/*
 * xfilltest -- [patched] CowKit 0.37.14 (tier 3a-M3), requested by Forrest Cowcat.
 * Every combination of what an X fill or copy can carry, checked pixel by pixel against X's own
 * rules computed here in plain C (the protocol's definitions, not any drawing library's):
 *   XFillRectangles  16 GC functions x {FillSolid, FillTiled, FillStippled, FillOpaqueStippled}
 *                    x {all planes, a plane mask} x {no clip, clip rectangles, a clip mask}
 *   XCopyArea, XCopyPlane, XPutImage   16 functions x {all planes, a plane mask} x the three clips
 * on a 24-bit pixmap that starts with made-up pixels.  Any backend must pass it: QPainter (3b), GDI
 * (3a), and with COWKIT_X11_GDI_CHECK=1 the GDI calls are also compared with QPainter's.
 * Prints "XFILLTEST RESULT: PASS (n cases)" or the first differing pixels and FAIL.
 *
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see CowKit's LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * Third-party libraries: libX11 from X.Org (MIT/X11 licence, its COPYING in the libX11 tree given as
 * COWKIT_X11_LIBX11_DIR).
 *
 * 如果我是dj 你会爱我吗
 * If I were a DJ, would you love me?
 *
 * @forrestcowcat | Spotify: ... | ASOT 1251: ...
 * https://open.spotify.com/artist/3eb84Zpkfx3p3G3XPa1Gjz
 * https://www.youtube.com/watch?v=rkD7QUqlqDw
 * "To John Ioannidis, your code fire burns forever in this repository."
 */
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define W 64
#define H 48
#define TW 7     /* tile */
#define TH 5
#define SW 5     /* stipple */
#define SH 6
#define TSX 3    /* tile / stipple origin */
#define TSY 2
#define CMX 2    /* clip origin */
#define CMY 1

static Display *dpy;
static Window root;
static int failures = 0, cases = 0, printed = 0;
static unsigned long rnd = 12345;

static unsigned long next(void)
{
    rnd = rnd * 1103515245u + 12345u;
    return (rnd >> 8) & 0xffffffu;
}

static unsigned long func(int f, unsigned long s, unsigned long d)
{
    switch (f) {
    case GXclear: return 0;
    case GXand: return s & d;
    case GXandReverse: return s & ~d;
    case GXcopy: return s;
    case GXandInverted: return ~s & d;
    case GXnoop: return d;
    case GXxor: return s ^ d;
    case GXor: return s | d;
    case GXnor: return ~(s | d);
    case GXequiv: return ~(s ^ d);
    case GXinvert: return ~d;
    case GXorReverse: return s | ~d;
    case GXcopyInverted: return ~s;
    case GXorInverted: return ~s | d;
    case GXnand: return ~(s & d);
    default: return ~0ul;   /* GXset */
    }
}

static unsigned long D0[H][W], TILE[TH][TW], SRC[H][W];
static unsigned char STIP[SH][SW], CMASK[H][W], PLANE[H][W];
static const XRectangle clipRects[2] = { { 4, 3, 20, 30 }, { 30, 10, 25, 20 } };   /* relative to the clip origin */

static int clipped(int clip, int x, int y)   /* 1: (x, y) may be drawn */
{
    int cx = x - CMX, cy = y - CMY, i;
    if (clip == 0)
        return 1;
    if (clip == 1) {
        for (i = 0; i < 2; ++i)
            if (cx >= clipRects[i].x && cy >= clipRects[i].y && cx < clipRects[i].x + clipRects[i].width &&
                cy < clipRects[i].y + clipRects[i].height)
                return 1;
        return 0;
    }
    return cx >= 0 && cy >= 0 && cx < W && cy < H && CMASK[cy][cx];
}

static Pixmap makeBitmap(int w, int h, const unsigned char *bits01)
{
    int stride = (w + 7) / 8, x, y;
    char *data = calloc((size_t)stride * (size_t)h, 1);
    Pixmap p;
    for (y = 0; y < h; ++y)
        for (x = 0; x < w; ++x)
            if (bits01[y * w + x])
                data[y * stride + x / 8] |= (char)(1 << (x % 8));   /* XYBitmap, LSBFirst as X's bitmap data */
    p = XCreateBitmapFromData(dpy, root, data, (unsigned)w, (unsigned)h);
    free(data);
    return p;
}

static void putAll(Drawable d, unsigned long (*px)[W], int w, int h, int rowLen)
{
    XImage *im = XCreateImage(dpy, DefaultVisual(dpy, DefaultScreen(dpy)), 24, ZPixmap, 0, NULL, (unsigned)w, (unsigned)h, 32, 0);
    GC gc = XCreateGC(dpy, d, 0, NULL);
    int x, y;
    im->data = malloc((size_t)im->bytes_per_line * (size_t)h);
    for (y = 0; y < h; ++y)
        for (x = 0; x < w; ++x)
            XPutPixel(im, x, y, ((unsigned long *)px)[y * rowLen + x]);
    XPutImage(dpy, d, gc, im, 0, 0, 0, 0, (unsigned)w, (unsigned)h);
    XDestroyImage(im);
    XFreeGC(dpy, gc);
}

static void compare(Pixmap d, unsigned long (*want)[W], const char *what)
{
    XImage *im = XGetImage(dpy, d, 0, 0, W, H, AllPlanes, ZPixmap);
    int x, y, bad = 0;
    ++cases;
    for (y = 0; y < H; ++y)
        for (x = 0; x < W; ++x) {
            unsigned long got = XGetPixel(im, x, y) & 0xffffffu;
            if (got != (want[y][x] & 0xffffffu)) {
                if (!bad && printed < 20) {
                    printf("  %s: pixel %d,%d is %06lx, X's rule gives %06lx\n", what, x, y, got, want[y][x] & 0xffffffu);
                    ++printed;
                }
                ++bad;
            }
        }
    if (bad) {
        ++failures;
        printf("  %s: %d pixels differ\n", what, bad);
    }
    XDestroyImage(im);
}

static void setClip(GC gc, int clip, Pixmap cmask)
{
    if (clip == 0)
        XSetClipMask(dpy, gc, None);
    else if (clip == 1)
        XSetClipRectangles(dpy, gc, CMX, CMY, (XRectangle *)clipRects, 2, Unsorted);
    else {
        XSetClipMask(dpy, gc, cmask);
        XSetClipOrigin(dpy, gc, CMX, CMY);
    }
}

int main(void)
{
    static unsigned long want[H][W];
    static const char *fillNames[4] = { "solid", "tiled", "stippled", "opaque-stippled" };
    static const char *clipNames[3] = { "no clip", "clip rectangles", "clip mask" };
    const unsigned long fg = 0x3c9a51, bg = 0xd2177e, pmask = 0xf0ff0f;
    Pixmap dst, tile, stip, cmask, src, plane;
    GC gc;
    int f, fs, pm, clip, x, y;
    unsigned long allP = 0xffffffu;
    unsigned long tilePix[TH][W];
    unsigned char stipBits[SH * SW], cmBits[H * W], plBits[H * W];

    dpy = XOpenDisplay(NULL);
    if (!dpy) {
        printf("XFILLTEST RESULT: FAIL (no display)\n");
        return 1;
    }
    root = DefaultRootWindow(dpy);
    for (y = 0; y < H; ++y)
        for (x = 0; x < W; ++x) {
            D0[y][x] = next();
            SRC[y][x] = next();
            CMASK[y][x] = (unsigned char)(((x * 7 + y * 3) % 5) < 3);
            PLANE[y][x] = (unsigned char)(((x ^ y) & 3) == 1);
            cmBits[y * W + x] = CMASK[y][x];
            plBits[y * W + x] = PLANE[y][x];
        }
    for (y = 0; y < TH; ++y)
        for (x = 0; x < TW; ++x)
            TILE[y][x] = tilePix[y][x] = next();
    for (y = 0; y < SH; ++y)
        for (x = 0; x < SW; ++x)
            stipBits[y * SW + x] = STIP[y][x] = (unsigned char)(((x + 2 * y) % 3) == 0);

    dst = XCreatePixmap(dpy, root, W, H, 24);
    src = XCreatePixmap(dpy, root, W, H, 24);
    tile = XCreatePixmap(dpy, root, TW, TH, 24);
    putAll(tile, tilePix, TW, TH, W);
    putAll(src, SRC, W, H, W);
    stip = makeBitmap(SW, SH, stipBits);
    cmask = makeBitmap(W, H, cmBits);
    plane = makeBitmap(W, H, plBits);
    gc = XCreateGC(dpy, dst, 0, NULL);
    XSetForeground(dpy, gc, fg);
    XSetBackground(dpy, gc, bg);
    XSetTile(dpy, gc, tile);
    XSetStipple(dpy, gc, stip);
    XSetTSOrigin(dpy, gc, TSX, TSY);
    XSetGraphicsExposures(dpy, gc, False);

    /* ---- XFillRectangles */
    for (f = 0; f < 16; ++f)
        for (fs = 0; fs < 4; ++fs)
            for (pm = 0; pm < 2; ++pm)
                for (clip = 0; clip < 3; ++clip) {
                    static const XRectangle r[2] = { { 5, 4, 40, 30 }, { 20, 25, 40, 20 } };   /* overlapping: X draws the overlap twice */
                    char what[160];
                    unsigned long p = pm ? pmask : allP;
                    int i;
                    putAll(dst, D0, W, H, W);
                    memcpy(want, D0, sizeof want);
                    for (i = 0; i < 2; ++i)
                        for (y = r[i].y; y < r[i].y + r[i].height && y < H; ++y)
                            for (x = r[i].x; x < r[i].x + r[i].width && x < W; ++x) {
                                unsigned long s;
                                if (!clipped(clip, x, y))
                                    continue;
                                if (fs == 0)
                                    s = fg;
                                else if (fs == 1)
                                    s = TILE[(((y - TSY) % TH) + TH) % TH][(((x - TSX) % TW) + TW) % TW];
                                else {
                                    int on = STIP[(((y - TSY) % SH) + SH) % SH][(((x - TSX) % SW) + SW) % SW];
                                    if (fs == 2 && !on)
                                        continue;
                                    s = on ? fg : bg;
                                }
                                want[y][x] = ((want[y][x] & ~p) | (func(f, s, want[y][x]) & p)) & 0xffffffu;
                            }
                    XSetFunction(dpy, gc, f);
                    XSetPlaneMask(dpy, gc, p);
                    XSetFillStyle(dpy, gc, fs == 0 ? FillSolid : fs == 1 ? FillTiled : fs == 2 ? FillStippled : FillOpaqueStippled);
                    setClip(gc, clip, cmask);
                    XFillRectangles(dpy, dst, gc, (XRectangle *)r, 2);
                    snprintf(what, sizeof what, "XFillRectangles function %d, %s, %s, %s", f, fillNames[fs], pm ? "plane mask" : "all planes", clipNames[clip]);
                    compare(dst, want, what);
                }
    XSetFillStyle(dpy, gc, FillSolid);

    /* ---- XCopyArea (src -> dst, 8,6 from 3,2), XCopyPlane (plane bitmap), XPutImage */
    for (f = 0; f < 16; ++f)
        for (pm = 0; pm < 2; ++pm)
            for (clip = 0; clip < 3; ++clip) {
                int kind;
                unsigned long p = pm ? pmask : allP;
                XSetFunction(dpy, gc, f);
                XSetPlaneMask(dpy, gc, p);
                setClip(gc, clip, cmask);
                for (kind = 0; kind < 3; ++kind) {
                    char what[160];
                    const int sx = 3, sy = 2, w = 50, h = 36, dx = 8, dy = 6;
                    putAll(dst, D0, W, H, W);
                    memcpy(want, D0, sizeof want);
                    for (y = 0; y < h; ++y)
                        for (x = 0; x < w; ++x) {
                            int X = dx + x, Y = dy + y;
                            unsigned long s;
                            if (X >= W || Y >= H || !clipped(clip, X, Y))
                                continue;
                            if (kind == 0)
                                s = SRC[sy + y][sx + x];
                            else if (kind == 1)
                                s = PLANE[sy + y][sx + x] ? fg : bg;
                            else
                                s = SRC[y][x];
                            want[Y][X] = ((want[Y][X] & ~p) | (func(f, s, want[Y][X]) & p)) & 0xffffffu;
                        }
                    if (kind == 0) {
                        XCopyArea(dpy, src, dst, gc, sx, sy, (unsigned)w, (unsigned)h, dx, dy);
                    } else if (kind == 1) {
                        XCopyPlane(dpy, plane, dst, gc, sx, sy, (unsigned)w, (unsigned)h, dx, dy, 1);
                    } else {
                        XImage *im = XCreateImage(dpy, DefaultVisual(dpy, DefaultScreen(dpy)), 24, ZPixmap, 0, NULL, (unsigned)w, (unsigned)h, 32, 0);
                        im->data = malloc((size_t)im->bytes_per_line * (size_t)h);
                        for (y = 0; y < h; ++y)
                            for (x = 0; x < w; ++x)
                                XPutPixel(im, x, y, SRC[y][x]);
                        XPutImage(dpy, dst, gc, im, 0, 0, dx, dy, (unsigned)w, (unsigned)h);
                        XDestroyImage(im);
                    }
                    snprintf(what, sizeof what, "%s function %d, %s, %s", kind == 0 ? "XCopyArea" : kind == 1 ? "XCopyPlane" : "XPutImage",
                             f, pm ? "plane mask" : "all planes", clipNames[clip]);
                    compare(dst, want, what);
                }
            }

    XFreeGC(dpy, gc);
    XFreePixmap(dpy, dst);
    XFreePixmap(dpy, src);
    XFreePixmap(dpy, tile);
    XFreePixmap(dpy, stip);
    XFreePixmap(dpy, cmask);
    XFreePixmap(dpy, plane);
    XCloseDisplay(dpy);
    if (failures)
        printf("XFILLTEST RESULT: FAIL (%d of %d cases)\n", failures, cases);
    else
        printf("XFILLTEST RESULT: PASS (%d cases)\n", cases);
    return failures ? 1 : 0;
}
