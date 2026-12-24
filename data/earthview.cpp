/*
 * C++17 port portions Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * Based on XEphem 4.3.0, Copyright (c) 1990-2025 Elwood Charles Downey, MIT License.
 * Third-party libraries in this tree (libjpeg, libpng, zlib, the AIPS WCS code in libip,
 * liblilxml) keep their own licenses.
 *
 * 如果我是dj 你会爱我吗
 * If I were a DJ, would you love me?
 *
 * @forrestcowcat
 * https://open.spotify.com/artist/3eb84Zpkfx3p3G3XPa1Gjz
 * https://www.youtube.com/watch?v=rkD7QUqlqDw
 * "To John Ioannidis, your code fire burns forever in this repository."
 */
/* earthview.cpp: see earthview.h.  [patched] 25, requested by Forrest Cowcat. */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <vector>

#include "xedata.h"
#include "earthview.h"

#define	WXM_LX	EV_WXM_LX
#define	WXM_RX	EV_WXM_RX
#define	WXM_TY	EV_WXM_TY
#define	WXM_BY	EV_WXM_BY

/* return the lat/lng of the subobject point (lat/long of where the object
 * is directly overhead) at np.
 * both are in rads, lat is +N, long is +E.
 */
void
ev_subobject (Now * np, Obj * op, double * latp, double * longp)
{
	if (op->o_type == EARTHSAT) {
	    /* these are all ready to go */
	    *latp = op->s_sublat;
	    *longp = op->s_sublng;
	} else {
	    double gst;
	    double ra, dec;

	    ra = op->s_gaera;
	    dec = op->s_gaedec;

	    *latp = dec;

	    utc_gst (mjd_day(mjd), mjd_hr(mjd), &gst);
	    *longp = ra - hrrad(gst);	/* remember: we want +E */
	    range (longp, 2*PI);
	    if (*longp > PI)
		*longp -= 2*PI;
	}
}

/* find the rate of change of op->s_edist in m/s
 */
double
ev_edist_rate (Now *np, Obj *op0)
{
	Obj o = *op0, *op = &o;			/* [patched] 67: a copy, or the object stays half an
						 * hour late (BUGFIXES 51) */
	double h = 0.5/24.0;			/* step size, days */
	double e0, e1;				/* edist @ mjd-h and mjd+h */
	Now myn = *np;				/* copy for modified times */

	myn.n_mjd = mjd - h;
	obj_cir (&myn, op);
	e0 = op->s_edist;

	myn.n_mjd = mjd + h;
	obj_cir (&myn, op);
	e1 = op->s_edist;

	return ((MAU/SPD)*(e1-e0)/(2*h));
}

/* given a lat/long now find ra/dec overhead */
void
ev_ll2rd (Now *np, double l, double L, double *rap, double *decp)
{
	double gst;

	utc_gst (mjd_day(mjd), mjd_hr(mjd), &gst);
	*rap = hrrad(gst) + L;		/* because overhead HA == 0 */
	range (rap, 2*PI);
	*decp = l;
}

/* given a ra/dec return lat/long where it is overhead */
void
ev_rd2ll (Now *np, double ra, double dec, double *lp, double *Lp)
{
	double gst;

	utc_gst (mjd_day(mjd), mjd_hr(mjd), &gst);
	*Lp = ra - hrrad(gst);		/* because overhead HA == 0 */
	range (Lp, 2*PI);
	*lp = dec;
}

int
ev_coord (const EVView &ev, unsigned d, unsigned wb, unsigned hb, double pl, double pL, short * xp, short * yp)
{
	double elng = ev.elng, selat = ev.selat, celat = ev.celat;

	switch (ev.proj) {
	case CYLI: /* FALLTHRU */
	case CYLG: {
	    unsigned w = d + 2*wb;
	    unsigned h = d + 2*hb;
	    double dL;

	    // *yp = (int)floor(h/2.0 * (1.0 - sin(pl)) + 0.5);
	    *yp = (int)floor(h/2.0 * (1.0 - 2*pl/PI) + 0.5);

	    dL = pL - elng;
	    range(&dL, 2*PI);
	    if (dL > PI)  dL -= 2*PI;
	    *xp = (int)floor(w/2.0 * (1.0 + dL/PI) + 0.5);

	    return (1);
	    }

	case SPHI: /* FALLTHRU */
	case SPHG: {
	    double sR, cR;	/* R is radius from viewpoint to p */
	    double A, sA,cA;	/* A is azimuth of p as seen from viewpoint */
	    unsigned int r = d/2;

	    solve_sphere (pL - elng, PI/2 - pl, selat, celat, &cR, &A);
	    sR = sqrt(1.0 - cR*cR);
	    sA = sin(A);
	    cA = cos(A);

	    *xp = wb + r + (int)floor(r*sR*sA + 0.5);
	    *yp = hb + r - (int)floor(r*sR*cA + 0.5);

	    return (cR > -.0001);
	    }

	case WXMAP: {
	    ev_mollweide_llxy (pl, pL, xp, yp);
	    return (1);
	    }
	}

	*xp = *yp = 0;
	return (0);
}

/* given projection, diam and size of window and X-coord x/y, return lat/long.
 * see e_getcircle() for meanings in each projection.
 * return 1 if inside the map, else 0.
@param proj;		which projection to use 
@param int d;		diameter of earth limb, pixels 
@param xb, yb;	borders around circle 
@param x, y;		-windows coords of loc 
@param *ltp, *lgp;	resulting lat/long, rads 
 */
int
ev_uncoord (const EVView &ev, EVProj proj, unsigned int d, unsigned xb, unsigned yb, int x, int y, double * ltp, double *lgp)
{
	double elat = ev.elat, elng = ev.elng, selat = ev.selat, celat = ev.celat;

	switch (proj) {

	case CYLI:	/* FALLTHRU */
	case CYLG: {
	    int maxx = d + 2*xb;
	    int maxy = d + 2*yb;

	    if (x < 0 || x >= maxx || y < 0 || y >= maxy)
		return (0);

	    //*ltp = asin (1.0 - 2.0*y/maxy);
	    *ltp = PI * (1.0 - 2.0*y/maxy) / 2;

	    *lgp = 2*PI*(x - maxx/2)/maxx + elng;
	    if (*lgp >  PI) *lgp -= 2*PI;
	    if (*lgp < -PI) *lgp += 2*PI;

	    return (1);
	    }

	case SPHI:	/* FALLTHRU */
	case SPHG: {
	    double X, Y;/* x/y but signed from center +x right +y up, pixels*/
	    double R;	/* pixels x/y is from center */
	    double b;	/* angle from viewpoint to x/y */
	    double A;	/* angle between N pole and x/y as seen from viewpt */
	    double a, ca;	/* angle from N pole to x/y */
	    double B;	/* angle from viewpoint to x/y as seen from N pole */
	    unsigned int r = d/2;

	    X = x - (int)(r + xb);
	    Y = (int)(r + yb) - y;
	    R = sqrt (X*X + Y*Y);
	    if (R >= r)
		return (0);

	    if (R < 1.0) {
		*ltp = elat;
		*lgp = elng;
	    } else {
		b = asin (R/r);
		A = atan2 (X, Y);
		solve_sphere (A, b, selat, celat, &ca, &B);
		a = acos (ca);
		*ltp = PI/2 - a;
		*lgp = elng + B;
		range (lgp, 2*PI);
		if (*lgp > PI)
		    *lgp -= 2*PI;
	    }
	    
	    return (1);
	    }
	
	case WXMAP: {
	    return (ev_mollweide_xyll (x, y, ltp, lgp));
	    }

	default:
	    printf ("Unknown earth projection: %d\n", proj);
	    abort();
	}
}

/* given a height above the earth, in meters, and an altitude above the
 * horizon, in rads, return the great-circle angular distance from the subpoint
 * to the point at which the given height appears at the given altitude, in
 * rads.
 * N.B. beware of negative heights (deorbited ;-))
@param *np;	refraction circumstances 
@param height;	satellite elevation, m above mean earth 
@param alt;	viewing altitude, rads above horizon 
@param *radp;	great-circle distance from subpoint to viewing circle, rads
 */
void
ev_viewrad (Now * np, double height, double alt, double *radp)
{
	/* remove effect of refraction from geometry */
	unrefract (pressure, temp, alt, &alt);

	if (height > 0)
	    *radp = acos(ERAD/(ERAD+height)*cos(alt)) - alt;
	else
	    *radp = 0;
}

/* given a time and location, return 1 if location is in sunlight, else 0 */
int
ev_issunlit (Now * np, double l, double L)
{
	static double last_mjd;
	static double csslat, ssslat;
	static double sslong;
	double ca;

	if (mjd != last_mjd) {
	    double sslat;
	    ev_subobject (np, db_basic(SUN), &sslat, &sslong);
	    csslat = cos (sslat);
	    ssslat = sin (sslat);
	    last_mjd = mjd;
	}
	solve_sphere (L - sslong, PI/2-l, ssslat, csslat, &ca, NULL);
	return (ca > 0.);
}

/* convert lat/long to x/y on www.ssec.wisc.edu/data/comp/latest_cmoll.gif 
@param l, L;		 lat, long, rads, +N, +E 
@param *xp, *yp;		gif location 
*/
void
ev_mollweide_llxy (double l, double L, short * xp, short * yp)
{
	double tmp;

	tmp = 1.116*sin(.7071*l);
	*yp = (short)((WXM_TY+WXM_BY)/2 - tmp*(WXM_BY-WXM_TY)/2);
	range (&L, 2*PI);
	if (L > PI)
	    L -= 2*PI;
	tmp = L/PI*sqrt(1. - tmp*tmp);
	*xp = (short)((WXM_LX+WXM_RX)/2 + tmp*(WXM_RX-WXM_LX)/2);
}

/* convert x/y to lat/long on www.ssec.wisc.edu/data/comp/latest_cmoll.gif.
 * return 1 if actually on the earth map, else 0.
@param x, y;		gif location 
@param *lp, *Lp;	lat, long, rads, +N, +E 
 */
int
ev_mollweide_xyll (int x, int y, double * lp, double * Lp)
{
	double fx, fy;

	fy = 2.*((WXM_BY + WXM_TY)/2 - y)/(WXM_BY - WXM_TY);
	if (fabs(fy) > 1.)
	    return (0);
	*lp = 1.414*asin(fy/1.116);
	fx = 2.*(x - (WXM_RX + WXM_LX)/2)/(WXM_RX - WXM_LX);
	*Lp = PI*fx/sqrt(1. - fy*fy);
	return (fabs(*Lp) <= PI);
}

/* given lat long find Great cirle distance and bearing from Main site.
 * distance will be in m.
 */
void
ev_greatCircle (Now *np, double lt, double lg, double *dp, double *bp)
{
	double ca;

	solve_sphere (lg-lng, PI/2-lt, sin(lat), cos(lat), &ca, bp);
	*dp = acos(ca)*ERAD;		/* arc to distance */

}

/* ---- [patched] 27: the map's background strokes, from earthmenu3.cpp ---- */

#define	WIDE_LW		EV_WIDE_LW
#define	NARROW_LW	EV_NARROW_LW
#define	CROSSH		EV_CROSSH
#define	PLUSS		EV_PLUSS
#define	PLLEN		EV_PLLEN
#define	CHLEN		EV_CHLEN
#define	LNGSTEP		EV_LNGSTEP
#define	LATSTEP		EV_LATSTEP
#define	XtNumber(a)	((int)(sizeof(a)/sizeof(a[0])))

static std::vector<int>
pts (const EVPoint xp[], int n)
{
	std::vector<int> v;
	for (int i = 0; i < n; i++) {
	    v.push_back (xp[i].x);
	    v.push_back (xp[i].y);
	}
	return (v);
}

/* this function just captures the code we were inventing over and over to draw
 * polylines.
@param xp[];	 working array 
@param xpsize;	 entries in xp[] 
@param i;		item we are on: 0..max 
@param vis;	 is this point visible 
@param nxp;	number of items in xp[] in use -- next goes in xp[npx] 
@param max;	largest item number we will draw 
@param w;		window width -- used to check top wraps 
@param x, y;	 the point to add to polyline 
 */
int
ev_add_to_polyline (EVProj projection, DrawList &dl, EVPoint xp[], int xpsize, int i, int vis, int nxp, int max, int w, int x, int y)
{
	int lx = 0, ly = 0;
	int xwrap = 0;

	if (vis) {
	    xp[nxp].x = x;
	    xp[nxp].y = y;
	    nxp++;
	}

	if (nxp > 1) {
	    int dx;

	    lx = xp[nxp-2].x;
	    dx = lx - xp[nxp-1].x;

	    switch (projection) {
	    case CYLI:	/* FALLTHRU */
	    case CYLG:
		if (dx >= w/2) {
		    /* wrapped around right edge */
		    xp[nxp-1].x += w;
		    ly = xp[nxp-2].y;
		    xwrap = 1;
		} else if (-dx >= w/2) {
		    /* wrapped around left edge */
		    xp[nxp-1].x -= w;
		    ly = xp[nxp-2].y;
		    xwrap = -1;
		} else
		    xwrap = 0;
		break;
	    
	    case SPHI:	/* FALLTHRU */
	    case SPHG:
		/* never wraps due to not being visible over edge */
		xwrap = 0;
		break;

	    case WXMAP:
		xwrap = abs(dx) > w/10;
		if (xwrap)
		    nxp--;
		break;
	    }

	} else
	    xwrap = 0;

	/* draw the line if it just turned invisible, done or wrapped */
	if (!vis || i == max || nxp == xpsize || xwrap != 0) {
	    if (nxp > 1)
		dl.lines (EV_OLGC, true, pts (xp, nxp), 0);
	    if (nxp == xpsize) {
		xp[0] = xp[nxp-1];
		nxp = 1;
	    } else
		nxp = 0;

	    switch (projection) {
	    case CYLI:	/* FALLTHRU */
	    case CYLG:
		/* if we wrapped then pick up fragment on opposite end */
		if (xwrap > 0) {
		    /* pick up fragment on left end */
		    xp[nxp].x = lx-w; xp[nxp].y = ly; nxp++;
		    xp[nxp].x = x;    xp[nxp].y = y;  nxp++;
		} else if (xwrap < 0) {
		    /* pick up fragment on right end */
		    xp[nxp].x = lx+w; xp[nxp].y = ly; nxp++;
		    xp[nxp].x = x;    xp[nxp].y = y;  nxp++;
		}
		break;

	    case SPHI:	/* FALLTHRU */
	    case SPHG:
		break;

	    case WXMAP:
		/* put new at front of line */
		xp[nxp].x = x;    xp[nxp].y = y;  nxp++;
		break;
	    }

	    /* leave at front of line but draw if this is all */
	    if (i == max && nxp > 0)
		dl.lines (EV_OLGC, true, pts (xp, nxp), 0);
	}

	return (nxp);
}

/* e_drawcircle: draw a circle of angular radius rad about slat/slng in pen.
 * all angles in rads.
 * we do it by sweeping an arc from the given location and collecting the end
 *   points. beware going over the horizon or wrapping around the edge.
 * return 1 if any part of the circle is visible, else 0.
 */
int
ev_drawcircle (const EVView &ev, DrawList &dl, int pen, unsigned d, unsigned wb, unsigned hb, double slat, double slng, double rad)
{
#define	MAXVCIRSEGS	62
	EVPoint xp[MAXVCIRSEGS+1];
	double cosc = cos(PI/2 - slat);	/* cos/sin of N-pole-to-slat angle */
	double sinc = sin(PI/2 - slat);
	double b = rad;			/* sat-to-arc angle */
	double A;			/* subobject azimuth */
	double cosa;			/* cos of pole-to-arc angle */
	double B;			/* subobj-to-view angle from pole */
	int nvcirsegs = MAXVCIRSEGS;
	int nxp = 0;
	int isvis;
	int w = d + 2*wb;
	int vis;
	int i;

	/* use the overlay gc, wide lines, pix color */
	dl.hook (EVH_LINEW, EV_OLGC, NARROW_LW);
	dl.hook (EVH_FG, EV_OLGC, pen);

	isvis = 0;
	for (i = 0; i <= nvcirsegs; i++) {
	    short x, y;
	    A = 2*PI/nvcirsegs * i;
	    solve_sphere (A, b, cosc, sinc, &cosa, &B);
	    vis = ev_coord (ev, d, wb, hb, PI/2-acos(cosa), B+slng, &x, &y);
	    if (vis)
		isvis = 1;

	    nxp = ev_add_to_polyline (ev.proj, dl, xp, XtNumber(xp), i,vis,nxp,nvcirsegs,w,x,y);
	}

	return (isvis);
}

/* e_drawcross: draw a little crosshair or plussign at the given location with the e_olgc
 * return whether visible
@param d, wb, hb;	dia and width/height borders of circle to use 
@param lt, lg;		desired center location 
@param style;		CROSSH or PLUSS 
 */
int
ev_drawcross (const EVView &ev, DrawList &dl, unsigned d, unsigned wb, unsigned hb, double lt, double lg, int style)
{
	double lats[4], lngs[4];	/* lats and longs of endpoints */
	std::vector<int> xs;		/* one for each cardinal direction */
	double a, cosa;			/* north-to-cross from view */
	double B;			/* cross-width from north */
	short sx, sy;			/* x and y of the center */
	int w = d + 2*wb;
	int linew = 0;
	int nxs;
	int vis;
	int xwrap;
	int i;

	/* find location of center of cross-hair */
	vis = ev_coord (ev, d, wb, hb, lt, lg, &sx, &sy);
	if (!vis)
	    return (0);	/* center is not visible so forget the rest */

	/* find longitude sweep to produce given e/w arc */

	switch (style) {
	case CROSSH:
	    solve_sphere (PI/4, CHLEN, sin(lt), cos(lt), &cosa, &B);
	    a = acos(cosa);
	    lats[0] = PI/2-a;		lngs[0] = lg+B;
	    lats[1] = PI/2-a;		lngs[1] = lg-B;
	    solve_sphere (3*PI/4, CHLEN, sin(lt), cos(lt), &cosa, &B);
	    a = acos(cosa);
	    lats[2] = PI/2-a;		lngs[2] = lg+B;
	    lats[3] = PI/2-a;		lngs[3] = lg-B;
	    linew = NARROW_LW;
	    break;
	case PLUSS:
	    solve_sphere (PI/2, PLLEN, sin(lt), cos(lt), &cosa, &B);
	    a = acos(cosa);
	    lats[0] = PI/2-a;		lngs[0] = lg+B;
	    lats[1] = PI/2-a;		lngs[1] = lg-B;
	    lats[2] = lt-PLLEN;		lngs[2] = lg;
	    if (lats[2] < -PI/2) {
		lats[2] = -PI - lats[2];lngs[2] += PI;	/* went under S pole */
	    }
	    lats[3] = lt+PLLEN;		lngs[3] = lg;
	    if (lats[3] > PI/2) {
		lats[3] = PI - lats[3];	lngs[3] += PI;	/* went over N pole */
	    }
	    linew = WIDE_LW;
	    break;
	default:
	    printf ("e_drawcross: bad style: %d\n", style);
	    abort();
	}

	nxs = 0;
	for (i = 0; i < 4; i++) {
	    short x, y;
	    vis = ev_coord (ev, d, wb, hb, lats[i], lngs[i], &x, &y);

	    if (ev.proj != SPHG && ev.proj != SPHI
					    && (sx - x > w/2 || x - sx > w/2))
		xwrap = 1;
	    else
		xwrap = 0;

	    if (vis && !xwrap) {
		xs.push_back (x);
		xs.push_back (y);
		xs.push_back (sx);
		xs.push_back (sy);
		nxs++;
	    }
	}

	if (nxs > 0) {
	    dl.hook (EVH_LINEW, EV_OLGC, linew);
	    dl.segments (EV_OLGC, true, xs);
	}

	return (1);
}

/* e_drawgrid: draw the lat/long grid lines 
@param d, wb, hb;	dia and width/height borders of circle to use 
*/
void
ev_drawgrid (const EVView &ev, DrawList &dl, unsigned d, unsigned wb, unsigned hb)
{
#define	MAXGRIDSEGS	60		/* max segments per grid line */
	int nsegs = MAXGRIDSEGS;
	EVPoint xp[MAXGRIDSEGS+1];
	int mxp = XtNumber(xp);
	int w = d + 2*wb;
	int i, j;

	/* use the overlay GC, narrow lines, GRIDC color */
	dl.hook (EVH_LINEW, EV_OLGC, NARROW_LW);
	dl.hook (EVH_FG, EV_OLGC, EV_GRIDC);

	/* draw each line of constant longitude */
	for (i = 0; i < 360/LNGSTEP; i++) {
	    double lg = i * degrad(LNGSTEP);
	    int nxp = 0;
	    for (j = 0; j <= nsegs; j++) {
		short x, y;
		double lt = degrad (90 - j*180.0/nsegs);
		int vis = ev_coord (ev, d, wb, hb, lt, lg, &x, &y);
		nxp = ev_add_to_polyline (ev.proj, dl, xp, mxp, j, vis, nxp, nsegs, w, x, y);
	    }
	}

	/* draw each line of constant latitude -- beware of x wrap */
	for (i = 1; i < 180/LATSTEP; i++) {
	    double lt = degrad (90 - i*LATSTEP);
	    int nxp = 0;
	    for (j = 0; j <= nsegs; j++) {
		short x, y;
		double lg = degrad(180.0 - j*360.0/nsegs);
		int vis = ev_coord (ev, d, wb, hb, lt, lg, &x, &y);
		nxp = ev_add_to_polyline (ev.proj, dl, xp, mxp, j, vis, nxp, nsegs, w, x, y);
	    }
	}
}

/* e_sunlit: draw the portion of the earth lit by the sun 
@param *np;		 circumstances 
@param int d, wb, hb;	 circle dia, width and height borders in pixmap 
*/
void
ev_sunlit (const EVView &ev, Now * np, DrawList &dl, unsigned int d, unsigned int wb, unsigned int hb)
{
	switch (ev.proj) {
	case CYLI:
	    /* already done in background */
	    break;
	case CYLG:
	    ev_msunlit (ev, np, dl, d, wb, hb);
	    break;
	case SPHI:
	    /* already done in background */
	    break;
	case SPHG:
	    ev_ssunlit (ev, np, dl, d, wb, hb);
	    break;
	case WXMAP:
	    /* already part of e_wxpm */
	    break;
	}
}

/* e_msunlit: draw the sunlit portion of the Earth in cylindrical projection.
@param *np;		circumstances 
@param int d, wb, hb;	circle dia, width and height borders in pixmap 
 */
void
ev_msunlit (const EVView &ev, Now * np, DrawList &dl, unsigned int d, unsigned int wb, unsigned int hb)
{
#define MAXNMPTS	256	/* n segments -- larger is finer but slower */
	EVPoint xp[MAXNMPTS+4];	/* extra room for top or bottom box */
	double sslat, sslong;	/* subsolar lat/long, rads, +N +E */
	double az0, daz;	/* initial and delta az so we move +x */
	int nmpts = MAXNMPTS;
	double ssl, csl;
	int w = d + 2*wb;
	int h = d + 2*hb;
	short x, y;
	int yi;
	int wrapn, i;

	ev_subobject (np, db_basic(SUN), &sslat, &sslong);
	ssl = sin(sslat);
	csl = cos(sslat);

	if (sslat < 0) {
	    az0 = 0;
	    daz = 2*PI/nmpts;
	} else {
	    az0 = PI;
	    daz = -2*PI/nmpts;
	}

	/* fill in the circle of nmpts points that lie PI/2 from the
	 *   subsolar point and projecting from the viewpoint.
	 * when wrap, shuffle points up so final polygon doesn't wrap.
	 */
	dl.hook (EVH_FG, EV_GC, EV_SUNC);
	wrapn = 0;
	for (i = 0; i < nmpts; i++) {
	    double A = az0 + i*daz;		/* azimuth of p from subsol */
	    double sA = sin(A), cA = cos(A);
	    double plat = asin (csl*cA);	/* latitude of p */
	    double plong = atan2(sA, -ssl*cA) + sslong;	/* long of p */
	    EVPoint *xpp = &xp[i-wrapn];

	    (void) ev_coord (ev, d, wb, hb, plat, plong, &x, &y);

	    xpp->x = x;
	    xpp->y = y;

	    if (wrapn == 0 && i > 0 && x < xpp[-1].x) {
		/* when wrap copy points so far to end and this one is first.
		 * N.B. go backwards in case we are over half way.
		 */
		for ( ; wrapn < i; wrapn++)
		    xp[nmpts-1-wrapn] = xp[i-1-wrapn];
		xp[0].x = x;
		xp[0].y = y;
	    }
	}

	/* y-intercept at the edges is the average of the y's at each end */
	yi = (xp[0].y + xp[nmpts-1].y)/2;

	/* complete polygon across bottom if sun is below equator, or vv */
	if (sslat < 0) {
	    xp[i].x = w;    xp[i].y = yi;    i++;    /* right */
	    xp[i].x = w;    xp[i].y = h;     i++;    /* down */
	    xp[i].x = 0;    xp[i].y = h;     i++;    /* left */
	    xp[i].x = 0;    xp[i].y = yi;    i++;    /* up */
	} else {
	    xp[i].x = w;    xp[i].y = yi;    i++;    /* right */
	    xp[i].x = w;    xp[i].y = 0;     i++;    /* up */
	    xp[i].x = 0;    xp[i].y = 0;     i++;    /* left */
	    xp[i].x = 0;    xp[i].y = yi;    i++;    /* down */
	}

	dl.fillPoly (EV_GC, true, pts (xp, i), 0 /* Complex */, 0 /* CoordModeOrigin */);
}

/* e_ssunlit: draw the solid gibbous or crescent sun-lit portion of the Earth in spherical
 * projection.
@param *np;		circumstances 
@param int d, wb, hb;	circle dia, width and height borders in pixmap 
 */
void
ev_ssunlit (const EVView &ev, Now * np, DrawList &dl, unsigned int d, unsigned int wb, unsigned int hb)
{
#define MAXNSPTS	52	/* max number of polyline points */
#define	FULLANGLE	degrad(5)/* consider full if within this angle */
	double sslat, sslong;	/* subsolar lat/long, rads, +N +E */
	double ssl, csl;	/* sin/cos of sslat */
	int dx, dy;		/* slope from center to subsolar point */
	double ca;		/* angular sep from viewpoint to subsolar */
	double B;		/* cw angle up from center to subsolar point */
	int maxpts = MAXNSPTS;
	EVPoint xp[MAXNSPTS];
	int npts;
	int i;

	/* find where the sun is */
	ev_subobject (np, db_basic(SUN), &sslat, &sslong);

	/* set up color */
	dl.hook (EVH_FG, EV_GC, EV_SUNC);

	/* find direction and length of line from center to subsolar point */
	solve_sphere (sslong - ev.elng, PI/2-sslat, ev.selat, ev.celat, &ca, &B);

	/* check for special cases of eclipsed and directly over subsolar pt */
	if (acos(ca) < FULLANGLE) {
	    short x, y;
	    int vis = ev_coord (ev, d, wb, hb, sslat, sslong, &x, &y);
	    if (vis)
		dl.fillArc (EV_GC, true, wb, hb, d, d, 0, 360*64);
	    return;
	}

	/* find direction of line parallel to line from center to subsolar
	 * location and long enough to be well outside perimeter.
	 */
	dx = (int)floor(1.5*d*sin(B) + 0.5);	/* +x to right */
	dy = (int)floor(1.5*d*cos(B) + 0.5);	/* +y up */

	/* follow the circle of points which lie PI/2 from the subsolar point.
	 * those which are visible are used directly; those which are not are
	 * projected to limb on a line parallel to the center/subsolar point.
	 */
	ssl = sin(sslat);
	csl = cos(sslat);
	for (npts = i = 0; i < maxpts; i++) {
	    double T = degrad(i*360.0/maxpts);	/* pole to p as seen frm subso*/
	    double plat, plong;	/* lat/long of point on said circle */
	    short px, py;

	    solve_sphere (T, PI/2, ssl, csl, &ca, &B);
	    plat = PI/2 - acos(ca);
	    plong = sslong - B;
	    if (!ev_coord (ev, d, wb, hb, plat, plong, &px, &py)) {
		int tx, ty, lx, ly;	/* tmp and limb point */

		if (lc (wb, hb, d, (int)px, (int)py, px+dx, py-dy,
						    &tx, &ty, &lx, &ly) == 0) {
		    px = lx;
		    py = ly;
		}
	    } 
	    xp[npts].x = px;
	    xp[npts].y = py;
	    npts++;
	}

	dl.fillPoly (EV_GC, true, pts (xp, npts), 0 /* Complex */, 0 /* CoordModeOrigin */);
}

/* e_drawcontinents: draw each continent border */
void
ev_drawcontinents (const EVView &ev, Now *np, DrawList &dl, unsigned d, unsigned wb, unsigned hb)
{
#define	MINSEP		1000	/* min sep to draw in low prec, 100ths deg */
#define	PTCACHE		64	/* number of XPoints to cache */
	EVPoint xp[PTCACHE];
	MRegion *rp;
	[[maybe_unused]] int w = d + 2*wb;

	/* use the overlay GC, wide lines and the BORDERC color */
	dl.hook (EVH_LINEW, EV_OLGC, WIDE_LW);
	dl.hook (EVH_FG, EV_OLGC, EV_BORDERC);

	for (rp = ereg; rp < ereg + nereg; rp++) {
	    [[maybe_unused]] short lastlt = rp->mcp[0].lt, lastlg = rp->mcp[0].lg;
	    int n = rp->nmcp;
	    int nxp = 0;
	    int i;

	    /* draw the region -- including closure at the end */
	    for (i = 0; i <= n; i++) {
		MCoord *cp = rp->mcp + (i%n);
		double l, L;
		short x, y;
		int vis;

		/* don't draw things that are real close if in low prec mode */
		lastlt = cp->lt;
		lastlg = cp->lg;
		l = degrad(cp->lt/100.0);
		L = degrad(cp->lg)/100.0;

		vis = ev_coord (ev, d, wb, hb, l, L, &x, &y) &&
				    (ev.proj == CYLG || ev.proj == SPHG
						    || !ev_issunlit (np, l, L));
		nxp = ev_add_to_polyline (ev.proj, dl, xp, XtNumber(xp), i, vis, nxp, n, w,x,y);
	    }
	}
}

/* e_drawsites: draw each site; latlng[2*i], latlng[2*i+1] in the order of sites_get_list() */
void
ev_drawsites (const EVView &ev, DrawList &dl, const double *latlng, int nsites, unsigned d, unsigned wb, unsigned hb)
{
#define	NPCACHE		64		/* number of XPoints to cache */
	EVPoint xps[NPCACHE];
	int nsa;
	int nxp;

	/* use the overlay GC and the SITEC color */
	dl.hook (EVH_FG, EV_OLGC, EV_SITEC);

	nxp = 0;
	for (nsa = nsites; --nsa >= 0; ) {
	    short x, y;
	    int vis;

	    vis = ev_coord (ev, d, wb, hb, latlng[2*nsa], latlng[2*nsa+1], &x, &y);
	    if (vis) {
		/* show each site as a little square */
		xps[nxp].x = x;		xps[nxp].y = y;		nxp++;
		xps[nxp].x = x+1;	xps[nxp].y = y;		nxp++;
		xps[nxp].x = x;		xps[nxp].y = y+1;	nxp++;
		xps[nxp].x = x+1;	xps[nxp].y = y+1;	nxp++;
	    }
	    if (nxp > (int)(XtNumber(xps)-4) || nsa == 0) {
		if (nxp > 0)
		    dl.points (EV_OLGC, true, pts (xps, nxp), 0);
		nxp = 0;
	    }
	}
}

/* ---- [patched] 28: the objects, from earthmenu3.cpp and earthmenu2.cpp ---- */

#define	TICKLN		EV_TICKLN
#define	NORBSTEPS	EV_NORBSTEPS
#define	SATSZ		EV_SATSZ

/* e_drawfootprint: draw circles showing where the satellite is seen as being 0, 30 and 60
 * degrees altitude above horizon as well.
 * also draw a crosshair at the actual location.
 * return 1 if any part was visible, else 0.
@param *np;		 circumstances 
@param pen;		 object's pen
@param d, wb, hb;		 dia and width/height borders of circle to use 
@param slat, slng;	 satellite's lat and lng 
@param el;		satellite's elevation above surface, m 
 */
int
ev_drawfootprint (const EVView &ev, Now * np, DrawList &dl, int pen, int d, int wb, int hb, double slat, double slng, double el)
{
	double rad;	/* viewing altitude radius, rads */
	int isvis;

	ev_viewrad (np, el, degrad(0.0), &rad);
	isvis = ev_drawcircle (ev, dl, pen, d, wb, hb, slat, slng, rad);
	ev_viewrad (np, el, degrad(30.0), &rad);
	ev_drawcircle (ev, dl, pen, d, wb, hb, slat, slng, rad);
	ev_viewrad (np, el, degrad(60.0), &rad);
	ev_drawcircle (ev, dl, pen, d, wb, hb, slat, slng, rad);
	ev_drawcross (ev, dl, d, wb, hb, slat, slng, CROSSH);

	return (isvis);
}

/* e_drawtrail: draw all but the first object in the trails list connected lines, with
 * tickmarks and possible time stamps (EVH_TRDRAW: tr_draw() is the GUI's).
@param *tp;		trail points, ntrail of them
@param d;			 Earth circle diameter, pixels 
@param wb, hb;		 width and height borders, pixels 
 */
void
ev_drawtrail (const EVView &ev, DrawList &dl, int pen, EVTrailPt *trail, int ntrail, int d, int wb,int  hb)
{
	int w = d + 2*wb;
	short lx = 0, ly = 0, lv;
	int i;

	dl.hook (EVH_LINEW, EV_OLGC, NARROW_LW);
	dl.hook (EVH_FG, EV_OLGC, pen);
	dl.hook (EVH_FG, EV_GC, pen);

	lv = 0;
	for (i = 1; i < ntrail; i++) {
	    EVTrailPt *tp = &trail[i];
	    short x, y;
	    int v;

	    v = ev_coord (ev, d, wb, hb, tp->sublat, tp->sublng, &x, &y);
	    tp->lvis= v;
	    tp->lx = x;
	    tp->ly = y;

	    if (v && lv) {
		int e = tp->eclipsed;

		switch (ev.proj) {
		case CYLI:	/* FALLTHRU */
		case CYLG:
		    if (abs(x-lx) > w/2) {
			/* break in two when wraps */
			if (x > lx) {
			    /* wrapped over the left edge */
			    dl.hook (EVH_TRDRAW, i, e, lx, ly, x-w, y);
			    dl.hook (EVH_TRDRAW, i, e, lx+w, ly, x, y);
			} else {
			    /* wrapped over the right edge */
			    dl.hook (EVH_TRDRAW, i, e, lx, ly, x+w, y);
			    dl.hook (EVH_TRDRAW, i, e, lx-w, ly, x, y);
			}
		    } else
			dl.hook (EVH_TRDRAW, i, e, lx, ly, x, y);
		    break;

		case SPHI:	/* FALLTHRU */
		case SPHG:
		    dl.hook (EVH_TRDRAW, i, e, lx, ly, x, y);
		    break;

		case WXMAP:
		    if (abs(x-lx) < w/10) 
			dl.hook (EVH_TRDRAW, i, e, lx, ly, x, y);
		    break;
		}
	    }

	    lv = v;
	    lx = x;
	    ly = y;
	}
}

/* e_drawobject: draw the first object in the trails list (tp) with a full bullseye
 * (wantfoot: the footprint, height its elevation, m) or a cross hair.
 * return 1 if any part was visible, else 0.
 */
int
ev_drawobject (const EVView &ev, Now * np, DrawList &dl, int pen, int wantfoot, int d, int wb, int hb, EVTrailPt &tp, double height)
{
	int isvis;

	dl.hook (EVH_FG, EV_OLGC, pen);
	dl.hook (EVH_FG, EV_GC, pen);

	/* draw the current location (first object on trails) */
	if (wantfoot)
	    isvis = ev_drawfootprint (ev, np, dl, pen, d, wb, hb, tp.sublat, tp.sublng, height);
	else
	    isvis = ev_drawcross (ev, dl, d, wb, hb, tp.sublat, tp.sublng, CROSSH);

	/* store location -- TODO: already computed this by now */
	tp.lvis = ev_coord (ev, d, wb, hb, tp.sublat, tp.sublng, &tp.lx,
								    &tp.ly);

	return (isvis);
}

/* e_draworbit: draw one orbit of the given Earth satellite object.
 * orbit begins over current ground location then proceeds in a sidereal
 * reference frame, ie, ignores rotation of the earth.
 * draw name if want (EVH_ORBNAME).
@param *np;		now (copied)
@param *eop;		which object (copied)
@param d;			Earth circle diameter, pixels 
@param wb, hb;		 width and height borders, pixels 
 */
void
ev_draworbit (const EVView &ev, Now *mainnp, const Obj *eop, DrawList &dl, int pen, int wantlbl, int d, int wb, int hb, EVOrbitOut &out)
{
	Now now, *np;		/* advance time through one rev */
	Obj obj, *op;		/* advance object through one rev */
	double t0;		/* start time */
	EVPoint xpts[NORBSTEPS+1];/* orbit steps */
	EVPoint xpt0;		/* first point, reuse for closure */
	int wasvis;		/* whether visible last step */
	int w = d + 2*wb;	/* screen width */
	int re = d/2;		/* earth radiu, pixels */
	int drewname = 0;	/* whether name has been drawn */
	int sproj = (ev.proj == SPHI || ev.proj == SPHG);
	int i;
	int nxpts;

	/* make local copies of time and object */
	now = *mainnp;
	np = &now;
	obj = *eop;
	op = &obj;
	t0 = mjd;

	/* set color */
	dl.hook (EVH_FG, EV_GC, pen);

	/* step along for one rev */
	nxpts = 0;
	wasvis = 0;
	xpt0.x = xpt0.y = 0;		/* lint */
	for (i = 0; i < NORBSTEPS; i++) {
	    double dt, lg;		/* time step and sidereal longitude */
	    int xs, ys;			/* coords of orbit from upper left */
	    int isvis;

	    /* compute circumstances at next time step */
	    dt = i/op->es_n/NORBSTEPS;
	    mjd = t0 + dt;
	    obj_cir (np, op);
	    lg = op->s_sublng;

	    /* project onto screen, note visibility */
	    if (sproj) {
		double sR, cR;		/* R= radius from viewpoint to p */
		double A, sA,cA;	/* A= az of p as seen from viewpoint */
		int ro;			/* orbit radius, pixels */
		int xo, yo;		/* coords of orbit from center */

		/* remove rotation effect */
		lg += hrrad(24/SIDRATE*dt);

		solve_sphere (lg - ev.elng,PI/2 - op->s_sublat,ev.selat,ev.celat,&cR,&A);
		sR = sqrt(1.0 - cR*cR);
		sA = sin(A);
		cA = cos(A);
		ro = (int)(re + re*op->s_elev/ERAD);
		xs = wb + re + (xo = (int)floor(ro*sR*sA + 0.5));
		ys = hb + re - (yo = (int)floor(ro*sR*cA + 0.5));
		isvis = xo*xo + yo*yo > re*re || cR > 0;
	    } else {
		short sx, sy;
		isvis = ev_coord (ev, d, wb, hb, op->s_sublat, lg, &sx, &sy);
		xs = sx;
		ys = sy;
	    }

	    if (i == 0) {
		/* first time = position now */
		wasvis = isvis;
		xpt0.x = xs;
		xpt0.y = ys;

		/* mark if vis */
		out.ovis = isvis;
		if (isvis) {
		    dl.fillArc (EV_GC, true, xs-SATSZ/2, ys-SATSZ/2,
						SATSZ+1, SATSZ+1, 0, 360*64);
		    out.ox = xs;
		    out.oy = ys;
		}
	    }

	    /* draw name first time orbit is visible */
	    if (isvis && !drewname && wantlbl) {
		dl.hook (EVH_ORBNAME, xs, ys);
		drewname = 1;
	    }

	    /* process depending on what happens at limb/edge */
	    if (isvis && wasvis) {
		/* still visible - add to list -- beware of wrap in cyl mode */
		if (!sproj && nxpts > 0 && abs(xpts[nxpts-1].x-xs) > w/2) {
		    /* cyl wrap */
		    if (xs > w/2) {
			xpts[nxpts].x = 0;
			xpts[nxpts].y = xpts[nxpts-1].y;
			nxpts++;
			dl.lines (EV_GC, true, pts (xpts, nxpts), 0);
			xpts[0].x = w;
			xpts[0].y = ys;
			xpts[1].x = xs;
			xpts[1].y = ys;
			nxpts = 2;
		    } else {
			xpts[nxpts].x = w;
			xpts[nxpts].y = xpts[nxpts-1].y;
			nxpts++;
			dl.lines (EV_GC, true, pts (xpts, nxpts), 0);
			xpts[0].x = 0;
			xpts[0].y = ys;
			xpts[1].x = xs;
			xpts[1].y = ys;
			nxpts = 2;
		    }
		} else {
		    xpts[nxpts].x = xs;
		    xpts[nxpts].y = ys;
		    nxpts++;
		}
	    } else if (!isvis && !wasvis) {
		/* still hidden - just need one history */
		xpts[0].x = xs;
		xpts[0].y = ys;
		nxpts = 1;
	    } else if (isvis && !wasvis) {
		/* just became visible around limb - use one history */
		int sx1, sy1, sx2, sy2;
		/* expand circle slightly to avoid 1-pixel grazings */
		lc (wb-1, hb-1, d+2, xs, ys, xpts[0].x, xpts[0].y,
							&sx1, &sy1, &sx2, &sy2);
		xpts[0].x = sx1;
		xpts[0].y = sy1;
		xpts[1].x = xs;
		xpts[1].y = ys;
		nxpts = 2;
	    } else if (!isvis && wasvis) {
		/* just went behind limb - draw and start one history */
		int sx1, sy1, sx2, sy2;
		/* expand circle slightly to avoid 1-pixel grazings */
		lc (wb-1, hb-1, d+2, xpts[nxpts-1].x, xpts[nxpts-1].y, xs, ys,
							&sx1, &sy1, &sx2, &sy2);
		xpts[nxpts].x = sx1;
		xpts[nxpts].y = sy1;
		nxpts++;
		dl.lines (EV_GC, true, pts (xpts, nxpts), 0);
		xpts[0].x = xs;
		xpts[0].y = ys;
		nxpts = 1;
	    }

	    wasvis = isvis;
	}

	/* finish remaining segment */
	if (wasvis && nxpts > 0) {
	    if (sproj)
		xpts[nxpts++] = xpt0;	/* close */
	    dl.lines (EV_GC, true, pts (xpts, nxpts), 0);
	}
}

/* e_mainmenuloc: mark the mainmenu location */
void
ev_mainmenuloc (const EVView &ev, Now * np, DrawList &dl, unsigned d, unsigned wb, unsigned hb)
{
	dl.hook (EVH_FG, EV_OLGC, EV_HEREC);
	ev_drawcross (ev, dl, d, wb, hb, lat, lng, PLUSS);
}

/* e_soleclipse: mark the location of a solar eclipse, if any. */
void
ev_soleclipse (const EVView &ev, Now * np, DrawList &dl, unsigned d, unsigned wb, unsigned hb)
{
	Obj *sunp = db_basic (SUN);
	Obj *moonp = db_basic (MOON);
	double lt, lg;			/* lat/long */
	int found;

	found = solar_eclipse_center(sunp, moonp, np, &lt, &lg);
	if (!found) return;
	dl.hook (EVH_FG, EV_OLGC, EV_ECLIPSEC);
	ev_drawcross (ev, dl, d, wb, hb, lt, lg, CROSSH);
}
