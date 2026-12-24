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
/* earthview.h: the Earth view's geometry, without a GUI.  [patched] 25, requested by Forrest Cowcat:
 * from GUI/xephem/earthmenu3.cpp, moved line for line (data/earthview.cpp) -- the projections
 * (cylindrical, spherical, the weather map's Mollweide) both ways, the sub-object point, where a
 * lat/long has something overhead and back, a satellite's viewing circle, sunlit or not, great
 * circle distance and bearing from the main site, and the rate of change of distance.  The
 * continents (data/earthmap.cpp, from xearth) moved here from the GUI too.
 */
#ifndef EARTHVIEW_H
#define EARTHVIEW_H

#include "astro.h"
#include "map.h"
#include "drawlist.h"

/* data/earthmap.cpp */
extern MRegion ereg[];
extern int nereg;

/* projection style */
typedef enum {
    CYLG,			/* cylindrical graphics */
    CYLI,			/* cylindrical image */
    SPHG,			/* spherical graphics */
    SPHI,			/* spherical image */
    WXMAP			/* special weather map */
} EVProj;

/* the weather map gif (www.ssec.wisc.edu/data/comp/latest_cmoll.gif) */
#define	EV_WXM_W	640		/* overall gif width */
#define	EV_WXM_H	480		/* overall gif height */
#define	EV_WXM_LX	11		/* offset to left edge of map */
#define	EV_WXM_RX	629		/* offset to right edge of map */
#define	EV_WXM_TY	84		/* offset down to top of map */
#define	EV_WXM_BY	396		/* offset down to bottom of map */

/* the view: projection and view center (the GUI's projection, elat, elng, selat, celat) */
struct EVView {
    EVProj proj;
    double elat, elng;		/* view center lat/long: +N +E rads */
    double selat, celat;	/* sin and cos of elat */
};

extern void ev_subobject (Now *np, Obj *op, double *latp, double *longp);
extern double ev_edist_rate (Now *np, Obj *op);
extern void ev_ll2rd (Now *np, double l, double L, double *rap, double *decp);
extern void ev_rd2ll (Now *np, double ra, double dec, double *lp, double *Lp);
extern int ev_coord (const EVView &ev, unsigned d, unsigned wb, unsigned hb, double pl, double pL,
							short *xp, short *yp);
extern int ev_uncoord (const EVView &ev, EVProj proj, unsigned d, unsigned xb, unsigned yb, int x,
							int y, double *ltp, double *lgp);
extern void ev_viewrad (Now *np, double height, double alt, double *radp);
extern int ev_issunlit (Now *np, double l, double L);
extern void ev_mollweide_llxy (double l, double L, short *xp, short *yp);
extern int ev_mollweide_xyll (int x, int y, double *lp, double *Lp);
extern void ev_greatCircle (Now *np, double lt, double lg, double *dp, double *bp);

/* [patched] 27: the map's background strokes as drawing lists, in the original X call order:
 * the sunlit area (graphic projections), the lat/long grid, the continents, the sites, and the
 * viewing circles and crosses the objects use.  The view draws with two pens (GCs) whose line
 * width and colour change as it goes: the hooks say so, the GUI does it. */
enum { EV_GC, EV_OLGC, EV_NGCS };	/* e_gc, e_olgc */
enum { EVH_LINEW,			/* d[0] gc, d[1] line width: XSetLineAttributes */
       EVH_FG,				/* d[0] gc, d[1] pen: XSetForeground */
       /* [patched] 28: the text the GUI draws with its own font and trail ticks */
       EVH_ORBNAME,			/* d[0] x, d[1] y: the object's name at the orbit */
       EVH_TRDRAW };			/* d[0] trail index i, d[1] eclipsed, d[2..5] lx ly x y:
					 * tr_draw() from trail point i-1 to i */
/* pens: the view's colours (same order as the GUI's ecolors[]); a GUI may use larger numbers
 * for its own pens (the objects' colours) */
enum { EV_BORDERC, EV_GRIDC, EV_SITEC, EV_ECLIPSEC, EV_SUNC, EV_HEREC, EV_GREATC, EV_NCOLORS };
#define	EV_WIDE_LW	1		/* wide line width */
#define	EV_NARROW_LW	0		/* narrow line width */
#define	EV_CROSSH	1		/* drawcross code for a cross hair */
#define	EV_PLUSS	2		/* drawcross code for a plus sign */
#define	EV_PLLEN	degrad(3)	/* plussign arm radius, rads */
#define	EV_CHLEN	degrad(1)	/* cross hair leg length, rads */
#define	EV_LNGSTEP	15		/* longitude grid spacing, degrees */
#define	EV_LATSTEP	15		/* latitude grid spacing, degrees */
struct EVPoint { short x, y; };		/* as XPoint */

extern int ev_add_to_polyline (EVProj proj, DrawList &dl, EVPoint xp[], int xpsize, int i, int vis,
						int nxp, int max, int w, int x, int y);
extern int ev_drawcircle (const EVView &ev, DrawList &dl, int pen, unsigned d, unsigned wb,
					unsigned hb, double slat, double slng, double rad);
extern int ev_drawcross (const EVView &ev, DrawList &dl, unsigned d, unsigned wb, unsigned hb,
							double lt, double lg, int style);
extern void ev_drawgrid (const EVView &ev, DrawList &dl, unsigned d, unsigned wb, unsigned hb);
extern void ev_sunlit (const EVView &ev, Now *np, DrawList &dl, unsigned d, unsigned wb, unsigned hb);
extern void ev_msunlit (const EVView &ev, Now *np, DrawList &dl, unsigned d, unsigned wb, unsigned hb);
extern void ev_ssunlit (const EVView &ev, Now *np, DrawList &dl, unsigned d, unsigned wb, unsigned hb);
extern void ev_drawcontinents (const EVView &ev, Now *np, DrawList &dl, unsigned d, unsigned wb,
							unsigned hb);
/* sites: lat/long pairs in the order of the GUI's site list */
extern void ev_drawsites (const EVView &ev, DrawList &dl, const double *latlng, int nsites,
						unsigned d, unsigned wb, unsigned hb);

/* [patched] 28: the objects -- footprints, cross hairs, trails, an earth satellite's orbit, the
 * main site and a solar eclipse. */
#define	EV_TICKLN	2		/* length of tickmarks on trails */
#define	EV_NORBSTEPS	256		/* number of orbit time steps */
#define	EV_SATSZ	5		/* sat marker size, pixels */
struct EVTrailPt {
    double sublat, sublng;	/* sub lat/lng of object at that time */
    int eclipsed;		/* an earth satellite in the earth's shadow */
    short lvis, lx, ly;		/* out: if visible, screen x and y */
};
struct EVOrbitOut {
    short ovis, ox, oy;		/* if orbit visible: screen x and y */
};
extern int ev_drawfootprint (const EVView &ev, Now *np, DrawList &dl, int pen, int d, int wb, int hb,
						double slat, double slng, double el);
extern int ev_drawobject (const EVView &ev, Now *np, DrawList &dl, int pen, int wantfoot, int d,
				int wb, int hb, EVTrailPt &tp, double height);
extern void ev_drawtrail (const EVView &ev, DrawList &dl, int pen, EVTrailPt *tp, int ntrail, int d,
							int wb, int hb);
extern void ev_draworbit (const EVView &ev, Now *np, const Obj *eop, DrawList &dl, int pen,
				int wantlbl, int d, int wb, int hb, EVOrbitOut &out);
extern void ev_mainmenuloc (const EVView &ev, Now *np, DrawList &dl, unsigned d, unsigned wb,
							unsigned hb);
extern void ev_soleclipse (const EVView &ev, Now *np, DrawList &dl, unsigned d, unsigned wb,
							unsigned hb);

#endif /* EARTHVIEW_H */
