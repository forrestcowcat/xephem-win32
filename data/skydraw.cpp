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
/* skydraw.cpp: see skydraw.h.  [patched] 32, requested by Forrest Cowcat.
 * The bodies are those of GUI/xephem/skyviewmenu5.cpp line for line.  The X calls they made are
 * the macros below, which add to D.dl in the same order; GC and colour changes are hooks.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <ctype.h>

#include <algorithm>
#include <vector>

#include "xedata.h"
#include "host.h"
#include "preferences.h"
#include "skydraw.h"

namespace {
/* X's point and segment: shorts, as the original's arithmetic on them */
typedef SVXPoint XPoint;
typedef SVXSegment XSegment;
typedef SVXArc XArc;	/* [patched] 35 */
typedef SVXRect XRectangle;
struct XCharStruct { short lbearing, rbearing, width, ascent, descent; unsigned short attributes; };
struct SDFont { int fid; };
const SDFont sd_pf = {SVF_PF}, sd_cf = {SVF_CF}, sd_gf = {SVF_GF};
}

static void
sd_points (SVDraw &D, int gc, const XPoint *p, int n, int mode)
{
	std::vector<int> v;
	for (int i = 0; i < n; i++) {
	    v.push_back (p[i].x);
	    v.push_back (p[i].y);
	}
	D.dl->points (gc, true, v, mode);
}

static void
sd_lines (SVDraw &D, int gc, const XPoint *p, int n, int mode)
{
	std::vector<int> v;
	for (int i = 0; i < n; i++) {
	    v.push_back (p[i].x);
	    v.push_back (p[i].y);
	}
	D.dl->lines (gc, true, v, mode);
}

static void
sd_segments (SVDraw &D, int gc, const XSegment *s, int n)
{
	std::vector<int> v;
	for (int i = 0; i < n; i++) {
	    v.push_back (s[i].x1);
	    v.push_back (s[i].y1);
	    v.push_back (s[i].x2);
	    v.push_back (s[i].y2);
	}
	D.dl->segments (gc, true, v);
}

static void
sd_font (SVDraw &D, int gc, int fid)
{
	D.gcfont[gc] = fid;
	D.dl->hook (SVH_FONT, gc, fid);
}

static void
sd_extents (SVDraw &D, int fid, int query, const char *s, int l, int *dir, int *asc, int *dsc,
								XCharStruct *all)
{
	SVExtents e;
	D.extents (D.arg, fid, query, s, l, e);
	*dir = e.dir;
	*asc = e.font_ascent;
	*dsc = e.font_descent;
	all->lbearing = e.lbearing;
	all->rbearing = e.rbearing;
	all->width = e.width;
	all->ascent = e.ascent;
	all->descent = e.descent;
	all->attributes = 0;
}

#define	XPSDrawLine(dsp,win,gc,x1,y1,x2,y2)	D.dl->line (gc, true, x1, y1, x2, y2)
#define	XPSDrawString(dsp,win,gc,x,y,s,l)	D.dl->string (gc, true, x, y, s, l)
#define	XPSDrawArc(dsp,win,gc,x,y,w,h,a1,a2)	D.dl->arc (gc, true, x, y, w, h, a1, a2)
#define	XPSDrawPoints(dsp,win,gc,p,n,m)		sd_points (D, gc, p, n, m)
#define	XPSDrawLines(dsp,win,gc,p,n,m)		sd_lines (D, gc, p, n, m)
#define	XPSDrawSegments(dsp,win,gc,s,n)		sd_segments (D, gc, s, n)
#define	XSetFont(dsp,gc,f)			sd_font (D, gc, f)
#define	XSetForeground(dsp,gc,p)		D.dl->hook (SVH_FG, gc, p)
#define	XSetLineAttributes(dsp,gc,w,st,c,j)	D.dl->hook (SVH_LINE, gc, w, st)
#define	XGContextFromGC(gc)			(gc)
#define	XQueryTextExtents(dsp,gcx,s,l,d,a,ds,all) sd_extents (D, D.gcfont[gcx], 1, s, l, d, a, ds, all)
#define	XTextExtents(fs,s,l,d,a,ds,all)		sd_extents (D, (fs)->fid, 0, s, l, d, a, ds, all)
#define	sv_set_dashed_cnsgc(dsp,d)		D.dl->hook (SVH_CNSDASH, d)
#define	split_line(dsp,win,gc,a,b,c,d)		svd_split_line (v, D, gc, a, b, c, d)
#define	split_lines(dsp,win,gc,p,n)		svd_split_lines (v, D, gc, p, n)
#define	split_segs(dsp,win,gc,s,n)		svd_split_segs (v, D, gc, s, n)
#define	split_wrap(sp,xw,yw)			svd_split_wrap (v, sp, xw, yw)
#define	draw_cnsname(dsp,win,i,a,b,c,d)		svd_cnsname (v, D, i, a, b, c, d)
#define	XtNumber(a)		((int)(sizeof(a)/sizeof(a[0])))
#define	XtMalloc(n)		malloc(n)
#define	XtFree(p)		free(p)
#define	xe_msg			host_msg
#define	CoordModeOrigin		0
#define	LineSolid		SV_SOLID
#define	LineOnOffDash		SV_DASHED
#define	CapButt			0
#define	JoinMiter		0
#define	sv_strgc		SVG_STR
#define	sv_cnsgc		SVG_CNS
#define	sv_pf			(&sd_pf)
#define	sv_cf			(&sd_cf)
#define	eq_p			SVP_EQ
#define	cnsbnd_p		SVP_CNSBND
#define	cnsfig_p		SVP_CNSFIG
#define	cnsnam_p		SVP_CNSNAM
#define	want_conn		D.want_conn
#define	want_cona		D.want_cona
#define	want_conf		D.want_conf
#define	aa_mode	v.aa_mode
#define	cyl_proj v.cyl_proj
#define	sv_altdec v.altdec
#define	sv_azra	v.azra
#define	sv_vfov	v.vfov
#define	sv_dfov	v.dfov
#define	sv_h	v.h
#define	sv_loc(a,b,x,y)		svv_loc (v, a, b, x, y)
#define	sv_other(a,b,aa,p,q)	svv_other (np, a, b, aa, p, q)
#define	sv_fullwhere		svv_fullwhere
#define	segisvis(a,b,c,d,e,f,g,h)	svv_segisvis (v, a, b, c, d, e, f, g, h)
#define	GAL_W		SV_GAL_W
#define	ASR		SV_ASR
#define	EQ_NON		3	/* dots on in equator line pattern */
#define	EQ_NOFF		6	/* dots off in equator line pattern */
#define	ECL_NON		2	/* dots on in ecliptic line pattern */
#define	ECL_NOFF	2	/* dots off in ecliptic line pattern */
#define	GAL_NON		1	/* dots on in galaxy plane line pattern */
#define	GAL_NOFF	4	/* dots off in galaxy plane line pattern */

static int svd_split_segs (const SVView &v, SVDraw &D, int gc, XSegment xsp[], int ns);
static void svd_split_wrap (const SVView &v, XSegment *sp, int *xwp, int *ywp);
static void svd_cnsname (const SVView &v, SVDraw &D, int conid, int minx, int miny, int maxx,
								int maxy);

/* like XPSDrawLine but for use when cyl_proj to split around left or right
 *   edge if longer than half a screen width.
 * return 1 if had to split, else 0.
 */
static int
svd_split_line (const SVView &v, SVDraw &D, int gc, int x1, int y1, int x2, int y2)
{
	if (cyl_proj) {
	    XSegment xs;

	    xs.x1 = x1;
	    xs.y1 = y1;
	    xs.x2 = x2;
	    xs.y2 = y2;
	    return (split_segs (dsp, win, gc, &xs, 1));
	} else {
	    XPSDrawLine (dsp, win, gc, x1, y1, x2, y2);
	    return (0);
	}
}

/* like XPSDrawLines but for use when in cyl_proj to split around left or
 *   right edge if any leg longer than half a screen width.
 * return the number of legs that were split.
 * N.B. we assume np >= 2.
 */
static int
svd_split_lines (const SVView &v, SVDraw &D, int gc, XPoint xp[], int np)
{
	if (cyl_proj) {
	    int ns = np-1;
	    XSegment *sp0 = (XSegment *) XtMalloc (ns * sizeof(XSegment));
	    XSegment *sp = sp0;
	    XPoint *lxp;
	    int nsplit;

	    for (lxp = xp+ns; xp<lxp; sp++, xp++) {
		sp->x1 = xp->x;
		sp->y1 = xp->y;
		sp->x2 = xp[1].x;
		sp->y2 = xp[1].y;
	    }
	    nsplit = split_segs (dsp, win, gc, sp0, ns);
	    XtFree (static_cast<char *>((void*)sp0));
	    return (nsplit);
	} else {
	    XPSDrawLines (dsp, win, gc, xp, np, CoordModeOrigin);
	    return (0);
	}
}

/* like XPSDrawSegments but for use when in cyl_proj to split around edge.
 * we know that both ends of each segment are visible.
 * return the number of segments that were split.
 * N.B. unlike XPSDrawSegments we may modify sp[] IN PLACE
 */
static int
svd_split_segs (const SVView &v, SVDraw &D, int gc, XSegment xsp[], int ns)
{
	int nsplit = 0;

	/* check for probably wraps */
	if (cyl_proj) {
	    XSegment *sp = xsp, *lsp;
	    int xwrap, ywrap;

	    for (lsp = sp+ns; sp<lsp; sp++) {
		split_wrap (sp, &xwrap, &ywrap);
		if (xwrap || ywrap) {
		    /* draw one end here, modify other end for array draw */
		    XPSDrawLine (dsp, win, gc, sp->x1, sp->y1,
						    sp->x2+xwrap, sp->y2+ywrap);
		    sp->x1 -= xwrap;
		    sp->y1 -= ywrap;
		    nsplit++;
		}
	    }
	}

	XPSDrawSegments (dsp, win, gc, xsp, ns);

	return (nsplit);
}

/* given a segment, determine if wraps around in the cyl projection.
 * if so, return how far to wrap in each direction, or 0 if none.
 */
static void
svd_split_wrap (const SVView &v, XSegment *sp, int *xwp, int *ywp)
{
	double scale = sv_h/sv_vfov;
	int diff;

	if (abs(diff = sp->x2 - sp->x1) > PI*scale)
	    *xwp = (int)floor((2*PI)*scale * (diff > 1 ? -1 : 1) + .5);
	else
	    *xwp = 0;

	if (abs(diff = sp->y2 - sp->y1) > 2*scale)
	    *ywp = (int)floor(PI*scale * (diff > 1 ? -1 : 1) + .5);
	else
	    *ywp = 0;
}

/* draw the ecliptic */
void
svd_ecliptic (const SVView &v, Now *np, SVDraw &D, int gc)
{
	XPoint ptcache[100];
        double elat0, elng0;    /* ecliptic lat and long at center of fov */
	double elngmin, elngmax;/* ecliptic long limits */
	double ra, dec;
	double altdec, azra;
	double elng;
	double lst;
	int ncache;
	int x, y;
	int on, n;

	now_lst (np, &lst);
	XSetFont (dsp, sv_strgc, sv_pf->fid);
	XSetForeground (dsp, sv_strgc, eq_p);

	/* poles */

	ecl_eq (mjd, PI/2, 0.0, &azra, &altdec);
	if (aa_mode)
	    sv_other (altdec, azra, 0, &altdec, &azra);
	if (sv_loc (altdec, azra, &x, &y)) {
	    int dir, asc, dsc;
	    XCharStruct all;
	    char buf[32];
	    int l;

	    XPSDrawLine(dsp, win, gc, x-GAL_W, y, x+GAL_W, y);
	    XPSDrawLine(dsp, win, gc, x, y-GAL_W, x, y+GAL_W);

	    l = sprintf (buf, "%s", "NEP");
	    XQueryTextExtents (dsp, XGContextFromGC(sv_strgc), buf, l,
							&dir, &asc, &dsc, &all);
	    XPSDrawString (dsp, win, sv_strgc, x-all.width/2, y-GAL_W-2, buf,l);
	}
	ecl_eq (mjd, -PI/2, 0.0, &azra, &altdec);
	if (aa_mode)
	    sv_other (altdec, azra, 0, &altdec, &azra);
	if (sv_loc (altdec, azra, &x, &y)) {
	    int dir, asc, dsc;
	    XCharStruct all;
	    char buf[32];
	    int l;

	    XPSDrawLine(dsp, win, gc, x-GAL_W, y, x+GAL_W, y);
	    XPSDrawLine(dsp, win, gc, x, y-GAL_W, x, y+GAL_W);

	    l = sprintf (buf, "%s", "SEP");
	    XQueryTextExtents (dsp, XGContextFromGC(sv_strgc), buf, l,
							&dir, &asc, &dsc, &all);
	    XPSDrawString (dsp, win, sv_strgc, x-all.width/2, y-GAL_W-2, buf,l);
	}

	/* some points of interest on the ecliptic */

	ecl_eq (mjd, 0.0, 0.0, &azra, &altdec);
	if (aa_mode)
	    sv_other (altdec, azra, 0, &altdec, &azra);
	if (sv_loc (altdec, azra, &x, &y)) {
	    int dir, asc, dsc;
	    XCharStruct all;
	    char buf[32];
	    int l;

	    XPSDrawLine(dsp, win, gc, x-GAL_W, y, x+GAL_W, y);
	    XPSDrawLine(dsp, win, gc, x, y-GAL_W, x, y+GAL_W);

	    l = sprintf (buf, "%s", "VEq");
	    XQueryTextExtents (dsp, XGContextFromGC(sv_strgc), buf, l,
							&dir, &asc, &dsc, &all);
	    XPSDrawString (dsp, win, sv_strgc, x-all.width/2, y-GAL_W-2, buf,l);
	}
	ecl_eq (mjd, 0.0, PI, &azra, &altdec);
	if (aa_mode)
	    sv_other (altdec, azra, 0, &altdec, &azra);
	if (sv_loc (altdec, azra, &x, &y)) {
	    int dir, asc, dsc;
	    XCharStruct all;
	    char buf[32];
	    int l;

	    XPSDrawLine(dsp, win, gc, x-GAL_W, y, x+GAL_W, y);
	    XPSDrawLine(dsp, win, gc, x, y-GAL_W, x, y+GAL_W);

	    l = sprintf (buf, "%s", "AEq");
	    XQueryTextExtents (dsp, XGContextFromGC(sv_strgc), buf, l,
							&dir, &asc, &dsc, &all);
	    XPSDrawString (dsp, win, sv_strgc, x-all.width/2, y-GAL_W-2, buf,l);
	}
	ecl_eq (mjd, 0.0, PI/2., &azra, &altdec);
	if (aa_mode)
	    sv_other (altdec, azra, 0, &altdec, &azra);
	if (sv_loc (altdec, azra, &x, &y)) {
	    int dir, asc, dsc;
	    XCharStruct all;
	    char buf[32];
	    int l;

	    XPSDrawLine(dsp, win, gc, x-GAL_W, y, x+GAL_W, y);
	    XPSDrawLine(dsp, win, gc, x, y-GAL_W, x, y+GAL_W);

	    l = sprintf (buf, "%s", "SS");
	    XQueryTextExtents (dsp, XGContextFromGC(sv_strgc), buf, l,
							&dir, &asc, &dsc, &all);
	    XPSDrawString (dsp, win, sv_strgc, x-all.width/2, y-GAL_W-2, buf,l);
	}
	ecl_eq (mjd, 0.0, -PI/2., &azra, &altdec);
	if (aa_mode)
	    sv_other (altdec, azra, 0, &altdec, &azra);
	if (sv_loc (altdec, azra, &x, &y)) {
	    int dir, asc, dsc;
	    XCharStruct all;
	    char buf[32];
	    int l;

	    XPSDrawLine(dsp, win, gc, x-GAL_W, y, x+GAL_W, y);
	    XPSDrawLine(dsp, win, gc, x, y-GAL_W, x, y+GAL_W);

	    l = sprintf (buf, "%s", "WS");
	    XQueryTextExtents (dsp, XGContextFromGC(sv_strgc), buf, l,
							&dir, &asc, &dsc, &all);
	    XPSDrawString (dsp, win, sv_strgc, x-all.width/2, y-GAL_W-2, buf,l);
	}

	/* find equatorial coords of center of view */

	if (aa_mode) {
	    double ha0;		/* local hour angle */
	    aa_hadec (lat, sv_altdec, sv_azra, &ha0, &dec);
	    ra = hrrad(lst) - ha0;
	} else {
	    ra = sv_azra;
	    dec = sv_altdec;
	}
	eq_ecl (mjd, ra, dec, &elat0, &elng0);

	/* no ecliptic visible if ecliptic latitude at center of view 
	 * is more than the window diagonal.
	 */
	if (fabs(elat0) >= sv_dfov)
	    return;

	/* worst-case elong limits is center elong += half size unless cyl */
	if (cyl_proj) {
	    elngmin = elng0 - PI;
	    elngmax = elng0 + PI;
	} else {
	    elngmin = elng0 - sv_dfov/2.0;
	    elngmax = elng0 + sv_dfov/2.0;
	}

	/* draw dashed line */
	ncache = 0;
	on = 1;
	n = 0;
	for (elng = elngmin; elng <= elngmax; elng += sv_vfov/sv_h) {

	    /* dashed pattern */
	    if (on && n == ECL_NON)
		on = 0, n = 0;
	    else if (!on && n == ECL_NOFF)
		on = 1, n = 0;
	    n++;
	    if (!on)
		continue;

	    /* convert longitude along the ecliptic to ra/dec */
	    ecl_eq (mjd, 0.0, elng, &azra, &altdec);

	    /* if in aa mode, we need it in alt/az */
	    if (aa_mode)
		sv_other (altdec, azra, 0, &altdec, &azra);

	    /* if visible, display point */
	    if (sv_loc (altdec, azra, &x, &y)) {
		XPoint *xp = &ptcache[ncache++];
                xp->x = x;
		xp->y = y;

		if (ncache == XtNumber(ptcache)) {
		    XPSDrawPoints(dsp,win,gc,ptcache,ncache,CoordModeOrigin);
		    ncache = 0;
		}
	    }
	}

	if (ncache > 0)
	    XPSDrawPoints (dsp, win, gc, ptcache, ncache, CoordModeOrigin);
}

/* draw the [pe]numbra, and throw in the anti-solar point too */
void
svd_umbra (const SVView &v, Now *np, SVDraw &D, int gc)
{
	Obj *sop, *mop;
	double altdec, azra;
	double asra, asdec;
	int x, y;

	/* mark the far-field anti-solar point */
	sop = db_basic (SUN);
	mop = db_basic (MOON);
	asra = sop->s_ra + PI;
	asdec = -sop->s_dec;
	azra = asra;
	altdec = asdec;
	if (aa_mode)
	    sv_other (altdec, azra, 0, &altdec, &azra);
	if (sv_loc (altdec, azra, &x, &y)) {
            XPSDrawLine (dsp, win, gc, x-ASR, y, x+ASR, y);
	    XPSDrawLine (dsp, win, gc, x, y-ASR, x, y+ASR);
	    XPSDrawArc (dsp, win, gc, x-ASR, y-ASR, 2*ASR, 2*ASR, 0, 64*360);
	}

	/* mark the umbra/penumbra.
	 * account for parallax if showing topocentric
	 */
	if (pref_get(PREF_EQUATORIAL) == PREF_TOPO) {
	    double ha_in, ha_out;
	    double lst, rho_topo;
	    now_lst (np, &lst);
	    ha_in = hrrad(lst) - asra;
	    rho_topo = mop->s_edist * MAU/ERAD;    /* convert to earth radii */
	    ta_par (ha_in, asdec, lat, elev, &rho_topo, &ha_out, &asdec);
	    asra -= ha_out - ha_in;
	    azra = asra;
	    altdec = asdec;
	    if (aa_mode)
		sv_other (altdec, azra, 0, &altdec, &azra);
	}

	if (sv_loc (altdec, azra, &x, &y)) {
	    double rsn = sop->s_edist;
	    double rmn = mop->s_edist;
	    double shadow0 = ERAD + rmn / rsn * (ERAD - SRAD); /* umbra */
	    double shadow1 = ERAD + rmn / rsn * (ERAD + SRAD); /* penumbra */
	    double urad = asin(shadow0/MAU/rmn);
	    double prad = asin(shadow1/MAU/rmn);
	    int upix = (int)floor(urad/(sv_vfov/sv_h) + 0.5);
	    int ppix = (int)floor(prad/(sv_vfov/sv_h) + 0.5);

	    XPSDrawArc (dsp, win, gc, x-upix,y-upix,2*upix+1,2*upix+1,0,64*360);
	    XSetLineAttributes (XtD, gc, 0, LineOnOffDash, CapButt, JoinMiter);
	    XPSDrawArc (dsp, win, gc, x-ppix,y-ppix,2*ppix+1,2*ppix+1,0,64*360);
	    XSetLineAttributes (XtD, gc, 0, LineSolid, CapButt, JoinMiter);
	}
}

/* draw the equator */
void
svd_equator (const SVView &v, Now *np, SVDraw &D, int gc)
{
	XPoint ptcache[100];
	double alt0, az0, ra0, dec0;
	double ramin, ramax;	/* display limits */
	double ra;
	double altdec, azra;
	double lst;
	int ncache;
	int on, n;
	int x, y;

	now_lst (np, &lst);
	XSetFont (dsp, sv_strgc, sv_pf->fid);
	XSetForeground (dsp, sv_strgc, eq_p);

	/* first the poles as little crosses with labels */
	azra = 0.;
	altdec = PI/2.;
	if (aa_mode)
	    sv_other (altdec, azra, 0, &altdec, &azra);
	if (sv_loc (altdec, azra, &x, &y)) {
	    int dir, asc, dsc;
	    XCharStruct all;
	    char buf[32];
	    int l;

	    XPSDrawLine(dsp, win, gc, x-GAL_W, y, x+GAL_W, y);
	    XPSDrawLine(dsp, win, gc, x, y-GAL_W, x, y+GAL_W);

	    l = sprintf (buf, "%s", "NCP");
	    XQueryTextExtents (dsp, XGContextFromGC(sv_strgc), buf, l,
							&dir, &asc, &dsc, &all);
	    XPSDrawString (dsp, win, sv_strgc, x-all.width/2, y-GAL_W-2, buf,l);
	}
	azra = 0.;
	altdec = -PI/2.;
	if (aa_mode)
	    sv_other (altdec, azra, 0, &altdec, &azra);
	if (sv_loc (altdec, azra, &x, &y)) {
	    int dir, asc, dsc;
	    XCharStruct all;
	    char buf[32];
	    int l;

	    XPSDrawLine(dsp, win, gc, x-GAL_W, y, x+GAL_W, y);
	    XPSDrawLine(dsp, win, gc, x, y-GAL_W, x, y+GAL_W);

	    l = sprintf (buf, "%s", "SCP");
	    XQueryTextExtents (dsp, XGContextFromGC(sv_strgc), buf, l,
							&dir, &asc, &dsc, &all);
	    XPSDrawString (dsp, win, sv_strgc, x-all.width/2, y-GAL_W-2, buf,l);
	}

	/* no equator visible if dec at center of view 
	 * is not less than half the window diagonal.
	 */
	sv_fullwhere (np, sv_altdec, sv_azra, aa_mode, &alt0, &az0, &ra0,&dec0);
	if (fabs(dec0) >= sv_dfov/2.0)
	    return;

	/* worst-case limits is center += half diag size unless cyl */
	if (cyl_proj) {
	    ramin = ra0 - PI;
	    ramax = ra0 + PI;
	} else {
	    ramin = ra0 - sv_dfov/2.0;
	    ramax = ra0 + sv_dfov/2.0;
	}

	/* draw dashed line */
	ncache = 0;
	on = 1;
	n = 0;
	for (ra = ramin; ra <= ramax; ra += sv_vfov/sv_h) {
	    double altdec = 0.0, azra = ra;
	    int x, y;

	    /* dashed pattern */
	    if (on && n == EQ_NON)
		on = 0, n = 0;
	    else if (!on && n == EQ_NOFF)
		on = 1, n = 0;
	    n++;
	    if (!on)
		continue;

	    /* if in aa mode, we need it in alt/az */
	    if (aa_mode)
		sv_other (altdec, azra, 0, &altdec, &azra);

	    /* if visible, display point */
	    if (sv_loc (altdec, azra, &x, &y)) {
		XPoint *xp = &ptcache[ncache++];
                xp->x = x;
		xp->y = y;

		if (ncache == XtNumber(ptcache)) {
		    XPSDrawPoints(dsp,win,gc,ptcache,ncache,CoordModeOrigin);
		    ncache = 0;
		}
	    }
	}

	if (ncache > 0)
	    XPSDrawPoints (dsp, win, gc, ptcache, ncache, CoordModeOrigin);
}

/* draw the galactic plane and poles */
void
svd_galactic (const SVView &v, Now *np, SVDraw &D, int gc)
{
	XPoint ptcache[100];
	double e = epoch == EOD ? mjd : epoch;
        double glat0, glng0;    /* galactic lat and long at center of fov */
	double glngmin, glngmax;/* galactic long limits */
	double altdec, azra;
	double ra, dec;
	double glng;
	double lst;
	int x, y;
	int ncache;
	int on, n;

	now_lst (np, &lst);
	XSetFont (dsp, sv_strgc, sv_pf->fid);
	XSetForeground (dsp, sv_strgc, eq_p);

	/* first the poles and center as little crosses with labels */
	gal_eq (e, PI/2, 0.0, &azra, &altdec);
	if (aa_mode)
	    sv_other (altdec, azra, 0, &altdec, &azra);
	if (sv_loc (altdec, azra, &x, &y)) {
	    int dir, asc, dsc;
	    XCharStruct all;
	    char buf[32];
	    int l;

	    XPSDrawLine(dsp, win, gc, x-GAL_W, y, x+GAL_W, y);
	    XPSDrawLine(dsp, win, gc, x, y-GAL_W, x, y+GAL_W);

	    l = sprintf (buf, "%s", "NGP");
	    XQueryTextExtents (dsp, XGContextFromGC(sv_strgc), buf, l,
							&dir, &asc, &dsc, &all);
	    XPSDrawString (dsp, win, sv_strgc, x-all.width/2, y-GAL_W-2, buf,l);
	}
	gal_eq (e, -PI/2, 0.0, &azra, &altdec);
	if (aa_mode)
	    sv_other (altdec, azra, 0, &altdec, &azra);
	if (sv_loc (altdec, azra, &x, &y)) {
	    int dir, asc, dsc;
	    XCharStruct all;
	    char buf[32];
	    int l;

	    XPSDrawLine(dsp, win, gc, x-GAL_W, y, x+GAL_W, y);
	    XPSDrawLine(dsp, win, gc, x, y-GAL_W, x, y+GAL_W);

	    l = sprintf (buf, "%s", "SGP");
	    XQueryTextExtents (dsp, XGContextFromGC(sv_strgc), buf, l,
							&dir, &asc, &dsc, &all);
	    XPSDrawString (dsp, win, sv_strgc, x-all.width/2, y-GAL_W-2, buf,l);
	}
	gal_eq (e, 0.0, 0.0, &azra, &altdec);
	if (aa_mode)
	    sv_other (altdec, azra, 0, &altdec, &azra);
	if (sv_loc (altdec, azra, &x, &y)) {
	    int dir, asc, dsc;
	    XCharStruct all;
	    char buf[32];
	    int l;

	    XPSDrawLine(dsp, win, gc, x-GAL_W, y, x+GAL_W, y);
	    XPSDrawLine(dsp, win, gc, x, y-GAL_W, x, y+GAL_W);

	    l = sprintf (buf, "%s", "GC");
	    XQueryTextExtents (dsp, XGContextFromGC(sv_strgc), buf, l,
							&dir, &asc, &dsc, &all);
	    XPSDrawString (dsp, win, sv_strgc, x-all.width/2, y-GAL_W-2, buf,l);
	}

	/* now the equator */

	/* find ecliptic coords of center of view */
	if (aa_mode) {
	    double ha0;		/* local hour angle */
	    aa_hadec (lat, sv_altdec, sv_azra, &ha0, &dec);
	    ra = hrrad(lst) - ha0;
	} else {
	    ra = sv_azra;
	    dec = sv_altdec;
	}
	eq_gal (e, ra, dec, &glat0, &glng0);

	/* no galactic eq visible if galactic latitude at center of view 
	 * is not less than diagonal window radius.
	 */
	if (fabs(glat0) >= sv_dfov/2.0)
	    return;

	/* worst-case glng limits is center glng += half win size unless cyl */
	if (cyl_proj) {
	    glngmin = glng0 - PI;
	    glngmax = glng0 + PI;
	} else {
	    glngmin = glng0 - sv_dfov/2;
	    glngmax = glng0 + sv_dfov/2;
	}

	/* draw dashed line */
	ncache = 0;
	on = 1;
	n = 0;
	for (glng = glngmin; glng <= glngmax; glng += sv_vfov/sv_h) {

	    /* dashed pattern */
	    if (on && n == GAL_NON)
		on = 0, n = 0;
	    else if (!on && n == GAL_NOFF)
		on = 1, n = 0;
	    n++;
	    if (!on)
		continue;

	    /* convert longitude along the galactic eq to ra/dec */
	    gal_eq (e, 0.0, glng, &azra, &altdec);

	    /* if in aa mode, we need it in alt/az */
	    if (aa_mode)
		sv_other (altdec, azra, 0, &altdec, &azra);

	    /* if visible, display point */
	    if (sv_loc (altdec, azra, &x, &y)) {
		XPoint *xp = &ptcache[ncache++];
                xp->x = x;
		xp->y = y;

		if (ncache == XtNumber(ptcache)) {
		    XPSDrawPoints(dsp,win,gc,ptcache,ncache,CoordModeOrigin);
		    ncache = 0;
		}
	    }
	}

	if (ncache > 0)
	    XPSDrawPoints (dsp, win, gc, ptcache, ncache, CoordModeOrigin);
}

/* Pertti Paakkonen, Nov. 24, 2003 */
void
svd_milkyway (const SVView &v, Now *np, SVDraw &D, int gc)
{
	/* rough presentation of the Milky Way edges */
	static float mw1[257][2] = {
	    {180.0f,-1.1f}, {178.5f,-1.6f}, {177.1f,-2.0f}, {174.1f,-1.7f}, 
	    {172.7f,-1.1f}, {171.0f,-1.6f}, {170.3f,-1.2f}, {170.2f,-0.3f}, 
	    {169.5f,-0.3f}, {169.0f,0.3f}, {167.9f,-0.0f}, {165.9f,-0.3f}, 
	    {163.4f,-1.2f}, {162.0f,-2.8f}, {161.1f,-5.1f},  {160.8f,-6.4f}, 
	    {159.5f,-6.6f}, {158.0f,-6.2f}, {155.7f,-5.7f}, {153.7f,-6.1f}, 
	    {153.6f,-6.8f}, {151.8f,-6.7f}, {148.9f,-7.5f}, {146.3f,-8.4f}, 
	    {144.7f,-9.8f}, {142.8f,-10.0f}, {141.9f,-9.2f}, {140.9f,-7.7f}, 
	    {139.5f,-7.4f}, {138.6f,-8.2f},  {137.6f,-7.8f}, {136.3f,-7.3f}, 
	    {135.0f,-6.5f}, {134.1f,-6.6f}, {134.0f,-7.8f}, {133.1f,-7.8f}, 
	    {132.0f,-8.1f}, {131.7f,-7.6f}, {130.1f,-6.8f}, {129.5f,-5.9f}, 
	    {128.3f,-5.3f}, {126.0f,-5.6f}, {124.3f,-5.6f}, {123.0f,-5.9f}, 
	    {121.1f,-7.2f},  {119.3f,-7.7f}, {118.8f,-8.7f}, {118.0f,-8.7f}, 
	    {117.7f,-7.9f}, {116.8f,-7.8f}, {115.7f,-8.8f}, {114.3f,-10.2f}, 
	    {112.5f,-12.0f}, {111.2f,-12.1f}, {109.7f,-11.5f}, {108.1f,-10.7f}, 
	    {106.4f,-9.5f}, {104.2f,-8.7f}, {102.1f,-8.7f}, {100.9f,-8.4f},  
	    {100.2f,-7.3f}, {98.8f,-6.8f}, {97.1f,-7.0f}, {95.1f,-7.8f}, {93.7f,-7.9f}, 
	    {93.2f,-7.5f}, {92.3f,-7.0f}, {90.3f,-8.1f}, {90.4f,-9.3f}, {90.0f,-10.3f}, 
	    {88.5f,-11.1f}, {86.8f,-10.7f}, {84.3f,-10.7f}, {83.5f,-11.7f}, 
	    {82.4f,-11.8f},  {80.3f,-11.2f}, {78.1f,-10.9f}, {76.8f,-11.1f}, 
	    {74.8f,-11.1f}, {73.9f,-10.6f}, {72.3f,-11.0f}, {69.1f,-10.7f}, 
	    {65.3f,-11.0f}, {63.0f,-11.0f}, {61.3f,-9.3f}, {60.0f,-9.2f}, 
	    {58.3f,-9.8f}, {56.9f,-9.2f}, {55.5f,-9.7f}, {53.6f,-10.4f},  
	    {52.4f,-10.4f}, {51.1f,-9.6f}, {50.2f,-9.9f}, {48.9f,-10.0}, 
	    {45.7f,-9.3f}, {43.1f,-8.9f}, {41.3f,-8.6f}, {39.7f,-7.9f}, {38.5,-7.0}, 
	    {37.9f,-7.3f}, {37.6f,-8.8f}, {36.7f,-9.3f}, {34.8f,-8.6f}, {34.6f,-6.9f}, 
	    {33.9f,-6.1f},  {33.1f,-6.3f}, {33.2f,-8.3f}, {32.6f,-10.2f}, 
	    {30.8f,-11.0f}, {27.8f,-11.2f}, {25.7f,-11.5f}, {24.5f,-12.4f}, 
	    {24.1f,-14.0f}, {22.2f,-14.4f}, {19.2f,-14.2f}, {16.9f,-13.8f}, 
	    {14.9f,-14.0f}, {13.3f,-13.1f}, {12.0f,-11.5f}, {11.0f,-10.3f},  
	    {10.2f,-10.4f}, {10.2f,-12.3f}, {10.4f,-14.5f}, {9.2f,-17.1f}, 
	    {6.9f,-18.3f}, {3.7f,-18.0f}, {1.6f,-17.1f}, {-0.3f,-16.8f}, 
	    {-2.2f,-16.2f}, {-5.0f,-15.0f}, {-8.0f,-13.2f}, {-10.4f,-11.3f}, 
	    {-13.1f,-10.3f}, {-15.8f,-10.5f}, {-18.5f,-11.7f},  {-21.1f,-12.3f}, 
	    {-24.0f,-11.8f}, {-26.2f,-11.4f}, {-27.5f,-10.4f}, {-29.4f,-9.8f}, 
	    {-31.5f,-10.1f}, {-33.5f,-11.4f}, {-36.4f,-12.2f}, {-39.6f,-12.1f}, 
	    {-41.2f,-11.5f}, {-42.6f,-9.8f}, {-44.9f,-7.9f}, {-47.1f,-5.8f}, 
	    {-49.6f,-5.4f}, {-51.9f,-7.2f},  {-53.0f,-9.3f}, {-53.9f,-10.9f}, 
	    {-55.3f,-11.3f}, {-56.6f,-10.1f}, {-58.2f,-9.3f}, {-59.8f,-8.9f}, 
	    {-59.9f,-8.4f}, {-58.9f,-8.1f}, {-59.3f,-7.6f}, {-62.2f,-7.8f}, 
	    {-63.9f,-9.0f}, {-65.7f,-10.4f}, {-67.8f,-10.3f}, {-70.0f,-9.6f}, 
	    {-72.3f,-8.9f},  {-74.2f,-8.9f}, {-75.3f,-8.6f}, {-74.9f,-7.6f}, 
	    {-74.3f,-6.5f}, {-74.8f,-6.3f}, {-76.2f,-7.2f}, {-77.7f,-7.3f}, 
	    {-80.4f,-7.0f}, {-82.7f,-6.4f}, {-84.4f,-6.1f}, {-86.3f,-5.5}, 
	    {-88.2f,-5.0f}, {-89.7f,-4.4f}, {-90.6f,-3.3f}, {-91.5,-3.0},  
	    {-93.2f,-3.3f}, {-95.3f,-3.0f}, {-96.5f,-2.2f}, {-96.5f,-2.8f}, 
	    {-96.0f,-3.9f}, {-94.8f,-5.1f}, {-95.5f,-6.9f}, {-97.7f,-8.8f}, 
	    {-99.0f,-8.9f}, {-100.1f,-7.8f}, {-100.0f,-7.2f}, {-98.7f,-7.4f}, 
	    {-98.6f,-6.9f}, {-100.8f,-6.2f}, {-102.9f,-4.7f},  {-104.7f,-4.5}, 
	    {-106.7f,-4.0f}, {-106.4f,-3.0f}, {-104.2f,-2.2f}, {-104.3f,-1.2f}, 
	    {-106.6f,-0.3f}, {-107.6f,0.6f}, {-108.2f,1.9f}, {-109.9f,2.2f}, 
	    {-108.9f,1.4f}, {-109.0f,0.9f}, {-112.3f,1.2f}, {-113.6f,1.9f}, 
	    {-114.9f,2.0f}, {-115.5f,1.1f},  {-117.6f,0.9f}, {-118.6f,0.3f}, 
	    {-121.9f,-0.4f}, {-124.9f,-0.8f}, {-126.4f,-0.5f}, {-127.7f,-1.1f}, 
	    {-127.9f,-3.1f}, {-129.4f,-3.6f}, {-130.6f,-3.3f}, {-131.0f,-2.1f}, 
	    {-132.3f,-2.1f}, {-133.1f,-3.1f}, {-134.2f,-3.7f}, {-135.7f,-2.4f}, 
	    {-137.3f,-1.8f},  {-138.2f,-0.3f}, {-138.6f,1.3f}, {-141.1f,1.9f}, 
	    {-143.5f,1.7f}, {-145.1f,1.2f}, {-146.3f,-0.2f}, {-147.3f,-0.7f}, 
	    {-147.6f,-2.0f}, {-147.1f,-3.0f}, {-148.1f,-3.4f}, {-150.3f,-3.0}, 
	    {-152.6f,-2.8f}, {-155.8f,-3.1f}, {-158.7f,-3.0f}, {-161.3f,-3.6f},  
	    {-163.0f,-4.4f}, {-163.9f,-5.3f}, {-165.8f,-5.9f}, {-167.3f,-6.0}, 
	    {-168.8f,-5.4f}, {-168.4f,-6.3f}, {-169.9f,-7.0f}, {-171.4f,-7.9f}, 
	    {-172.8f,-8.0f}, {-173.6f,-7.0f}, {-173.9f,-4.0f}, {-174.6f,-2.9f}, 
	    {-174.4f,-1.4f}, {-174.8f,-0.3f}, {-176.6f,-0.3f},  {-178.2f,-1.1f}, 
	    {-180.0f,-1.1f}
	};

	static float mw2[537][2] = {
	    {-180.0f,9.2f}, {-178.2f,8.6f}, {-177.4f,7.1f}, {-176.0,5.9f}, 
	    {-174.2f,5.4f}, {-173.7f,5.7f}, {-173.8f,6.3f}, {-175.2f,7.1f}, 
	    {-175.7f,8.4f}, {-175.4f,9.5f}, {-174.4f,10.3f}, {-174.0,11.5}, 
	    {-173.7f,12.7f}, {-172.9f,13.1f}, {-171.9f,12.5f},  {-171.9f,11.3f}, 
	    {-171.2f,10.9f}, {-170.1f,10.6f}, {-169.2f,10.2f}, {-168.4f,9.5}, 
	    {-167.6f,9.3f}, {-166.4f,9.9f}, {-166.2f,10.4f}, {-164.9f,10.7f}, 
	    {-164.2f,11.1f}, {-163.6f,10.9f}, {-163.5f,10.3f}, {-163.9f,9.6f}, 
	    {-163.2f,9.0f}, {-161.8f,8.4f},  {-161.1f,8.6f}, {-160.7f,9.6f}, 
	    {-160.0f,10.2f}, {-158.8f,10.2f}, {-158.0f,9.5f}, {-157.6f,8.3f}, 
	    {-157.5f,6.9f}, {-157.1f,6.7f}, {-156.6f,7.0f}, {-156.0,8.4f}, 
	    {-155.5f,8.7f}, {-154.2f,8.7f}, {-153.0f,8.5f}, {-152.1f,8.9f}, 
	    {-151.5f,8.9f},  {-151.1f,7.9f}, {-150.2f,7.7f}, {-149.5,8.2f}, 
	    {-149.7f,9.2f}, {-150.2f,10.3f}, {-150.7f,11.7f}, {-150.2f,12.2f}, 
	    {-148.6f,11.8f}, {-147.3f,11.6f}, {-146.7f,11.0f}, {-146.1f,10.0}, 
	    {-145.1f,9.9f}, {-144.5f,10.4f}, {-144.6f,11.7f}, {-143.9f,12.1f},  
	    {-142.8f,11.8f}, {-141.1f,11.2f}, {-139.0f,10.9f}, {-136.8f,10.0}, 
	    {-134.3f,8.7f}, {-133.0f,7.4f}, {-132.5f,6.5f}, {-131.4f,5.8f}, 
	    {-130.3f,5.9f}, {-129.1f,6.6f}, {-127.8f,7.8f}, {-126.1f,8.9f}, 
	    {-124.4f,9.9f}, {-122.7f,10.7f}, {-120.3f,11.5f},  {-117.7f,11.5}, 
	    {-115.4f,11.4f}, {-114.1f,10.7f}, {-113.3f,10.0f}, {-112.3f,10.0}, 
	    {-111.0f,10.9f}, {-109.4f,11.6f}, {-108.0f,12.0f}, {-106.6f,11.8f}, 
	    {-105.1f,10.7f}, {-103.6f,9.0f}, {-101.8f,7.8f}, {-99.2f,6.5}, 
	    {-96.9f,5.3f}, {-95.5f,4.7f},  {-94.8f,3.1f}, {-93.6f,2.0f}, {-92.3f,1.7f}, 
	    {-90.9f,2.2f}, {-90.2f,1.9f}, {-90.5f,0.4f}, {-90.5f,-0.3f}, 
	    {-89.8f,-0.9f}, {-88.2f,-0.9f}, {-86.9f,0.0f}, {-87.0,0.8f}, 
	    {-87.8f,1.7f}, {-87.9f,2.9f}, {-87.3f,3.7f}, {-87.8f,4.7f},  {-87.5,6.0}, 
	    {-86.9f,6.9f}, {-86.9f,7.5f}, {-87.3f,8.6f}, {-86.4f,10.1f}, 
	    {-84.6f,11.1f}, {-83.5f,11.0f}, {-82.0f,10.4f}, {-79.3f,10.4f}, 
	    {-77.8f,9.6f}, {-77.5f,8.9f}, {-77.2f,7.9f}, {-76.4f,7.6f}, {-74.8f,8.7f}, 
	    {-73.7f,10.5f},  {-72.3f,11.8f}, {-70.8f,12.5f}, {-69.9f,12.3f}, 
	    {-70.4f,11.2f}, {-70.4f,10.7f}, {-70.8f,10.5f}, {-70.7f,10.0}, 
	    {-69.7f,10.0f}, {-68.2f,10.7f}, {-66.3f,11.7f}, {-64.4f,12.5}, 
	    {-62.4f,12.9f}, {-62.0f,12.5f}, {-63.1f,11.5f}, {-63.0,10.6f},  
	    {-62.3f,10.3f}, {-60.3f,11.2f}, {-57.9f,11.8f}, {-57.2f,11.5}, 
	    {-57.5f,10.8f}, {-59.8f,9.6f}, {-61.1f,8.8f}, {-61.8f,7.8f}, {-61.4f,7.5}, 
	    {-59.2f,7.9f}, {-56.0f,8.7f}, {-52.7f,9.7f}, {-49.7f,10.0f}, {-46.6f,9.9f}, 
	    {-44.7f,9.2f},  {-44.6f,7.8f}, {-43.7f,7.0f}, {-42.9f,7.3f}, {-42.2f,8.3f}, 
	    {-41.6f,9.2f}, {-40.1f,8.9f}, {-38.8f,9.2f}, {-38.3f,10.1f}, 
	    {-39.0f,11.5f}, {-38.8f,13.2f}, {-38.0f,13.8f}, {-37.1f,12.8f}, 
	    {-36.6f,10.5f}, {-36.4f,8.9f}, {-34.7f,8.4f},  {-31.4f,8.6f}, 
	    {-28.6f,9.8f}, {-28.7f,10.6f}, {-29.8f,11.6f}, {-30.0,12.9f}, 
	    {-28.4f,14.4f}, {-27.0f,15.5f}, {-26.3f,16.9f}, {-25.2f,16.8f}, 
	    {-24.8f,13.7f}, {-24.4f,12.0f}, {-23.5f,11.7f}, {-21.9f,12.0}, 
	    {-19.7f,12.5f}, {-18.3f,11.8f},  {-18.2f,10.7f}, {-20.4f,9.0}, 
	    {-22.0f,7.8f}, {-24.1f,7.1f}, {-25.5f,5.8f}, {-26.7f,5.3f}, {-27.6f,3.6f}, 
	    {-28.8f,3.1f}, {-29.4f,1.9f}, {-29.4f,1.0f}, {-30.0f,0.6f}, {-31.1f,0.9f}, 
	    {-32.5f,0.8f}, {-34.5f,0.6f}, {-37.2f,1.3f},  {-39.0,1.9f}, {-41.0,3.4f}, 
	    {-42.5f,3.6f}, {-43.2f,2.6f}, {-43.0f,0.6f}, {-42.3f,0.0f}, {-40.2f,0.1f}, 
	    {-38.2f,-0.2f}, {-36.5f,-1.0f}, {-35.3f,-1.8f}, {-33.7f,-1.6f}, 
	    {-32.7f,-1.2f}, {-30.5f,-1.2f}, {-28.2f,-0.3f}, {-27.2f,1.4f},  
	    {-24.4f,1.8f}, {-23.0f,2.4f}, {-21.9f,2.9f}, {-19.9f,2.8f}, {-18.2f,2.2f}, 
	    {-17.4f,3.0f}, {-17.4f,3.8f}, {-16.6f,5.2f}, {-15.8f,7.2f}, {-14.6f,8.4f}, 
	    {-12.9f,8.9f}, {-11.8f,8.6f}, {-11.2f,7.9f}, {-10.2f,7.8f}, {-10.1f,8.4f},  
	    {-10.1f,9.0f}, {-8.8f,10.1f}, {-7.0f,11.7f}, {-5.9f,12.3f}, {-4.2f,12.3f}, 
	    {-2.7f,13.3f}, {-1.4f,13.5f}, {-0.5,13.4f}, {0.1f,13.9f}, {0.9f,14.3f}, 
	    {2.5f,14.3f}, {3.7f,13.9f}, {4.9f,13.1f}, {7.1f,12.1f}, {7.8f,11.9f},  
	    {9.3f,10.6f}, {10.1f,10.3f}, {10.3f,11.1f}, {10.8f,11.4f}, {11.2f,10.8f}, 
	    {11.5f,9.2f}, {12.3f,7.5f}, {13.6f,6.2f}, {13.7f,4.4f}, {12.8f,3.0}, 
	    {11.2f,2.6f}, {10.2f,2.0f}, {10.4f,1.3f}, {12.2f,0.8f}, {13.6f,1.6f},  
	    {15.1f,2.5f}, {16.3f,2.5f}, {17.1f,2.1f}, {17.8f,0.9f}, {19.1f,0.4f}, 
	    {21.3f,-0.1f}, {22.3f,-0.2f}, {22.3f,-0.5f}, {21.7f,-1.2f}, {22.0f,-1.8f}, 
	    {23.4f,-1.4f}, {24.5f,-0.5}, {24.2f,0.0f}, {24.5f,0.5f}, {26.1f,0.8f},  
	    {27.0f,1.2f}, {28.1f,2.0f}, {30.2f,2.2f}, {32.2f,1.7f}, {34.0f,1.6f}, 
	    {34.7f,0.8f}, {36.3f,-0.1f}, {38.1f,0.1f}, {39.7f,0.2f}, {41.2f,-0.2f}, 
	    {43.4f,-0.6f}, {44.7f,-0.2f}, {45.6f,-0.2f}, {46.1f,-0.9f}, {47.4f,-1.2f},  
	    {49.1f,-1.3f}, {50.2f,-1.6f}, {52.3f,-1.5}, {52.7f,-1.0}, {53.1f,-0.5}, 
	    {54.4f,-1.0f}, {55.9f,-1.6f}, {57.7f,-1.6f}, {58.9f,-1.9f}, {60.2f,-1.8f}, 
	    {61.5f,-2.8f}, {62.6f,-3.8f}, {65.4f,-4.0f}, {66.1f,-3.4f}, {67.2f,-2.5},  
	    {68.9f,-2.5f}, {69.8f,-1.7f}, {70.3f,-0.9f}, {71.1f,-0.9f}, {72.1f,-1.2f}, 
	    {74.1f,-0.9f}, {76.0f,-0.6f}, {77.2f,-1.0f}, {78.8f,-1.9f}, {80.3f,-2.2f}, 
	    {81.6f,-2.5f}, {83.0f,-1.8f}, {83.5f,-1.2f}, {84.0f,-0.3f}, {84.1f,1.2f},  
	    {84.8f,2.2f}, {84.7f,3.4f}, {83.5f,4.9f}, {82.6f,5.0f}, {81.7f,4.6f}, 
	    {81.5f,3.4f}, {80.5f,2.6f}, {79.8f,1.9f}, {78.2f,1.2f}, {76.6f,0.5}, 
	    {72.6f,0.4f}, {70.3f,0.2f}, {68.6f,-0.7f}, {66.8f,-0.4f}, {65.1f,-0.9f},  
	    {63.8f,-1.5f}, {62.3f,-1.2f}, {61.8f,-0.1f}, {62.3f,1.3f}, {61.9f,2.2f}, 
	    {60.8f,2.5f}, {59.8f,2.2f}, {58.6f,2.8f}, {58.3f,3.9f}, {58.6f,4.8f}, 
	    {57.4f,5.9f}, {56.2f,6.4f}, {55.2f,6.4f}, {54.9f,5.6f}, {54.6f,5.3f},  
	    {54.1f,5.8f}, {54.1f,6.7f}, {53.4f,7.2f}, {53.0f,6.8f}, {52.5f,6.1f}, 
	    {51.3f,5.0f}, {50.3f,3.7f}, {50.3f,2.6f}, {49.9f,1.8f}, {48.4f,1.7f}, 
	    {47.7f,2.6f}, {47.4f,3.3f}, {46.7f,3.3f}, {45.9f,2.4f}, {44.7f,2.1f},  
	    {43.4f,2.8f}, {41.6f,2.8f}, {40.0f,3.6f}, {38.6f,4.0f}, {37.2f,3.9f}, 
	    {36.2f,3.3f}, {35.4f,2.9f}, {34.2f,3.4f}, {33.3f,5.2f}, {32.5,6.5}, 
	    {30.5f, 8.6f}, {28.8f,10.3f}, {27.4f,11.5f}, {27.3f,12.3f}, {28.3f,14.1f},  
	    {29.4f,14.5f}, {30.8f,13.9f}, {31.9f,12.7f}, {33.1f,11.5f}, {35.2f,10.7f}, 
	    {37.0f,10.0f}, {38.4f,10.1f}, {40.5f,10.3f}, {42.0f,9.5f}, {43.4f,8.2f}, 
	    {45.5f,7.6f}, {47.1f,7.6f}, {49.2f,8.6f}, {51.5f,9.6f}, {53.6f,9.9f},  
	    {55.9f,9.9f}, {56.6f,10.4f}, {57.4f,10.9f}, {59.0f,10.7f}, {61.1f,11.0}, 
	    {62.0f,11.9f}, {62.8f,11.6f}, {63.0f,10.1f}, {63.3f,9.1f}, {64.9f,8.8f}, 
	    {67.3f,9.2f}, {69.2f,10.7f}, {69.1f,11.0f}, {68.8f,11.6f}, {69.8f,11.7f},  
	    {71.6f,10.9f}, {72.6f,10.5f}, {75.4f,10.6f}, {76.9f,11.1f}, {78.8f,11.8f}, 
	    {80.8f,11.6f}, {81.5f,12.0f}, {81.7f,12.6f}, {82.4f,11.8f}, {82.8f,11.2f}, 
	    {83.6f,11.1f}, {84.5f,11.8f}, {85.6f,11.7f}, {87.2f,11.0f}, {88.6f,11.0},  
	    {90.5f,11.7f}, {92.0f,10.8f}, {92.3f,9.9f}, {91.1f,7.6f}, {90.1f,5.9f}, 
	    {90.5f,4.0f}, {89.5f,1.9f}, {89.5f,1.1f}, {90.3f,0.4f}, {90.0f,-0.2f}, 
	    {90.6f,-0.5}, {91.3f,0.4f}, {92.6f,1.2f}, {94.2f,2.1f}, {95.5f,2.1f},  
	    {96.0f,2.9f}, {95.4f,3.7f}, {95.5f,4.7f}, {96.2f,5.1f}, {96.7f,4.9f}, 
	    {97.6f,3.9f}, {98.4f,4.2f}, {98.8f,5.1f}, {98.8f,6.7f}, {100.5f,8.2f}, 
	    {102.1f,8.4f}, {104.0f,7.9f}, {105.6f,8.1f}, {107.1f,9.6f}, 
	    {108.2f,10.6f},  {109.1f,10.4f}, {108.7f,8.8f}, {108.8f,8.2f}, 
	    {110.1f,7.6f}, {110.3f,6.3f}, {109.5f,5.5f}, {108.1f,6.0f}, {106.3f,5.5}, 
	    {105.1f,4.5f}, {104.5f,3.4f}, {104.0f,2.3f}, {104.1f,1.1f}, {105.8f,0.7f}, 
	    {109.1f,1.4f}, {111.4f,1.6f},  {114.4f,1.9f}, {117.4f,2.5}, {120.5,2.5}, 
	    {122.5f,2.5f}, {122.8f,2.0f}, {121.8f,0.8f}, {121.8f,0.2f}, {122.3f,0.0}, 
	    {123.6f,0.6f}, {125.3f,1.4f}, {125.0f,1.9f}, {124.1f,2.2f}, {124.2f,2.8f}, 
	    {126.7f,3.4f}, {128.7f,3.8f},  {130.2f,4.4f}, {133.4f,4.5f}, {137.6f,5.6f}, 
	    {140.9f,5.3f}, {142.6f,5.5f}, {143.5f,4.1f}, {142.6f,3.0f}, {140.8f,2.6f}, 
	    {138.8f,2.0f}, {136.2f,2.0f}, {133.4f,2.0f}, {131.4f,1.6f}, {131.3f,0.9f}, 
	    {132.6f,0.5f}, {135.0f,0.6f},  {137.5f,1.0f}, {138.9f,1.0f}, {139.4f,0.4f}, 
	    {139.0f,-1.7f}, {138.2f,-3.1f}, {138.5f,-4.0f}, {142.2f,-5.9f}, 
	    {145.7f,-6.8f}, {147.5f,-6.8f}, {147.6f,-5.9f}, {146.7f,-4.9f}, 
	    {147.2f,-3.7f}, {149.0f,-3.6f}, {151.2f,-4.0}, {153.1f,-4.0},  
	    {154.9f,-3.8f}, {156.8f,-3.7f}, {156.9f,-2.8f}, {155.6f,-2.0}, 
	    {154.1f,-0.9f}, {153.8f,-0.2f}, {152.3f,1.2f}, {152.9f,2.6f}, 
	    {154.6f,2.5f}, {155.9f,1.7f}, {156.1f,0.8f}, {157.6f,-0.3f}, 
	    {159.7f,-0.8f}, {161.1f,-0.4f}, {161.9f,1.6f},  {161.9f,2.5}, 
	    {161.9f,3.8f}, {162.3f,5.5f}, {164.3f,7.3f}, {165.4f,7.8f}, {169.4f,7.8f}, 
	    {171.4f,8.4f}, {172.7f,9.8f}, {175.0f,10.3f}, {177.1f,10.0}, 
	    {179.3f,9.3f}, {180.0f,9.2f}
	};

	XSegment xsegs[100], *xs;	/* segments cache */
	double e = epoch == EOD ? mjd : epoch;
	double altdec, azra;
	double glon, glat;
	int n, i;

	for (i=0; i<2; i++) {
	    int nmax = i==0 ? XtNumber(mw1) : XtNumber(mw2);
	    int x1 = 0, y1 = 0, x2, y2;
	    int before = 0;
	    int vis1 = 0, vis2;
	    xs = xsegs;

	    for (n=0; n<nmax; n++) {

		if (i==0) {
                    /* draw the first run */
                    glon=degrad(mw1[n][0]);
                    glat=degrad(mw1[n][1]);
		} else {
                    /* draw the second run */
                    glon=degrad(mw2[n][0]);
                    glat=degrad(mw2[n][1]);
		}
		/* convert longitude along the galactic eq to ra/dec */
		gal_eq (e, glat, glon, &azra, &altdec);

		/* if in aa mode, we need it in alt/az */
		if (aa_mode)
		    sv_other (altdec, azra, 0, &altdec, &azra);

		vis2 = sv_loc(altdec,azra,&x2,&y2);
		if (before++ && (vis1 || vis2)) {
		    int sx1, sy1, sx2, sy2;

		    /* draw segment if visible */
		    if (segisvis(x1, y1, x2, y2, &sx1, &sy1, &sx2, &sy2)) {
			xs->x1 = sx1; xs->y1 = sy1;
			xs->x2 = sx2; xs->y2 = sy2;
			if (++xs == &xsegs[XtNumber(xsegs)]) {
			    split_segs (dsp, win, gc, xsegs, (int)(xs - xsegs));
			    xs = xsegs;
			}
		    }
		}
		x1 = x2;
		y1 = y2;
		vis1 = vis2;
	    }

	    if (xs > xsegs)
		split_segs (dsp, win, gc, xsegs, (int)(xs - xsegs));
	}
}

/* draw the constellation lines */
void
svd_cnsbounds (const SVView &v, Now *np, SVDraw &D)
{
#define	NCONSEGS    23	/* draw with this fraction of r (primes look best) */
	double alt, az, ra, dec;
	double e = epoch == EOD ? mjd : epoch;
	double segsize = sv_dfov/NCONSEGS;
	double cdec, sdec;
	double *era0, *edec0, *era1, *edec1;
	double lst;
	int nedges;

	/* get all the edges, precessed to e.
	 */
	nedges = cns_edges (e, &era0, &edec0, &era1, &edec1);
	if (nedges <= 0) {
	    xe_msg (1, "Can't find constellation edges");
	    return;
	}

	/* prepare for drawing */
	XSetForeground (dsp, sv_cnsgc, cnsbnd_p);
	sv_fullwhere (np, sv_altdec, sv_azra, aa_mode, &alt, &az, &ra, &dec);
	now_lst (np, &lst);
	cdec = cos(dec);
	sdec = sin(dec);

	/* for each edge.. break into smaller segments
	 * and draw any that are even partially visible.
	 */
	while (--nedges >= 0) {
	    double ra0  = era0[nedges];
	    double dec0 = edec0[nedges];
	    double ra1  = era1[nedges];
	    double dec1 = edec1[nedges];
	    XPoint xpts[NCONSEGS+10];
	    int lastvis, lastx, lasty;
	    double dra, ddec;
	    double sep, csep;
	    int see0, see1;
	    int nsegs;
	    int npts;
	    int j;

	    /* cull segments that aren't even close */
	    solve_sphere (ra-ra0, PI/2-dec0, sdec, cdec, &csep, NULL);
	    see0 = (acos(csep) < sv_dfov);
	    solve_sphere (ra-ra1, PI/2-dec1, sdec, cdec, &csep, NULL);
	    see1 = (acos(csep) < sv_dfov);
	    if (!see0 && !see1)
		continue;

	    /* find number of segments with which to draw this edge */
	    solve_sphere (ra1-ra0, PI/2-dec1, sin(dec0), cos(dec0), &csep,NULL);
	    sep = acos(csep);
	    nsegs = (int)(sep/segsize) + 1;

	    /* find step sizes.
	     * N.B. watch for RA going the long way through 0
	     */
	    dra = ra1 - ra0;
	    if (dra < -PI)
		dra += 2*PI;
	    else if (dra > PI)
		dra -= 2*PI;
	    dra /= nsegs;
	    ddec = (dec1 - dec0)/nsegs;

	    /* step along the segment ends */
	    lastvis = -1; /* illegal return value from sv_loc() */
	    lastx = lasty = 0;
	    npts = 0;
	    for (j = 0; j <= nsegs; j++) {
		int vis, x, y;
		double ad, ar;

		ad = dec0 + j*ddec;
		ar = ra0 + j*dra;

		/* need alt/az when are in aa mode */
		if (aa_mode)
		    sv_other (ad, ar, 0, &ad, &ar);

		vis = sv_loc (ad, ar, &x, &y);	/* hzn down with clipping */

		if (lastvis >= 0 && vis != lastvis) {
		    int x1, y1, x2, y2;

		    /* at edge of circle -- find crossing point */
		    if (segisvis (lastx, lasty, x, y, &x1, &y1, &x2, &y2)) {
			if (vis) {
			    xpts[npts].x = x1;
			    xpts[npts].y = y1;
			    npts++;
			} else {
			    xpts[npts].x = x2;
			    xpts[npts].y = y2;
			    npts++;
			    break;	/* end of visible portion */
			}
		    }
		}
		if (vis) {
		    xpts[npts].x = x;
		    xpts[npts].y = y;
		    npts++;
		}

		lastvis = vis;
		lastx = x;
		lasty = y;
	    }

	    if (npts > (int)XtNumber(xpts)) {
		/* stack has already overflowed but try to show how much */
		printf ("cnsbounds Bug! npts=%d N=%d\n", npts, XtNumber(xpts));
		abort();
	    }

	    if (npts > 1)
		split_lines(dsp, win, sv_cnsgc, xpts, npts);
	}
#undef	NCONSEGS
}

/* draw the constellation figures and/or names */
void
svd_cns (const SVView &v, Now *np, SVDraw &D)
{
#define	BBOX(x1,y1,x2,y2)   {				\
	    if (want_conn || want_cona) {		\
		if (!begun || x1 < minx) minx = x1;	\
		if (!begun || x1 > maxx) maxx = x1;	\
		if (!begun || y1 < miny) miny = y1;	\
		if (!begun || y1 > maxy) maxy = y1;	\
		if (x2 < minx) minx = x2;		\
		if (x2 > maxx) maxx = x2;		\
		if (y2 < miny) miny = y2;		\
		if (y2 > maxy) maxy = y2;		\
		begun = 1;				\
	    }						\
	}
	double alt, az, ra, dec;
	double altdec, azra;
	double e = epoch == EOD ? mjd : epoch;
	double fra[40], fdec[40];
	double lst;
	int dcodes[40];
	int conids[89];
	int ncns, ndc;
	int x, lastx = 0, y, lasty = 0;
	int vis, lastvis = 0;
	int sx1, sy1, sx2, sy2;
	int minx = 0, maxx = 0, miny = 0, maxy = 0;
	int begun;
	int split;
	int i;

	XSetForeground (dsp, sv_cnsgc, cnsfig_p);
	sv_fullwhere (np, sv_altdec, sv_azra, aa_mode, &alt, &az, &ra, &dec);
	ncns = cns_list (ra, dec, e, sv_dfov/2, conids);
	now_lst (np, &lst);

	while (--ncns >= 0) {
	    ndc = cns_figure (conids[ncns], e, fra, fdec, dcodes);
	    if (ndc <= 0) {
		printf ("Can't get cns figures! id=%d\n", conids[ncns]);
		abort();
	    }
	    split = begun = 0;
	    for (i = 0; i < ndc; i++) {
		/* need alt/az if in alt/az mode */
		if (aa_mode) {
		    sv_other (fdec[i], fra[i], 0, &altdec, &azra);
		} else {
		    altdec = fdec[i];
		    azra = fra[i];
		}
		vis =  sv_loc (altdec, azra, &x, &y); /* hzn uses clipping */

		if (dcodes[i]) {
		    if (want_conf)
			sv_set_dashed_cnsgc (dsp, dcodes[i] == 2);
		    if (vis != lastvis) {
			if (segisvis(lastx,lasty,x,y,&sx1,&sy1,&sx2,&sy2)) {
			    if (want_conf)
				split += split_line (dsp, win, sv_cnsgc, sx1,
								sy1, sx2, sy2);
			    BBOX(sx1, sy1, sx2, sy2);
			}
		    } else if (vis) {
			if (want_conf)
			    split += split_line (dsp, win, sv_cnsgc, lastx,
								lasty, x, y);
			BBOX(lastx, lasty, x, y);
		    }
		}
		lastx = x;
		lasty = y;
		lastvis = vis;
	    }

	    if ((want_conn || want_cona) && begun && !split)
		draw_cnsname (dsp, win, conids[ncns], minx, miny, maxx, maxy);
	}

	sv_set_dashed_cnsgc (dsp, 0);
#undef	BBOX
}

/* draw the name of the given constellation centered in the bounding box */
static void
svd_cnsname (const SVView &v, SVDraw &D, int conid, int minx, int miny, int maxx, int maxy)
{
	const char *name = cns_name (conid);
	XCharStruct all;
	int len;
	int dir, asc, des;
	int x, y;

	if (want_conn) {
	    name += 5;				/* skip "XXX: " */
	    len = (int)strlen (name);
	} else
	    len = 3;				/* just XXX: */
	XTextExtents (sv_cf, name, len, &dir, &asc, &des, &all);

	x = minx + (maxx - minx - all.rbearing)/2;
	y = miny + (maxy - miny - (all.ascent + all.descent))/2 + all.ascent;

	XSetFont (dsp, sv_strgc, sv_cf->fid);
	XSetForeground (dsp, sv_strgc, cnsnam_p);
	XPSDrawString (dsp, win, sv_strgc, x, y, name, len); 
}


/* ---- [patched] 33: grid, horizon, compass, eyepieces (skyviewmenu5.cpp line for line) ---- */

static void
sd_fillpoly (SVDraw &D, int gc, bool ps, const XPoint *p, int n, int shape, int mode)
{
	std::vector<int> v;
	for (int i = 0; i < n; i++) {
	    v.push_back (p[i].x);
	    v.push_back (p[i].y);
	}
	D.dl->fillPoly (gc, ps, v, shape, mode);
}

static void
sd_rotstr (SVDraw &D, int gc, double a, int x, int y, const char *s)
{
	D.dl->hook (SVH_ROTSTR, gc, a, x, y);
	D.dl->ops.back().text = s;
}

static void
sd_ellipse (SVDraw &D, int gc, int fill, int x, int y, int a0, unsigned w, unsigned h, int a1,
									int a2)
{
	D.dl->hook (SVH_ELLIPSE, gc, fill);
	D.dl->ops.back().pts = {x, y, a0, (int)w, (int)h, a1, a2};
}

/* copy s into the text field array w, as XmTextFieldSetString */
template <size_t N> static void
sd_settext (char (&w)[N], const char *s)
{
	snprintf (w, N, "%s", s);
}

/* XtMalloc for the horizon arrays: an allocator the compiler can't see into, as Xt's.  With
 * malloc itself GCC's -Wstringop-overflow warns on draw_hznother's memcpy's because it can't
 * know hznNProfile() is >= 0 (it is: a count).
 */
#if defined(__GNUC__) && !defined(__clang__)
__attribute__((noipa))
#endif
static void *
sd_xtmalloc (size_t n)
{
	return malloc (n);
}

#undef	XtMalloc
#define	XtMalloc(n)		sd_xtmalloc(n)
#define	XPSFillPolygon(dsp,win,gc,p,n,s,m)	sd_fillpoly (D, gc, true, p, n, s, m)
#define	XFillPolygon(dsp,win,gc,p,n,s,m)	sd_fillpoly (D, gc, false, p, n, s, m)
#define	XPSRotDrawAlignedString(dsp,f,a,m,win,gc,x,y,s,al)	sd_rotstr (D, gc, a, x, y, s)
#define	XPSDrawEllipse(dsp,win,gc,x,y,a0,w,h,a1,a2)	sd_ellipse (D, gc, 0, x, y, a0, w, h, a1, a2)
#define	XPSFillEllipse(dsp,win,gc,x,y,a0,w,h,a1,a2)	sd_ellipse (D, gc, 1, x, y, a0, w, h, a1, a2)
#define	XPSDrawing()		(D.ps_drawing)
#define	WhitePixel(dsp,scr)	SVP_WHITE
#define	BlackPixel(dsp,scr)	SVP_BLACK
#define	DefaultScreen(dsp)	0
#define	Complex			0
#define	Nonconvex		1
#define	XmTextFieldGetString(w)	strdup (w)
#define	XmTextFieldSetString(w,s)	sd_settext (w, s)
#define	gridStepLabel()		(D.grid_set = 1)
#define	hgrid_w			D.grid_h
#define	vgrid_w			D.grid_v
#define	want_aagrid		D.want_aagrid
#define	want_gridlbl		D.want_gridlbl
#define	want_autogrid		D.want_autogrid
#define	want_clipping		D.want_clipping
#define	si_ison()		(D.si_on)
#define	hznNProfile()		(*D.hzn_n) ()
#define	hznProfile(i,a,z)	(*D.hzn_profile) (i, a, z)
#define	hznAlt(az)		(*D.hzn_alt) (az)
#define	se_getlist(pp)		(*(pp) = D.eyep, D.neyep)
#define	EyePiece		SVEyePiece
#define	largeyepr		D.largeyepr
#define	neyepr			D.neyepr
#define	hzn_p			SVP_HZN
#define	annot_p			SVP_ANNOT
#define	eyep_p			SVP_EYEP
#define	sky_p			(D.eyep_is_sky ? SVP_EYEP : SVP_SKY)
#define	sv_w	v.w
#define	sv_hfov	v.hfov
#define	flip_lr	v.flip_lr
#define	flip_tb	v.flip_tb
#define	sv_unloc(x,y,a,b)	svv_unloc (v, x, y, a, b)
#define	x_angle(r,d,p)		svv_x_angle (v, np, r, d, p)
#define	niceStep		svd_niceStep
#define	draw_grid_label(dsp,win,gc,a,b,c,d,e,f,g,h)	svd_grid_label (v, np, D, gc, a, b, c, d, e, f, g, h)
#define	draw_hznac(dsp,win,gc)		svd_hznac (v, np, D, gc)
#define	draw_hznother(dsp,win,gc)	svd_hznother (v, np, D, gc)
#define	draw_hznProfile(dsp,win,gc)	svd_hznProfile (v, np, D, gc)
#define	MAXGRID		20	/* max grid lines each dimension */
#define	NGSEGS		3	/* piecewise segments per grid arc */
#define	MINEPR		1	/* minimum eyepiece radius we'll draw, pixels */

static void svd_hznac (const SVView &v, Now *np, SVDraw &D, int gc);
static void svd_hznother (const SVView &v, Now *np, SVDraw &D, int gc);

/* choose a nice step size for about MAXGRID steps for angular range a.
 * *dp will be step size, *np will be number of steps to include full range.
 * all angles in rads.
 */
static void
svd_niceStep (double a, double * dp, int *np)
{
	static int nicesecs[] = {
	       1,    2,     5,    10,    20,     30,
	      60,  120,   300,   600,  1200,   1800,
	    3600, 7200, 18000, 36000, 72000, 108000,
	    1296000 /* safety net */
	};
	double as = raddeg(a)*3600.0;
	double d;
	int i;

	for (i = 0; i < (int)XtNumber(nicesecs); i++)
	    if ((int)floor(as/nicesecs[i]) < MAXGRID)
		break;

	d = degrad(nicesecs[i]/3600.0);
	*np = (int)ceil(a/d);
	*dp = d;
}

/* draw label on grid near [x,y] 
@param ad, ar;		 location known to be at intersection
@param x0, y0;		 location known to be at intersection
@param samesys;		 whether grid is in same coord system as display 
@param arlabel;		 whether want azra or altdec label 
@param dv, dh;		 altdec and azra whole grid step sizes, rads 
*/
static void
svd_grid_label (const SVView &v, Now *np, SVDraw &D, int gc, double ad, double ar, int x0, int y0, int samesys, int arlabel, double dv, double dh)
{
	char buf[32];		/* coord string */
	double a;		/* text rotation angle */
	int x1, y1;		/* other end */
	int xc, yc;		/* center pos */

	/* comes in as display mode, we need grid mode coordinates */
	if (!samesys)
	    sv_other (ad, ar, !want_aagrid, &ad, &ar);

	/* want perfect grid crossing and no wrap */
	ad = dv*floor((ad+dv/2)/dv);
	ar = dh*floor((ar+dh/2)/dh);
	range (&ar, 2*PI);

	/* build string and move to other end one grid step away */
	if (arlabel) {
	    fs_sexa (buf, want_aagrid ? raddeg(ar) : radhr(ar), 3, 3600);
	    ad += (ad > 0) ? -dv : dv;		/* back off from poles */
	} else {
	    fs_sexa (buf, raddeg(ad), 3, 3600);
	    ar -= dh;				/* not down the center */
	}

	/* back to display mode to get screen coords of other end */
	if (!samesys)
	    sv_other (ad, ar, want_aagrid, &ad, &ar);
	if (!sv_loc (ad, ar, &x1, &y1))
	    return;

	/* rotate so text is never upside down */
	a = raddeg(atan2((double)y0-y1, (double)(x1==x0?1:x1-x0)));
	if (a > 90)
	    a -= 180;
	if (a < -90)
	    a += 180;

	/* center label between parallels */
	xc = (x0+x1)/2;
	yc = (y0+y1)/2;
	XPSRotDrawAlignedString (dsp, sv_rf, a, 1.0, win, gc,xc,yc,buf,BCENTRE);
}

/* draw a nice grid, with labels */
void
svd_grid (const SVView &v, Now *np, SVDraw &D, int gc)
{
	XSegment xsegs[50], *xs;/* segments cache */
	int samesys;		/* whether grid is in same coord sys as dsp */
	double altdec, azra;	/* center in grid coords */
	double dv, dh;		/* gv and h step size in grid coords */
	double pangle;		/* grid coord polar angle */
	int seepole;		/* whether can see pole in grid coord sys */
	double polegap;		/* don't crowd closer than this to pole */
	int nvt, nht;		/* num gv and h steps */
	char msg[128];
	int i, j;
	/* [patched] 33: the local v of the original is gv here (v is the view) */

	/* decide whether grid is in different coord system than display mode */
	samesys = (!!want_aagrid == !!aa_mode);

	/* find center and whether pole is visible in grid system */
	if (samesys) {
	    altdec = sv_altdec;
	    azra = sv_azra;
	    seepole = sv_loc (altdec >= 0.0 ? PI/2 : -PI/2, 0.0, &i, &j);
	} else {
	    double h, gv;
	    sv_other (sv_altdec, sv_azra, aa_mode, &altdec, &azra);
	    sv_other (PI/2, 0.0, want_aagrid, &gv, &h);
	    seepole = sv_loc (gv, h, &i, &j);
	    if (!seepole) {
		sv_other (-PI/2, 0.0, want_aagrid, &gv, &h);
		seepole = sv_loc (gv, h, &i, &j);
	    }
	}

	/* grid's polar angle: 2*PI if pole visible, else scales by 1/cos */
	if (seepole || fabs(altdec) >= PI/2)
	    pangle = 2*PI;
	else
	    pangle = sv_dfov/cos(altdec) * 1.2;	/* fudge */
	if (pangle > 2*PI)
	    pangle = 2*PI;

	/* pick size and number of steps, either from user or automatically */
	if (want_autogrid) {
	    if (want_aagrid)
		niceStep (pangle, &dh, &nht);
	    else {
		/* do RA in hours */
		niceStep (pangle/15.0, &dh, &nht);
		dh *= 15.0;
	    }
	    niceStep (sv_dfov, &dv, &nvt);
	} else {
	    char *str;

	    str = XmTextFieldGetString (hgrid_w);
	    f_scansexa (str, &dh);
	    XtFree (str);
	    dh = want_aagrid ? degrad(dh) : hrrad(dh);
	    if (dh > pangle/2) {
		xe_msg (1, "Horizontal grid spacing must be < FOV/2");
		return;
	    }
	    nht = (int)floor(pangle/dh + 0.5) + 1; /* inclusive */

	    str = XmTextFieldGetString (vgrid_w);
	    f_scansexa (str, &dv);
	    XtFree (str);
	    dv = degrad(dv);
	    if (dv > sv_dfov/2) {
		xe_msg (1, "Vertical grid spacing must be < FOV/2");
		return;
	    }
	    nvt = (int)floor(sv_dfov/dv + 0.5) + 1; /* inclusive */
	}

	/* round center to nearest whole multiple of step size */
	altdec -= fmod (altdec, dv);
	azra -= fmod (azra, dh);

	/* report */
	fs_sexa (msg, raddeg(dv), 3, 3600);
	XmTextFieldSetString (vgrid_w, msg);
	fs_sexa(msg, want_aagrid ? raddeg(dh) : radhr(dh), 3, 3600);
	XmTextFieldSetString (hgrid_w, msg);
	gridStepLabel();

	/* set up max eq dist, dv down then seg size up towards PI/2 */
	polegap = dv*floor(PI/2/dv - dv/NGSEGS/2) + dv/NGSEGS/2;

	/* do the vertical lines (constant ra or az):
	 * for each horizontal tick mark
	 *   for each vertical tick mark, by NGSEGS
	 *     compute coord on screen
	 *     if we've at least 2 pts now
	 *       connect the points with what is visible within the circle.
	 */
	nht*=2;
	nvt*=2;
	for (i = -nht/2; i <= nht/2; i++) {
	    double h0 = azra + i*dh;
	    int before = 0;
	    int vis1 = 0, vis2;
	    int x1 = 0, y1 = 0, x2, y2;
	    xs = xsegs;
	    for (j = -NGSEGS*nvt/2; j <= NGSEGS*nvt/2; j++) {
		double h = h0, gv = altdec + j*dv/NGSEGS;
		if (fabs(gv) > polegap)
		    continue;
		if (!samesys)
		    sv_other (gv, h0, want_aagrid, &gv, &h);
		vis2 = sv_loc(gv,h,&x2,&y2);	/* hzn done with clipping */
		if (before++ && (vis1 || vis2)) {
		    int sx1, sy1, sx2, sy2;

		    /* move label away from pole and a little off center */
		    if (want_gridlbl && j == (altdec<0?1:-1)*NGSEGS)
			draw_grid_label(dsp,win,gc,gv,h,x2,y2,samesys,1,dv,dh);

		    /* draw segment if visible */
		    if (segisvis(x1, y1, x2, y2, &sx1, &sy1, &sx2, &sy2)) {
			xs->x1 = sx1; xs->y1 = sy1;
			xs->x2 = sx2; xs->y2 = sy2;
			if (++xs == &xsegs[XtNumber(xsegs)]) {
			    split_segs (dsp, win, gc, xsegs, (int)(xs - xsegs));
			    xs = xsegs;
			}
		    }
		}
		x1 = x2;
		y1 = y2;
		vis1 = vis2;
	    }
	    if (xs > xsegs)
		split_segs (dsp, win, gc, xsegs, (int)(xs - xsegs));
	}

	/* do the horizontal lines (constant dec or alt):
	 * for each vertical tick mark
	 *   for each horizontal tick mark, by NGSEGS
	 *     compute coord on screen
	 *     if we've at least 2 pts now
	 *       connect the points with what is visible within the circle.
	 */
	for (j = -nvt/2; j <= nvt/2; j++) {
	    double v0 = altdec + j*dv;
	    int before = 0;
	    int vis1 = 0, vis2;
	    int x1 = 0, y1 = 0, x2, y2;
	    xs = xsegs;
	    for (i = -NGSEGS*nht/2; i <= NGSEGS*nht/2; i++) {
		double gv = v0, h = azra + i*dh/NGSEGS;
		if (fabs(gv) > polegap)
		    continue;
		if (!samesys)
		    sv_other (gv, h, want_aagrid, &gv, &h);
		vis2 = sv_loc(gv,h,&x2,&y2);	/* hzn down with clipping */
		if (before++ && (vis1 || vis2)) {
		    int sx1, sy1, sx2, sy2;

		    /* draw label once a little off center */
		    if (want_gridlbl && i == -NGSEGS)
			draw_grid_label(dsp,win,gc,gv,h,x2,y2,samesys,0,dv,dh);

		    /* draw segment if visible */
		    if (segisvis(x1, y1, x2, y2, &sx1, &sy1, &sx2, &sy2)) {
			xs->x1 = sx1; xs->y1 = sy1;
			xs->x2 = sx2; xs->y2 = sy2;
			if (++xs == &xsegs[XtNumber(xsegs)]) {
			    split_segs (dsp, win, gc, xsegs, (int)(xs - xsegs));
			    xs = xsegs;
			}
		    }
		}
		x1 = x2;
		y1 = y2;
		vis1 = vis2;
	    }
	    if (xs > xsegs)
		split_segs (dsp, win, gc, xsegs, (int)(xs - xsegs));
	}
}

/* draw the horizon map.
 */
void
svd_hznmap (const SVView &v, Now *np, SVDraw &D, int gc)
{
	if (cyl_proj && aa_mode)
	    draw_hznac (dsp, win, gc);
	else
	    draw_hznother (dsp, win, gc);
}

/* draw the filled horizon in aa_mode && cyl_proj.
 * this one is easy because the path to infinity is always parallel to the
 * vertical dimension of the screen.
 */
static void
svd_hznac (const SVView &v, Now *np, SVDraw &D, int gc)
{
#define	UNIVLEN	2	/* points for wrap around the universe */
	XPoint *xpts;
	short top;
	int x;

	/* get points array, contour plus fill pattern */
	xpts = (XPoint *) XtMalloc ((sv_w+UNIVLEN) * sizeof(XPoint));

	/* walk across the screen */
	for (x = 0; x < sv_w; x++) {
	    double alt, az, halt;
	    int hx, hy;

	    sv_unloc (x, sv_h/2, &alt, &az);
	    halt = hznAlt (az);
	    if (!sv_loc (halt, az, &hx, &hy))
		hy = hy < 0 ? 0 : sv_h;
	    xpts[x].x = x;
	    xpts[x].y = hy;
	}

	/* add path around top (or bottom if flipped) */
	top = (short)(flip_tb ? 0 : sv_h);
	xpts[x].x = sv_w;  xpts[x].y = top;  x++;
	xpts[x].x =    0;  xpts[x].y = top;  x++;

	/* black fill */
	if (want_clipping) {
	    if (XPSDrawing()) {
		XSetForeground (dsp, gc, WhitePixel(dsp, DefaultScreen(dsp)));
		XPSFillPolygon (dsp, win, gc, xpts, sv_w+UNIVLEN, Complex,
								CoordModeOrigin);
	    }
	    XSetForeground (dsp, gc, BlackPixel(dsp, DefaultScreen(dsp)));
	    XFillPolygon (dsp, win, gc, xpts, sv_w+UNIVLEN, Complex,
							    CoordModeOrigin);
	}

	/* crisp boundary */
	draw_hznProfile (dsp, win, gc);

	/* finished */
	XtFree ((char *)xpts);
#undef UNIVLEN
}

/* draw the filled horizon in !aa_mode && cyl_proj.
 * if !cyl_proj then only the horizon border is drawn
 */
static void
svd_hznother (const SVView &v, Now *np, SVDraw &D, int gc)
{
#define	UNIVLEN	2	/* points for wrap around the universe */
	int wx, lx;
	int sv_w_eff = sv_w;
	XPoint *xpts;
	short top;
	int nprofile;
	int npts;
	int i;

	/* get n entries in profile, skip if none */
	nprofile = hznNProfile();
	if (!nprofile)
	    return;

	if (!cyl_proj || !want_clipping) {
	    /* crisp boundary */
	    draw_hznProfile (dsp, win, gc);
	    return;
	}

	/* calculate effective screen width */
	if (sv_hfov > 2 * PI)
	    sv_w_eff = (int)((2 * PI / sv_hfov) * sv_w);

	/* get array for contour */
	xpts = (XPoint *) XtMalloc (((5*nprofile)+UNIVLEN) * sizeof(XPoint));

	/* top/left position for path completion */

	/* find points around entire horizon */
	wx = -1;
	lx = 0;
	npts = 0;
	for (i = 0; i < nprofile; i++) {
	    double altdec, azra;
	    int x, y;

	    /* find x,y */
	    hznProfile (i, &altdec, &azra);
	    if (!aa_mode)
		sv_other (altdec, azra, 1, &altdec, &azra);
	    sv_loc (altdec, azra, &x, &y);

	    /* find the maximum right pixel */
	    if (x > wx)
		wx = x;

	    /* collect and mind the wrap */
	    xpts[npts].x = x;
	    xpts[npts].y = y;
	    npts++;

	    if (npts > 1 && abs(lx-x) > sv_w_eff/2) {
		/* wrapped */
		if (!flip_lr) {
		    x = x + wx - (sv_w - wx);
		} else
		{
		    x = x - wx + (sv_w - wx);
		}
		xpts[npts-1].x = x;
	    }

	    lx = x;
	}

	/* make the horizon wider */
	memcpy(&xpts[npts], xpts, nprofile * sizeof(XPoint));
	memcpy(&xpts[2*npts], xpts, nprofile * sizeof(XPoint));
	memcpy(&xpts[3*npts], xpts, nprofile * sizeof(XPoint));
	memcpy(&xpts[4*npts], xpts, nprofile * sizeof(XPoint));

	int xshift = wx - (sv_w - wx);
	if (flip_lr) {
	    for (i = 0; i < nprofile; i++) {
		xpts[i].x = xpts[i].x + 2 * xshift;
		xpts[i+npts].x = xpts[i+npts].x + xshift;
		xpts[i+3*npts].x = xpts[i+3*npts].x - xshift;
		xpts[i+4*npts].x = xpts[i+4*npts].x - 2 * xshift;
	    }
	} else
	{
	    for (i = 0; i < nprofile; i++) {
		xpts[i].x = xpts[i].x - 2 * xshift;
		xpts[i+npts].x = xpts[i+npts].x - xshift;
		xpts[i+3*npts].x = xpts[i+3*npts].x + xshift;
		xpts[i+4*npts].x = xpts[i+4*npts].x + 2 * xshift;
	    }
	}
	npts = 5 * npts;
	
	/* add path around top (or bottom if flipped) */
	top = (short)(flip_tb ? 0 : sv_h);
	xpts[npts].x = xpts[npts-1].x;  xpts[npts].y = top;  npts++;
	xpts[npts].x =      xpts[0].x;  xpts[npts].y = top;  npts++;
	
	/* black fill */
	if (XPSDrawing()) {
	    XSetForeground (dsp, gc, WhitePixel(dsp, DefaultScreen(dsp)));
	    XPSFillPolygon (dsp, win, gc, xpts, npts, Complex, CoordModeOrigin);
	}
	XSetForeground (dsp, gc, BlackPixel(dsp, DefaultScreen(dsp)));
	XFillPolygon (dsp, win, gc, xpts, npts, Complex, CoordModeOrigin);

	/* finished */
	XtFree ((char *)xpts);

	/* crisp boundary */
	draw_hznProfile (dsp, win, gc);
#undef UNIVLEN
}

/* draw the horizon profile in any mode */
void
svd_hznProfile (const SVView &v, Now *np, SVDraw &D, int gc)
{
	int lx, ly, lv;
	int sv_w_eff = sv_w;
	XPoint *xpts;
	int nprofile;
	int npts;
	int i;
	/* [patched] 33: the local v of the original is pv here (v is the view) */

	/* get n entries in profile, skip if none */
	nprofile = hznNProfile();
	if (!nprofile)
	    return;

	/* calculate effective screen width */
	if (sv_hfov > 2 * PI)
	    sv_w_eff = (int)((2 * PI / sv_hfov) * sv_w);

	/* get array for contour */
	xpts = (XPoint *) XtMalloc (nprofile * sizeof(XPoint));

	/* find points around entire horizon, draw at exit/entry */
	XSetForeground (dsp, gc, hzn_p);
	lx = ly = lv = 0;
	npts = 0;
	for (i = 0; i < nprofile; i++) {
	    double altdec, azra;
	    int x, y, pv;

	    /* find x,y and whether visible */
	    hznProfile (i, &altdec, &azra);
	    if (!aa_mode)
		sv_other (altdec, azra, 1, &altdec, &azra);
	    pv = sv_loc (altdec, azra, &x, &y);

	    /* collect and break cleanly where it exits/enters or wraps */
	    xpts[npts].x = x;
	    xpts[npts].y = y;
	    npts++;
	    if (pv || lv) {
		if (pv != lv && npts > 1) {
		    /* just became visible */
		    int x1, y1, x2, y2;
		    if (segisvis (lx, ly, x, y, &x1, &y1, &x2, &y2)) {
			xpts[npts-2].x = (short)x1;
			xpts[npts-2].y = (short)y1;
			xpts[npts-1].x = (short)x2;
			xpts[npts-1].y = (short)y2;
		    } else
			npts -= 2;
		}
		if (!pv && lv) {
		    /* just went non-visible so draw and restart */
		    XPSDrawLines (dsp, win, gc, xpts, npts,CoordModeOrigin);
		    npts = 0;
		}
		if (npts > 1 && abs(lx-x) > sv_w_eff/2) {
		    /* wrapped */
		    XPSDrawLines (dsp, win, gc, xpts, npts-1, CoordModeOrigin);
		    xpts[0] = xpts[npts-1];
		    npts = 1;
		}
	    } else
		npts = 1;

	    lx = x;
	    ly = y;
	    lv = pv;
	}

	/* remaining boundary */
	XPSDrawLines (dsp, win, gc, xpts, npts, CoordModeOrigin);

	/* finished */
	XtFree ((char *)xpts);
}

/* draw compass */
void
svd_compass (const SVView &v, Now *np, SVDraw &D)
{
#define	COMPASSHH	25	/* compass half-height, pixels */
	XCharStruct xcs;	/* char metrics */
	int dir, asc, des;	/* more char metrics */
	int chh, chw;		/* char half-height and half-width */
	double minpole;		/* min pole distance, rads */
	int dxu=0, dyu=0;	/* step up */
	int dxr=0, dyr=0;	/* step right */
	int dxn=0, dyn=0;	/* step north */
	int dxe=0, dye=0;	/* step east */
	int xaa0=0, yaa0=0;	/* alt/az cross center */
	int xrd0=0, yrd0=0;	/* ra/dec cross center */
	int x0, y0;		/* image center */
	double step;		/* COMPASSHH in rads */
	double altdec, azra;	/* center in opposite coords */
	int aaok, rdok;		/* whether ok, ie, away from pole */
	double r;		/* normalization radius */

	/* basic size based upon font */
	XSetFont (dsp, sv_strgc, sv_pf->fid);
	XSetForeground (dsp, sv_strgc, annot_p);
	XTextExtents (sv_pf, "E", 1, &dir, &asc, &des, &xcs);
	chh = xcs.ascent/2;
	chw = xcs.width/2;

	/* find step north, east, up and right directions */
	sv_other (sv_altdec, sv_azra, aa_mode, &altdec, &azra);
	step = sv_dfov/8;
	minpole = PI/2-1.1*step;	/* don't step over pole */
	x0 = sv_w/2;
	y0 = sv_h/2;
	if (aa_mode) {
	    aaok = (fabs(sv_altdec) < minpole);
	    if (aaok) {
		/* U-D always vertical */
		dxu = 0;
		dyu = flip_tb ? COMPASSHH : -COMPASSHH;

		/* L-R always horizontal */
		dxr = flip_lr ? -COMPASSHH/2 : COMPASSHH/2;
		dyr = 0;

		xaa0 = sv_w - 3*COMPASSHH/2;
		yaa0 = sv_h - 3*COMPASSHH/2;
	    }

	    rdok = (fabs(altdec) < minpole);
	    if (rdok) {
		double a, b;
		int x, y;

		sv_other (altdec+step, azra, !aa_mode, &a, &b);
		sv_loc (a, b, &x, &y);
		dxn = x - x0;
		dyn = y - y0;
		r = sqrt((double)dxn*dxn + (double)dyn*dyn);
		dxn = (int)floor(COMPASSHH * dxn / r + 0.5);
		dyn = (int)floor(COMPASSHH * dyn / r + 0.5);

		/* E-W always right angles to N-S */
		dxe = flip_tb ^ flip_lr ? -dyn/2 : dyn/2;
		dye = flip_tb ^ flip_lr ? dxn/2 : -dxn/2;

		xrd0 = sv_w - 9*COMPASSHH/2;
		yrd0 = sv_h - 3*COMPASSHH/2;
	    }
	} else {
	    int x, y;

	    rdok = (fabs(sv_altdec) < minpole);
	    if (rdok) {
		if (si_ison()) {
		    sv_loc (sv_altdec+step, sv_azra, &x, &y);
		    dxn = x - x0;
		    dyn = y - y0;
		    r = sqrt((double)dxn*dxn + (double)dyn*dyn);
		    dxn = (int)floor(COMPASSHH * dxn / r + 0.5);
		    dyn = (int)floor(COMPASSHH * dyn / r + 0.5);

		    sv_loc (sv_altdec, sv_azra+step/cos(sv_altdec), &x, &y);
		    dxe = (x > x0) ? abs(dyn)/2 : -abs(dyn)/2;
		    dye = (y > y0) ? abs(dxn)/2 : -abs(dxn)/2;
		} else {
		    /* N-S always vertical */
		    dxn = 0;
		    dyn = flip_tb ? COMPASSHH : -COMPASSHH;

		    /* E-W always horizontal */
		    dxe = flip_lr ? COMPASSHH/2 : -COMPASSHH/2;
		    dye = 0;
		}

		xrd0 = sv_w - 3*COMPASSHH/2;
		yrd0 = sv_h - 3*COMPASSHH/2;
	    }

	    aaok = (fabs(altdec) < minpole);
	    if (aaok) {
		double r, d;

		sv_other (altdec+step, azra, !aa_mode, &r, &d);
		sv_loc (r, d, &x, &y);
		dxu = x - x0;
		dyu = y - y0;
		r = sqrt((double)dxu*dxu + (double)dyu*dyu);
		dxu = (int)floor(COMPASSHH * dxu / r + 0.5);
		dyu = (int)floor(COMPASSHH * dyu / r + 0.5);

		if (si_ison()) {
		    sv_other (altdec, azra+step/cos(altdec), !aa_mode,&r,&d);
		    sv_loc (r, d, &x, &y);
		    dxr = x - x0;
		    dyr = y - y0;
		    r = sqrt((double)dxr*dxr + (double)dyr*dyr);
		    dxr = (int)floor(COMPASSHH/2 * dxr / r + 0.5);
		    dyr = (int)floor(COMPASSHH/2 * dyr / r + 0.5);
		} else {
		    /* R-L always at right angles to U-D */
		    dxr = flip_tb ^ flip_lr ? dyu/2 : -dyu/2;
		    dyr = flip_tb ^ flip_lr ? -dxu/2 : dxu/2;
		}

		xaa0 = sv_w - 9*COMPASSHH/2;
		yaa0 = sv_h - 3*COMPASSHH/2;
	    }
	}

	/* draw each rose, if known */
	if (aaok) {
	    XPSDrawLine (dsp,win,sv_strgc,xaa0-dxu,yaa0-dyu,xaa0+dxu,yaa0+dyu);
	    r = sqrt ((double)dxu*dxu + (double)dyu*dyu);
	    r = (r + 3*chh)/r;
	    dxu = (int)floor(r*dxu + 0.5);
	    dyu = (int)floor(r*dyu + 0.5);
	    XPSDrawString (dsp, win, sv_strgc, xaa0+dxu-chw,yaa0+dyu+chh,"Z",1);

	    XPSDrawLine (dsp,win,sv_strgc,xaa0-dxr,yaa0-dyr,xaa0+dxr,yaa0+dyr);
	    r = sqrt ((double)dxr*dxr + (double)dyr*dyr);
	    r = (r + 3*chh)/r;
	    dxr = (int)floor(r*dxr + 0.5);
	    dyr = (int)floor(r*dyr + 0.5);
	    XPSDrawString (dsp, win, sv_strgc, xaa0+dxr-chw,yaa0+dyr+chh,"R",1);
	}

	if (rdok) {
	    XPSDrawLine (dsp,win,sv_strgc,xrd0-dxn,yrd0-dyn,xrd0+dxn,yrd0+dyn);
	    r = sqrt ((double)dxn*dxn + (double)dyn*dyn);
	    r = (r + 3*chh)/r;
	    dxn = (int)floor(r*dxn + 0.5);
	    dyn = (int)floor(r*dyn + 0.5);
	    XPSDrawString (dsp, win, sv_strgc, xrd0+dxn-chw,yrd0+dyn+chh,"N",1);

	    XPSDrawLine (dsp,win,sv_strgc,xrd0-dxe,yrd0-dye,xrd0+dxe,yrd0+dye);
	    r = sqrt ((double)dxe*dxe + (double)dye*dye);
	    r = (r + 3*chh)/r;
	    dxe = (int)floor(r*dxe + 0.5);
	    dye = (int)floor(r*dye + 0.5);
	    XPSDrawString (dsp, win, sv_strgc, xrd0+dxe-chw,yrd0+dye+chh,"E",1);
	}
}

/* draw all visible eyepieces */
void
svd_eyep (const SVView &v, Now *np, SVDraw &D, int gc)
{
	int cir = 360*64;/* 360 degrees in X */
	EyePiece *eyep;
	int neyep;
	int i;

	/* gather the list */
	neyep = se_getlist (&eyep);
	if (neyep == 0)
	    return;

	/* use ep color unless it matches the sky then use fg color */
	XSetForeground (dsp, gc, eyep_p == sky_p ? annot_p : eyep_p);

	/* set this to the largest eyep we actually draw -- just used for the
	 * print label.
	 */
	largeyepr = NULL;
	neyepr = 0;

	/* draw each eyepiece */
	for (i = 0; i < neyep; i++) {
	    EyePiece *ep = &eyep[i];
	    double altdec, azra;
	    int epw, eph;	/* eyepiece half width, height, pixels */
	    double xra, xdec, xpa;
	    int x, y;

	    /* forget it if too small */
	    epw = (int)floor(ep->eyepw*sv_h/sv_vfov/2 + 0.5);
	    eph = (int)floor(ep->eyeph*sv_h/sv_vfov/2 + 0.5);
	    if (epw < MINEPR && eph < MINEPR)
		continue;

	    /* get ep coords in this display mode */
	    if (aa_mode == ep->aamode) {
		altdec = ep->altdec;
		azra = ep->azra;
	    } else {
		sv_other (ep->altdec, ep->azra, ep->aamode, &altdec, &azra);
	    }

	    /* get ep ra/dec/pa */
	    if (ep->aamode) {
		/* [patched] 33: np is the parameter (was mm_get_now()) */
		double lst;
		sv_other (ep->altdec, ep->azra, 1, &xdec, &xra);
		now_lst (np, &lst);
		xpa = parallacticLHD (lat, hrrad(lst) - xra, xdec) - ep->eyepa;
	    } else {
		xra  = ep->azra;
		xdec = ep->altdec;
		xpa  = ep->eyepa;
	    }

	    /* only draw if center is on screen */
	    if (sv_loc (altdec, azra, &x, &y)) {
		double a = x_angle (xra, xdec, xpa) + PI/2;
		if (ep->round) {
		    int xa = (int)floor(raddeg(a)*64 + 0.5);
		    if (ep->solid)
			XPSFillEllipse(dsp, win, gc, x-epw, y-eph, xa, 2*epw,
								2*eph, 0, cir);
		    else
			XPSDrawEllipse(dsp, win, gc, x-epw, y-eph, xa, 2*epw,
								2*eph, 0, cir);
		} else {
		    XPoint r[5];
		    double ca = cos(a);
		    double sa = sin(a);
		    int xr =  (int)(epw*ca + eph*sa);
		    int yr = (int)(-epw*sa + eph*ca);
		    int xl = (int)(-epw*ca + eph*sa);
		    int yl =  (int)(epw*sa + eph*ca);
		    r[0].x = x + xr; r[0].y = y + yr;
		    r[1].x = x + xl; r[1].y = y + yl;
		    r[2].x = x - xr; r[2].y = y - yr;
		    r[3].x = x - xl; r[3].y = y - yl;
		    r[4] = r[0];
		    if (ep->solid)
			XPSFillPolygon (dsp, win, gc, r, 4, Nonconvex,
							    CoordModeOrigin);
		    else
			XPSDrawLines (dsp, win, gc, r, 5, CoordModeOrigin);
		}
		if (!largeyepr || largeyepr->eyepw < ep->eyepw
						|| largeyepr->eyeph < ep->eyeph)
		    largeyepr = ep;
		neyepr++;
	    }
	}
}



/* ---- [patched] 35: object symbols (skyviewmenu4.cpp's sv_draw_obj and helpers, line for line) ---- */

static void
sd_arcs (SVDraw &D, int gc, const XArc *a, int n, int fill)
{
	std::vector<int> v;
	for (int i = 0; i < n; i++) {
	    v.push_back (a[i].x);
	    v.push_back (a[i].y);
	    v.push_back (a[i].width);
	    v.push_back (a[i].height);
	    v.push_back (a[i].angle1);
	    v.push_back (a[i].angle2);
	}
	if (fill)
	    D.dl->fillArcs (gc, true, v);
	else
	    D.dl->arcs (gc, true, v);
}

static void
sd_rects (SVDraw &D, int gc, const XRectangle *r, int n, int fill)
{
	std::vector<int> v;
	for (int i = 0; i < n; i++) {
	    v.push_back (r[i].x);
	    v.push_back (r[i].y);
	    v.push_back (r[i].width);
	    v.push_back (r[i].height);
	}
	if (fill)
	    D.dl->fillRects (gc, true, v);
	else
	    D.dl->rects (gc, true, v);
}

static void svd_drawBin (const SVView &v, Now *np, Obj *op, XArc *xfap[], XSegment *xsp[],
							int diam, int x, int y);
static int svd_drawComet (XArc xfa[], int diam, int x, int y);
static void svd_draw_pl (const SVView &v, Now *np, SVDraw &D, int gc, Obj * op, int x, int y,
									int d);

#define	XPSDrawArcs(dsp,win,gc,a,n)		sd_arcs (D, gc, a, n, 0)
#define	XPSFillArcs(dsp,win,gc,a,n)		sd_arcs (D, gc, a, n, 1)
#define	XPSDrawRectangles(dsp,win,gc,r,n)	sd_rects (D, gc, r, n, 0)
#define	XPSFillRectangles(dsp,win,gc,r,n)	sd_rects (D, gc, r, n, 1)
#define	XPSDrawStar(dsp,win,gc,x,y,d)		D.dl->star (gc, true, x, y, d)
#define	XPSFillArc(dsp,win,gc,x,y,w,h,a1,a2)	D.dl->fillArc (gc, true, x, y, w, h, a1, a2)
#undef	sky_p
#define	sky_p			SVP_SKY
#define	sv_gc			SVG_GC
#define	xpoints		C.xpoints
#define	xp		C.xp
#define	xdrawarcs	C.xdrawarcs
#define	xda		C.xda
#define	xfillarcs	C.xfillarcs
#define	xfa		C.xfa
#define	xstars		C.xstars
#define	xst		C.xst
#define	xsegments	C.xsegments
#define	xs		C.xs
#define	xdrawrects	C.xdrawrects
#define	xdr		C.xdr
#define	xfillrects	C.xfillrects
#define	xfr		C.xfr
#define	cache_gc	C.cache_gc
#define	sv_drawBin(op,a,b,d,x,y)	svd_drawBin (v, np, op, a, b, d, x, y)
#define	sv_drawComet		svd_drawComet
#define	sv_draw_pl(dsp,win,gc,op,x,y,d)	svd_draw_pl (v, np, D, gc, op, x, y, d)

/* draw the given object so it has a nominal diameter of diam pixels.
 * we maintain a static cache of common X drawing objects for efficiency.
 * (mallocing seemed to keep the memory arena too fragmented).
 * to force a flush of this cache, call with op == NULL.
 * N.B. X's DrawRect function is actually w+1 wide and h+1 high.
 */
void
svd_draw_obj (SVObjCache &C, const SVView &v, Now *np, SVDraw &D, int gc, Obj *op, int x, int y, int diam, int dotsonly)
{
#define	MINSYMDIA	4	/* never use fancy symbol at diam this small */
#define	CACHE_SZ	75	/* size of points/arcs/etc cache */
#define	CACHE_PAD	10	/* most we ever need in one call */
#define	CACHE_HWM	(CACHE_SZ - CACHE_PAD)	/* hi water mark */
	/* [patched] 35: the statics are C's (SVObjCache, the GUI keeps one) */
	int force;
	int n;

	/* [patched] 35: the GUI creates the Sky View shell before calling */

	/* for sure if no op or different gc */
	force = !op || gc != cache_gc;

	if ((n = (int)(xp - xpoints)) >= CACHE_HWM || (force && n > 0)) {
	    XPSDrawPoints (dsp, win, cache_gc, xpoints, n, CoordModeOrigin);
	    xp = xpoints;
	}
	if ((n = (int)(xda - xdrawarcs)) >= CACHE_HWM || (force && n > 0)) {
	    XPSDrawArcs (dsp, win, cache_gc, xdrawarcs, n);
	    xda = xdrawarcs;
	}
	if ((n = (int)(xfa - xfillarcs)) >= CACHE_HWM || (force && n > 0)) {
	    XPSFillArcs (dsp, win, cache_gc, xfillarcs, n);
	    xfa = xfillarcs;
	}
	if ((n = (int)(xs - xsegments)) >= CACHE_HWM || (force && n > 0)) {
	    XPSDrawSegments (dsp, win, cache_gc, xsegments, n);
	    xs = xsegments;
	}
	if ((n = (int)(xdr - xdrawrects)) >= CACHE_HWM || (force && n > 0)) {
	    XPSDrawRectangles (dsp, win, cache_gc, xdrawrects, n);
	    xdr = xdrawrects;
	}
	if ((n = (int)(xfr - xfillrects)) >= CACHE_HWM || (force && n > 0)) {
	    XPSFillRectangles (dsp, win, cache_gc, xfillrects, n);
	    xfr = xfillrects;
	}
	if ((n = (int)(xst - xstars)) >= CACHE_HWM || (force && n > 0)) {
	    int i;
	    for (i = 0; i < n; i++)
		XPSDrawStar (dsp, win, cache_gc, xstars[i].x, xstars[i].y,
							    xstars[i].width);
	    xst = xstars;
	}

	cache_gc = gc;

	if (!op)
	    return;	/* just flushing, thanks */

	/* if object is smallish then we don't use the fancy
	 * symbols, just use dots or filled circles.
	 */
	if (diam <= MINSYMDIA) {
	    if (diam <= 1) {
		xp->x = x;
		xp->y = y;
		xp++;
	    } else {
		xst->x = x - diam/2;
		xst->y = y - diam/2;
		xst->width = diam;
		xst++;
	    }
	    return;
	}

	switch (op->o_type) {
	case PLANET:
	    if (op->s_phase > 98) {
		/* just use a filled circle */
		xst->x = x - diam/2;
		xst->y = y - diam/2;
		xst->width = diam;
		xst++;
	    } else
		sv_draw_pl (dsp, win, gc, op, x, y, diam);
	    break;

	case FIXED:
	    switch (op->f_class) {
	    case 'G': /* galaxies */
	    case 'H':
		{
		    int xa;		/* X angle: + CCW from 3 oclock */
		    int hh;		/* half-height */
		    double a;		/* ellipse axis: angle CCW from 3 oclk*/

		    a = x_angle (op->s_ra, op->s_dec, get_pa(op));

		    /* convert to X Windows units */
		    xa = (int)floor(raddeg(a)*64 + 0.5);

		    /* draw ellipse */
		    n = diam/2;
		    hh = (int)floor(n*get_ratio(op) + 0.5);
		    XPSDrawEllipse (dsp, win, gc, x - n, y - hh,
						    xa, 2*n, 2*hh, 0, 360*64);
		}
		break;

	    case 'A': /* galaxy cluster */
		/* ellipse */
		n = diam/2;
		xda->x = x - n;
		xda->y = y - n/2;
		xda->width = diam;
		xda->height = n;
		xda->angle1 = 0;
		xda->angle2 = 360*64;
		xda++;
		break;

	    case 'C': /* globular clusters */
		/* plus in a circle, like Tirion */
		n = diam/2;
		xda->x = x - n;
		xda->y = y - n;
		xda->width = 2*n;
		xda->height = 2*n;
		xda->angle1 = 0;
		xda->angle2 = 360*64;
		xda++;
		xs->x1 = x-n; xs->y1 = y; xs->x2 = x+n; xs->y2 = y; xs++;
		xs->x1 = x; xs->y1 = y-n; xs->x2 = x; xs->y2 = y+n; xs++;
		break;

	    case 'U': /* glubular cluster within nebulosity */
		/* plus in a dotted circle */
		n = diam/2;
		xs->x1 = x-n; xs->y1 = y; xs->x2 = x+n; xs->y2 = y; xs++;
		xs->x1 = x; xs->y1 = y-n; xs->x2 = x; xs->y2 = y+n; xs++;

		/* FALLTHRU */

	    case 'O': /* open cluster */
		/* dotted circle */
		{
		    int nd = (int)(PI*diam/12 + 1); /* every 3rd dot */
		    double da = PI/2/nd;
		    int r  = diam/2;
		    int i;

		    /* reflect for quadrants 2-4 */
		    for (i = 0; i < nd; i++) {
			int dx = (int)floor(r*cos(i*da) + 0.5);
			int dy = (int)floor(r*sin(i*da) + 0.5);

			/* be mindful of filling the xpoints cache */
			if ((n = (int)(xp - xpoints)) > CACHE_HWM-4) {
			    XPSDrawPoints (dsp, win, cache_gc, xpoints, n,
							    CoordModeOrigin);
			    xp = xpoints;
			}

			xp->x = x + dx; xp->y = y + dy; xp++;
			xp->x = x - dy; xp->y = y + dx; xp++;
			xp->x = x - dx; xp->y = y - dy; xp++;
			xp->x = x + dy; xp->y = y - dx; xp++;
		    }
		}
		break;

	    case 'P': /* planetary nebula */
		/* open square */
		n = diam/2;
		xdr->x = x-n;
		xdr->y = y-n;
		xdr->width = diam;
		xdr->height = diam;
		xdr++;
		break;

	    case 'R': /* supernova remnant */
		/* two concentric circles */
		n = diam/2;
		xda->x = x - n;
		xda->y = y - n;
		xda->width = 2*n+1;
		xda->height = 2*n+1;
		xda->angle1 = 0;
		xda->angle2 = 360*64;
		xda++;

		if (diam > 3) {
		    n /= 2;			/* well inside */
		    xda->x = x - n;
		    xda->y = y - n;
		    xda->width = 2*n+1;
		    xda->height = 2*n+1;
		    xda->angle1 = 0;
		    xda->angle2 = 360*64;
		    xda++;
		} else {
		    xp->x = x;
		    xp->y = y;
		    xp++;
		}

		break;

	    case 'Y': /* supernova */
		/* filled circle in diamond */
		n = diam/2;

		xs->x1 = x-n; xs->y1 = y; xs->x2 = x; xs->y2 = y-n; xs++;
		xs->x1 = x; xs->y1 = y-n; xs->x2 = x+n; xs->y2 = y; xs++;
		xs->x1 = x+n; xs->y1 = y; xs->x2 = x; xs->y2 = y+n; xs++;
		xs->x1 = x; xs->y1 = y+n; xs->x2 = x-n; xs->y2 = y; xs++;

		if (diam > 3) {
		    n /= 2;			/* well inside */
		    xfa->x = x - n;
		    xfa->y = y - n;
		    xfa->width = 2*n+1;
		    xfa->height = 2*n+1;
		    xfa->angle1 = 0;
		    xfa->angle2 = 360*64;
		    xfa++;
		} else {
		    xp->x = x;
		    xp->y = y;
		    xp++;
		}

		break;

	    case 'S': /* stars */
		/* filled circle */
		n = diam/2;
		xst->x = x - n;
		xst->y = y - n;
		xst->width = diam;
		xst++;
		break;

	    case 'D': /* double stars */
		/* filled circle with one horizontal line through it */
		n = diam/2;
		xst->x = x - n;
		xst->y = y - n;
		xst->width = diam;
		xst++;

		if (!dotsonly) {
		    xs->x1 = x - n - diam/4;
		    xs->y1 = y;
		    xs->x2 = x - n + diam + diam/4;
		    xs->y2 = y;
		    xs++;
		}

		break;

	    case 'M': /* multiple stars */
		/* open circle with two horizontal lines through it */
		n = diam/2;
		xda->x = x - n;
		xda->y = y - n;
		xda->width = diam;
		xda->height = diam;
		xda->angle1 = 0;
		xda->angle2 = 360*64;
		xda++;

		if (!dotsonly) {
		    xs->x1 = x - n - diam/4;
		    xs->x2 = x - n + diam + diam/4;
		    xs->y2 = xs->y1 = y - n + n/2 + 1;
		    xs++;
		    xs->x1 = x - n - diam/4;
		    xs->x2 = x - n + diam + diam/4;
		    xs->y2 = xs->y1 = y - n + diam - 1 - n/2;
		    xs++;
		}

		break;
	    case 'V': /* variable star */
		/* central dot with concentric circle */
		n = diam/2;
		if (dotsonly) {
		    xst->x = x - n;
		    xst->y = y - n;
		    xst->width = diam;
		    xst++;
		} else {
		    xda->x = x - n;
		    xda->y = y - n;
		    xda->width = 2*n+1;
		    xda->height = 2*n+1;
		    xda->angle1 = 0;
		    xda->angle2 = 360*64;
		    xda++;

		    if (diam > 3) {
			n /= 2;
			xfa->x = x - n+1;
			xfa->y = y - n+1;
			xfa->width = 2*n;
			xfa->height = 2*n;
			xfa->angle1 = 0;
			xfa->angle2 = 360*64;
			xfa++;
		    }
		}

		break;

	    case 'F': /* diffuse nebula */
		/* open diamond with top and bottom bar */
		n = diam/2;
		xs->x1 = x-n; xs->y1 = y; xs->x2 = x; xs->y2 = y-n; xs++;
		xs->x1 = x; xs->y1 = y-n; xs->x2 = x+n; xs->y2 = y; xs++;
		xs->x1 = x+n; xs->y1 = y; xs->x2 = x; xs->y2 = y+n; xs++;
		xs->x1 = x; xs->y1 = y+n; xs->x2 = x-n; xs->y2 = y; xs++;
		xs->x1 = x-n; xs->y1 = y-n; xs->x2 = x+n; xs->y2 = y-n; xs++;
		xs->x1 = x-n; xs->y1 = y+n; xs->x2 = x+n; xs->y2 = y+n; xs++;
		break;

	    case 'K': /* dark nebulae */
		/* open diamond */
		n = diam/2;
		xs->x1 = x-n; xs->y1 = y; xs->x2 = x; xs->y2 = y-n; xs++;
		xs->x1 = x; xs->y1 = y-n; xs->x2 = x+n; xs->y2 = y; xs++;
		xs->x1 = x+n; xs->y1 = y; xs->x2 = x; xs->y2 = y+n; xs++;
		xs->x1 = x; xs->y1 = y+n; xs->x2 = x-n; xs->y2 = y; xs++;
		break;

	    case 'N': /* bright nebulae */
		/* open hexagon */
		n = diam/2;
		xs->x1 = x-n; xs->y1 = y; xs->x2 = x-n/2; xs->y2 = y-n; xs++;
		xs->x1 = x-n/2; xs->y1 = xs->y2 = y-n; xs->x2 = x+n/2;  xs++;
		xs->x1 = x+n/2; xs->y1 = y-n; xs->x2 = x+n; xs->y2 = y; xs++;
		xs->x1 = x+n; xs->y1 = y; xs->x2 = x+n/2; xs->y2 = y+n; xs++;
		xs->x1 = x+n/2; xs->y1 = xs->y2 = y+n; xs->x2 = x-n/2;  xs++;
		xs->x1 = x-n/2; xs->y1 = y+n; xs->x2 = x-n; xs->y2 = y; xs++;
		break;

	    case 'Q': /* Quasar */
		/* plus sign */
		n = diam/2;
		xs->x1 = x-n; xs->y1 = y; xs->x2 = x+n; xs->y2 = y; xs++;
		xs->x1 = x; xs->y1 = y-n; xs->x2 = x; xs->y2 = y+n; xs++;
		break;

	    case 'L':	/* Pulsar */
		/* opposing jets */
		n = diam/2;
		xfa->x = x - n;
		xfa->y = y - n;
		xfa->width = diam;
		xfa->height = diam;
		xfa->angle1 = 160*64;
		xfa->angle2 = 40*64;
		xfa++;
		xfa->x = x - n;
		xfa->y = y - n;
		xfa->width = diam;
		xfa->height = diam;
		xfa->angle1 = 340*64;
		xfa->angle2 = 40*64;
		xfa++;
		break;

	    case 'J':	/* Radio source */
		/* half-circle pointing up and to the left */
		n = diam/2;
		xda->x = x - n;
		xda->y = y - n;
		xda->width = diam;
		xda->height = diam;
		xda->angle1 = 225*64;
		xda->angle2 = 180*64;
		xda++;
		break;

	    case 'T':	/* stellar object */
		if (dotsonly) {
		    /* filled circle */
		    n = diam/2;
		    xst->x = x - n;
		    xst->y = y - n;
		    xst->width = diam;
		    xst++;
		    break;
		}
		/* FALLTHRU */

	    default:	/* unknown type */
		/* an X */
		n = diam/3;
		xs->x1= x-n; xs->y1= y-n; xs->x2= x+n; xs->y2= y+n; xs++;
		xs->x1= x-n; xs->y1= y+n; xs->x2= x+n; xs->y2= y-n; xs++;
		break;
	    }
	    break;

	case HYPERBOLIC:
	case PARABOLIC:
	    /* hopefully has a tail -- draw a filled circle with one */
	    xfa += sv_drawComet (xfa, diam, x, y);
	    break;

	case ELLIPTICAL: /* asteroids --- and periodic comets */
	    if (op->o_name[0] == 'C' && op->o_name[1] == '/') {
		/* name looks like a comet - draw tail */
		xfa += sv_drawComet (xfa, diam, x, y);
	    } else {
		/* asteroid is filled square */
		n = diam/2;
		xfr->x = x - n;
		xfr->y = y - n;
		xfr->width = diam;
		xfr->height = diam;
		xfr++;
	    }
	    break;
	case EARTHSAT:
	    /* bird */
	    n = diam/2;
	    xda->x = x - diam/4 - n;
	    xda->y = y - diam/15;
	    xda->width = diam;
	    xda->height = diam;
	    xda->angle1 = 60*64;
	    xda->angle2 = 60*64+1;	/* insure completion */
	    xda++;
	    xda->x = x - diam/4;
	    xda->y = y - diam/15;
	    xda->width = diam;
	    xda->height = diam;
	    xda->angle1 = 60*64;
	    xda->angle2 = 60*64;
	    xda++;

	    break;

	case BINARYSTAR:
	    /* filled circle, or two angled properly if not dotsonly */
	    if (dotsonly) {
		n = diam/2;
		xst->x = x - n;
		xst->y = y - n;
		xst->width = diam;
		xst++;
	    } else
		sv_drawBin (op, &xfa, &xs, diam, x, y);
	    break;

	default:
	    printf ("Bad type to sv_draw_obj: %d\n", op->o_type);
	    abort();
	}
}

#undef	xpoints
#undef	xp
#undef	xdrawarcs
#undef	xda
#undef	xfillarcs
#undef	xfa
#undef	xstars
#undef	xst
#undef	xsegments
#undef	xs
#undef	xdrawrects
#undef	xdr
#undef	xfillrects
#undef	xfr
#undef	cache_gc
static void
svd_drawBin (const SVView &v, Now *np, Obj *op, XArc *xfap[], XSegment *xsp[], int diam, int x, int y)
{
	XArc *xfa = *xfap;
	XSegment *xs = *xsp;
	int n = diam/2;
	double xa;			/* X angle: rads CCW from 3 oclock */
	int dx, dy;

	/* find X Windows angle from primary to secondary */
	if (op->b_nbp == 0) {
	    /* [patched] 35: np is the parameter (was mm_get_now()) */
	    op->b_2compute = 1;
	    obj_cir (np, op);
	    xa = x_angle (op->s_ra, op->s_dec, op->b_bo.bo_pa);
	} else {
	    xa = 0;
	}

	/* offset in direction of sec */
	dx = (int)(n * cos(xa));
	dy = (int)(n * sin(xa));

	/* primary full size opposite direction */
	xfa->x = x - dx - n;
	xfa->y = y + dy - n;
	xfa->width = diam;
	xfa->height = diam;
	xfa->angle1 = 0;
	xfa->angle2 = 360*64;
	xfa++;

	/* secondary half size correct direction */
	xfa->x = x + dx - n/2;
	xfa->y = y - dy - n/2;
	xfa->width = n;
	xfa->height = n;
	xfa->angle1 = 0;
	xfa->angle2 = 360*64;
	xfa++;

	/* connector */
	xs->x1 = x - 3*dx/2;
	xs->y1 = y + 3*dy/2;
	xs->x2 = x + 3*dx/2;
	xs->y2 = y - 3*dy/2;
	xs++;

	*xfap = xfa;
	*xsp = xs;
}

static int
svd_drawComet (XArc xfa[], int diam, int x, int y)
{
	int n = diam/2;

	xfa->x = x;
	xfa->y = y;
	xfa->width = n;
	xfa->height = n;
	xfa->angle1 = 0;
	xfa->angle2 = 360*64;
	xfa++;

	xfa->x = x - n;
	xfa->y = y - n;
	xfa->width = diam;
	xfa->height = diam;
	xfa->angle1 = 120*64;
	xfa->angle2 = 30*64;
	xfa++;

	return (2);
}

/* draw the planet at [x,y] with diameter d showing proper phase */
static void
svd_draw_pl (const SVView &v, Now *np, SVDraw &D, int gc, Obj * op, int x, int y, int d)
{
	double f = op->s_phase/100.0;	/* fraction lit */
	int x0 = x-d/2, y0 = y-d/2;	/* corner of moon bounding box */
	int sx, sy;			/* screen x,y of sun */
	int r;				/* rotation to face sun, X units */
	int df;				/* diam to terminator */
	Obj *sop;			/* Sun info */

	/* find direction towards sun from input x,y */
	sop = db_basic (SUN);
	db_update (sop);
	if (aa_mode)
	    sv_loc (sop->s_alt, sop->s_az, &sx, &sy);
	else
	    sv_loc (sop->s_dec, sop->s_ra, &sx, &sy);
	r = (int)floor(64*raddeg(atan2((double)(y-sy),(double)(sx-x))) + .5);

	/* all sky, then half towards sun lit, then ellipse for phase */
	XSetForeground (dsp, sv_gc, sky_p);
	XPSFillArc (dsp, win, sv_gc, x0, y0, d, d, 0, 360*64);
	if (f > .5) {
	    /* gibbous: more than half is lit */
	    df = (int)floor(d*(2*f - 1) + .5);
	    XPSFillEllipse (dsp, win, gc, x0, y0, r, d, d, -90*64, 180*64);
	    XPSFillEllipse (dsp, win, gc, x-df/2, y0, r, df, d, 0, 64*360);
	} else if (f*d > 3) {
	    /* crescent: more than half is sky */
	    df = (int)floor(d*(1 - 2*f) + .5);
	    XPSFillEllipse (dsp, win, gc, x0, y0, r, d, d, -90*64, 180*64);
	    XPSFillEllipse (dsp, win, sv_gc, x-df/2, y0, r, df, d, 0, 64*360);
	} else {
            /* almost new, idealized crescent with variable angle, to a point */
            df = (int)((1.0-f*d/6)*180*64);
	    if (df > 120*64)
		df = 181*64;
            XPSDrawArc (dsp, win, gc, x0, y0, d, d, r-df, 2*df);
	}
}


/* ---- [patched] 36: labels (skyviewmenu5.cpp's draw_label and chk_greeklabel, line for line) ---- */

namespace {
struct XGCValues { int foreground; };	/* here the GC number whose foreground it is */
}

#undef	XSetForeground
#define	XSetForeground(dsp,gc,g)		D.dl->hook (SVH_GCFG, gc, g)
#define	XGetGCValues(dsp,gc,m,v)		((void)(m), (v)->foreground = (gc), 1)
#define	GCForeground		0
#define	sv_gf			(&sd_gf)
#define	sv_ggc			(D.have_ggc ? (int)SVG_GGC : 0)
#define	chk_greeklabel(n,g,c)	svd_greeklabel (D, n, g, c)

static int svd_greeklabel (SVDraw &D, char name[], int * glp, char * gcodep);

/* draw a label for an object that is located at [x,y] with symbol diam d.
 * the label consists OBJF_* in flags.
 * label may contain greek names with superscripts.
@param flags;	 mask of OBJF_{L,R,N,M,PERSLB}LABEL set 
@param x, y;	 center of object we are labeling, pixels 
@param d;		 diam of object we are labeling, pixels 
 */
void
svd_label (SVDraw &D, int gc, Obj * op, int flags, int x, int y, int d)
{
	/* [patched] 36: no display here */
	char *name = op->o_name;
	int gw = 0;	/* greek width, pixels */
	int sw = 0;	/* superscript width */
	int sa = 0;	/* superscript ascent */
	int nw = 0;	/* regular name width (might include mag too) */
	int gl = 0;	/* n chars in greek name, if any */
	char g = '\0';	/* char code to drawn greek character, if any */
	XCharStruct xcs;
	char buf[128];
	int dir, asc, des;
	int sx, sy;
	int tw;

	/* check the trivial case of not drawing anything :-) */
	if (!name[0] || !(flags & (OBJF_NLABEL|OBJF_MLABEL|OBJF_PERSLB)))
	    return;

	/* default to name if persistent and neither name or mag are set */
	if (!(flags & (OBJF_NLABEL|OBJF_MLABEL))) {
	    flags |= OBJF_NLABEL;
	    if (!(flags & (OBJF_LLABEL|OBJF_RLABEL)))
		flags |= OBJF_RLABEL;
	}

	/* deal with name portion first */
	if (flags & OBJF_NLABEL) {
	    if (sv_ggc && chk_greeklabel (name, &gl, &g)) {
		XTextExtents (sv_gf, &g, 1, &dir, &asc, &des, &xcs);
		gw = xcs.width;
		if (isdigit(name[4+gl])) {
		    /* don't crowd the superscript */
		    XTextExtents (sv_pf, name+gl+4, 1, &dir, &asc, &des, &xcs);
		    gw += 1;
		    sw = xcs.width + 1;
		    sa = xcs.ascent;
		    (void) strcpy (buf, name+gl+5);
		} else
		    (void) strcpy (buf, name+gl+4);
	    } else
		(void) strcpy (buf, name);
	}

	/* set (or append) mag in buf (too) if enabled */
	if (flags & OBJF_MLABEL) {
	    int m = (int)floor(get_mag(op)*10.0 + 0.5);
	    if (flags & OBJF_NLABEL)
		(void) sprintf (buf+strlen(buf), "(%d)", m);
	    else
		(void) sprintf (buf, "%d", m);
	}

	/* eclipsed earth sat in parens */
	if (is_type(op,EARTHSATM) && op->s_eclipsed) {
	    int l = (int)strlen(buf);
	    memmove (buf+1, buf, l);
	    buf[0] = '[';
	    buf[++l] = ']';
	    buf[++l] = '\0';
	}

	XTextExtents (sv_pf, buf, (int)strlen(buf), &dir, &asc, &des, &xcs);
	nw = xcs.width;

	/* find total offset from x to be drawn then starting x and y */
	tw = gw + sw + nw;
	sx = (flags & OBJF_LLABEL) ? x - tw - 2*d/5 - 2 : x + 2*d/5 + 2;
	sy = y - 2*d/5;

	/* draw everything, starting at sx,sy */
	if (gw) {
	    unsigned long gcm;
	    XGCValues gcv;

	    /* use same color in ggc as in gc */
	    gcm = GCForeground;
	    (void) XGetGCValues (dsp, gc, gcm, &gcv);
	    XSetForeground (dsp, sv_ggc, gcv.foreground);

	    XPSDrawString (dsp, win, sv_ggc, sx, sy, &g, 1);
	    sx += gw;
	    if (sw) {
		XPSDrawString (dsp, win, gc, sx, sy-sa/2, name+gl+4, 1);
		sx += sw;
	    }
	}
	XPSDrawString (dsp, win, gc, sx, sy, buf, (int)strlen(buf));
}

/* see if the given name is of the form "Cns BayerN-Flams". If so, find the
 * number of chars in the Bayer (greek) part and the greek font code and ret 1.
 * else return 0.
@param name[];	name 
@param *glp;	 number of chars in the greek name part 
@param *gcodep;	 code to use for drawing the greek character 
 */
static int
svd_greeklabel (SVDraw &D, char name[], int * glp, char * gcodep)
{
	static const char *greeks[] = {
	    "Alpha", "Beta",    "Gamma",   "Delta", "Epsilon", "Zeta",
	    "Eta",   "Theta",   "Iota",    "Kappa", "Lambda",  "Mu", 
	    "Nu",    "Xi",      "Omicron", "Pi",    "Rho",     "Sigma",
	    "Tau",   "Upsilon", "Phi",     "Chi",   "Psi",     "Omega",
	};
	static char grfontidx[] = "abgdezhqiklmnxoprstufcjw";
	static int glen[XtNumber(greeks)];
	int strl;
	int gl;
	int i;

	/* forget it if no greek gc available */
	if (!sv_ggc)
	    return (0);

	/* init glen array the first time */
	if (glen[0] == 0)
	    for (i = 0; i < (int)XtNumber(greeks); i++)
		glen[i] = (int)strlen(greeks[i]);

	/* fast preliminary checks */
	strl = (int)strlen (name);
	if (strl < 6)	/* shortest greek entry is "Cns Pi" */
	    return (0);
	if (name[3] != ' ')
	    return (0);

	/* find length of potentionally greek portion */
	for (gl = 0; ; gl++)
	    if (!isalpha(name[4+gl]))
		break;
	if (gl < 2)	/* shortest greek name is 2 chars */
	    return (0);

	/* scan for greek name -- it may be truncated */
	for (i = 0; i < (int)XtNumber(greeks); i++) {
	    if (gl <= glen[i] && strncmp (name+4, greeks[i], gl) == 0) {
		*gcodep = grfontidx[i];
		*glp = gl;
		return (1);
	    }
	}

	return (0);
}

#undef	XSetForeground
#define	XSetForeground(dsp,gc,p)		D.dl->hook (SVH_FG, gc, p)

/* ---- [patched] 37: all objects (skyviewmenu4.cpp's draw_allobjs and its labelSide, line for
 * line) ---- */

namespace {
typedef int GC;			/* GC numbers */
typedef void *Region;		/* the GUI's (X) regions, through A */

/* aux info for labeling */

/* one per label category, order sets position priority */
typedef enum 
{
    DrawLblFirst = SVL_FS,
    LBLFS = DrawLblFirst, 
    LBLDS = SVL_DS, 
    LBLST = SVL_ST, 
    LBLSS = SVL_SS,			/* last so gets drawn last */
    DrawLblNb = SVL_N			/* Number of label categories */
} DrawLbl;

/* one per object drawn on screen */
typedef struct {
    Obj *op;			/* Obj to draw */
    int x, y, d;		/* x,y, diam */
    GC gc;			/* GC */
    int lbl;			/* DrawLbl category */
} OneObj;

/* one per category */
typedef struct
{
    OneObj *objlist;		/* list of objects on screen */
    int objlistsize;		/* total room */
    int objlistnb;		/* n in use */
} OneObjList;
}

#define	XRectInRegion(r,x,y,w,h)	(*A.rrectin) (A.arg, r, x, y, w, h)
#define	RectangleOut			0
#define	XCreateRegion()			(*A.rcreate) (A.arg)
#define	XUnionRectWithRegion(xr,s,d)	(*A.runion) (A.arg, xr, s, d)
#define	XDestroyRegion(r)		(*A.rdestroy) (A.arg, r)
#define	XmScaleGetValue(w,p)		(*(p) = (w))
#define	lbl_bst_w		A.nwant[SVL_ST]
#define	lbl_bds_w		A.nwant[SVL_DS]
#define	lbl_bfs_w		A.nwant[SVL_FS]
#define	lbl_bss_w		A.nwant[SVL_SS]
#define	lbl_lst			A.lblflags[SVL_ST]
#define	lbl_lds			A.lblflags[SVL_DS]
#define	lbl_lfs			A.lblflags[SVL_FS]
#define	lbl_lss			A.lblflags[SVL_SS]
#define	want_fs			A.want_fs
#define	fldstars		A.fldstars
#define	nfldstars		A.nfldstars
#define	justdots		A.justdots
#define	sv_dbobjloc(op,x,y,d)	(*A.objloc) (A.arg, op, x, y, d)
#define	objGC(op,d,gp)		(*(gp) = (*A.objgc) (A.arg, op, d))
#define	sv_draw_obj(dsp,win,g,op,x,y,d,dots)	svd_draw_obj (C, v, np, D, (op) ? (g) : -1, op, x, y, d, dots)
#define	draw_label(win,g,op,f,x,y,d)	svd_label (D, g, op, f, x, y, d)
#define	labelSide(o,r,cw,ch,xr,f)	svd_labelSide (A, o, r, cw, ch, xr, f)
#define	draw_edist_cmpf		svd_edist_cmpf
#define	draw_mag_cmpf		svd_mag_cmpf

/* given two LBLSS OneObj* compare by decreasing edist, qsort-style */
static int
svd_edist_cmpf (const void *v1, const void *v2)
{
	OneObj *oop1 = (OneObj*)v1;
	OneObj *oop2 = (OneObj*)v2;
	return (oop1->op->s_edist > oop2->op->s_edist ? -1 : 1);
}

/* given two OneObj* compare by increasing numeric mag, qsort-style */
static int
svd_mag_cmpf (const void *v1, const void *v2)
{
	OneObj *oop1 = (OneObj*)v1;
	OneObj *oop2 = (OneObj*)v2;
	return (get_mag(oop1->op) < get_mag(oop2->op) ? -1 : 1);
}

/* [patched] 56: neither comparison ever answers "equal", so where objects of the same magnitude went,
 * and which of them still got one of the N labels, was the C library's choice.  This is what glibc's
 * qsort does with them (a merge sort, its steps in the same order), everywhere.  BUGFIXES 32 */
static void
svd_msort (OneObj *b, OneObj *tmp, size_t n, int (*cmp)(const void *, const void *))
{
	if (n <= 1)
	    return;
	size_t n1 = n/2, i = 0, j = n1, k = 0;

	svd_msort (b, tmp, n1, cmp);
	svd_msort (b + n1, tmp, n - n1, cmp);
	while (i < n1 && j < n)
	    tmp[k++] = cmp (&b[i], &b[j]) <= 0 ? b[i++] : b[j++];
	while (i < n1)
	    tmp[k++] = b[i++];
	std::copy (tmp, tmp + k, b);	/* the rest of the second half is there already */
}
static void
svd_sort (OneObj *b, int n, int (*cmp)(const void *, const void *))
{
	std::vector<OneObj> tmp ((size_t)n);

	svd_msort (b, tmp.data(), (size_t)n, cmp);
}

/* decide which side to draw label */
static int
svd_labelSide (SVAllObjs &A, OneObj *oop, Region lr, int cw, int ch, XRectangle *xrp, int lblflags)
{
	int d, lx, rx, y, w, h;
	int prefl;

	/* find label size. TODO: use exact same as draw_label() */
	d = oop->d/3;			/* ~d/(2*sqrt2)) */
	w = 0;
	if (lblflags & OBJF_MLABEL)
	    w += cw * 3;
	if (lblflags & OBJF_NLABEL)
	    w += cw * (int)strlen (oop->op->o_name);
	h = ch;
	lx = oop->x - w - d;
	rx = oop->x + d;
	y = oop->y - d - ch;

	/* use preferred side unless it overlaps and opposite side does not */
	prefl = (oop->op->o_flags & OBJF_LLABEL);
	if (XRectInRegion (lr, prefl?lx:rx, y, w, h) != RectangleOut &&
		    XRectInRegion (lr, prefl?rx:lx,  y, w, h) == RectangleOut)
	    prefl = !prefl;

	/* assign desired region */
	xrp->y = y;
	xrp->width = w;
	xrp->height = h;
	if (prefl) {
	    xrp->x = lx;
	    lblflags &= ~OBJF_RLABEL;
	    lblflags |=  OBJF_LLABEL;
	} else {
	    xrp->x = rx;
	    lblflags &= ~OBJF_LLABEL;
	    lblflags |=  OBJF_RLABEL;
	}

	return (lblflags);
}

/* draw all visible objects */
void
svd_allobjs (SVObjCache &C, const SVView &v, Now *np, SVDraw &D, SVAllObjs &A)
{
#define NOPMEM		4096
	OneObjList oplist[DrawLblNb];	/* objects on screen, by category */
        OneObjList *catlist;		/* Object list for one category */
	int nwant=0, nlbl=0;		/* n wanted labeled, n so far */
	DBScan dbs;			/* db scan context */
	int lblflags=0;			/* how to label current category */
	int cw, ch;                     /* char w and h */
	int dir, asc, des;		/* char dir, ascent and descent */
	XCharStruct xcs;		/* char info */
	Region lr;			/* all labels in one region */
        DrawLbl lbl;
	OneObj *oop;
	Obj *op;
	int i;
	int d;

        /* Initialize each list */
        for (lbl = DrawLblFirst; lbl < DrawLblNb; lbl = (DrawLbl)(lbl+1)) {
	    oplist[lbl].objlist = (OneObj*) malloc (1); /* seed for realloc */
	    oplist[lbl].objlistsize = 0;
	    oplist[lbl].objlistnb = 0;
        }

	/* go through the database and find what we want to display */
	for (db_scaninit(&dbs, ALLM, want_fs ? fldstars : NULL, nfldstars);
					    (op = db_scan(&dbs)) != NULL; ) {
	    int x, y;

	    if (!sv_dbobjloc(op, &x, &y, &d))
		op->o_flags &= ~OBJF_ONSCREEN;
	    else {
		op->o_flags |= OBJF_ONSCREEN;

		/* Determine object type */
		if (op->o_flags & FLDSTAR)
		    lbl = LBLFS;
		else if (is_ssobj (op))
		    lbl = LBLSS;
		else if (is_deepsky (op))
		    lbl = LBLDS;
		else
		    lbl = LBLST;

		/* Fill list according to category */
		catlist = &oplist[lbl];

		/* expand list if need more room */
		if (catlist->objlistnb >= catlist->objlistsize) {
		    catlist->objlistsize += NOPMEM;
		    catlist->objlist = (OneObj*) realloc (catlist->objlist,
					   catlist->objlistsize*sizeof(OneObj));
		}

		/* find info for this obj once */
		oop = &catlist->objlist[catlist->objlistnb++];
		memset (oop, 0, sizeof(*oop));
		oop->op = op;
		oop->x = x;
		oop->y = y;
		oop->d = d;
		objGC (op, d, &oop->gc);
		oop->lbl = lbl;
	    }
	}

        /* Sort only solar system objects by distance */
	svd_sort (oplist[LBLSS].objlist, oplist[LBLSS].objlistnb, draw_edist_cmpf);

	/* draw objects by decreasing distance from earth */
        for (lbl = DrawLblFirst; lbl < DrawLblNb; lbl = (DrawLbl)(lbl+1)) {
           catlist = &oplist[lbl];

           for (i = 0; i < catlist->objlistnb; i++) {
		oop = &catlist->objlist[i];
		sv_draw_obj (dsp, win, oop->gc, oop->op, oop->x, oop->y, oop->d,
								    justdots);
	    }
	}
	sv_draw_obj (dsp, win, (GC)0, NULL, 0, 0, 0, 0);	/* flush */

	/* get rough char size */
	XTextExtents (sv_pf, "A", 1, &dir, &asc, &des, &xcs);
	cw = xcs.width;
	ch = xcs.ascent;

	/* init label regions */
	lr = XCreateRegion();

  	/* label all persistent and n brightest per category */
	for (lbl = DrawLblFirst; lbl < DrawLblNb; lbl = (DrawLbl)(lbl+1)) {
	    switch (lbl) {
	    case LBLST:
		XmScaleGetValue (lbl_bst_w, &nwant);
		lblflags = lbl_lst;
		break;
	    case LBLDS:
		XmScaleGetValue (lbl_bds_w, &nwant);
		lblflags = lbl_lds;
		break;
	    case LBLFS:
		XmScaleGetValue (lbl_bfs_w, &nwant);
		lblflags = lbl_lfs;
		break;
	    case LBLSS:
		XmScaleGetValue (lbl_bss_w, &nwant);
		lblflags = lbl_lss;
		break;
	    case DrawLblNb:
		break;			/* for lint */
	    }
	    nlbl = 0;
  
	    catlist = &oplist[lbl];
  
	    svd_sort (catlist->objlist, catlist->objlistnb, draw_mag_cmpf);
  
	    for (i = 0; i < catlist->objlistnb; i++) {
		oop = &catlist->objlist[i];
		op = oop->op;

		if ((op->o_flags & OBJF_PERSLB) ||
					((lblflags&(OBJF_NLABEL|OBJF_MLABEL))
							&& nlbl++ < nwant)) {
		    XRectangle xr;
		    Region tmpr;

		    /* draw on best side */
		    lblflags = labelSide (oop, lr, cw, ch, &xr, lblflags);
		    draw_label (win, oop->gc, op, lblflags|op->o_flags, oop->x,
							    oop->y, oop->d);

		    /* add label to region */
		    tmpr = XCreateRegion();
		    XUnionRectWithRegion (&xr, lr, tmpr);
		    XDestroyRegion (lr);
		    lr = tmpr;
		}
	    }

	    /* This list is not needed any more */
	    free (catlist->objlist) ;
        }

	XDestroyRegion (lr);

#undef	NOPMEM
}


/* ---- [patched] 39: sv_hznOpOk (skyviewmenu5), sv_precheck, sv_dbobjloc, sv_trailobjloc, the
 * trail loop of tobj_display_all, sv_drawtm and sv_drawm (skyviewmenu4) line for line ---- */
#undef	sv_dbobjloc
#undef	sv_draw_obj
#undef	lbl_lst
#undef	lbl_lds
#undef	lbl_lfs
#undef	lbl_lss
#undef	XDrawLine
#undef	XDrawArc
#undef	XSetForeground
#define	want_hznmap		D.want_hznmap
#define	dateOK(np,op)		(*D.dateok) (np, op)
#define	svf_filter_ok(op)	svf_filter_ok_d (F, op)
#define	sv_onscrn(np,op)	svv_onscrn (v, np, op)
#define	sv_precheck(op)		svd_precheck (v, np, D, F, op)
#define	sv_hznOpOk(op)		svd_hznOpOk (D, op)
#define	svf_getmaglimits(a,b,c,d)	(*(a) = F.stmag, *(b) = F.ssmag, *(c) = F.dsmag, *(d) = F.magstp)
#define	objdiam(op)		svv_objdiam (v, op, F.stmag, F.ssmag, F.dsmag, F.magstp)
#define	MAXXW			SV_MAXXW
#define	sv_trailobjloc(t,x,y)	svd_trailobjloc (v, D, t, x, y)
#define	lbl_lst			lblflags[SVL_ST]
#define	lbl_lds			lblflags[SVL_DS]
#define	lbl_lfs			lblflags[SVL_FS]
#define	lbl_lss			lblflags[SVL_SS]
#define	anytrails		(*anytrails_p)
#define	tr_draw(dsp,win,g,e,tl,tp,ltp,a,b,c,d)	D.dl->hook (SVH_TRDRAW, g, i*8 + (e) + ((tp) ? 2 : 0) \
								+ ((ltp) ? 4 : 0), a, b, c, d)
#define	XDrawLine(dsp,win,gc,x1,y1,x2,y2)	D.dl->line (gc, false, x1, y1, x2, y2)
#define	XDrawArc(dsp,win,gc,x,y,w,h,a1,a2)	D.dl->arc (gc, false, x, y, w, h, a1, a2)
#define	XSetForeground(dsp,gc,p)		D.dl->hook (SVH_FG, gc, p)
#define	MARKR			SV_MARKR

/* return whether op is visible with respect to horizon choices */
int
svd_hznOpOk (const SVDraw &D, Obj *op)
{
	return (!want_clipping || !want_hznmap || op->s_alt >= hznAlt(op->s_az));
}

/* do as much as possible to pre-check whether op should be on screen now
 * WITHOUT computing it's actual coordinates. put another way, we are not to
 * use any s_* fields in these tests.
 * return 0 if we know it's definitely not on screen, or 1 if it might be.
 */
int
svd_precheck (const SVView &v, Now *np, const SVDraw &D, const SVFilter &F, Obj * op)
{
	/* Now *np = mm_get_now(); [patched] 39: np is passed */

	if (op->o_type == UNDEFOBJ)
	    return(0);

	/* check orbital elements for proper date range */
	if (dateOK (np, op) < 0)
	    return (0);

	/* persistent labels are immune to faint cutoff */
	if (!(op->o_flags & OBJF_PERSLB) && !svf_filter_ok(op))
	    return(0);
	if (!sv_onscrn(np, op))
	    return(0);
	
	return (1);
}

/* determine if the given object is visible and within sv_w/sv_h.
 * if so, return 1 and compute the size and location, else return 0.
 * N.B. only call this for bona fide db objects -- *not* for objects in the
 *   TrailObj lists -- it will destroy their history.
 */
int
svd_dbobjloc (const SVView &v, Now *np, const SVDraw &D, const SVFilter &F, Obj *op, int *xp,
								int *yp, int *dp)
{
	double altdec, azra;

	if (!sv_precheck(op))
	    return (0);

	/* remaining things need accurate s_* fields */
	db_update(op);
	if (op->o_flags & NOCIRCUM)
	    return (0);

	if (!sv_hznOpOk(op))
	    return(0);

	/* persistent labels are immune to faint cutoff */
	if (!(op->o_flags & OBJF_PERSLB)) {
	    int stmag, ssmag, dsmag, magstp;
	    double m = get_mag(op);

	    svf_getmaglimits (&stmag, &ssmag, &dsmag, &magstp);
	    if (m > (is_deepsky(op) ? dsmag : (is_ssobj(op) ? ssmag : stmag)))
		return(0);	/* it's not within mag range after all */
	}

	/* check if any part of object is on screen */
	altdec = aa_mode ? op->s_alt : op->s_dec;
	azra   = aa_mode ? op->s_az  : op->s_ra;
	*dp = objdiam (op);
	if (sv_loc (altdec, azra, xp, yp))
	    return (1);
	if (abs(*xp)!=MAXXW && abs(*yp)!=MAXXW && sv_dfov<PI) {
	    /* might still have a portion visible */
	    int r = *dp/2;
	    return (*xp+r>=0 && *xp-r<sv_w && *yp+r>=0 && *yp-r<sv_h);
	}
	return (0);
}

/* given a TSky find its location on a window of size sv_w/sv_h.
 * return 1 if the resulting x/y is in fact within the window, else 0 if it is
 *   outside or otherwise should not be shown now (but return the x/y anyway).
 * N.B. we take care to not change the tsp->o in any way.
 */
int
svd_trailobjloc (const SVView &v, const SVDraw &D, TSky * tsp, int * xp, int * yp)
{
	Obj *op = &tsp->o;
	double altdec, azra;

	altdec = aa_mode ? op->s_alt : op->s_dec;
	azra   = aa_mode ? op->s_az  : op->s_ra;
	return (sv_loc (altdec, azra, xp, yp) && sv_hznOpOk(op));
}

/* the trail of one TrailObj (sky[], nsky of them) of tobj_display_all, with symbol diameter d
 * on GC number gc: persistent labels and the segments between the points.  The segments are
 * SVH_TRDRAW hooks (tr_draw() is the GUI's); *anytrails counts them.
 */
void
svd_trail (const SVView &v, SVDraw &D, int gc, int d, TSky *sky, int nsky,
					const int lblflags[SVL_N], int *anytrails_p)
{
	int x1 = 0, y1 = 0, x2, y2;
	int i;

	    for (i = 0; i < nsky; i++) {
		TSky *sp = &sky[i];
		Obj *op = &sp->o;

		if (sv_trailobjloc (sp, &x2, &y2)) {
		    if (sp->flags & OBJF_PERSLB) {
			int lflags;
			if (is_deepsky (op))
			    lflags = lbl_lds;
			else if (is_ssobj (op))
			    lflags = lbl_lss;
			else if (op->o_flags & FLDSTAR)
			    lflags = lbl_lfs;
			else
			    lflags = lbl_lst;
			draw_label (sv_pm, gc, op, lflags|sp->flags, x2, y2, d);
		    }
		}
		if (i > 0) {
		    int sx1, sy1, sx2, sy2;

		    if (segisvis (x1, y1, x2, y2, &sx1, &sy1, &sx2, &sy2)) {
			TrTS *tp = (x2==sx2 && y2==sy2) ? &sp->trts : NULL;
			TrTS *ltp = (i==1 && x1==sx1 && y1==sy1)
						? &sky[0].trts : NULL;
			int e = (is_type(op,EARTHSATM) && op->s_eclipsed);
			int xwrap, ywrap;
			XSegment xs;

			xs.x1 = sx1;
			xs.y1 = sy1;
			xs.x2 = sx2;
			xs.y2 = sy2;
			split_wrap (&xs, &xwrap, &ywrap);

			if (xwrap || ywrap) {
			    tr_draw (dsp, sv_pm, gc, e, TICKLEN, tp, ltp,
				    sx1, sy1, sx2+xwrap, sy2+ywrap);
			    tr_draw (dsp, sv_pm, gc, e, TICKLEN, tp, ltp,
				    sx1-xwrap, sy1-ywrap, sx2, sy2);
			} else
			    tr_draw (dsp, sv_pm, gc, e, TICKLEN, tp, ltp,
					    sx1, sy1, sx2, sy2);
			anytrails++;
		    }
		}
		x1 = x2;
		y1 = y2;
	    }
}

/* draw the transient window marker at [x,y] using sv_tmgc */
void
svd_drawtm (SVDraw &D, int sv_tmgc, int x, int y)
{
	int diag = 707*MARKR/1000;

	/* draw window marker */
	XDrawLine (dsp, win, sv_tmgc, x-diag, y-diag, x-diag/2, y-diag/2);
	XDrawLine (dsp, win, sv_tmgc, x+diag, y-diag, x+diag/2, y-diag/2);
	XDrawLine (dsp, win, sv_tmgc, x+diag, y+diag, x+diag/2, y+diag/2);
	XDrawLine (dsp, win, sv_tmgc, x-diag, y+diag, x-diag/2, y+diag/2);
	XDrawArc (dsp, win, sv_tmgc, x-MARKR, y-MARKR, 2*MARKR, 2*MARKR,
								    0, 64*360);
	XDrawArc (dsp, win, sv_tmgc, x-MARKR/2, y-MARKR/2, MARKR, MARKR,
								    0, 64*360);
}

/* draw the stickier pixmap marker at [x,y] using sv_gc */
void
svd_drawm (SVDraw &D, int x, int y)
{
	int diag = 707*MARKR/1000;

	/* draw window marker */
	XSetForeground (dsp, sv_gc, annot_p);
	XDrawLine (dsp, pm, sv_gc, x-diag, y-diag, x+diag, y+diag);
	XDrawLine (dsp, pm, sv_gc, x+diag, y-diag, x-diag, y+diag);
	XDrawArc (dsp, pm, sv_gc, x-MARKR, y-MARKR, 2*MARKR, 2*MARKR, 0,64*360);
}
