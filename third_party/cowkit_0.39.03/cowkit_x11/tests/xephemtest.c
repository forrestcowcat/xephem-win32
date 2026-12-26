/*
 * xephemtest -- the Xlib calls CowKit 0.37.23.01 adds, found missing while porting XEphem 4.3.0 to
 * C++17 (requested by Forrest Cowcat): XQueryTextExtents (with a font and with XGContextFromGC),
 * XCopyGC, XDrawPoints, XDrawRectangles; XGContextFromGC and XGetSubImage (found when linking XEphem).  Every check holds against a real X server too: build
 * it with the real libX11 and run it on Xvfb to see the same "XEPHEMTEST RESULT: PASS".
 *   - XQueryTextExtents gives what XTextExtents works out from XQueryFont's table; a GContext
 *     stands for its GC's font, and for the server's default font ("fixed") when it has none;
 *   - XCopyGC copies the components in the mask and nothing else, a clip list included;
 *   - XDrawPoints draws what XDrawPoint draws point by point (CoordModeOrigin / CoordModePrevious);
 *   - XDrawRectangles draws what XDrawRectangle draws one by one (thin, wide, dashed);
 *   - XGetSubImage puts XGetImage's pixels into another image at dest_x, dest_y.
 *
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see CowKit's LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * Third-party libraries: libX11 from X.Org (MIT/X11 licence).
 */
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <stdio.h>
#include <string.h>

static Display *dpy;
static Window root;
static int failures = 0, passes = 0;

static void check(int ok, const char *what)
{
    printf("%s  %s\n", ok ? "ok  " : "FAIL", what);
    if (ok)
        ++passes;
    else
        ++failures;
}

static int sameChar(const XCharStruct *a, const XCharStruct *b)
{
    return a->lbearing == b->lbearing && a->rbearing == b->rbearing && a->width == b->width &&
           a->ascent == b->ascent && a->descent == b->descent;
}

/* ---- XQueryTextExtents */
static void textExtents(void)
{
    static const char *names[] = { "fixed", "6x13", "9x15", "-misc-fixed-bold-r-normal--13-120-75-75-c-70-iso8859-1" };
    static const char *texts[] = { "W", "Saturn", "M 31  -12:34", "", "\x7f\x80 xyz" };
    char what[160];
    int i, j;
    for (i = 0; i < 4; ++i) {
        XFontStruct *fs = XLoadQueryFont(dpy, names[i]);
        GC gc;
        if (!fs) {
            snprintf(what, sizeof what, "XLoadQueryFont %s", names[i]);
            check(0, what);
            continue;
        }
        gc = XCreateGC(dpy, root, 0, NULL);
        XSetFont(dpy, gc, fs->fid);
        for (j = 0; j < 5; ++j) {
            int n = (int) strlen(texts[j]), d1, a1, s1, d2, a2, s2, d3, a3, s3;
            XCharStruct o1, o2, o3;
            Status r2, r3;
            memset(&o1, 0, sizeof o1);
            memset(&o2, 0x55, sizeof o2);
            memset(&o3, 0x55, sizeof o3);
            XTextExtents(fs, texts[j], n, &d1, &a1, &s1, &o1);
            r2 = XQueryTextExtents(dpy, fs->fid, texts[j], n, &d2, &a2, &s2, &o2);
            r3 = XQueryTextExtents(dpy, XGContextFromGC(gc), texts[j], n, &d3, &a3, &s3, &o3);
            snprintf(what, sizeof what, "XQueryTextExtents %s \"%s\": font id = XTextExtents (width %d)", names[i],
                     texts[j], o1.width);
            check(r2 && d1 == d2 && a1 == a2 && s1 == s2 && sameChar(&o1, &o2), what);
            snprintf(what, sizeof what, "XQueryTextExtents %s \"%s\": XGContextFromGC = font id", names[i], texts[j]);
            check(r3 && d1 == d3 && a1 == a3 && s1 == s3 && sameChar(&o1, &o3), what);
        }
        XFreeGC(dpy, gc);
        XFreeFont(dpy, fs);
    }
    /* a GC with no font: the server's default font */
    {
        XFontStruct *fx = XLoadQueryFont(dpy, "fixed");
        GC gc = XCreateGC(dpy, root, 0, NULL);
        int d1, a1, s1, d2, a2, s2;
        XCharStruct o1, o2;
        Status r;
        XFontStruct *q = XQueryFont(dpy, XGContextFromGC(gc));
        XTextExtents(fx, "Moon", 4, &d1, &a1, &s1, &o1);
        r = XQueryTextExtents(dpy, XGContextFromGC(gc), "Moon", 4, &d2, &a2, &s2, &o2);
        check(r && a1 == a2 && s1 == s2 && sameChar(&o1, &o2), "XQueryTextExtents: a GC with no font uses \"fixed\"");
        check(q && q->ascent == fx->ascent && q->max_bounds.width == fx->max_bounds.width,
              "XQueryFont(XGContextFromGC): the GC's font");
        if (q)
            XFreeFontInfo(NULL, q, 1);
        XFreeGC(dpy, gc);
        XFreeFont(dpy, fx);
    }
}

/* ---- XCopyGC */
static unsigned long pixelAt(Pixmap p, int x, int y)
{
    XImage *im = XGetImage(dpy, p, x, y, 1, 1, AllPlanes, ZPixmap);
    unsigned long v = im ? XGetPixel(im, 0, 0) : 0xdeadbeef;
    if (im)
        XDestroyImage(im);
    return v;
}

static void copyGC(void)
{
    XGCValues v, s, d;
    GC src, dst;
    Pixmap p = XCreatePixmap(dpy, root, 40, 40, (unsigned) DefaultDepth(dpy, DefaultScreen(dpy)));
    XRectangle clip = { 10, 10, 5, 5 };
    v.foreground = 0x123456;
    v.background = 0x654321;
    v.function = GXxor;
    v.line_width = 7;
    v.line_style = LineOnOffDash;
    v.plane_mask = 0x00ffff;
    src = XCreateGC(dpy, p, GCForeground | GCBackground | GCFunction | GCLineWidth | GCLineStyle | GCPlaneMask, &v);
    dst = XCreateGC(dpy, p, 0, NULL);
    XCopyGC(dpy, src, GCForeground | GCFunction | GCPlaneMask, dst);
    XGetGCValues(dpy, src, GCForeground | GCBackground | GCFunction | GCLineWidth | GCLineStyle | GCPlaneMask, &s);
    XGetGCValues(dpy, dst, GCForeground | GCBackground | GCFunction | GCLineWidth | GCLineStyle | GCPlaneMask, &d);
    check(d.foreground == s.foreground && d.function == s.function && d.plane_mask == s.plane_mask,
          "XCopyGC: foreground, function, plane mask copied");
    check(d.background == 1 && d.line_width == 0 && d.line_style == LineSolid,
          "XCopyGC: background, line width, line style left (not in the mask)");

    /* drawing with the copy: GXxor of 0x123456 over 0, through plane mask 0x00ffff */
    {
        GC clr = XCreateGC(dpy, p, 0, NULL);
        XSetForeground(dpy, clr, 0);
        XFillRectangle(dpy, p, clr, 0, 0, 40, 40);
        XDrawPoint(dpy, p, dst, 3, 3);
        check((pixelAt(p, 3, 3) & 0xffffff) == 0x003456, "XCopyGC: the copy draws with the copied function / plane mask");
        /* a clip list goes with GCClipMask */
        XSetClipRectangles(dpy, src, 0, 0, &clip, 1, Unsorted);
        XSetFunction(dpy, src, GXcopy);
        XSetPlaneMask(dpy, src, AllPlanes);
        XSetForeground(dpy, src, 0xffffff);
        XCopyGC(dpy, src, GCClipMask | GCClipXOrigin | GCClipYOrigin | GCFunction | GCPlaneMask | GCForeground, dst);
        XFillRectangle(dpy, p, clr, 0, 0, 40, 40);
        XFillRectangle(dpy, p, dst, 0, 0, 40, 40);
        check((pixelAt(p, 12, 12) & 0xffffff) == 0xffffff && (pixelAt(p, 2, 2) & 0xffffff) == 0 &&
              (pixelAt(p, 15, 15) & 0xffffff) == 0, "XCopyGC: the clip rectangles go with GCClipMask");
        XFreeGC(dpy, clr);
    }
    XFreeGC(dpy, src);
    XFreeGC(dpy, dst);
    XFreePixmap(dpy, p);
}

/* ---- XDrawPoints / XDrawRectangles: the same pixels as the one-at-a-time calls */
static int samePixmaps(Pixmap a, Pixmap b, int w, int h)
{
    XImage *ia = XGetImage(dpy, a, 0, 0, (unsigned) w, (unsigned) h, AllPlanes, ZPixmap);
    XImage *ib = XGetImage(dpy, b, 0, 0, (unsigned) w, (unsigned) h, AllPlanes, ZPixmap);
    int x, y, diff = 0, lit = 0;
    for (y = 0; y < h; ++y)
        for (x = 0; x < w; ++x) {
            unsigned long pa = XGetPixel(ia, x, y), pb = XGetPixel(ib, x, y);
            if (pa != pb)
                ++diff;
            if (pa)
                ++lit;
        }
    XDestroyImage(ia);
    XDestroyImage(ib);
    return diff == 0 && lit > 0;
}

static void pointsAndRects(void)
{
    enum { W = 120, H = 100 };
    unsigned depth = (unsigned) DefaultDepth(dpy, DefaultScreen(dpy));
    Pixmap a = XCreatePixmap(dpy, root, W, H, depth), b = XCreatePixmap(dpy, root, W, H, depth);
    GC gc = XCreateGC(dpy, a, 0, NULL), clr = XCreateGC(dpy, a, 0, NULL);
    XPoint pts[6] = { { 5, 5 }, { 3, 0 }, { 0, 4 }, { -2, -1 }, { 50, 50 }, { 1, 1 } };
    XRectangle rs[4] = { { 4, 4, 20, 10 }, { 30, 8, 1, 1 }, { 40, 30, 50, 40 }, { 10, 60, 0, 0 } };
    char what[96];
    int i, k, x, y;
    XSetForeground(dpy, clr, 0);
    XSetForeground(dpy, gc, 0xffffff);

    for (k = 0; k < 2; ++k) {
        int mode = k ? CoordModePrevious : CoordModeOrigin;
        XFillRectangle(dpy, a, clr, 0, 0, W, H);
        XFillRectangle(dpy, b, clr, 0, 0, W, H);
        XDrawPoints(dpy, a, gc, pts, 6, mode);
        for (i = 0, x = 0, y = 0; i < 6; ++i) {
            if (mode == CoordModePrevious && i > 0) {
                x += pts[i].x;
                y += pts[i].y;
            } else {
                x = pts[i].x;
                y = pts[i].y;
            }
            XDrawPoint(dpy, b, gc, x, y);
        }
        snprintf(what, sizeof what, "XDrawPoints %s = XDrawPoint one by one", k ? "CoordModePrevious" : "CoordModeOrigin");
        check(samePixmaps(a, b, W, H), what);
    }
    check((pixelAt(a, 8, 9) & 0xffffff) == 0xffffff && (pixelAt(a, 57, 59) & 0xffffff) == 0xffffff,
          "XDrawPoints CoordModePrevious: (5,5)+(3,0)+(0,4) = (8,9) ... (57,59)");

    for (k = 0; k < 3; ++k) {
        XGCValues v;
        v.line_width = k == 0 ? 0 : 5;
        v.line_style = k == 2 ? LineOnOffDash : LineSolid;
        XChangeGC(dpy, gc, GCLineWidth | GCLineStyle, &v);
        XFillRectangle(dpy, a, clr, 0, 0, W, H);
        XFillRectangle(dpy, b, clr, 0, 0, W, H);
        XDrawRectangles(dpy, a, gc, rs, 4);
        for (i = 0; i < 4; ++i)
            XDrawRectangle(dpy, b, gc, rs[i].x, rs[i].y, rs[i].width, rs[i].height);
        snprintf(what, sizeof what, "XDrawRectangles = XDrawRectangle one by one (%s)",
                 k == 0 ? "thin" : k == 1 ? "width 5" : "width 5, dashed");
        check(samePixmaps(a, b, W, H), what);
    }
    XFreeGC(dpy, gc);
    XFreeGC(dpy, clr);
    XFreePixmap(dpy, a);
    XFreePixmap(dpy, b);
}

/* ---- XGetSubImage: XGetImage's pixels, put into another image at dest_x, dest_y */
static void subImage(void)
{
    unsigned depth = (unsigned) DefaultDepth(dpy, DefaultScreen(dpy));
    Pixmap p = XCreatePixmap(dpy, root, 30, 20, depth);
    GC gc = XCreateGC(dpy, p, 0, NULL);
    XImage *whole, *dest;
    int x, y, bad = 0;
    XSetForeground(dpy, gc, 0x102030);
    XFillRectangle(dpy, p, gc, 0, 0, 30, 20);
    XSetForeground(dpy, gc, 0xa0b0c0);
    XFillRectangle(dpy, p, gc, 5, 4, 7, 6);
    XSetForeground(dpy, gc, 0xffffff);
    XDrawLine(dpy, p, gc, 0, 19, 29, 0);
    whole = XGetImage(dpy, p, 0, 0, 30, 20, AllPlanes, ZPixmap);
    dest = XGetImage(dpy, p, 0, 0, 30, 20, AllPlanes, ZPixmap);   /* the same size, then overwritten */
    for (y = 0; y < 20; ++y)
        for (x = 0; x < 30; ++x)
            XPutPixel(dest, x, y, 0);
    check(XGetSubImage(dpy, p, 3, 2, 12, 9, AllPlanes, ZPixmap, dest, 10, 8) == dest, "XGetSubImage returns dest_image");
    for (y = 0; y < 20; ++y)
        for (x = 0; x < 30; ++x) {
            int in = x >= 10 && x < 22 && y >= 8 && y < 17;
            unsigned long want = in ? XGetPixel(whole, x - 10 + 3, y - 8 + 2) : 0;
            if (XGetPixel(dest, x, y) != want)
                ++bad;
        }
    check(bad == 0, "XGetSubImage: (3,2) 12 x 9 lands at (10,8), the rest untouched");
    XDestroyImage(whole);
    XDestroyImage(dest);
    XFreeGC(dpy, gc);
    XFreePixmap(dpy, p);
}

int main(void)
{
    dpy = XOpenDisplay(NULL);
    if (!dpy) {
        printf("XEPHEMTEST RESULT: FAIL (no display)\n");
        return 1;
    }
    root = DefaultRootWindow(dpy);
    textExtents();
    copyGC();
    pointsAndRects();
    subImage();
    printf("%d ok, %d failed\nXEPHEMTEST RESULT: %s\n", passes, failures, failures ? "FAIL" : "PASS");
    XCloseDisplay(dpy);
    return failures ? 1 : 0;
}
