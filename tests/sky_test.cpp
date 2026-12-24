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
/* sky_test.cpp: the Sky View's geometry without a GUI (data/skyview.h).
 * [patched] 31, requested by Forrest Cowcat.
 * 288 views (alt/az and ra/dec, spherical and cylindrical, three flips, four fields of view,
 * three centers, two window sizes) plus 8 on a FITS image with WCS: the window position of a
 * grid of sky points, the sky position of a grid of window points, both directions of sv_ano,
 * segment clipping, the cheap on-screen check, symbol diameters and position angles on screen.
 * (32) the background strokes of 24 views at two dates (one in a lunar eclipse): ecliptic,
 * umbra, equator, galactic plane, Milky Way, constellation boundaries, figures and names, as
 * drawing lists (every op, GC change and the text measured with made-up font metrics).
 * Compared with tests/sky_test.expected.
 * (39) the filter (type/class tables, mag limits, AutoMag table and pick), the on-screen checks
 * of db objects (sv_precheck, sv_dbobjloc, sv_hznOpOk), trails (the loop of tobj_display_all,
 * sv_trailobjloc) and the two markers.
 * usage: sky_test <share dir> <expected> [--write]     exit 0 = pass
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>
#include <stdarg.h>

#include "xedata.h"
#include "skyview.h"
#include "skydraw.h"
#include "host.h"
#include "expected_win.h"	/* 71 */

/* the GUI's globals */
static int aa_mode, cyl_proj, flip_lr, flip_tb, sv_w, sv_h;
static double sv_altdec, sv_azra, sv_vfov, sv_hfov, sv_dfov;
static int imon;			/* si_ison() */
static FImage fim;
static double fmag, fximoff, fyimoff;
static int nup, elf;
static int stmag_g, ssmag_g, dsmag_g, magstp_g;	/* svf_getmaglimits() */
static Now gnow;

static SVView
V ()
{
	SVView v;
	v.aa_mode = aa_mode; v.cyl_proj = cyl_proj; v.flip_lr = flip_lr; v.flip_tb = flip_tb;
	v.altdec = sv_altdec; v.azra = sv_azra; v.vfov = sv_vfov; v.hfov = sv_hfov;
	v.dfov = sv_dfov; v.w = sv_w; v.h = sv_h; v.imon = imon;
	v.im.fip = imon ? &fim : NULL; v.im.fmag = fmag; v.im.fximoff = fximoff;
	v.im.fyimoff = fyimoff; v.im.nup = nup; v.im.elf = elf;
	return (v);
}

/* what the driver calls, as the GUI spells it */
static int sv_loc (double a, double b, int *xp, int *yp) { return (svv_loc (V(), a, b, xp, yp)); }
static int sv_unloc (int x, int y, double *a, double *b) { return (svv_unloc (V(), x, y, a, b)); }
static int sv_ano (double *a, double *b, int *x, int *y, int w2x, int arg)
	{ return (svv_ano (V(), &gnow, a, b, x, y, w2x, arg)); }
static int segisvis (int x1, int y1, int x2, int y2, int *a, int *b, int *c, int *d)
	{ return (svv_segisvis (V(), x1, y1, x2, y2, a, b, c, d)); }
static int sv_onscrn (Now *np, Obj *op) { return (svv_onscrn (V(), np, op)); }
static int objdiam (Obj *op) { return (svv_objdiam (V(), op, stmag_g, ssmag_g, dsmag_g, magstp_g)); }
static double x_angle (double ra, double dec, double pa) { return (svv_x_angle (V(), &gnow, ra, dec, pa)); }
static void sv_win2im (int wx, int wy, double *ix, double *iy) { svv_win2im (V(), wx, wy, ix, iy); }
static void sv_fullwhere (Now *np, double a, double b, int aa, double *p, double *q, double *r, double *s)
	{ svv_fullwhere (np, a, b, aa, p, q, r, s); }
static void si_im2win (double x, double y, int w, int h, int *a, int *b)
	{ svv_im2win (V().im, x, y, w, h, a, b); }

/* (32) the X types of the GUI's spellings */
typedef void Display;
typedef long Window;
typedef long GC;
static int want_conn, want_cona, want_conf;
static std::string &outs ();

/* made-up font metrics, the same in the oracle's XQueryTextExtents / XTextExtents */
static void
fake_extents (int font, const char *s, int l, SVExtents &e)
{
	int cw = font == SVF_PF ? 6 : 7;
	int n = 0;
	for (int i = 0; i < l; i++)
	    n += (s[i] == 'i' || s[i] == 'l') ? cw - 3 : cw;
	e.dir = 0;
	e.font_ascent = font == SVF_PF ? 10 : 12;
	e.font_descent = 3;
	e.lbearing = 0;
	e.rbearing = n - 1;
	e.width = n;
	e.ascent = font == SVF_PF ? 9 : 11;
	e.descent = (strpbrk (s, "gjpqy") && strpbrk (s, "gjpqy") < s + l) ? 3 : 0;
}

static void
test_extents (void *, int font, int, const char *s, int l, SVExtents &e)
{
	fake_extents (font, s, l, e);
}

static void dump (const DrawList &dl);

/* (33) grid, horizon, compass and eyepiece state, the GUI's globals; set by the driver */
static int want_aagrid, want_gridlbl, want_autogrid, want_clipping, psdraw, compass_si;
static int eyep_is_sky;
static int have_ggc;				/* (36) the greek font exists */
static int want_hznmap;			/* (39) */
static int dateOK (Now *np, Obj *op);
static char hgrid_text[128], vgrid_text[128];	/* the grid step text fields */
static int grid_set;				/* gridStepLabel() was called */
static int hznNProfile (void);
static void hznProfile (int i, double *altp, double *azp);
static double hznAlt (double az);
static SVEyePiece eyeps[5];
static int neyeps;
static SVEyePiece *largeyepr;
static int neyepr;

static void
dinit (SVDraw &D, DrawList &dl)
{
	D.dl = &dl; D.extents = test_extents; D.arg = NULL;
	D.want_conn = want_conn; D.want_cona = want_cona; D.want_conf = want_conf;
	for (int i = 0; i < SVG_NGCS; i++) D.gcfont[i] = -1;
	D.want_aagrid = want_aagrid; D.want_gridlbl = want_gridlbl;
	D.want_autogrid = want_autogrid; D.want_clipping = want_clipping;
	D.si_on = compass_si; D.ps_drawing = psdraw; D.eyep_is_sky = eyep_is_sky;
	snprintf (D.grid_h, sizeof(D.grid_h), "%s", hgrid_text);
	snprintf (D.grid_v, sizeof(D.grid_v), "%s", vgrid_text);
	D.grid_set = 0;
	D.hzn_n = hznNProfile; D.hzn_profile = hznProfile; D.hzn_alt = hznAlt;
	D.eyep = NULL; D.neyep = 0; D.largeyepr = NULL; D.neyepr = 0;
	D.have_ggc = have_ggc;
	D.want_hznmap = want_hznmap; D.dateok = dateOK;	/* (39) */
}

#define	DRAWF(name, call) \
	static void name { \
	    DrawList dl; SVDraw D; dinit (D, dl); \
	    call; dump (dl); }
DRAWF (draw_ecliptic (Now *np, Display *, Window, GC), svd_ecliptic (V(), np, D, SVG_GC))
DRAWF (draw_umbra (Now *np, Display *, Window, GC), svd_umbra (V(), np, D, SVG_GC))
DRAWF (draw_equator (Now *np, Display *, Window, GC), svd_equator (V(), np, D, SVG_GC))
DRAWF (draw_galactic (Now *np, Display *, Window, GC), svd_galactic (V(), np, D, SVG_GC))
DRAWF (draw_milkyway (Now *np, Display *, Window, GC), svd_milkyway (V(), np, D, SVG_GC))
DRAWF (draw_cnsbounds (Now *np, Display *, Window), svd_cnsbounds (V(), np, D))
DRAWF (draw_cns (Now *np, Display *, Window), svd_cns (V(), np, D))
DRAWF (draw_hznmap (Now *np, Display *, Window, GC), svd_hznmap (V(), np, D, SVG_GC))
DRAWF (draw_compass (Display *, Window), svd_compass (V(), &gnow, D))

static void
draw_grid (Display *, Window, GC)
{
	DrawList dl; SVDraw D; dinit (D, dl);
	svd_grid (V(), &gnow, D, SVG_GC);
	if (D.grid_set) {
	    strcpy (vgrid_text, D.grid_v);
	    strcpy (hgrid_text, D.grid_h);
	    grid_set = 1;
	}
	dump (dl);
}

static void
draw_eyep (Display *, Window, GC)
{
	DrawList dl; SVDraw D; dinit (D, dl);
	D.eyep = eyeps; D.neyep = neyeps;
	svd_eyep (V(), &gnow, D, SVG_GC);
	if (D.neyep) {
	    largeyepr = D.largeyepr;
	    neyepr = D.neyepr;
	}
	dump (dl);
}

static void sv_other (double a, double b, int aa, double *p, double *q) { svv_other (&gnow, a, b, aa, p, q); }

/* (37) X regions as a list of rectangles: XRectInRegion is 0 (RectangleOut) when the rectangle
 * meets none of them, else 1; empty rectangles are not added (as X) */
struct FR { std::vector<int> r; };
typedef FR *Region;
static Region XCreateRegion () { return (new FR); }
static void XDestroyRegion (Region r) { delete r; }
static int
XRectInRegion (Region rg, int x, int y, unsigned w, unsigned h)
{
	for (size_t i = 0; i < rg->r.size(); i += 4)
	    if (rg->r[i] < x + (int)w && rg->r[i] + rg->r[i+2] > x && rg->r[i+1] < y + (int)h
						&& rg->r[i+1] + rg->r[i+3] > y)
		return (1);
	return (0);
}
template <class R> static void
XUnionRectWithRegion (R *xr, Region src, Region dst)
{
	dst->r = src->r;
	if (xr->width && xr->height) {
	    dst->r.push_back (xr->x);
	    dst->r.push_back (xr->y);
	    dst->r.push_back (xr->width);
	    dst->r.push_back (xr->height);
	}
}

/* (37) the Sky View's object and label settings (set by the driver) */
static ObjF *fldstars;
static int nfldstars, want_fs, justdots;
static int lbl_bst_w, lbl_bds_w, lbl_bfs_w, lbl_bss_w;	/* the "brightest" scales */
static int lbl_lst, lbl_lds, lbl_lfs, lbl_lss;
static int sv_dbobjloc (Obj *op, int *xp, int *yp, int *dp);
static void objGC (Obj *op, int d, GC *gcp);
static int t_loc (void *, Obj *op, int *xp, int *yp, int *dp) { return (sv_dbobjloc (op, xp, yp, dp)); }
static int t_gc (void *, Obj *op, int d) { GC g; objGC (op, d, &g); return ((int)g); }
static void *t_rcreate (void *) { return (XCreateRegion()); }
static int t_rin (void *, void *r, int x, int y, unsigned w, unsigned h) { return (XRectInRegion ((Region)r, x, y, w, h)); }
static void t_runion (void *, const SVXRect *xr, void *s, void *d) { XUnionRectWithRegion (xr, (Region)s, (Region)d); }
static void t_rdestroy (void *, void *r) { XDestroyRegion ((Region)r); }

/* (36) labels */
static void
draw_label (Window, GC gc, Obj *op, int flags, int x, int y, int d)
{
	DrawList dl; SVDraw D; dinit (D, dl);
	svd_label (D, (int)gc, op, flags, x, y, d);
	dump (dl);
}

static SVObjCache objcache;	/* (35) */

/* (39) the filter's tables (mags are stmag_g ...), horizon map, trails */
static char type_table[NOBJTYPES], fclass_table[NCLASSES];
static int anytrails;
static int dateOK (Now *np, Obj *op) { return (dateRangeOK (np, op) == 0 ? 0 : -1); }
static SVFilter
FG ()
{
	SVFilter F;
	memcpy (F.type_table, type_table, sizeof(type_table));
	memcpy (F.fclass_table, fclass_table, sizeof(fclass_table));
	F.stmag = stmag_g; F.ssmag = ssmag_g; F.dsmag = dsmag_g; F.magstp = magstp_g;
	return (F);
}
static int svf_filter_ok (Obj *op) { return (svf_filter_ok_d (FG(), op)); }
static int
sv_precheck (Obj *op)
{
	DrawList dl; SVDraw D; dinit (D, dl);
	return (svd_precheck (V(), &gnow, D, FG(), op));
}
static int
real_dbobjloc (Obj *op, int *xp, int *yp, int *dp)	/* the GUI's sv_dbobjloc */
{
	DrawList dl; SVDraw D; dinit (D, dl);
	return (svd_dbobjloc (V(), &gnow, D, FG(), op, xp, yp, dp));
}
typedef SVAutoMag AutoMag;
static int automag_init (const char *res, AutoMag **ampp) { return (svf_initautomag_d (res, ampp)); }
static void svf_setmaglimits (int st, int ss, int ds, int s);
static void
automag_pick (AutoMag *amp, int namp, double fov)	/* svf_automag with this table */
{
	int i = svf_automag_pick (amp, namp, fov);
	svf_setmaglimits (amp[i].st, amp[i].ss, amp[i].ds, amp[i].s);
}
static TSky *cur_sky;		/* the trail being dumped */
static void
trail_loop (GC gc, int d, TSky *sky, int nsky)	/* tobj_display_all's loop for one trail */
{
	DrawList dl; SVDraw D; dinit (D, dl);
	int lf[SVL_N];
	lf[SVL_FS] = lbl_lfs; lf[SVL_DS] = lbl_lds; lf[SVL_ST] = lbl_lst; lf[SVL_SS] = lbl_lss;
	svd_trail (V(), D, (int)gc, d, sky, nsky, lf, &anytrails);
	cur_sky = sky;
	dump (dl);
}
static void
sv_drawtm (Display *, Window, int x, int y)
{
	DrawList dl; SVDraw D; dinit (D, dl);
	svd_drawtm (D, 9, x, y);	/* sv_tmgc */
	dump (dl);
}
static void
sv_drawm (Display *, Window, int x, int y)
{
	DrawList dl; SVDraw D; dinit (D, dl);
	svd_drawm (D, x, y);
	dump (dl);
}

/* (37) all objects */
static void
draw_allobjs (Display *, Window)
{
	DrawList dl; SVDraw D; dinit (D, dl);
	SVAllObjs A;
	A.fldstars = fldstars; A.nfldstars = nfldstars; A.want_fs = want_fs; A.justdots = justdots;
	A.nwant[SVL_ST] = lbl_bst_w; A.nwant[SVL_DS] = lbl_bds_w;
	A.nwant[SVL_FS] = lbl_bfs_w; A.nwant[SVL_SS] = lbl_bss_w;
	A.lblflags[SVL_ST] = lbl_lst; A.lblflags[SVL_DS] = lbl_lds;
	A.lblflags[SVL_FS] = lbl_lfs; A.lblflags[SVL_SS] = lbl_lss;
	A.arg = NULL; A.objloc = t_loc; A.objgc = t_gc;
	A.rcreate = t_rcreate; A.rrectin = t_rin; A.runion = t_runion; A.rdestroy = t_rdestroy;
	svd_allobjs (objcache, V(), &gnow, D, A);
	dump (dl);
}

/* (35) the object symbols; GCs are numbers here, (GC)0 is "just flush" */
static void
sv_draw_obj (Display *, Window, GC gc, Obj *op, int x, int y, int diam, int dotsonly)
{
	DrawList dl; SVDraw D; dinit (D, dl);
	svd_draw_obj (objcache, V(), &gnow, D, gc ? (int)gc : -1, op, x, y, diam, dotsonly);
	dump (dl);
}

static void
dump (const DrawList &dl)
{
	std::string &o = outs();
	char b[256];

	for (const DLOp &op : dl.ops) {
	    switch (op.kind) {
	    case DL_HOOK:
		if (op.hook == SVH_ROTSTR) {	/* (33) */
		    snprintf (b, sizeof(b), "  rotstr %d %.6f %d %d [%s]\n", (int)op.d[0], op.d[1],
					(int)op.d[2], (int)op.d[3], op.text.c_str());
		    o += b;
		    break;
		}
		if (op.hook == SVH_TRDRAW) {	/* (39) */
		    int i = (int)op.d[1] / 8, f = (int)op.d[1] % 8;
		    snprintf (b, sizeof(b), "  trdraw %d %d %.1f %.1f %d %d %d %d\n", (int)op.d[0],
			f & 1, (f & 2) ? cur_sky[i].trts.t : -1.0, (f & 4) ? cur_sky[0].trts.t : -1.0,
			(int)op.d[2], (int)op.d[3], (int)op.d[4], (int)op.d[5]);
		    o += b;
		    break;
		}
		if (op.hook == SVH_ELLIPSE) {
		    const std::vector<int> &e = op.pts;
		    snprintf (b, sizeof(b), "  ellipse %d %d %d %d %d %d %d %d %d\n", (int)op.d[0],
				(int)op.d[1], e[0], e[1], e[2], e[3], e[4], e[5], e[6]);
		    o += b;
		    break;
		}
		snprintf (b, sizeof(b), "  hook %d %d %d %d\n", op.hook, (int)op.d[0], (int)op.d[1],
								(int)op.d[2]);
		o += b;
		break;
	    case DL_LINE:
		snprintf (b, sizeof(b), "  line %d %d %d %d %d\n", op.color, op.x, op.y, op.w, op.h);
		o += b;
		break;
	    case DL_ARC:
		snprintf (b, sizeof(b), "  arc %d %d %d %d %d %d %d\n", op.color, op.x, op.y, op.w,
								op.h, op.a1, op.a2);
		o += b;
		break;
	    case DL_STRING:
		snprintf (b, sizeof(b), "  string %d %d %d [%s]\n", op.color, op.x, op.y,
								op.text.c_str());
		o += b;
		break;
	    case DL_STAR:	/* (35) */
		snprintf (b, sizeof(b), "  star %d %d %d %d\n", op.color, op.x, op.y, op.w);
		o += b;
		break;
	    case DL_FILLARC:
		snprintf (b, sizeof(b), "  fillarc %d %d %d %d %d %d %d\n", op.color, op.x, op.y,
							op.w, op.h, op.a1, op.a2);
		o += b;
		break;
	    case DL_FILLPOLY:	/* (33) */
		snprintf (b, sizeof(b), "  fillpoly %d %d %d n %d:", op.color, op.a1, op.mode,
								(int)op.pts.size());
		o += b;
		for (int v : op.pts) {
		    snprintf (b, sizeof(b), " %d", (short)v);
		    o += b;
		}
		o += "\n";
		break;
	    default:
		snprintf (b, sizeof(b), "  %s %d %d n %d:", op.kind == DL_POINTS ? "points" :
			op.kind == DL_LINES ? "lines" : op.kind == DL_SEGMENTS ? "segments" :
			op.kind == DL_ARCS ? "arcs" : op.kind == DL_FILLARCS ? "fillarcs" :
			op.kind == DL_RECTS ? "rects" : op.kind == DL_FILLRECTS ? "fillrects" : "?",
			op.color, op.mode, (int)op.pts.size());
		o += b;
		for (int v : op.pts) {
		    snprintf (b, sizeof(b), " %d", (short)v);
		    o += b;
		}
		o += "\n";
		break;
	    }
	    if (!op.ps && op.kind != DL_HOOK)
		o += "  (not ps)\n";
	}
}

/* ---- shared driver (tests/sky_test.cpp and the one-off oracle) ---- */

static std::string out;

static void
say (const char *fmt, ...)
{
	char b[4096];
	va_list ap;
	va_start (ap, fmt);
	vsnprintf (b, sizeof(b), fmt, ap);
	va_end (ap);
	out += b;
}

static void
one_view ()
{
	static const double alts[] = {-89, -45, -10, 0, 10, 30, 60, 85, 89.9, 90};
	static const double azs[] = {0, 10, 90, 170, 180, 250, 359.9};
	int x, y;
	double a, b;

	say ("view aa %d cyl %d flip %d %d fov %.4f center %.4f %.4f size %dx%d im %d\n", aa_mode,
		cyl_proj, flip_lr, flip_tb, raddeg(sv_vfov), raddeg(sv_altdec), raddeg(sv_azra),
		sv_w, sv_h, imon);

	/* sky to window: the grid, then points near the center */
	for (double ad : alts) {
	    say (" loc %g:", ad);
	    for (double az : azs) {
		int r = sv_loc (degrad(ad), degrad(az), &x, &y);
		say (" %d,%d,%d", r, x, y);
	    }
	    say ("\n");
	}
	say (" near:");
	for (int k = -3; k <= 3; k++) {
	    double d = k * sv_vfov / 5;
	    int r = sv_loc (sv_altdec + d/3, sv_azra + d, &x, &y);
	    say (" %d,%d,%d", r, x, y);
	}
	say ("\n");

	/* window to sky */
	int xs[] = {-1, 0, sv_w/4, sv_w/2, sv_w/2 + 1, 3*sv_w/4, sv_w - 1, sv_w};
	int ys[] = {-1, 0, sv_h/3, sv_h/2, sv_h - 1, sv_h};
	for (int yy : ys) {
	    say (" unloc %d:", yy);
	    for (int xx : xs) {
		int r = sv_unloc (xx, yy, &a, &b);
		if (r)
		    say (" 1,%.7f,%.7f", a, b);
		else
		    say (" 0");
	    }
	    say ("\n");
	}

	/* sv_ano both ways, both systems */
	for (int arg = 0; arg < 2; arg++) {
	    say (" ano %d:", arg);
	    for (int k = 0; k < 4; k++) {
		x = sv_w * (k + 1) / 5;
		y = sv_h * (4 - k) / 5;
		int r = sv_ano (&a, &b, &x, &y, 0, arg);
		say (" %d", r);		/* a, b are not set when not r */
		if (r) {
		    say (",%.7f,%.7f", a, b);
		    int r2 = sv_ano (&a, &b, &x, &y, 1, arg);
		    say (">%d,%d,%d", r2, x, y);
		}
	    }
	    say ("\n");
	}

	/* segments */
	static const int segs[][4] = {
	    {-50, -50, 50, 50}, {10, 10, 20, 20}, {-100, 200, 2000, 200}, {-5000, -5000, -10, -10},
	    {300, -1000, 300, 3000}, {0, 0, 0, 0}, {-16000, 5, 16000, 7}, {599, 399, 600, 400},
	};
	say (" seg:");
	for (const int *s : segs) {
	    int c1, c2, c3, c4;
	    int r = segisvis (s[0], s[1], s[2], s[3], &c1, &c2, &c3, &c4);
	    say (" %d", r);
	    if (r)
		say (",%d,%d,%d,%d", c1, c2, c3, c4);
	}
	say ("\n");

	/* cheap on-screen check of fixed objects around the sky */
	say (" onscrn:");
	for (int k = 0; k < 24; k++) {
	    Obj o;
	    memset (&o, 0, sizeof(o));
	    o.o_type = FIXED;
	    o.f_RA = (float)degrad (k * 15 + 3);
	    o.f_dec = (float)degrad (-80 + (k * 37) % 165);
	    o.f_epoch = (float)(k % 3 ? J2000 : gnow.n_mjd - 5000);
	    say (" %d", sv_onscrn (&gnow, &o));
	}
	say ("\n");

	/* diameters: stars, a planet-like and deep sky objects of several sizes */
	say (" diam:");
	for (int k = 0; k < 10; k++) {
	    Obj o;
	    memset (&o, 0, sizeof(o));
	    o.o_type = k < 4 ? FIXED : k < 6 ? PLANET : FIXED;
	    if (k >= 6)
		o.f_class = 'G';
	    else if (k < 4)
		o.f_class = 'S';
	    set_smag (&o, -1.5 + k * 1.7);
	    o.s_size = (float)(k * k * 30.0);
	    say (" %d", objdiam (&o));
	}
	say ("\n");

	/* position angles on screen */
	say (" xang:");
	for (int k = 0; k < 6; k++)
	    say (" %.6f", x_angle (degrad (k * 50 + 10), degrad (-60 + k * 27), degrad (k * 30)));
	say ("\n");
}

static void
views ()
{
	static const double fovs[] = {0.5, 20, 100, 179};
	static const double centers[][2] = {{-30, 100}, {45, 3}, {90, 200}};
	static const int flips[][2] = {{0, 0}, {1, 0}, {0, 1}};

	for (aa_mode = 0; aa_mode < 2; aa_mode++)
	for (cyl_proj = 0; cyl_proj < 2; cyl_proj++)
	for (const int *f : flips)
	for (double fov : fovs)
	for (int c = 0; c < 3; c++)
	for (int sz = 0; sz < 2; sz++) {
	    flip_lr = f[0];
	    flip_tb = f[1];
	    sv_w = sz ? 401 : 600;
	    sv_h = sz ? 399 : 400;
	    sv_vfov = degrad (fov);
	    sv_hfov = sv_vfov*sv_w/sv_h;
	    sv_dfov = sqrt(sv_vfov*sv_vfov + sv_hfov*sv_hfov);
	    sv_altdec = degrad (centers[c][0]);
	    sv_azra = degrad (centers[c][1]);
	    imon = 0;
	    one_view ();
	}
}

/* a 512x512 image with a TAN WCS centered at ra 83.8, dec -5.4, 1.5"/pixel */
static void
image_views ()
{
	initFImage (&fim);
	fim.bitpix = 16; fim.sw = 512; fim.sh = 512;
	setRealFITS (&fim, "CRVAL1", 83.8, 10, NULL);
	setRealFITS (&fim, "CRVAL2", -5.4, 10, NULL);
	setRealFITS (&fim, "CRPIX1", 256.5, 10, NULL);
	setRealFITS (&fim, "CRPIX2", 256.5, 10, NULL);
	setRealFITS (&fim, "CDELT1", -1.5/3600, 10, NULL);
	setRealFITS (&fim, "CDELT2", 1.5/3600, 10, NULL);
	setRealFITS (&fim, "CROTA2", 12.0, 10, NULL);
	setStringFITS (&fim, "CTYPE1", "RA---TAN", NULL);
	setStringFITS (&fim, "CTYPE2", "DEC--TAN", NULL);

	for (int k = 0; k < 8; k++) {
	    aa_mode = 0;
	    cyl_proj = k & 1;
	    flip_lr = (k >> 1) & 1;
	    flip_tb = (k >> 2) & 1;
	    sv_w = 600; sv_h = 400;
	    sv_vfov = degrad (512*1.5/3600);
	    sv_hfov = sv_vfov*sv_w/sv_h;
	    sv_dfov = sqrt(sv_vfov*sv_vfov + sv_hfov*sv_hfov);
	    sv_altdec = degrad (-5.4);
	    sv_azra = degrad (83.8);
	    imon = 1;
	    fmag = 0.78125 * (1 + k % 3);
	    fximoff = -40.5 + 30*k;
	    fyimoff = 10.25 - 7*k;
	    nup = k & 1;
	    elf = (k >> 1) & 1;
	    one_view ();
	    say (" win2im:");
	    for (int j = 0; j < 5; j++) {
		double ix, iy;
		sv_win2im (j * 150 - 1, j * 99 + 1, &ix, &iy);
		say (" %.6f,%.6f", ix, iy);
	    }
	    say ("\n im2win:");
	    for (int j = 0; j < 5; j++) {
		int wx, wy;
		si_im2win (j * 127.3, 511 - j * 99.9, sv_w, sv_h, &wx, &wy);
		say (" %d,%d", wx, wy);
	    }
	    say ("\n");
	}
	imon = 0;
}

static void
wheres ()
{
	double p, q, r, s;
	say ("fullwhere\n");
	for (int aa = 0; aa < 2; aa++)
	for (int e = 0; e < 2; e++) {
	    gnow.n_epoch = e ? J2000 : EOD;
	    for (int k = 0; k < 8; k++) {
		sv_fullwhere (&gnow, degrad (-70 + k * 22), degrad (k * 47), aa, &p, &q, &r, &s);
		say (" %d %d %d: %.9f %.9f %.9f %.9f\n", aa, e, k, p, q, r, s);
	    }
	}
	gnow.n_epoch = EOD;
}

/* (32) the background strokes of some views; the second date is in the lunar eclipse of
 * 2025-03-14, with views centered on the Moon
 */
static const char *share_dir;	/* constellation figure files are in its auxil/ */

/* (33) a made-up horizon profile: 72 points, 5 degrees apart */
static int hznNProfile (void) { return (72); }
static void
hznProfile (int i, double *altp, double *azp)
{
	*azp = degrad (5*i);
	*altp = degrad (4 + 3*sin(3*degrad(5*i)) + (i%7 == 3 ? 6 : 0));
}
static double
hznAlt (double az)
{
	double a0, z0, a1, z1;
	range (&az, 2*PI);
	int i = (int)floor(raddeg(az)/5);
	hznProfile (i, &a0, &z0);
	hznProfile ((i+1)%72, &a1, &z1);
	return (a0 + (a1-a0)*(az - z0)/degrad(5));
}

/* (35) every symbol sv_draw_obj knows, at several sizes, dots only or not, on three GCs, with
 * flushes; then enough dots on one GC to fill the cache */
static void
objs35 ()
{
	static const char classes[] = "GHACUOPRYSDMVFKNQLJTX";
	static const int diams[] = {1, 3, 4, 5, 8, 13, 24, 40};
	static const double phases[] = {100, 99, 75, 50, 30, 10, 1};
	Display *dsp = NULL;
	Window win = 0;
	char buf[256], why[256];
	Obj o;
	int k = 0;

	eyep_is_sky = 0;
	for (int dots = 0; dots < 2; dots++)
	for (int di = 0; di < (int)(sizeof(diams)/sizeof(diams[0])); di++) {
	    int d = diams[di];
	    say (" objs dots %d diam %d\n", dots, d);
	    for (const char *cp = classes; *cp; cp++) {
		memset (&o, 0, sizeof(o));
		o.o_type = FIXED;
		o.f_class = *cp;
		o.s_ra = (float)(sv_azra + 0.01*k);
		o.s_dec = (float)(sv_altdec - 0.005*k);
		o.f_pa = (byte)(k*37 % 256);
		o.f_ratio = (byte)(k*53 % 256);
		sv_draw_obj (dsp, win, (GC)(5 + k%3), &o, 100 + 17*(k%30), 50 + 11*(k%31), d, dots);
		k++;
	    }
	    for (double ph : phases) {
		memset (&o, 0, sizeof(o));
		o.o_type = PLANET;
		o.s_phase = (float)ph;
		sv_draw_obj (dsp, win, (GC)(5 + k%3), &o, 300 - 7*(k%20), 200 + 5*(k%20), d, dots);
		k++;
	    }
	    static const char *edb[] = {
		"C/2099 Z1,h,1/1.5/2026,30,40,50,1.01,0.5,2000,6,4",
		"P/2099 Y,p,1/1.5/2026,30,40,0.5,50,2000,6,4",
		"C/2098 X,e,10,20,30,3,0.2,0.5,30,1/1/2026,2000,g 6,4",
		"Ceres,e,10.6,80.3,73.6,2.77,0.214,0.0758,60,1/1/2026,2000,H3.3,0.12",
		"ISS,E,12/19/2026,51.6,100,0.0005,200,100,15.5,0,30000,0",
		"Test Bin,B|d|G2|K1,14:39:36.5,-60:50:02,0.0|1.3,2000,17.57|79.91|204.85|0.5179|1955.6|231.65|79.91",
		"Test Bin2,B|d|G2|K1,10:00:00,10:00:00,3.0|5.0,2000,1.0|10|20|0.1|2000|30|10",
	    };
	    for (const char *e : edb) {
		snprintf (buf, sizeof(buf), "%s", e);
		if (db_crack_line (buf, &o, NULL, 0, why) < 0) {
		    say ("  edb: %s\n", why);
		    continue;
		}
		o.s_ra = (float)sv_azra;
		o.s_dec = (float)sv_altdec;
		if (o.o_type == BINARYSTAR && e[9] == '2')
		    o.b_nbp = 1;
		sv_draw_obj (dsp, win, (GC)(5 + k%3), &o, 250 + 9*(k%20), 150 + 3*(k%20), d, dots);
		k++;
	    }
	    sv_draw_obj (dsp, win, (GC)0, NULL, 0, 0, 0, 0);	/* flush */
	}
	say (" objs many dots\n");
	memset (&o, 0, sizeof(o));
	o.o_type = FIXED;
	o.f_class = 'S';
	for (int i = 0; i < 160; i++)
	    sv_draw_obj (dsp, win, (GC)5, &o, i, 2*i, i%3 ? 1 : 3, 0);
	o.f_class = 'O';
	sv_draw_obj (dsp, win, (GC)5, &o, 300, 300, 120, 0);	/* the points cache fills inside */
	sv_draw_obj (dsp, win, (GC)0, NULL, 0, 0, 0, 0);
}

/* (37) a stand-in for sv_dbobjloc (the real one also asks the filter and horizon settings) and
 * objGC */
static int
sv_dbobjloc (Obj *op, int *xp, int *yp, int *dp)
{
	if (op->o_type == UNDEFOBJ)
	    return (0);
	db_update (op);
	if (!(op->o_flags & OBJF_PERSLB) && get_mag(op) > (is_deepsky(op) ? 10 : 5.5))
	    return (0);
	*dp = objdiam (op);
	return (sv_loc (aa_mode ? op->s_alt : op->s_dec, aa_mode ? op->s_az : op->s_ra, xp, yp));
}

static void
objGC (Obj *op, int d, GC *gcp)
{
	*gcp = d <= 1 ? 5 : 6 + (op->o_type + (op->o_type == FIXED ? op->f_class : 0)) % 3;
}

/* (37) Messier.edb and SKY2k65.edb, persistent labels on M 42 and Mars, 30 made-up field stars
 * around the center; labels as the original defaults and some others */
static void
allobjs37 (int date, int c)
{
	static int loaded;
	static ObjF fs[30];
	Display *dsp = NULL;
	Window win = 0;
	char fn[1024];

	if (!loaded) {
	    for (const char *cat : {"Messier.edb", "SKY2k65.edb"}) {
		snprintf (fn, sizeof(fn), "%s/catalogs/%s", share_dir, cat);
		db_read (fn);
	    }
	    loaded = 1;
	}
	DBScan dbs;
	Obj *op;
	for (db_scaninit (&dbs, ALLM, NULL, 0); (op = db_scan (&dbs)) != NULL; )
	    if (!strcmp (op->o_name, "M42") || !strcmp (op->o_name, "Mars"))
		op->o_flags |= date ? OBJF_LLABEL : OBJF_RLABEL;
	for (int i = 0; i < 30; i++) {
	    Obj *o = (Obj *)&fs[i];
	    memset (o, 0, sizeof(fs[i]));
	    o->o_type = FIXED;
	    o->f_class = 'S';
	    o->o_flags = FLDSTAR;
	    snprintf (o->o_name, sizeof(o->o_name), "GSC %d", 1000 + i);
	    o->f_RA = (float)(sv_azra + degrad(0.3)*((i%6) - 2.5));
	    o->f_dec = (float)(sv_altdec + degrad(0.3)*((i/6) - 2));
	    o->f_epoch = (float)J2000;
	    set_fmag (o, 4 + 0.05*i);
	}
	fldstars = fs;
	nfldstars = 30;
	want_fs = c != 1;
	justdots = c == 2;
	lbl_bst_w = 10; lbl_bds_w = 5; lbl_bfs_w = 3; lbl_bss_w = 20;
	lbl_lst = c == 1 ? OBJF_MLABEL : OBJF_NLABEL;
	lbl_lds = OBJF_NLABEL|(date ? OBJF_MLABEL : 0);
	lbl_lfs = c == 2 ? 0 : OBJF_NLABEL;
	lbl_lss = OBJF_NLABEL;
	say (" allobjs fs %d dots %d\n", want_fs, justdots);
	draw_allobjs (dsp, win);
	int n = 0;
	for (db_scaninit (&dbs, ALLM, NULL, 0); (op = db_scan (&dbs)) != NULL; )
	    n += !!(op->o_flags & OBJF_ONSCREEN);
	say (" onscreen %d\n", n);
}

/* (36) labels: plain and greek names (with and without the superscript and Flamsteed number),
 * magnitudes, left / right / persistent, an eclipsed satellite; with and without the greek font */
static void
labels36 ()
{
	static const char *names[] = {"Sirius", "Ori Alpha", "UMa Beta", "Cyg Omicron2-31", "Sco Mu1",
	    "And Pi", "Lyr Epsilon1-4", "Cas Gamma-27", "Ori Alphax", "Abc Delta", "Ori  Beta",
	    "Psc Omega", "Tau Upsilon9", "M 31", "X", "", "Cnc Iota1", "Ori Pi3-1", "UMi Phi",
	    "Vir Chi", "Hya Psi", "Leo Zeta", "Ari Eta", "Gem Theta", "Aql Kappa", "Aqr Lambda",
	    "Peg Nu", "Lib Xi", "Sgr Rho", "Ori Sigma", "Ori Tau"};
	static const int flags[] = {0, OBJF_NLABEL, OBJF_MLABEL, OBJF_NLABEL|OBJF_MLABEL,
	    OBJF_NLABEL|OBJF_LLABEL, OBJF_MLABEL|OBJF_LLABEL, OBJF_RLABEL, OBJF_LLABEL, OBJF_PERSLB,
	    OBJF_NLABEL|OBJF_MLABEL|OBJF_LLABEL, OBJF_MLABEL|OBJF_RLABEL};
	Obj o;
	int k = 0;

	for (have_ggc = 0; have_ggc < 2; have_ggc++) {
	    say (" labels ggc %d\n", have_ggc);
	    for (const char *n : names)
	    for (int f : flags) {
		memset (&o, 0, sizeof(o));
		o.o_type = FIXED;
		o.f_class = 'S';
		snprintf (o.o_name, sizeof(o.o_name), "%s", n);
		set_fmag (&o, -1.5 + 0.37*k);
		draw_label (0, (GC)(5 + k%3), &o, f, 40 + 13*(k%40), 30 + 7*(k%50), k%9);
		k++;
	    }
	    memset (&o, 0, sizeof(o));
	    o.o_type = EARTHSAT;
	    strcpy (o.o_name, "ISS");
	    o.s_eclipsed = 1;
	    set_smag (&o, 2.5);
	    for (int f : flags)
		draw_label (0, (GC)6, &o, f, 200, 100, 4);
	    o.s_eclipsed = 0;
	    draw_label (0, (GC)6, &o, OBJF_NLABEL|OBJF_MLABEL, 200, 100, 4);
	}
	have_ggc = 0;
}

/* (33) grid, horizon, compass, eyepieces for the current view */
static void
draws33 (int date, int c, double fov)
{
	Display *dsp = NULL;
	Window win = 0;
	GC gc = 0;

	want_aagrid = aa_mode ^ (c == 1);
	want_gridlbl = c != 2 || date;
	want_autogrid = c != 0;
	snprintf (hgrid_text, sizeof(hgrid_text), "%s", fov < 50 ? (date ? "6:00:00" : "0:30:00") : "3:00:00");
	snprintf (vgrid_text, sizeof(vgrid_text), "%s", fov < 50 ? "1:00:00" : "20:00:00");
	grid_set = 0;
	say (" grid aa %d lbl %d auto %d\n", want_aagrid, want_gridlbl, want_autogrid);
	draw_grid (dsp, win, gc);
	say (" gridstep %d [%s] [%s]\n", grid_set, vgrid_text, hgrid_text);

	want_clipping = c != 2;
	psdraw = c == 1;
	say (" hznmap clip %d ps %d\n", want_clipping, psdraw);
	draw_hznmap (&gnow, dsp, win, gc);

	compass_si = c == 1;
	say (" compass si %d\n", compass_si);
	draw_compass (dsp, win);

	double oa, ob;
	sv_other (sv_altdec, sv_azra, aa_mode, &oa, &ob);
	double f = sv_vfov;
	SVEyePiece e[5] = {
	    {sv_altdec, sv_azra, f/4, f/4, 0.3, aa_mode, 1, 1},
	    {oa, ob, f/3, f/5, 0.7, !aa_mode, 1, 0},
	    {sv_altdec+f/10, sv_azra, f/6, f/8, 1.0, aa_mode, 0, 1},
	    {sv_altdec, sv_azra, 1e-6, 1e-6, 0.0, aa_mode, 0, 0},
	    {oa-f/12, ob, f/5, f/7, -0.4, !aa_mode, 0, 0},
	};
	memcpy (eyeps, e, sizeof(e));
	neyeps = date && c == 2 ? 0 : 5;
	eyep_is_sky = c == 2;
	largeyepr = NULL;
	neyepr = -1;
	say (" eyep n %d sky %d\n", neyeps, eyep_is_sky);
	draw_eyep (dsp, win, gc);
	say (" eyepr %d largest %d\n", neyepr, largeyepr ? (int)(largeyepr - eyeps) : -1);
}

/* (39) host messages go to the report */
class TestHost : public Host
{
    public:
	Host &h;
	TestHost (Host &hh) : h(hh) {}
	void message (int alert, const char *text) override { say ("  msg %d [%s]\n", alert, text); }
	void splash (const char *t) override { h.splash (t); }
	void busy (int on) override { h.busy (on); }
	void progressBegin (void) override { h.progressBegin(); }
	void progress (int p) override { h.progress (p); }
	void progressEnd (void) override { h.progressEnd(); }
	void cancelBegin (void) override { h.cancelBegin(); }
	void cancelEnd (void) override { h.cancelEnd(); }
	const char *getRes (const char *n, const char *d) override { return (h.getRes (n, d)); }
	void setRes (const char *n, const char *v) override { h.setRes (n, v); }
	void registerRes (const char *n, char *c) override { h.registerRes (n, c); }
	char *privateDir (void) override { return (h.privateDir()); }
	long watchFd (int fd, HostFdFn fn, void *c) override { return (h.watchFd (fd, fn, c)); }
	void unwatchFd (long id) override { h.unwatchFd (id); }
	int cancelled (void) override { return (h.cancelled()); }
	Now *now (void) override { return (h.now()); }
	int wantAltNames (void) override { return (h.wantAltNames()); }
	int wantFavSingle (void) override { return (h.wantFavSingle()); }
	void objectsChanged (int a) override { h.objectsChanged (a); }
	void catalogsChanged (void) override { h.catalogsChanged(); }
	void favAdd (Obj *op) override { h.favAdd (op); }
	int favLoaded (void) override { return (h.favLoaded()); }
	Obj *favScan (int *np, int tm) override { return (h.favScan (np, tm)); }
};

static void
svf_setmaglimits (int st, int ss, int ds, int s)
{
	say ("  setmag %d %d %d %d\n", st, ss, ds, s);
}

/* (39) filter configurations: 0 everything on, 1 no planets, galaxies or nebulae, 2 every
 * other type and two of three classes; three sets of mag limits */
static void
setfilter (int cf)
{
	static const int m[3][4] = {{8, 6, 11, 2}, {4, 2, 6, 1}, {12, 20, 15, 3}};
	for (int t = 0; t < NOBJTYPES; t++)
	    type_table[t] = cf == 0 || (cf == 1 ? t != PLANET : t % 2);
	for (int c = 0; c < NCLASSES; c++)
	    fclass_table[c] = cf == 0 || (cf == 1 ? !strchr ("GN", c) : c % 3 != 0);
	stmag_g = m[cf][0]; ssmag_g = m[cf][1]; dsmag_g = m[cf][2]; magstp_g = m[cf][3];
}

/* (39) the filter on made-up objects of every type, and the AutoMag table */
static void
filters39 ()
{
	static const char *edb[] = {
	    "C/2099 Z1,h,1/1.5/2026,30,40,50,1.01,0.5,2000,6,4",
	    "P/2099 Y,p,1/1.5/2026,30,40,0.5,50,2000,6,4",
	    "C/2098 X,e,10,20,30,3,0.2,0.5,30,1/1/2026,2000,g 6,4",
	    "Ceres,e,10.6,80.3,73.6,2.77,0.214,0.0758,60,1/1/2026,2000,H3.3,0.12",
	    "Near1,e,10,20,30,1.0,0.2,0.05,30,1/1/2026,2000,H15,0.15",
	    "FaintHG,e,10,20,30,3,0.2,0.1,30,1/1/2026,2000,H12,0.15",
	    "BrightHG,e,10,20,30,3,0.2,0.1,30,1/1/2026,2000,H-2,0.15",
	    "Gk,e,10,20,30,2.5,0.2,0.3,30,1/1/2026,2000,g 3,4",
	    "Gk2,e,10,20,30,2.5,0.2,0.3,30,1/1/2026,2000,g 9,2",
	    "ISS,E,12/19/2026,51.6,100,0.0005,200,100,15.5,0,30000,0",
	    "Test Bin,B|d|G2|K1,14:39:36.5,-60:50:02,0.0|1.3,2000,17.57|79.91|204.85|0.5179|1955.6|231.65|79.91",
	    "Faint Bin,B|d|G2|K1,10:00:00,10:00:00,9.0|10.0,2000,1.0|10|20|0.1|2000|30|10",
	};
	static const char classes[] = "GHACUOPRYSDMVFKNQLJTX";
	static const double mags[] = {-1, 3.9, 4, 5.5, 6, 7.9, 8, 10.9, 11, 12, 14.9, 15, 16};
	static const char *amres[] = {NULL, "", "junk", "10 7 6 9 1, 1 12 10 14 2,  90 5 5 7 1",
	    "60 6 6 8 2,30 7 7 9 2,180 4 4 6 1,5 10 10 12 3,", "45 8 8 10 x, 2 13 13 15 4",
	    "20 9 9 11 2 , 20 8 8 10 1,0.5 14 14 16 4"};
	static const double fovs[] = {0, 0.1, 0.5, 1, 4.9, 5, 20, 30, 45, 59, 60, 89, 90, 179, 180, 200, 360};
	char buf[256], why[256];
	Obj o;

	for (int cf = 0; cf < 3; cf++) {
	    setfilter (cf);
	    say ("filter %d\n", cf);
	    for (const char *e : edb) {
		snprintf (buf, sizeof(buf), "%s", e);
		if (db_crack_line (buf, &o, NULL, 0, why) < 0) {
		    say ("  edb: %s\n", why);
		    continue;
		}
		set_smag (&o, o.o_type == BINARYSTAR ? 9.5 : 2.0);
		say ("  %s %d\n", o.o_name, svf_filter_ok (&o));
	    }
	    memset (&o, 0, sizeof(o));
	    o.o_type = PLANET;
	    say ("  planet %d\n", svf_filter_ok (&o));
	    for (const char *cp = classes; *cp; cp++) {
		say ("  %c", *cp);
		for (double m : mags) {
		    memset (&o, 0, sizeof(o));
		    o.o_type = FIXED;
		    o.f_class = *cp;
		    set_smag (&o, m);
		    say (" %d", svf_filter_ok (&o));
		}
		say ("\n");
	    }
	}

	TestHost th (xehost());
	host_install (&th);
	for (const char *r : amres) {
	    AutoMag *amp = NULL;
	    say ("automag [%s]\n", r ? r : "(none)");
	    int n = automag_init (r, &amp);
	    say ("  n %d\n", n);
	    if (n > 0) {
		for (int i = 0; i < n; i++)
		    say ("  %.9f %d %d %d %d\n", amp[i].r, amp[i].st, amp[i].ss, amp[i].ds, amp[i].s);
		for (double f : fovs) {
		    say ("  fov %g\n", f);
		    automag_pick (amp, n, degrad (f));
		}
		free (amp);
	    }
	}
	host_install (NULL);
	setfilter (0);
	stmag_g = 8; ssmag_g = 6; dsmag_g = 11; magstp_g = 2;
}

/* (39) a trail of n points of op's type from left beyond the window to right beyond it, some
 * labeled, every other time stamp labeled; cross the far side when wrap */
static void
mktrail (TSky *sky, int n, const Obj *op, int wrap)
{
	for (int i = 0; i < n; i++) {
	    TSky *sp = &sky[i];
	    sp->o = *op;
	    sp->flags = (unsigned char)(i%4 == 0 ? OBJF_RLABEL|OBJF_NLABEL : i%4 == 1 ? OBJF_LLABEL : 0);
	    sp->trts.t = 60000 + i;
	    sp->trts.lbl = i%2;
	    double ad = sv_altdec + (i - n/2)*sv_vfov/(wrap ? 50 : 15);
	    double ar = wrap ? sv_azra + PI + (i - n/2)*0.04 : sv_azra - (i - n/2)*sv_hfov/(n - 4);
	    if (ad > PI/2) ad = PI/2;
	    if (ad < -PI/2) ad = -PI/2;
	    range (&ar, 2*PI);
	    sp->o.s_dec = sp->o.s_alt = (float)ad;
	    sp->o.s_ra = sp->o.s_az = (float)ar;
	    if (op->o_type == EARTHSAT)
		sp->o.s_eclipsed = i%3 == 0;
	}
}

/* (39) per view: one filter configuration over the db (precheck, dbobjloc), trails, markers */
static void
objs39 (int date, int c)
{
	int cf = (date + aa_mode + c) % 3;
	DBScan dbs;
	Obj *op;
	int k = 0, nf = 0, np = 0, nl = 0;
	unsigned h = 2166136261u;

	setfilter (cf);
	want_hznmap = date;
	say (" objs39 filter %d hznmap %d clip %d\n", cf, want_hznmap, want_clipping);
	for (db_scaninit (&dbs, ALLM, NULL, 0); (op = db_scan (&dbs)) != NULL; k++) {
	    int x = 0, y = 0, d = 0;
	    int f = svf_filter_ok (op);
	    int p = sv_precheck (op);
	    int l = real_dbobjloc (op, &x, &y, &d);
	    nf += f;
	    np += p;
	    nl += l;
	    if (l) {
		h = (h ^ (unsigned)x) * 16777619u;
		h = (h ^ (unsigned)y) * 16777619u;
		h = (h ^ (unsigned)d) * 16777619u;
	    }
	    if (k % 211 == 0 || (l && nl <= 12))
		say ("  %s f %d p %d l %d %d %d %d\n", op->o_name, f, p, l, l ? x : 0, l ? y : 0,
								l ? d : 0);
	}
	say ("  n %d filter %d precheck %d loc %d hash %08x\n", k, nf, np, nl, h);

	/* trails: a planet, an earth satellite, a galaxy, a field star; and one across the far side */
	static TSky sky[14];
	Obj o;
	Display *dsp = NULL;
	Window win = 0;
	lbl_lst = OBJF_NLABEL; lbl_lds = OBJF_NLABEL|OBJF_MLABEL; lbl_lfs = OBJF_MLABEL;
	lbl_lss = OBJF_NLABEL;
	anytrails = 0;
	for (int t = 0; t < 5; t++) {
	    memset (&o, 0, sizeof(o));
	    switch (t) {
	    case 0: case 4: o = *db_basic (MARS); break;
	    case 1: o.o_type = EARTHSAT; strcpy (o.o_name, "ISS"); set_smag (&o, 1.5); break;
	    case 2: o.o_type = FIXED; o.f_class = 'G'; strcpy (o.o_name, "M 31"); set_smag (&o, 4.4); break;
	    case 3: o.o_type = FIXED; o.f_class = 'S'; o.o_flags = FLDSTAR; strcpy (o.o_name, "GSC 1");
		    set_smag (&o, 9.1); break;
	    }
	    int n = t == 3 ? 2 : t == 2 ? 1 : 14;
	    mktrail (sky, n, &o, t == 4);
	    say (" trail %d n %d\n", t, n);
	    trail_loop ((GC)(5 + t%3), 3 + t, sky, n);
	}
	say (" anytrails %d\n", anytrails);
	for (int i = 0; i < 3; i++) {
	    sv_drawtm (dsp, win, 100*i, 50 + 120*i);
	    sv_drawm (dsp, win, 590 - 100*i, 7 + 99*i);
	}
	setfilter (0);
	stmag_g = 8; ssmag_g = 6; dsmag_g = 11; magstp_g = 2;
	want_hznmap = 0;
}

static void
draws ()
{
	static const double fovs[] = {10, 120};
	Display *dsp = NULL;
	Window win = 0;
	GC gc = 0;

	for (int date = 0; date < 2; date++) {
	    char fn[1024], msg[1024];
	    snprintf (fn, sizeof(fn), "%s/auxil/%s", share_dir, date ? "HAReyfigs.csf" :
							"classicfigs.csf");
	    FILE *fp = fopen (fn, "r");
	    if (!fp || cns_loadfigs (fp, msg) < 0) {
		printf ("%s: %s\n", fn, fp ? msg : "can not open");
		exit (2);
	    }
	    fclose (fp);
	    if (date)
		gnow.n_mjd = 25567.5 + 1741935480/86400.0;	/* 2025-03-14 06:58 UTC */
	    else
		gnow.n_mjd = 46385.5 + 15000.4583333;	/* 2026-12-19 22:00 UTC */
	    *xehost().now() = gnow;
	    db_invalidate ();
	    db_update (db_basic (SUN));
	    db_update (db_basic (MOON));
	    Obj *mop = db_basic (MOON);

	    for (aa_mode = 0; aa_mode < 2; aa_mode++)
	    for (cyl_proj = 0; cyl_proj < 2; cyl_proj++)
	    for (double fov : fovs)
	    for (int c = 0; c < 3; c++) {
		int fl = c == 1;
		flip_lr = fl;
		flip_tb = c == 2;
		sv_w = 600;
		sv_h = 400;
		sv_vfov = degrad (fov);
		sv_hfov = sv_vfov*sv_w/sv_h;
		sv_dfov = sqrt(sv_vfov*sv_vfov + sv_hfov*sv_hfov);
		if (c == 0) {	/* the Moon */
		    sv_altdec = aa_mode ? mop->s_alt : mop->s_dec;
		    sv_azra = aa_mode ? mop->s_az : mop->s_ra;
		} else if (c == 1) {
		    sv_altdec = degrad (aa_mode ? 30 : -20);
		    sv_azra = degrad (aa_mode ? 200 : 270);
		} else {
		    sv_altdec = degrad (aa_mode ? 89 : 62);
		    sv_azra = degrad (aa_mode ? 10 : 15);
		}
		imon = 0;
		want_conf = c != 1 || fl;
		want_conn = c != 2;
		want_cona = c == 2;
		say ("draw date %d aa %d cyl %d flip %d %d fov %g center %.6f %.6f\n", date, aa_mode,
			cyl_proj, flip_lr, flip_tb, fov, sv_altdec, sv_azra);
		say (" ecliptic\n");
		draw_ecliptic (&gnow, dsp, win, gc);
		say (" umbra\n");
		draw_umbra (&gnow, dsp, win, gc);
		say (" equator\n");
		draw_equator (&gnow, dsp, win, gc);
		say (" galactic\n");
		draw_galactic (&gnow, dsp, win, gc);
		say (" milkyway\n");
		draw_milkyway (&gnow, dsp, win, gc);
		say (" cnsbounds\n");
		draw_cnsbounds (&gnow, dsp, win);
		say (" cns\n");
		draw_cns (&gnow, dsp, win);
		draws33 (date, c, fov);
		if (c == 0)
		    objs35 ();
		if (c == 0 && !cyl_proj && fov < 50)
		    labels36 ();
		allobjs37 (date, c);
		objs39 (date, c);
	    }
	}
	gnow.n_mjd = 46385.5 + 15000.4583333;
}

static void
run_all ()
{
	memset (&gnow, 0, sizeof(gnow));
	gnow.n_mjd = 46385.5 + 15000.4583333;	/* 2026-12-19 22:00 UTC */
	gnow.n_lat = degrad (40.7128);
	gnow.n_lng = degrad (-74.0060);
	gnow.n_tz = 5;
	gnow.n_temp = 10;
	gnow.n_pressure = 1010;
	gnow.n_elev = 10/ERAD;
	gnow.n_dip = degrad (18);
	gnow.n_epoch = EOD;
	stmag_g = 8; ssmag_g = 6; dsmag_g = 11; magstp_g = 2;

	wheres ();
	views ();
	image_views ();
	draws ();
	filters39 ();
}

/* ---- end of shared driver ---- */

Now *mm_get_now () { return (&gnow); }
static std::string &outs () { return (out); }
void pm_set (int) {}		/* libip's readFITS calls it */

int
main (int ac, char *av[])
{
	if (ac < 3) {
	    printf ("usage: %s <share dir> <expected> [--write]\n", av[0]);
	    return (2);
	}
	share_dir = av[1];
	run_all ();

	if (ac > 3 && !strcmp (av[3], "--write")) {
	    fputs (out.c_str(), stdout);
	    return (0);
	}
	FILE *fp = fopen (av[2], "r");
	if (!fp) {
	    perror (av[2]);
	    return (2);
	}
	std::string exp;
	char buf[512];
	while (fgets (buf, sizeof(buf), fp))
	    exp += buf;
	fclose (fp);
	if (!ew_same (exp, out)) {
	    size_t i = 0;
	    while (i < exp.size() && i < out.size() && exp[i] == out[i])
		i++;
	    size_t ls = out.rfind ('\n', i);
	    ls = ls == std::string::npos ? 0 : ls + 1;
	    printf ("first difference: %s\n", out.substr (ls, out.find ('\n', ls) - ls).c_str());
	    printf ("SKY_TEST: FAIL\n");
	    return (1);
	}
	int n = 0;
	for (char c : out)
	    n += c == '\n';
	printf ("%d lines same as expected\nSKY_TEST: PASS\n", n);
	return (0);
}
