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
/* skyview.cpp: see skyview.h.  [patched] 31, requested by Forrest Cowcat.
 * The bodies are those of GUI/xephem/skyviewmenu*.cpp and skyip.cpp line for line; the view's
 * globals are the fields of SVView, spelled as before through the macros below.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "xedata.h"
#include "skyview.h"

#define	MAXXW	SV_MAXXW
#define	MIND	SV_MIND
#define	aa_mode	v.aa_mode
#define	cyl_proj v.cyl_proj
#define	flip_lr	v.flip_lr
#define	flip_tb	v.flip_tb
#define	sv_altdec v.altdec
#define	sv_azra	v.azra
#define	sv_vfov	v.vfov
#define	sv_hfov	v.hfov
#define	sv_dfov	v.dfov
#define	sv_w	v.w
#define	sv_h	v.h
#define	fmag	im.fmag
#define	fximoff	im.fximoff
#define	fyimoff	im.fyimoff
#define	elf	im.elf
#define	nup	im.nup

void
svv_im2win (const SVImage &im, double imx, double imy, int winw, int winh, int *winxp, int *winyp)
{
	*winxp = (int)floor(fmag*(imx-fximoff) + .5);
	*winyp = (int)floor(fmag*(imy-fyimoff) + .5);
	if (!elf)
	    *winxp = winw - 1 - *winxp;
	if (!nup)
	    *winyp = winh - 1 - *winyp;
}

void
svv_win2im (const SVImage &im, int winx, int winy, int winw, int winh, double *imxp, double *imyp)
{
	if (!elf)
	    winx = winw - 1 - winx;
	if (!nup)
	    winy = winh - 1 - winy;
	*imxp = winx/fmag+fximoff;
	*imyp = winy/fmag+fyimoff;
}

void
svv_win2im (const SVView &v, int wx, int wy, double *ix, double *iy)
{
	if (flip_lr)
	    wx = sv_w - 1 - wx;
	if (flip_tb)
	    wy = sv_h - 1 - wy;
	svv_win2im (v.im, wx, wy, sv_w, sv_h, ix, iy);
}

int
svv_loc (const SVView &v, double altdec, double azra, int *xp, int *yp)
{
	if (v.imon) {
	    /* use FITS image */
	    double x, y;
	    const FImage *fip;

	    fip = v.im.fip;
	    if (!fip) {
		printf ("sv_loc Bug! FITS disappeared\n");
		abort();
	    }
	    if (RADec2xy ((FImage *)fip, azra, altdec, &x, &y) < 0) {
		*xp = sv_w/2;
		*yp = sv_h/2;
		return (0);
	    }

	    svv_im2win (v.im, x, y, sv_w, sv_h, xp, yp);
	    if (flip_lr)
		*xp = sv_w - 1 - *xp;
	    if (flip_tb)
		*yp = sv_h - 1 - *yp;
	} else if (cyl_proj) {
	    /* cylindrical:
	     * lines of constant altdec are horizontal,
	     * lines of constant azra are vertical.
	     * nothing shows beyond the poles.
	     */
	    double scale = sv_h/sv_vfov;
	    int fullwide = (int)(2*PI*scale+.5);
	    int halfwide = (int)(1*PI*scale+.5);

	    /* looks nice to space evenly with sv_azra in center */
	    *xp = (int)floor((sv_azra - azra)*scale + sv_w/2 + .5);
	    if (*xp < sv_w/2-halfwide)
		*xp += fullwide;
	    if (*xp >= sv_w/2+halfwide)
		*xp -= fullwide;
	    *yp = (int)floor((sv_altdec  - altdec)*scale + sv_h/2 + .5);

	    /* flipping */
	    if (aa_mode != flip_lr)	/* a/a opposite of r/d */
		*xp = sv_w - *xp;
	    if (flip_tb)
		*yp = sv_h - *yp;

	} else {
	    /* spherical */
#define	LOCEPS	(1e-7)	/* an angle too small to see on screen, rads */
	    static double last_sv_altdec = 123.0, last_sa, last_ca;
	    double a,sa,ca;	/* angle from viewpoint to pole */
	    double b,sb,cb;	/* angle from object to pole */
	    double c,sc,cc;	/* difference in polar angles of obj and vwpt */
	    double d,sd,cd;	/* angular separation of object and viewpoint */
	    double r;		/* proportion of d to desired field of view */
	    double se, ce;	/* angle between (vwpt,pole) and (vwpt,obj) */


	    a = PI/2 - sv_altdec;
	    if (sv_altdec == last_sv_altdec) {
		sa = last_sa;
		ca = last_ca;
	    } else {
		last_sv_altdec = sv_altdec;
		last_sa = sa = sin(a);
		last_ca = ca = cos(a);
	    }

	    b = PI/2 - altdec;
	    sb = sin(b);
	    cb = cos(b);

	    c = aa_mode ? azra - sv_azra : sv_azra - azra;
	    cc = cos(c);

	    cd = ca*cb + sa*sb*cc;
	    if (cd >  1.0) cd =  1.0;
	    if (cd < -1.0) cd = -1.0;
	    d = acos(cd);

	    if (d < LOCEPS) {
		*xp = sv_w/2;
		*yp = sv_h/2;
		return (1);
	    }

	    r = d/(sv_vfov/2.0);

	    sc = sin(c);
	    sd = sin(d);
	    se = sc*sb/sd;
	    *xp = (int)floor ((sv_w + sv_h*r*se)/2 + 0.5);
	    if (flip_lr)
		*xp = sv_w - *xp;
	    if (a < LOCEPS) {
		/* as viewpoint approaches N pole, e approaches PI - c */
		ce = -cc;
	    } else if (a > PI - LOCEPS) {
		/* as viewpoint approaches S pole, e approaches c */
		ce = cc;
	    } else {
		/* ok (we've already checked for small d) */
		ce = (cb - cd*ca)/(sd*sa);
	    }
	    *yp = (int)floor ((sv_h - sv_h*r*ce)/2 + 0.5);
	    if (flip_tb)
		*yp = sv_h - *yp;

	    if (d > PI/2)
		return (0);
#undef LOCEPS
	}

	/* maintain angles but reign in huge values */
	if (abs(*xp) > MAXXW || abs(*yp) > MAXXW) {
	    if (abs(*xp) > abs(*yp)) {
		/* set x to MAXXW and scale y to maintain ratio */
		*yp = (int)floor((MAXXW/(double)abs(*xp))*(*yp) + .5);
		*xp = *xp >= 0 ? MAXXW : -MAXXW;
	    } else {
		/* set y to MAXXW and scale x to maintain ratio */
		*xp = (int)floor((MAXXW/(double)abs(*yp))*(*xp) + .5);
		*yp = *yp >= 0 ? MAXXW : -MAXXW;
	    }
	}

	/* in any coord system, return whether on screen */
	return(*xp >= 0 && *xp < sv_w && *yp >= 0 && *yp < sv_h);
}

int
svv_unloc (const SVView &v, int x, int y, double *altdecp, double *azrap)
{
	/* basic bounds check */
	if (x < 0 || x >= sv_w || y < 0 || y >= sv_h)
	    return (0);

	if (v.imon) {
	    const FImage *fip = v.im.fip;
	    double ix, iy;
	    svv_win2im (v, x, y, &ix, &iy);
	    if (xy2RADec ((FImage *)fip, ix, iy, azrap, altdecp) < 0)
		return (0);
	} else if (cyl_proj) {
	    double scale = sv_vfov/sv_h;

	    if (aa_mode != flip_lr)	/* a/a opposite of r/d */
		x = sv_w - x;
	    if (flip_tb)
		y = sv_h - y;

	    *altdecp = sv_altdec  - scale*(y - sv_h/2);
	    *azrap = sv_azra - scale*(x - sv_w/2);
	    if (*altdecp > PI/2) {
		*altdecp = PI - *altdecp;
		*azrap += PI;
	    }
	    if (*altdecp < -PI/2) {
		*altdecp = -PI - *altdecp;
		*azrap += PI;
	    }
	    range (azrap, 2*PI);
	} else {
#define	UNLOCEPS (1e-7)	/* sufficiently close to pole to not know az/ra; rads */
	    double a,sa,ca;	/* angle from viewpoint to pole */
	    double r;		/* distance from center to object, pixels */
	    double d,sd,cd;	/* distance from center to object, rads */
	    double   se,ce;	/* angle between (vwpt,pole) and (vwpt,obj) */
	    double b,sb,cb;	/* angle from object to pole */
	    double c,   cc;	/* difference in polar angles of obj and vwpt */
	    int x0 = sv_w/2, y0 = sv_h/2;	/* screen center */

	    /* undo flipping first in case either sv_[wh] is odd ... */
	    if (flip_lr)
		x = sv_w - x;
	    if (flip_tb)
		y = sv_h - y;

	    /* then check for center -- avoids cases where r == 0 */
	    if (x == x0 && y == y0) {
		*altdecp = sv_altdec;
		*azrap = sv_azra;
		return (1);
	    }

	    a = PI/2 - sv_altdec;
	    sa = sin(a);
	    ca = cos(a);

	    r = sqrt ((double)((x-x0)*(x-x0) + (y-y0)*(y-y0)));
	    d = r*sv_vfov/sv_h;
	    if (fabs(d) >= PI/2)
		return (0);	/* outside sphere */
	    sd = sin(d);
	    cd = cos(d);
	    ce = (y0 - y)/r;
	    se = (x - x0)/r;
	    cb = ca*cd + sa*sd*ce;
	    b = acos(cb);
	    *altdecp = PI/2 - b;

	    /* find c, the polar angle between viewpoint and object */
	    if (a < UNLOCEPS) {
		/* as viewpoint approaches N pole, c approaches PI - e */
		c = acos(-ce);
	    } else if (a > PI - UNLOCEPS) {
		/* as viewpoint approaches S pole, c approaches e */
		c = acos(ce);
	    } else if (b < UNLOCEPS || b > PI - UNLOCEPS) {
		/* as object approaches either pole, c becomes arbitary */
		c = 0.0;
	    } else {
		sb = sin(b);
		cc = (cd - ca*cb)/(sa*sb);
		if (cc < -1.0) cc = -1.0;	/* heh man, it happens */
		if (cc >  1.0) cc =  1.0;	/* yah man, it happens */
		c = acos (cc);		/* 0 .. PI; next step checks if c
					     * should be > PI
					     */
	    }
	    if (se < 0.0) 		/* if e > PI */
		c = PI + (PI - c);	/*     so is c */

	    if (aa_mode)
		*azrap = sv_azra + c;
	    else
		*azrap = sv_azra - c;
	    range (azrap, 2*PI);

#undef UNLOCEPS
	}

	return (1);
}

void
svv_fullwhere (Now *np, double altdec, double azra, int aa, double *altp, double *azp, double *rap,
								double *decp)
{
	double ha;
	double lst;

	now_lst (np, &lst);
	lst = hrrad(lst);

	if (aa) {
	    /* need to make the ra/dec entries */
	    *altp = altdec;
	    *azp = azra;
	    unrefract (pressure, temp, altdec, &altdec);
	    aa_hadec (lat, altdec, azra, &ha, decp);
	    *rap = lst - ha;
	    range (rap, 2*PI);
	    if (epoch != EOD)
		ap_as (np, epoch, rap, decp);
	} else {
	    /* need to make the alt/az entries */
	    double ra, dec;

	    ra = *rap = azra;
	    dec = *decp = altdec;
	    if (epoch != EOD)
		as_ap (np, epoch, &ra, &dec);
	    ha = lst - ra;
	    hadec_aa (lat, ha, dec, altp, azp);
	    refract (pressure, temp, *altp, altp);
	}
}

void
svv_other (Now *np, double altdec, double azra, int aa, double *altdecp, double *azrap)
{
	double tmp;

	if (aa)
	    svv_fullwhere (np, altdec, azra, aa, &tmp, &tmp, azrap, altdecp);
	else
	    svv_fullwhere (np, altdec, azra, aa, altdecp, azrap, &tmp, &tmp);
}

int
svv_ano (const SVView &v, Now *np, double *ap, double *bp, int *xp, int *yp, int w2x, int arg)
{
	double altdec, azra;
	int vis;		/* [patched] 31: was v, now the view */

	if (w2x) {
	    if (arg != aa_mode)
		svv_other (np, *ap, *bp, arg, &altdec, &azra);
	    else {
		altdec = *ap;
		azra = *bp;
	    }
	    vis = svv_loc (v, altdec, azra, xp, yp);
	} else {
	    vis = svv_unloc (v, *xp, *yp, &altdec, &azra);
	    if (arg != aa_mode)
		svv_other (np, altdec, azra, arg, ap, bp);
	    else {
		*ap = altdec;
		*bp = azra;
	    }
	}

	return (vis);
}

int
svv_segisvis (const SVView &v, int x1, int y1, int x2, int y2, int *cx1, int *cy1, int *cx2,
								int *cy2)
{
	int vis;

	if (cyl_proj || sv_dfov < PI) {
	    /* no round edge so just check for rectangle vis.
	     */
	    *cx1 = x1;
	    *cy1 = y1;
	    *cx2 = x2;
	    *cy2 = y2;

	    vis = (x1>=0 || x2>=0) && (x1<sv_w || x2<sv_w)
			&& (y1>=0 || y2>=0) && (y1<sv_h || y2<=sv_h);
	} else {
	    int w = (int)(PI*sv_h/sv_vfov);
	    int x = (sv_w - w)/2;
	    int y = (sv_h - w)/2;

	    vis = lc (x, y, w, x1, y1, x2, y2, cx1, cy1, cx2, cy2) < 0 ? 0 : 1;
	}

	return (vis);
}

int
svv_onscrn (const SVView &v, Now *np, Obj *op)
{
#define	DELEP	3650		/* maximum epoch difference we dare go without
				 * precessing, days
				 */
#define	MARGIN	degrad(1.0)	/* border around fov still considered "in"
				 * in spite of having not precessed.
				 */
	double ra0, dec0;	/* ra/dec of our center of view */
	double r;
	int polecap;

	if (!is_type (op, FIXEDM))
	    return (1);
	if (fabs (mjd - op->f_epoch) > DELEP)
	    return (1);

	if (aa_mode) {
	    /* compute ra/dec of view center; worth caching too */
	    static double last_lat = 9876, last_alt, last_az;
	    static double last_ha, last_dec0;
	    double ha, lst;

	    if(lat == last_lat && sv_altdec == last_alt && sv_azra == last_az) {
		ha = last_ha;
		dec0 = last_dec0;
	    } else {
		aa_hadec (lat, sv_altdec, sv_azra, &ha, &dec0);
		last_lat = lat;
		last_alt = sv_altdec;
		last_az = sv_azra;
		last_ha = ha;
		last_dec0 = dec0;
	    }

	    /* now_lst() already knows how to cache; others are very cheap */
	    now_lst (np, &lst);
	    ra0 = hrrad(lst) - ha;
	    range (&ra0, 2*PI);
	} else {
	    ra0 = sv_azra;
	    dec0 = sv_altdec;
	}

	r = sv_dfov/2 + MARGIN;
	polecap = fabs((double)op->f_dec) > PI/2 - (r + fabs(dec0));

	/* just check a surrounding "rectangular" region. */
	return (fabs(op->f_dec - dec0) < r
		&& (polecap || delra(op->f_RA-ra0)*cos((double)op->f_dec) < r));
}

int
svv_objdiam (const SVView &v, Obj *op, int stmag, int ssmag, int dsmag, int magstp)
{
	int isdeep = is_deepsky(op);
	int faint, d;

	faint = isdeep ? dsmag : (is_ssobj(op) ? ssmag : stmag);
	d = magdiam (faint, magstp, sv_vfov/sv_h, get_mag(op),
					    degrad(op->s_size/3600.0));

	if (isdeep) {
	    if (d < MIND)
		d = MIND;
	}

	return (d);
}

double
svv_x_angle (const SVView &v, Now *np, double ra, double dec, double pa)
{
	double na;		/* angle from 3 o'clock to N */
	double a;		/* ellipse axis: angle CCW from 3 oclk*/
	int x0, y0;		/* location of object */
	int xn, yn;		/* location a little N of object */
	int xe, ye;		/* location a little E of object */
	double step;		/* "a little" */
	Obj o;			/* test object */
	double altdec, azra;	/* test location */
	int eccw;		/* 1 if E shows CCW of N, else 0 */

	/* move by about 50 pixels each way (or 1 degree if new) */
	step = sv_h>0 ? sv_vfov/sv_h*50 : degrad(1);

	/* location of object */
	memset (&o, 0, sizeof(o));
	o.o_type = FIXED;
	o.f_RA = (float)ra;
	o.f_dec = (float)dec;
	o.f_epoch = (float)epoch;
	(void) obj_cir (np, &o);
	altdec = aa_mode ? o.s_alt : o.s_dec;
	azra   = aa_mode ? o.s_az  : o.s_ra;
	(void) svv_loc (v, altdec, azra, &x0, &y0);

	/* location due north */
	o.f_RA = (float)ra;
	o.f_dec = (float)(dec + step);
	if (o.f_dec > PI/2) {
	    o.f_RA += (float)PI;
	    o.f_dec = (float)PI - o.f_dec;
	}
	(void) obj_cir (np, &o);
	altdec = aa_mode ? o.s_alt : o.s_dec;
	azra   = aa_mode ? o.s_az  : o.s_ra;
	(void) svv_loc (v, altdec, azra, &xn, &yn);

	/* location due east */
	o.f_RA = (float)(ra + step/cos(dec));
	o.f_dec = (float)dec;
	(void) obj_cir (np, &o);
	altdec = aa_mode ? o.s_alt : o.s_dec;
	azra   = aa_mode ? o.s_az  : o.s_ra;
	(void) svv_loc (v, altdec, azra, &xe, &ye);

	/* see which way is east from north -- use cross product */
	eccw = (xn-x0)*(y0-ye)-(y0-yn)*(xe-x0) > 0 ? 1 : 0;

	/* find angle ccw from 3-oclock */
	if (xn == x0)
	    na = yn > y0 ? -PI/2 : PI/2;
	else
	    na = atan2 ((double)(y0-yn), (double)(xn-x0));
	a = eccw ? na+pa : na-pa;
	range (&a, 2*PI);

	return (a);
}
