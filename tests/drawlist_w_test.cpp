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
/* drawlist_w_test.cpp: the Windows interface's DrawList player (GUI/win32/drawlist_w.cpp, on an
 * XCanvas) against the X calls GUI/xephem/drawlist_x.cpp makes (49, requested by Forrest Cowcat).
 * The reference below is drawlist_x.cpp's dl_render with the screen half of each XPS* call from
 * ps.cpp (x_fill_circle, x_drawstar, haloCache) -- the same X calls, here into an X pixmap.  Both
 * play random DrawLists of every kind with random pens (GXxor ones too), and the drawings
 * jup_describe and marsm_describe make for Jupiter and Mars over twelve years; every pixel must
 * agree.  Under Xvfb (ctest uses xvfb-run); with no X display it says SKIP.
 * usage: drawlist_w_test <share dir> [random lists] [seed]
 */

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>

#include <X11/Xlib.h>
#include <X11/Xutil.h>

#include "xedata.h"
#include "host.h"
#include "moonview.h"
#include "drawlist_w.h"

static Display *dsp;
static int scr;

/* ---- the X side: drawlist_x.cpp and ps.cpp's screen helpers, as they are there ---- */

static void
toHSV (double r, double g, double b, double *hp, double *sp, double *vp)
{
	double min, max, diff;
	double h, s, v;

	max = fmax (fmax (r, g), b);
	min = fmin (fmin (r, g), b);
	diff = max - min;
	v = max;
	s = max != 0 ? diff/max : 0;
	if (s == 0)
	    h = 0;
	else {
	    double rc = (max - r)/diff;
	    double gc = (max - g)/diff;
	    double bc = (max - b)/diff;
	    if (r == max)
		h = bc - gc;
	    else if (g == max)
		h = 2 + rc - bc;
	    else
		h = 4 + gc - rc;
	    if (h < 0)
		h += 6;
	    h /= 6;
	}
	*hp = h; *sp = s; *vp = v;
}

static void
toRGB (double h, double s, double v, double *rp, double *gp, double *bp)
{
	double r, g, b;
	double f, p, q, t;
	int i;

	if (v == 0)
	    r = g = b = 0.0;
	else if (s == 0)
	    r = g = b = v;
	else {
	    h *= 6;
	    i = (int)floor(h);
	    f = h - i;
	    p = v * (1.0 - s);
	    q = v * (1.0 - s * f);
	    t = v * (1.0 - s * (1.0 - f));
	    switch (i) {
	    default:
	    case 0: r = v; g = t; b = p; break;
	    case 1: r = q; g = v; b = p; break;
	    case 2: r = p; g = v; b = t; break;
	    case 3: r = p; g = q; b = v; break;
	    case 4: r = t; g = p; b = v; break;
	    case 5: r = v; g = p; b = q; break;
	    }
	}
	*rp = r; *gp = g; *bp = b;
}

static unsigned long
haloCache (unsigned long p)
{
	XColor xc;
	double r, g, b, h, s, v;
	Colormap cm = DefaultColormap (dsp, scr);

	xc.pixel = p;
	XQueryColor (dsp, cm, &xc);
	r = (double)xc.red/65535.0;
	g = (double)xc.green/65535.0;
	b = (double)xc.blue/65535.0;
	toHSV (r, g, b, &h, &s, &v);
	v *= 0.40;
	toRGB (h, s, v, &r, &g, &b);
	xc.red = (unsigned short)(int)(r*65535);
	xc.green = (unsigned short)(int)(g*65535);
	xc.blue = (unsigned short)(int)(b*65535);
	XAllocColor (dsp, cm, &xc);
	return (xc.pixel);
}

static void
x_fill_circle (Drawable win, GC gc, int x, int y, int diam)
{
	static unsigned char star2_bits[] = { 0x03, 0x03};
	static unsigned char star3_bits[] = { 0x07, 0x07, 0x07};
	static unsigned char star4_bits[] = { 0x06, 0x0f, 0x0f, 0x06};
	static unsigned char star5_bits[] = { 0x0e, 0x1f, 0x1f, 0x1f, 0x0e};
	static unsigned char star6_bits[] = { 0x1e, 0x3f, 0x3f, 0x3f, 0x3f, 0x1e};
	static unsigned char star7_bits[] = { 0x1c, 0x3e, 0x7f, 0x7f, 0x7f, 0x3e, 0x1c};
	static unsigned char star8_bits[] = { 0x3c, 0x7e, 0xff, 0xff, 0xff, 0xff, 0x7e, 0x3c};
	static unsigned char star9_bits[] = {
	   0x38, 0x00, 0xfe, 0x00, 0xfe, 0x00, 0xff, 0x01, 0xff, 0x01, 0xff,
	   0x01, 0xfe, 0x00, 0xfe, 0x00, 0x38, 0x00};
	static unsigned char star10_bits[] = {
	   0x78, 0x00, 0xfe, 0x01, 0xfe, 0x01, 0xff, 0x03, 0xff, 0x03, 0xff,
	   0x03, 0xff, 0x03, 0xfe, 0x01, 0xfe, 0x01, 0x78, 0x00};
	static unsigned char star11_bits[] = {
	   0xf8, 0x00, 0xfe, 0x03, 0xfe, 0x03, 0xff, 0x07, 0xff, 0x07, 0xff,
	   0x07, 0xff, 0x07, 0xff, 0x07, 0xfe, 0x03, 0xfe, 0x03, 0xf8, 0x00};
	static unsigned char star12_bits[] = {
	   0xf0, 0x00, 0xfe, 0x07, 0xfe, 0x07, 0xfe, 0x07, 0xff, 0x0f, 0xff,
	   0x0f, 0xff, 0x0f, 0xff, 0x0f, 0xfe, 0x07, 0xfe, 0x07, 0xfe, 0x07,
	   0xf0, 0x00};
	static unsigned char *star_bits[] = { NULL, NULL, star2_bits, star3_bits, star4_bits,
	    star5_bits, star6_bits, star7_bits, star8_bits, star9_bits, star10_bits, star11_bits,
	    star12_bits, };
	static Pixmap pms[sizeof(star_bits)/sizeof(star_bits[0])];
	const int npms = (int)(sizeof(pms)/sizeof(pms[0]));

	if (!pms[2])
	    for (int i = 0; i < npms; i++)
		if (star_bits[i])
		    pms[i] = XCreateBitmapFromData (dsp, win, (char *)(star_bits[i]), i, i);
	if (diam < 1)
	    return;
	if (diam < 2) {
	    XDrawPoint (dsp, win, gc, x, y);
	    return;
	}
	if (diam >= npms) {
	    XFillArc (dsp, win, gc, x, y, diam, diam, 0, 360*64);
	    return;
	}
	XSetClipMask (dsp, gc, pms[diam]);
	XSetClipOrigin (dsp, gc, x, y);
	XFillRectangle (dsp, win, gc, x, y, diam, diam);
	XSetClipMask (dsp, gc, None);
}

static void
x_drawstar (Drawable win, GC gc, int x, int y, int diam)
{
	static GC gc1;
	XGCValues gcv;

	if (diam <= 0)
	    return;
	if (!gc1)
	    gc1 = XCreateGC (dsp, win, 0L, NULL);
	if (diam == 1) {
	    XDrawPoint (dsp, win, gc, x, y);
	    return;
	}
	if (diam == 2) {
	    XDrawPoint (dsp, win, gc, x+1, y+1);
	    return;
	}
	XGetGCValues (dsp, gc, (unsigned long) GCForeground, &gcv);
	XSetForeground (dsp, gc1, haloCache (gcv.foreground));
	switch (diam) {
	case 3:
	    XFillRectangle (dsp, win, gc1, x, y, 3, 2);
	    XDrawLine (dsp, win, gc, x+1, y, x+1, y+1);
	    break;
	case 4:
	    x += 1; y += 1; diam -= 1;
	    XFillArc (dsp, win, gc, x, y, diam, diam, 0, 360*64);
	    XDrawArc (dsp, win, gc1, x, y, diam, diam, 0, 360*64);
	    break;
	default:
	    XFillArc (dsp, win, gc, x, y, diam, diam, 0, 360*64);
	    XDrawArc (dsp, win, gc1, x, y, diam, diam, 0, 360*64);
	}
}

struct XTarget {
    Drawable win;
    GC *gcs;
    PickList *lists;
    const unsigned long *imgpix;
    unsigned long imgbg;
    bool *clipped;	/* the pens with clip rectangles: x_fill_circle's XSetClipMask None ends them */
};

static void
put_image (const DLOp &op, const XTarget &t)
{
	int sz = op.w;
	XImage *xip = XCreateImage (dsp, DefaultVisual (dsp, scr), 24, ZPixmap, 0,
				(char *)malloc ((size_t)op.w*op.h*4), op.w, op.h, 32, 0);
	xip->bitmap_bit_order = LSBFirst;
	xip->byte_order = LSBFirst;
	for (int y = 0; y < op.h; y++)
	    for (int x = 0; x < op.w; x++) {
		int i = op.img[(size_t)y*sz + x];
		unsigned long p = i < 0 ? t.imgbg : t.imgpix[i];
		if (i >= 0 && op.bgidx >= 0 && p == t.imgpix[op.bgidx])
		    p = t.imgbg;
		XPutPixel (xip, x, y, p);
	    }
	XPutImage (dsp, t.win, t.gcs[op.color], xip, 0, 0, op.x, op.y, op.w, op.h);
	XDestroyImage (xip);
}

static void
dl_render_x (const DrawList &dl, const XTarget &t)
{
	Drawable win = t.win;

	for (const DLOp &op : dl.ops) {
	    GC gc = t.gcs[op.color];
	    int mode = op.mode ? CoordModePrevious : CoordModeOrigin;
	    switch (op.kind) {
	    case DL_FILLRECT: XFillRectangle (dsp, win, gc, op.x, op.y, op.w, op.h); break;
	    case DL_LINE: XDrawLine (dsp, win, gc, op.x, op.y, op.w, op.h); break;
	    case DL_LINES: case DL_POINTS: case DL_FILLPOLY: {
		std::vector<XPoint> xp (op.pts.size()/2);
		for (size_t i = 0; i < xp.size(); i++) {
		    xp[i].x = (short)op.pts[2*i];
		    xp[i].y = (short)op.pts[2*i+1];
		}
		if (op.kind == DL_LINES)
		    XDrawLines (dsp, win, gc, xp.data(), (int)xp.size(), mode);
		else if (op.kind == DL_POINTS)
		    XDrawPoints (dsp, win, gc, xp.data(), (int)xp.size(), mode);
		else
		    XFillPolygon (dsp, win, gc, xp.data(), (int)xp.size(), op.a1, mode);
		break;
		}
	    case DL_POINT: XDrawPoint (dsp, win, gc, op.x, op.y); break;
	    case DL_STAR: x_drawstar (win, gc, op.x, op.y, op.w); break;
	    case DL_STRING: XDrawString (dsp, win, gc, op.x, op.y, op.text.data(), (int)op.text.size()); break;
	    case DL_FILLARC:
		if (op.ps && (unsigned)op.w == (unsigned)op.h && op.a2 == 360*64)	/* XPSFillArc */
		    x_fill_circle (win, gc, op.x, op.y, op.w);
		else
		    XFillArc (dsp, win, gc, op.x, op.y, op.w, op.h, op.a1, op.a2);
		break;
	    case DL_ARC: XDrawArc (dsp, win, gc, op.x, op.y, op.w, op.h, op.a1, op.a2); break;
	    case DL_IMAGE: put_image (op, t); break;
	    case DL_PICK: t.lists[op.list].v.push_back (PickObj{op.obj, op.x, op.y}); break;
	    case DL_PICKRESET: t.lists[op.list].reset(); break;
	    case DL_HOOK: break;
	    case DL_SEGMENTS: {
		std::vector<XSegment> xs (op.pts.size()/4);
		for (size_t i = 0; i < xs.size(); i++) {
		    xs[i].x1 = (short)op.pts[4*i]; xs[i].y1 = (short)op.pts[4*i+1];
		    xs[i].x2 = (short)op.pts[4*i+2]; xs[i].y2 = (short)op.pts[4*i+3];
		}
		XDrawSegments (dsp, win, gc, xs.data(), (int)xs.size());
		break;
		}
	    case DL_ARCS: case DL_FILLARCS: {
		std::vector<XArc> xa (op.pts.size()/6);
		for (size_t i = 0; i < xa.size(); i++) {
		    xa[i].x = (short)op.pts[6*i];
		    xa[i].y = (short)op.pts[6*i+1];
		    xa[i].width = (unsigned short)op.pts[6*i+2];
		    xa[i].height = (unsigned short)op.pts[6*i+3];
		    xa[i].angle1 = (short)op.pts[6*i+4];
		    xa[i].angle2 = (short)op.pts[6*i+5];
		}
		if (op.kind == DL_ARCS)
		    XDrawArcs (dsp, win, gc, xa.data(), (int)xa.size());
		else if (!op.ps)
		    XFillArcs (dsp, win, gc, xa.data(), (int)xa.size());
		else
		    for (const XArc &a : xa)	/* XPSFillArcs */
			if (a.width == a.height && a.angle2 == 360*64)
			    x_fill_circle (win, gc, a.x, a.y, a.width);
			else
			    XFillArc (dsp, win, gc, a.x, a.y, a.width, a.height, a.angle1, a.angle2);
		break;
		}
	    case DL_RECTS: case DL_FILLRECTS: {
		std::vector<XRectangle> xr (op.pts.size()/4);
		for (size_t i = 0; i < xr.size(); i++) {
		    xr[i].x = (short)op.pts[4*i];
		    xr[i].y = (short)op.pts[4*i+1];
		    xr[i].width = (unsigned short)op.pts[4*i+2];
		    xr[i].height = (unsigned short)op.pts[4*i+3];
		}
		if (op.kind == DL_RECTS)
		    XDrawRectangles (dsp, win, gc, xr.data(), (int)xr.size());
		else
		    XFillRectangles (dsp, win, gc, xr.data(), (int)xr.size());
		break;
		}
	    }
	}
}

/* ---- the test ---- */

static unsigned long long rng = 0x2545F4914F6CDD1DULL;
static unsigned rnd (void) { rng ^= rng << 13; rng ^= rng >> 7; rng ^= rng << 17; return ((unsigned)(rng >> 11)); }
static int rint_ (int lo, int hi) { return (lo + (int)(rnd() % (unsigned)(hi - lo + 1))); }

static const char *fonts[] = {
    "fixed", "-b&h-lucidatypewriter-medium-r-normal-sans-10-100-75-75-m-60-iso8859-1",
    "-adobe-helvetica-medium-r-normal--10-100-75-75-p-56-iso8859-1",
    "-adobe-times-medium-i-normal--14-100-100-100-p-73-iso8859-1",
};
enum { NFONTS = sizeof(fonts)/sizeof(fonts[0]) };

struct Pens {
    std::vector<XPen> pen;
    std::vector<GC> gc;
    void make (int n, Drawable d, bool plain) {
	for (GC g : gc)
	    XFreeGC (dsp, g);
	pen.assign ((size_t)n, XPen());
	gc.assign ((size_t)n, (GC)0);
	for (int i = 0; i < n; i++) {
	    XPen &p = pen[(size_t)i];
	    p.fg = rnd() & 0xffffff;
	    p.bg = rnd() & 0xffffff;
	    if (!plain) {
		p.function = rnd() % 4 ? 3 : 6;
		int wk = rint_ (0, 5);
		p.lineWidth = wk < 3 ? 0 : rint_ (1, 4);
		p.lineStyle = rnd() % 3 ? 0 : 1;
		p.capStyle = rint_ (1, 2);
		p.joinStyle = rint_ (0, 2);
		p.dashLength = rint_ (1, 6);
	    }
	    p.font = fonts[rint_ (0, NFONTS - 1)];
	    XGCValues v;
	    v.foreground = p.fg; v.background = p.bg; v.function = p.function;
	    v.line_width = p.lineWidth; v.line_style = p.lineStyle; v.cap_style = p.capStyle;
	    v.join_style = p.joinStyle; v.dashes = (char)p.dashLength;
	    v.font = XLoadFont (dsp, p.font.c_str());
	    gc[(size_t)i] = XCreateGC (dsp, d, GCForeground|GCBackground|GCFunction|GCLineWidth|GCLineStyle|
				GCCapStyle|GCJoinStyle|GCDashList|GCFont, &v);
	}
    }
};

static int nbad, nlists;
static long kinds[32], viewkinds[32];
static bool inviews;

static void
compare (const char *what, const DrawList &dl, Pens &pens, int W, int H)
{
	Pixmap pm = XCreatePixmap (dsp, RootWindow (dsp, scr), (unsigned)W, (unsigned)H, 24);
	GC clr = XCreateGC (dsp, pm, 0, NULL);
	uint32_t bg = rnd() & 0xffffff;
	XSetForeground (dsp, clr, bg);
	XFillRectangle (dsp, pm, clr, 0, 0, (unsigned)W, (unsigned)H);
	XCanvas cv (W, H);
	XPen fill;
	fill.fg = bg;
	cv.fillRectangle (fill, 0, 0, W, H);

	std::vector<unsigned long> xpix (256);
	std::vector<uint32_t> wpix (256);
	for (int i = 0; i < 256; i++)
	    wpix[(size_t)i] = (uint32_t)(xpix[(size_t)i] = rnd() & 0xffffff);
	for (int i = 0; i < 256; i += 7)		/* some indices share a pixel (Saturn's bgidx rule) */
	    wpix[(size_t)i] = (uint32_t)(xpix[(size_t)i] = xpix[0]);
	uint32_t ibg = rnd() & 0xffffff;
	PickList xl[4], wl[4];

	XTarget xt = {pm, pens.gc.data(), xl, xpix.data(), ibg, NULL};
	dl_render_x (dl, xt);
	DLWTarget wt = {&cv, pens.pen.data(), wl, wpix.data(), ibg, NULL, NULL};
	dl_render_w (dl, wt);

	XImage *got = XGetImage (dsp, pm, 0, 0, (unsigned)W, (unsigned)H, AllPlanes, ZPixmap);
	long diff = 0;
	int fx = -1, fy = -1;
	for (int y = 0; y < H; y++)
	    for (int x = 0; x < W; x++)
		if ((XGetPixel (got, x, y) & 0xffffff) != cv.pixel (x, y) && !diff++) {
		    fx = x;
		    fy = y;
		}
	bool picks = true;
	for (int i = 0; i < 4; i++) {
	    picks = picks && xl[i].v.size() == wl[i].v.size();
	    for (size_t j = 0; picks && j < xl[i].v.size(); j++)
		picks = xl[i].v[j].x == wl[i].v[j].x && xl[i].v[j].y == wl[i].v[j].y;
	}
	nlists++;
	for (const DLOp &op : dl.ops)
	    (inviews ? viewkinds : kinds)[op.kind & 31]++;
	if (diff || !picks) {
	    if (nbad++ < 20) {
		printf ("%s: %ld pixels differ", what, diff);
		if (diff)
		    printf (" (first %d,%d: X %06lx, player %06x)", fx, fy, XGetPixel (got, fx, fy) & 0xffffff,
								cv.pixel (fx, fy));
		printf ("%s\n", picks ? "" : ", pick lists differ");
	    }
	}
	XDestroyImage (got);
	XFreeGC (dsp, clr);
	XFreePixmap (dsp, pm);
}

static DrawList
random_list (int W, int H, int npens)
{
	DrawList dl;
	auto cx = [&]() { return (rint_ (-20, W + 20)); };
	auto cy = [&]() { return (rint_ (-20, H + 20)); };
	int nops = rint_ (5, 60);

	for (int o = 0; o < nops; o++) {
	    int c = rint_ (0, npens - 1);
	    bool ps = rnd() % 2;
	    int n = rint_ (1, 8);
	    std::vector<int> v;
	    switch (rint_ (0, 18)) {
	    case 0: dl.fillRect (c, ps, cx(), cy(), rint_ (0, 80), rint_ (0, 60)); break;
	    case 1: dl.line (c, ps, cx(), cy(), cx(), cy()); break;
	    case 2: for (int i = 0; i <= n; i++) { v.push_back (cx()); v.push_back (cy()); }
		    dl.lines (c, ps, v, 0); break;
	    case 3: dl.point (c, ps, cx(), cy()); break;
	    case 4: case 5: dl.star (c, ps, cx(), cy(), rint_ (0, 16)); break;
	    case 6: { char s[24]; int l = rint_ (0, 20);
		    for (int i = 0; i < l; i++) s[i] = (char)rint_ (32, 126);
		    dl.string (c, ps, cx(), cy(), s, l); break; }
	    case 7: case 8: { int d = rint_ (0, 20);
		    if (rnd() % 2) dl.fillArc (c, ps, cx(), cy(), d, d, 0, 360*64);
		    else dl.fillArc (c, ps, cx(), cy(), rint_ (0, 60), rint_ (0, 60), rint_ (0, 23040), rint_ (-23040, 23040));
		    break; }
	    case 9: { int d = rint_ (0, 50);
		    dl.arc (c, ps, cx(), cy(), d, rnd() % 2 ? d : rint_ (0, 50), 0, rnd() % 2 ? 360*64 : rint_ (-23040, 23040));
		    break; }
	    case 10: { int w = rint_ (1, 40), h = rint_ (1, 30);
		    DLOp &op = dl.image (c, cx(), cy(), w, h);
		    op.bgidx = rnd() % 2 ? 7 : -1;
		    op.img.resize ((size_t)w*h);
		    for (short &p : op.img) p = (short)(rnd() % 5 == 0 ? -1 : rint_ (0, 255));
		    break; }
	    case 11: { Obj ob; memset (&ob, 0, sizeof(ob)); dl.pick (rint_ (0, 3), &ob, cx(), cy()); break; }
	    case 12: dl.pickReset (rint_ (0, 3)); break;
	    case 13: for (int i = 0; i < n; i++) { v.push_back (cx()); v.push_back (cy()); }
		    dl.points (c, ps, v, 0); break;
	    case 14: for (int i = 0; i < n; i++) { v.push_back (cx()); v.push_back (cy()); v.push_back (cx()); v.push_back (cy()); }
		    dl.segments (c, ps, v); break;
	    case 15: case 16: for (int i = 0; i < n; i++) { int d = rint_ (0, 18);
			v.push_back (cx()); v.push_back (cy()); v.push_back (d);
			v.push_back (rnd() % 2 ? d : rint_ (0, 40)); v.push_back (0); v.push_back (rnd() % 3 ? 360*64 : rint_ (0, 23040)); }
		    if (rnd() % 2) dl.arcs (c, ps, v); else dl.fillArcs (c, ps, v);
		    break;
	    case 17: for (int i = 0; i < n; i++) { v.push_back (cx()); v.push_back (cy()); v.push_back (rint_ (0, 40)); v.push_back (rint_ (0, 40)); }
		    if (rnd() % 2) dl.rects (c, ps, v); else dl.fillRects (c, ps, v);
		    break;
	    case 18: n = rint_ (3, 3); for (int i = 0; i < n; i++) { v.push_back (cx()); v.push_back (cy()); }
		    dl.fillPoly (c, ps, v, rint_ (0, 2), 0); break;
	    }
	}
	return (dl);
}

/* the moon views' own lists: view_test.cpp's settings */
static std::vector<unsigned char> mapbuf;

static void
views (const char *share, Pens &pens)
{
	Now *np = xehost().now();
	Obj *sop = db_basic (SUN), *jop = db_basic (JUPITER), *mop = db_basic (MARS);
	char dir[1024];
	MoonViewIn in;

	snprintf (dir, sizeof(dir), "%s/auxil", share);
	memset (&in, 0, sizeof(in));
	in.nx = in.ny = 300;
	in.tnx = in.tny = 200;
	in.want_top = 1;
	in.fmag = 20;
	in.font = DLFont{8, 13, 10};
	mapbuf.resize ((size_t)JUP_MAPW*JUP_MAPH);
	for (size_t i = 0; i < mapbuf.size(); i++)
	    mapbuf[i] = (unsigned char)(i % 251);
	in.mappix = mapbuf.data();
	in.tags = 1;

	for (int day = 0; day < 12*366; day += 61)
	    for (int sv = 0; sv <= 100; sv += 50) {
		MoonData md[J_NMOONS];
		MoonData mm[M_NMOONS];
		double jupsize, cmlI, cmlII, pole_ra, pole_dec;
		DrawList m, t, m2, t2;
		char what[64];

		cal_mjd (1, 1.0 + day, 2026, &np->n_mjd);
		db_update (sop);
		db_update (jop);
		db_update (mop);
		jupiter_data (np->n_mjd, dir, sop, jop, &jupsize, &cmlI, &cmlII, &pole_ra, &pole_dec, md);
		in.sv = sv;
		in.flip_tb = (day/61) & 1;
		in.flip_lr = (day/122) & 1;
		in.mappix = mapbuf.data();
		jup_describe (in, jop, jupsize, cmlII, pole_ra, pole_dec, md, m, t);
		pens.make (3, RootWindow (dsp, scr), true);
		pens.pen[MV_XOR].function = 6;	/* the views' xor pen */
		XSetFunction (dsp, pens.gc[MV_XOR], GXxor);
		snprintf (what, sizeof(what), "jupiter day %d sv %d", day, sv);
		compare (what, m, pens, (int)in.nx, (int)in.ny);
		compare (what, t, pens, (int)in.tnx, (int)in.tny);

		double msize;
		in.mappix = NULL;
		marsm_data (np->n_mjd, dir, sop, mop, &msize, &pole_ra, &pole_dec, mm);
		marsm_describe (in, mop, msize, mm, m2, t2);
		snprintf (what, sizeof(what), "mars moons day %d sv %d", day, sv);
		compare (what, m2, pens, (int)in.nx, (int)in.ny);
		compare (what, t2, pens, (int)in.tnx, (int)in.tny);
	    }
}

int
main (int argc, char *argv[])
{
	if (argc < 2) {
	    printf ("usage: %s <share dir> [random lists] [seed]\n", argv[0]);
	    return (2);
	}
	int nrand = argc > 2 ? atoi (argv[2]) : 400;
	if (argc > 3)
	    rng ^= strtoull (argv[3], NULL, 0) * 0x9E3779B97F4A7C15ULL;

	dsp = XOpenDisplay (NULL);
	if (!dsp) {
	    printf ("DRAWLIST_W_TEST RESULT: SKIP (no X display)\n");
	    return (0);
	}
	scr = DefaultScreen (dsp);
	if (DefaultDepth (dsp, scr) != 24) {
	    printf ("DRAWLIST_W_TEST RESULT: SKIP (screen depth %d, not 24)\n", DefaultDepth (dsp, scr));
	    return (0);
	}
	for (int i = 0; i < NFONTS; i++)
	    if (!XLoadQueryFont (dsp, fonts[i])) {
		printf ("DRAWLIST_W_TEST RESULT: SKIP (the X server lacks %s)\n", fonts[i]);
		return (0);
	    }

	/* the halo colour */
	int halobad = 0;
	for (int i = 0; i < 3000; i++) {
	    unsigned long p = i < 256 ? (unsigned long)i * 0x010101 : (rnd() & 0xffffff);
	    if (haloCache (p) != dlw_halo ((uint32_t)p) && halobad++ < 5)
		printf ("halo of %06lx: X %06lx, dlw_halo %06x\n", p, haloCache (p), dlw_halo ((uint32_t)p));
	}

	Pens pens;
	for (int i = 0; i < nrand; i++) {
	    int W = rint_ (40, 200), H = rint_ (30, 150);
	    int np = rint_ (1, 5);
	    pens.make (np, RootWindow (dsp, scr), false);
	    char what[40];
	    snprintf (what, sizeof(what), "random list %d", i);
	    compare (what, random_list (W, H, np), pens, W, H);
	}

	xehost().setRes ("ShareDir", argv[1]);
	Now *np = xehost().now();
	np->n_epoch = J2000;
	np->n_lat = degrad (40.75);
	np->n_lng = degrad (-73.8);
	np->n_pressure = 1010;
	np->n_temp = 10;
	np->n_elev = 0;
	inviews = true;
	views (argv[1], pens);

	static const char *kn[] = {"FILLRECT", "LINE", "LINES", "POINT", "STAR", "STRING", "FILLARC", "ARC",
	    "IMAGE", "PICK", "PICKRESET", "HOOK", "POINTS", "SEGMENTS", "ARCS", "FILLPOLY", "FILLARCS", "RECTS",
	    "FILLRECTS"};
	printf ("ops played (random, views):");
	for (int k = 0; k <= DL_FILLRECTS; k++)
	    printf (" %s %ld/%ld", kn[k], kinds[k], viewkinds[k]);
	printf ("\n");

	printf ("%d drawings played both ways, %d differ; halo colours: %d differ\n", nlists, nbad, halobad);
	bool ok = nbad == 0 && halobad == 0;
	printf ("DRAWLIST_W_TEST RESULT: %s\n", ok ? "PASS" : "FAIL");
	XCloseDisplay (dsp);
	return (ok ? 0 : 1);
}
