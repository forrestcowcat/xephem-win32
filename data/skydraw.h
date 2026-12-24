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
/* skydraw.h: the Sky View's background strokes as drawing lists, without a GUI.
 * [patched] 32, requested by Forrest Cowcat: draw_ecliptic, draw_umbra, draw_equator,
 * draw_galactic, draw_milkyway, draw_cnsbounds, draw_cns, draw_cnsname and the split_* helpers
 * of GUI/xephem/skyviewmenu5.cpp moved here line for line.  Each X call they made is an op of
 * the list, in the same order, on one of the view's GCs; setting a GC's font, colour or line
 * style is a hook the GUI does.  Text is measured with the GUI's fonts through D.extents.
 * [patched] 33: draw_grid (with niceStep, draw_grid_label), the horizon (draw_hznmap, draw_hznac,
 * draw_hznother, draw_hznProfile), draw_compass and draw_eyep too.  The horizon profile and the
 * eyepiece list come from the GUI (D.hzn_*, D.eyep); the grid step text fields are D.grid_h/v.
 */
#ifndef SKYDRAW_H
#define SKYDRAW_H

#include "skyview.h"
#include "drawlist.h"
#include "trts.h"
#include "skyfilter.h"	/* [patched] 39 */

/* Obj.flags or TSky flags values ([patched] 36: from GUI/xephem/skylist.h) */
#define OBJF_ONSCREEN	FUSER0	/* bit set if obj is on screen */
#define OBJF_RLABEL	FUSER1	/* set if right-label is to be on */
#define OBJF_LLABEL	FUSER4	/* set if left-label is to be on */
#define OBJF_PERSLB	(OBJF_RLABEL|OBJF_LLABEL) /* either means persistent */
#define OBJF_NLABEL	FUSER5	/* set if name-label is to be on */
#define OBJF_MLABEL	FUSER6	/* set if magnitude-label is to be on */

/* the GCs (DLOp::color) */
enum { SVG_GC, SVG_STR, SVG_CNS, SVG_GGC /* [patched] 36: greek labels */, SVG_NGCS };

/* hooks (DLOp::hook): d[0] is the GC where there is one */
enum {
    SVH_FONT,		/* XSetFont: d1 = SVF_* */
    SVH_FG,		/* XSetForeground: d1 = SVP_* */
    SVH_LINE,		/* XSetLineAttributes: d1 = width, d2 = SV_SOLID or SV_DASHED */
    SVH_CNSDASH,	/* sv_set_dashed_cnsgc (d0 = dashed) */
    /* [patched] 33 */
    SVH_ROTSTR,		/* XPSRotDrawAlignedString with the grid font, mag 1, BCENTRE:
			 * d1 = angle (degrees), d2 d3 = x y, text */
    SVH_ELLIPSE,	/* XPSDrawEllipse, or XPSFillEllipse when d1: pts = x y a0 w h a1 a2 */
    /* [patched] 36 */
    SVH_GCFG,		/* GC d0 gets the foreground of GC d1 (XGetGCValues, XSetForeground) */
    /* [patched] 39: tobj_display_all's tr_draw() on GC d0 from trail point i-1 to i: d1 = i*8 +
     * eclipsed + 2 (point i's time stamp) + 4 (point 0's time stamp), d2..d5 = x1 y1 x2 y2 */
    SVH_TRDRAW,
};
enum { SVF_PF, SVF_CF, SVF_GF };	/* fonts: object labels, constellation names, greek (36) */
enum { SVP_EQ, SVP_CNSBND, SVP_CNSFIG, SVP_CNSNAM,	/* colours */
    SVP_HZN, SVP_ANNOT, SVP_EYEP, SVP_SKY, SVP_WHITE, SVP_BLACK };	/* [patched] 33 */
enum { SV_SOLID, SV_DASHED };

#define	SV_GAL_W	5	/* half-width of galactic pole X */
#define	SV_ASR		4	/* anti-solar marker radius, pixels */

/* [patched] 35: X's point, arc, segment and rectangle (same members and sizes) */
struct SVXPoint { short x, y; };
struct SVXArc { short x, y; unsigned short width, height; short angle1, angle2; };
struct SVXSegment { short x1, y1, x2, y2; };
struct SVXRect { short x, y; unsigned short width, height; };

/* [patched] 35: sv_draw_obj's cache of symbols waiting to be drawn in one call per kind (the
 * original's statics).  It outlives a drawing: the next call (any view, any window) draws what is
 * waiting when the GC changes, the cache fills or it is told to flush (op NULL).  cache_gc is a
 * GC number (DLOp::color), -1 = none yet.
 */
struct SVObjCache {
    enum { SZ = 75 };
    SVXPoint xpoints[SZ], *xp;
    SVXArc xdrawarcs[SZ], *xda;
    SVXArc xfillarcs[SZ], *xfa;
    SVXArc xstars[SZ], *xst;
    SVXSegment xsegments[SZ], *xs;
    SVXRect xdrawrects[SZ], *xdr;
    SVXRect xfillrects[SZ], *xfr;
    int cache_gc;
    SVObjCache () : xp(xpoints), xda(xdrawarcs), xfa(xfillarcs), xst(xstars), xs(xsegments),
		    xdr(xdrawrects), xfr(xfillrects), cache_gc(-1) {}
    SVObjCache (const SVObjCache &) = delete;
    SVObjCache &operator= (const SVObjCache &) = delete;
};

/* an eyepiece (was EyePiece in GUI/xephem/skyeyep.h, which now names this) */
struct SVEyePiece {
    double altdec, azra;	/* location when created */
    double eyepw, eyeph;	/* width and height, rads */
    double eyepa;		/* rotation from Z if aadef else NCP, rads */
    int aamode;			/* whether defined as Alt/Az or else RA/Dec */
    int round;			/* true if want round, false if square */
    int solid;			/* true if want solid, else just border */
};

/* what XQueryTextExtents / XTextExtents answer */
struct SVExtents {
    int dir, font_ascent, font_descent;
    int lbearing, rbearing, width, ascent, descent;
};

struct SVDraw {
    DrawList *dl;		/* added to */
    /* query: XQueryTextExtents (from the server) as the original, else XTextExtents */
    void (*extents) (void *arg, int font, int query, const char *s, int l, SVExtents &e);
    void *arg;
    int want_conn, want_cona, want_conf;	/* constellation names, abbreviations, figures */
    int gcfont[SVG_NGCS];	/* font last set on each GC (for measuring) */

    /* [patched] 33 */
    int want_aagrid, want_gridlbl, want_autogrid, want_clipping;
    int si_on;			/* si_ison(): an image is shown */
    int ps_drawing;		/* XPSDrawing(): printing */
    int eyep_is_sky;		/* the eyepiece colour is the sky's (eyep_p == sky_p) */
    char grid_h[128], grid_v[128];	/* in: the grid step text fields; out: the steps used */
    int grid_set;		/* out: grid_h/v were set (then the GUI calls gridStepLabel) */
    int (*hzn_n) (void);	/* hznNProfile */
    void (*hzn_profile) (int i, double *altp, double *azp);	/* hznProfile */
    double (*hzn_alt) (double az);	/* hznAlt */
    SVEyePiece *eyep;		/* in: se_getlist's list */
    int neyep;
    SVEyePiece *largeyepr;	/* out: largest eyepiece drawn, for the print label */
    int neyepr;			/* out: number of eyepieces drawn */

    /* [patched] 36 */
    int have_ggc;		/* the greek font (and so SVG_GGC) exists */

    /* [patched] 39 */
    int want_hznmap;		/* the horizon map is in use */
    int (*dateok) (Now *np, Obj *op);	/* the GUI's dateOK: 0 ok, else -1 (it says why) */
};

/* gc is the GC the original drew the lines with (sv_gc) */
extern void svd_ecliptic (const SVView &v, Now *np, SVDraw &D, int gc);
extern void svd_umbra (const SVView &v, Now *np, SVDraw &D, int gc);
extern void svd_equator (const SVView &v, Now *np, SVDraw &D, int gc);
extern void svd_galactic (const SVView &v, Now *np, SVDraw &D, int gc);
extern void svd_milkyway (const SVView &v, Now *np, SVDraw &D, int gc);
extern void svd_cnsbounds (const SVView &v, Now *np, SVDraw &D);
extern void svd_cns (const SVView &v, Now *np, SVDraw &D);
/* [patched] 33; gc as above */
extern void svd_grid (const SVView &v, Now *np, SVDraw &D, int gc);
extern void svd_hznmap (const SVView &v, Now *np, SVDraw &D, int gc);
extern void svd_hznProfile (const SVView &v, Now *np, SVDraw &D, int gc);
extern void svd_compass (const SVView &v, Now *np, SVDraw &D);
extern void svd_eyep (const SVView &v, Now *np, SVDraw &D, int gc);
/* [patched] 35: sv_draw_obj (and its sv_drawBin, sv_drawComet, sv_draw_pl): the symbol of op at
 * [x,y], diameter diam, on GC number gc (op NULL: just flush C).  The planet's phase is drawn at
 * once on SVG_GC (the original's sv_gc) with SVP_SKY. */
/* [patched] 36: draw_label: op's name and/or magnitude (OBJF_* in flags) beside its symbol at
 * [x,y], diameter d, on GC number gc; "Cns BayerN-Flams" names with a greek letter when
 * D.have_ggc */
extern void svd_label (SVDraw &D, int gc, Obj *op, int flags, int x, int y, int d);
/* [patched] 37: draw_allobjs: every db object (and field star) on screen, farthest solar system
 * object first, then labels for the persistent ones and the n brightest per category, each label
 * on the side where it overlaps no earlier one.  What the GUI decides is asked through A. */
enum { SVL_FS, SVL_DS, SVL_ST, SVL_SS, SVL_N };	/* label categories, as the original DrawLbl */
struct SVAllObjs {
    ObjF *fldstars;		/* field stars, scanned when want_fs */
    int nfldstars, want_fs;
    int justdots;		/* symbols are dots only */
    int nwant[SVL_N];		/* label the n brightest of each category (the "brightest" scales) */
    int lblflags[SVL_N];	/* OBJF_NLABEL / OBJF_MLABEL for each category (lbl_l*) */
    void *arg;
    /* sv_dbobjloc: whether op is on screen, where, its diameter */
    int (*objloc) (void *arg, Obj *op, int *xp, int *yp, int *dp);
    /* objGC: the GC number for op at diameter d */
    int (*objgc) (void *arg, Obj *op, int d);
    /* X regions of the labels drawn so far: XCreateRegion, XRectInRegion (0 = RectangleOut),
     * XUnionRectWithRegion (into a new region), XDestroyRegion */
    void *(*rcreate) (void *arg);
    int (*rrectin) (void *arg, void *r, int x, int y, unsigned w, unsigned h);
    void (*runion) (void *arg, const SVXRect *xr, void *src, void *dst);
    void (*rdestroy) (void *arg, void *r);
};
extern void svd_allobjs (SVObjCache &C, const SVView &v, Now *np, SVDraw &D, SVAllObjs &A);
extern void svd_draw_obj (SVObjCache &C, const SVView &v, Now *np, SVDraw &D, int gc, Obj *op,
					int x, int y, int diam, int dotsonly);

/* [patched] 39: sv_hznOpOk, sv_precheck, sv_dbobjloc, sv_trailobjloc, the trail loop of
 * tobj_display_all and the markers sv_drawtm / sv_drawm.  F: the filter's tables and limits. */
#define	SV_MARKR	20	/* pointer marker half-width, pixels */
/* one point of a trail (was GUI skyviewmenu_p.h) */
typedef struct {
    unsigned char flags;/* OBJF_* flags (shared with Obj->o_flags) */
    TrTS trts;		/* mjd of o and whether to draw timestamp */
    Obj o;		/* copy of the object at ts_mjd */
} TSky;
extern int svd_hznOpOk (const SVDraw &D, Obj *op);
extern int svd_precheck (const SVView &v, Now *np, const SVDraw &D, const SVFilter &F, Obj *op);
extern int svd_dbobjloc (const SVView &v, Now *np, const SVDraw &D, const SVFilter &F, Obj *op,
							int *xp, int *yp, int *dp);
extern int svd_trailobjloc (const SVView &v, const SVDraw &D, TSky *tsp, int *xp, int *yp);
extern void svd_trail (const SVView &v, SVDraw &D, int gc, int d, TSky *sky, int nsky,
					const int lblflags[SVL_N], int *anytrails_p);
extern void svd_drawtm (SVDraw &D, int gc, int x, int y);	/* gc: sv_tmgc's number */
extern void svd_drawm (SVDraw &D, int x, int y);		/* on SVG_GC */

#endif /* SKYDRAW_H */
