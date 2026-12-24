/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_motif, the half without Qt (0.37.35.03): things Motif, Xt and Xlib give a program and
 * Win32 does not, written for Forrest Cowcat's native Windows version of XEphem. No Motif code is
 * used, in namespace cowkit::motif. No Qt, no X server; portable C++17.
 *
 * 如果我是dj 你会爱我吗
 * If I were a DJ, would you love me?
 *
 * @forrestcowcat | Spotify: ... | ASOT 1251: ...
 * https://open.spotify.com/artist/3eb84Zpkfx3p3G3XPa1Gjz
 * https://www.youtube.com/watch?v=rkD7QUqlqDw
 * "To John Ioannidis, your code fire burns forever in this repository."
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy of this software
 * and associated documentation files, to deal in the software without restriction, subject to
 * the conditions in LICENSE. THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND.
 */
/* xcanvas_test.cpp: XCanvas against a real X server (49, requested by Forrest
 * Cowcat).  Random drawing calls -- every primitive the views use, random GC states (all 16
 * functions, plane masks, widths, dashes, caps, joins, fill rules, arc modes, clip rectangles,
 * XEphem's fonts) -- go both to an X pixmap (Xlib, then XGetImage) and to an XCanvas; every
 * pixel must agree.  Run under Xvfb (ctest uses xvfb-run).  With no X display it says SKIP.
 * usage: xcanvas_test [cases] [seed]
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>

#include <X11/Xlib.h>
#include <X11/Xutil.h>

#include <cowkit_motif/Xlib/XCanvas.h>

using namespace cowkit::motif;

static unsigned long long rng = 88172645463325252ULL;
static unsigned
rnd (void)
{
	rng ^= rng << 13; rng ^= rng >> 7; rng ^= rng << 17;
	return ((unsigned)(rng >> 11));
}
static int rint_ (int lo, int hi) { return (lo + (int)(rnd() % (unsigned)(hi - lo + 1))); }

static const char *fonts[] = {
    "fixed", "6x10", "7x13bold", "9x15",
    "-b&h-lucidatypewriter-medium-r-normal-sans-10-100-75-75-m-60-iso8859-1",
    "-b&h-lucidatypewriter-medium-r-normal-sans-12-120-75-75-m-70-iso8859-1",
    "-adobe-helvetica-medium-r-normal--10-100-75-75-p-56-iso8859-1",
    "-adobe-helvetica-bold-r-normal--10-100-75-75-p-60-iso8859-1",
    "-adobe-times-medium-r-normal--10-100-75-75-p-54-iso8859-1",
    "-adobe-times-medium-i-normal--14-100-100-100-p-73-iso8859-1",
    "-adobe-symbol-medium-r-normal--10-100-75-75-p-61-adobe-fontspecific",
};
enum { NFONTS = sizeof(fonts)/sizeof(fonts[0]) };

static const char *kinds[] = {
    "FillRectangle", "FillRectangles", "DrawRectangle", "DrawRectangles", "DrawLine", "DrawLines",
    "DrawSegments", "DrawPoint", "DrawPoints", "DrawArc", "DrawArcs", "FillArc", "FillArcs",
    "FillPolygon", "DrawString", "DrawImageString", "PutImage",
};
enum { NKINDS = sizeof(kinds)/sizeof(kinds[0]) };

int
main (int argc, char *argv[])
{
	int ncases = argc > 1 ? atoi (argv[1]) : 3000;
	if (argc > 2)
	    rng ^= strtoull (argv[2], NULL, 0) * 0x9E3779B97F4A7C15ULL;

	Display *dpy = XOpenDisplay (NULL);
	if (!dpy) {
	    printf ("XCANVAS_TEST RESULT: SKIP (no X display)\n");
	    return (0);
	}
	int scr = DefaultScreen (dpy);
	if (DefaultDepth (dpy, scr) != 24) {
	    printf ("XCANVAS_TEST RESULT: SKIP (screen depth %d, not 24)\n", DefaultDepth (dpy, scr));
	    return (0);
	}
	const int W = 160, H = 120;
	Pixmap pm = XCreatePixmap (dpy, RootWindow (dpy, scr), W, H, 24);
	GC gc = XCreateGC (dpy, pm, 0, NULL);
	XFontStruct *xf[NFONTS];
	for (int i = 0; i < NFONTS; i++) {
	    xf[i] = XLoadQueryFont (dpy, fonts[i]);
	    XFontInfo fi = XCanvas::font (fonts[i]);
	    if (!xf[i] || !fi.ok) {
		printf ("font %s: X %s, XCanvas %s\n", fonts[i], xf[i] ? "ok" : "missing", fi.ok ? "ok" : "missing");
		printf ("XCANVAS_TEST RESULT: SKIP (the X server lacks XEphem's fonts)\n");
		return (0);
	    }
	    if (fi.ascent != xf[i]->ascent || fi.descent != xf[i]->descent || fi.maxWidth != xf[i]->max_bounds.width) {
		printf ("font %s metrics differ: %d %d %d vs X %d %d %d\n", fonts[i], fi.ascent, fi.descent,
			fi.maxWidth, xf[i]->ascent, xf[i]->descent, xf[i]->max_bounds.width);
		printf ("XCANVAS_TEST RESULT: FAIL\n");
		return (1);
	    }
	}

	XCanvas cv (W, H);
	std::vector<uint32_t> base ((size_t)W*H);
	int bad = 0, extbad = 0, perkind[NKINDS] = {0}, badkind[NKINDS] = {0};
	XPen full;

	for (int c = 0; c < ncases; c++) {
	    /* a background with something on it, so the functions and plane masks have work */
	    uint32_t c0 = rnd() & 0xffffff, c1 = rnd() & 0xffffff;
	    int sq = rint_ (3, 17);
	    for (int y = 0; y < H; y++)
		for (int x = 0; x < W; x++)
		    base[(size_t)y*W + x] = ((x/sq + y/sq) & 1) ? c1 : c0;
	    XImage *bi = XCreateImage (dpy, DefaultVisual (dpy, scr), 24, ZPixmap, 0,
				(char *)malloc ((size_t)W*H*4), W, H, 32, 0);
	    for (int y = 0; y < H; y++)
		for (int x = 0; x < W; x++)
		    XPutPixel (bi, x, y, base[(size_t)y*W + x]);
	    XSetFunction (dpy, gc, GXcopy);
	    XSetPlaneMask (dpy, gc, AllPlanes);
	    XSetClipMask (dpy, gc, None);
	    XPutImage (dpy, pm, gc, bi, 0, 0, 0, 0, W, H);
	    cv.putImage (full, 0, 0, W, H, base.data());

	    /* a random pen */
	    XPen p;
	    p.fg = rnd() & 0xffffff;
	    p.bg = rnd() & 0xffffff;
	    p.function = rnd() % 3 ? 3 : rint_ (0, 15);
	    p.planeMask = rnd() % 5 ? 0xffffffffu : (rnd() | 0xff000000u);
	    int wk = rint_ (0, 9);
	    p.lineWidth = wk < 5 ? 0 : wk < 8 ? rint_ (1, 4) : rint_ (5, 12);
	    p.lineStyle = rnd() % 3 ? 0 : rint_ (1, 2);
	    p.capStyle = rint_ (0, 3);
	    p.joinStyle = rint_ (0, 2);
	    p.fillRule = rint_ (0, 1);
	    p.arcMode = rint_ (0, 1);
	    p.dashLength = rint_ (1, 8);
	    p.dashOffset = rint_ (0, 7);
	    int fi = rint_ (0, NFONTS - 1);
	    p.font = fonts[fi];
	    if (rnd() % 4 == 0) {
		p.clipped = true;
		p.cx = rint_ (-20, W/2); p.cy = rint_ (-20, H/2);
		p.cw = rint_ (0, W); p.ch = rint_ (0, H);
	    }
	    XGCValues v;
	    v.foreground = p.fg; v.background = p.bg; v.function = p.function; v.plane_mask = p.planeMask;
	    v.line_width = p.lineWidth; v.line_style = p.lineStyle; v.cap_style = p.capStyle;
	    v.join_style = p.joinStyle; v.fill_rule = p.fillRule; v.arc_mode = p.arcMode;
	    v.dash_offset = p.dashOffset; v.dashes = (char)p.dashLength; v.font = xf[fi]->fid;
	    v.fill_style = FillSolid;
	    XChangeGC (dpy, gc, GCForeground|GCBackground|GCFunction|GCPlaneMask|GCLineWidth|GCLineStyle|
		GCCapStyle|GCJoinStyle|GCFillRule|GCArcMode|GCDashOffset|GCDashList|GCFont|GCFillStyle, &v);
	    if (p.clipped) {
		XRectangle r = {(short)p.cx, (short)p.cy, (unsigned short)p.cw, (unsigned short)p.ch};
		XSetClipRectangles (dpy, gc, 0, 0, &r, 1, Unsorted);
	    } else
		XSetClipMask (dpy, gc, None);

	    /* a random call */
	    int k = rint_ (0, NKINDS - 1);
	    if (getenv ("XC_KIND"))
		k = atoi (getenv ("XC_KIND"));
	    if (getenv ("XC_FUNC"))
		p.function = atoi (getenv ("XC_FUNC"));
	    if (getenv ("XC_FUNC"))
		XSetFunction (dpy, gc, p.function);
	    perkind[k]++;
	    auto cx = [&]() { return (rint_ (-30, W + 30)); };
	    auto cy = [&]() { return (rint_ (-30, H + 30)); };
	    int n = rint_ (1, 8);
	    std::vector<int> a;
	    switch (k) {
	    case 0: { int x = cx(), y = cy(), w = rint_ (0, 90), h = rint_ (0, 70);
		XFillRectangle (dpy, pm, gc, x, y, w, h); cv.fillRectangle (p, x, y, w, h); break; }
	    case 1: case 3: {
		std::vector<XRectangle> r;
		for (int i = 0; i < n; i++) {
		    XRectangle q = {(short)cx(), (short)cy(), (unsigned short)rint_ (0, 60), (unsigned short)rint_ (0, 50)};
		    r.push_back (q);
		    a.insert (a.end(), {q.x, q.y, q.width, q.height});
		}
		if (k == 1) { XFillRectangles (dpy, pm, gc, r.data(), n); cv.fillRectangles (p, a); }
		else { XDrawRectangles (dpy, pm, gc, r.data(), n); cv.drawRectangles (p, a); }
		break; }
	    case 2: { int x = cx(), y = cy(), w = rint_ (0, 90), h = rint_ (0, 70);
		XDrawRectangle (dpy, pm, gc, x, y, w, h); cv.drawRectangle (p, x, y, w, h); break; }
	    case 4: { int x1 = cx(), y1 = cy(), x2 = cx(), y2 = cy();
		if (rnd() % 4 == 0) x2 = x1; else if (rnd() % 4 == 0) y2 = y1;
		XDrawLine (dpy, pm, gc, x1, y1, x2, y2); cv.drawLine (p, x1, y1, x2, y2); break; }
	    case 5: case 8: case 13: {
		int mode = rnd() % 4 == 0 ? CoordModePrevious : CoordModeOrigin;
		std::vector<XPoint> pt;
		n += 1;
		for (int i = 0; i < n; i++) {
		    XPoint q;
		    if (mode == CoordModePrevious && i > 0) { q.x = (short)rint_ (-40, 40); q.y = (short)rint_ (-40, 40); }
		    else { q.x = (short)cx(); q.y = (short)cy(); }
		    pt.push_back (q);
		    a.insert (a.end(), {q.x, q.y});
		}
		if (k == 5) { XDrawLines (dpy, pm, gc, pt.data(), n, mode); cv.drawLines (p, a, mode); }
		else if (k == 8) { XDrawPoints (dpy, pm, gc, pt.data(), n, mode); cv.drawPoints (p, a, mode); }
		else { int sh = n == 3 ? rint_ (0, 2) : Complex;	/* Convex on a polygon that is not: undefined in X */
		    XFillPolygon (dpy, pm, gc, pt.data(), n, sh, mode); cv.fillPolygon (p, a, sh, mode); }
		break; }
	    case 6: {
		std::vector<XSegment> s;
		for (int i = 0; i < n; i++) {
		    XSegment q = {(short)cx(), (short)cy(), (short)cx(), (short)cy()};
		    s.push_back (q);
		    a.insert (a.end(), {q.x1, q.y1, q.x2, q.y2});
		}
		XDrawSegments (dpy, pm, gc, s.data(), n); cv.drawSegments (p, a); break; }
	    case 7: { int x = rint_ (-2, W + 1), y = rint_ (-2, H + 1);
		XDrawPoint (dpy, pm, gc, x, y); cv.drawPoint (p, x, y); break; }
	    case 9: case 10: case 11: case 12: {
		std::vector<XArc> r;
		int m = (k == 9 || k == 11) ? 1 : n;
		for (int i = 0; i < m; i++) {
		    XArc q;
		    q.x = (short)cx(); q.y = (short)cy();
		    q.width = (unsigned short)rint_ (0, 80); q.height = rnd() % 3 ? (unsigned short)rint_ (0, 60) : q.width;
		    q.angle1 = (short)(rnd() % 2 ? 0 : rint_ (-23040, 23040));
		    q.angle2 = (short)(rnd() % 2 ? 23040 : rint_ (-23040, 23040));
		    r.push_back (q);
		    a.insert (a.end(), {q.x, q.y, q.width, q.height, q.angle1, q.angle2});
		}
		const XArc &q = r[0];
		if (k == 9) { XDrawArc (dpy, pm, gc, q.x, q.y, q.width, q.height, q.angle1, q.angle2);
		    cv.drawArc (p, q.x, q.y, q.width, q.height, q.angle1, q.angle2); }
		else if (k == 11) { XFillArc (dpy, pm, gc, q.x, q.y, q.width, q.height, q.angle1, q.angle2);
		    cv.fillArc (p, q.x, q.y, q.width, q.height, q.angle1, q.angle2); }
		else if (k == 10) { XDrawArcs (dpy, pm, gc, r.data(), m); cv.drawArcs (p, a); }
		else { XFillArcs (dpy, pm, gc, r.data(), m); cv.fillArcs (p, a); }
		break; }
	    case 14: case 15: {
		char s[40];
		int len = rint_ (0, 30);
		for (int i = 0; i < len; i++)
		    s[i] = (char)(rnd() % 3 ? rint_ (32, 126) : rint_ (0, 255));
		int x = rint_ (-40, W), y = rint_ (-10, H + 10);
		if (k == 14) { XDrawString (dpy, pm, gc, x, y, s, len); cv.drawString (p, x, y, s, len); }
		else { XDrawImageString (dpy, pm, gc, x, y, s, len); cv.drawImageString (p, x, y, s, len); }
		/* and XTextExtents */
		int dir, as, de;
		XCharStruct o;
		XTextExtents (xf[fi], s, len, &dir, &as, &de, &o);
		XTextExtent e = XCanvas::textExtents (fonts[fi], s, len);
		if (as != e.ascent || de != e.descent || o.lbearing != e.lbearing || o.rbearing != e.rbearing
			|| o.width != e.width || o.ascent != e.cascent || o.descent != e.cdescent) {
		    if (extbad++ < 10)
			printf ("case %d: XTextExtents %s differs\n", c, fonts[fi]);
		}
		break; }
	    case 16: { int x = cx(), y = cy(), w = rint_ (1, 50), h = rint_ (1, 40);
		std::vector<uint32_t> px ((size_t)w*h);
		XImage *im = XCreateImage (dpy, DefaultVisual (dpy, scr), 24, ZPixmap, 0,
				(char *)malloc ((size_t)w*h*4), w, h, 32, 0);
		for (int j = 0; j < h; j++)
		    for (int i = 0; i < w; i++) {
			uint32_t pv = rnd() & 0xffffff;
			px[(size_t)j*w + i] = pv;
			XPutPixel (im, i, j, pv);
		    }
		XPutImage (dpy, pm, gc, im, 0, 0, x, y, w, h); cv.putImage (p, x, y, w, h, px.data());
		XDestroyImage (im);
		break; }
	    }

	    XImage *got = XGetImage (dpy, pm, 0, 0, W, H, AllPlanes, ZPixmap);
	    int diff = 0, fx = -1, fy = -1;
	    for (int y = 0; y < H; y++)
		for (int x = 0; x < W; x++)
		    if ((XGetPixel (got, x, y) & 0xffffff) != cv.pixel (x, y)) {
			if (!diff++) { fx = x; fy = y; }
		    }
	    if (diff) {
		badkind[k]++;
		if (bad++ < 40)
		    printf ("case %d %s: %d pixels differ (first %d,%d: X %06lx, XCanvas %06x) func %d lw %d ls %d cap %d"
			    " join %d clip %d font %s\n", c, kinds[k], diff, fx, fy, XGetPixel (got, fx, fy) & 0xffffff,
			    cv.pixel (fx, fy), p.function, p.lineWidth, p.lineStyle, p.capStyle, p.joinStyle,
			    p.clipped, fonts[fi]);
		if (getenv ("XC_VERBOSE")) {
		    printf ("   args:");
		    for (int q : a)
			printf (" %d", q);
		    printf ("\n   diff:");
		    int m = 0;
		    for (int y = 0; y < H; y++)
			for (int x = 0; x < W; x++)
			    if ((XGetPixel (got, x, y) & 0xffffff) != cv.pixel (x, y) && m++ < 12)
				printf (" %d,%d", x, y);
		    printf ("\n");
		}
	    }
	    XDestroyImage (got);
	    XDestroyImage (bi);
	}
	printf ("%d cases:", ncases);
	for (int k = 0; k < NKINDS; k++)
	    printf (" %s %d%s", kinds[k], perkind[k], badkind[k] ? "!" : "");
	printf ("\n%d cases differ, %d text extents differ\n", bad, extbad);
	printf ("XCANVAS_TEST RESULT: %s\n", bad || extbad ? "FAIL" : "PASS");
	XCloseDisplay (dpy);
	return (bad || extbad ? 1 : 0);
}
