/*
 * xdifftest -- X11 drawing semantics, compared pixel by pixel with a real X server (tier 3b M4.5,
 * requested by Forrest Cowcat). Differential testing: the same drawing code runs
 *   - linked with the real libX11 against a real X server (Xvfb on Linux), which writes the
 *     reference pictures (tests/xdiff_ref/<case>.bmp, kept in the tree), and
 *   - linked with cowkit_x11 (any backend: Qt raster now; GDI, GPU later), which compares
 *     its pixels with those pictures.
 * Pixels are compared as RGB values read back with XGetImage / XGetPixel and the visual's masks,
 * never as raw memory (byte order, stride and padding differ). Bitmaps (depth 1) as 0 / 255.
 *
 *   xdifftest                         compare with the reference folder built in (XDIFF_REF_DIR,
 *                                     CowKit's cowkit_x11/tests/xdiff_ref), else tests/xdiff_ref
 *   xdifftest --ref DIR --out DIR     other folders
 *   xdifftest --make-reference DIR    write the reference pictures (real X server only)
 *   xdifftest --list                  the cases
 * A failing case writes into the out folder (default xdiff_out): <case>_reference.bmp,
 * <case>_actual.bmp, <case>_diff.bmp (red: different, grey: same), and prints how many pixels
 * differ, the first ones with both colours, and what the case draws with which GC.
 *
 * Priorities (Forrest / ChatGPT, 2026-12-17): P0 GXcopy, GXxor and drawing it twice, the other
 * raster ops, plane masks, clipping, dashes, XCopyArea, windows' ClipByChildren; P1 stipples,
 * tiles, arcs, polygons; P2 text.
 *
 * MSVC build portions Copyright (c) 2026 Forrest Cowcat
 * Written for the Consed 29 Motif builds (tier 3b), requested by Forrest Cowcat.
 * Third-party libraries: libX11 from X.Org (MIT/X11 licence, its COPYING in the libX11 tree given as
 * COWKIT_X11_LIBX11_DIR). Part of CowKit since 0.37.4 (cowkit_x11/tests; MIT, see CowKit's LICENSE).
 *
 * In memory of John Ioannidis, who first tried to bring Consed to Windows.
 */
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef _WIN32
#include <direct.h>
#define MAKE_DIR(d) _mkdir(d)
#else
#include <sys/stat.h>
#define MAKE_DIR(d) mkdir(d, 0755)
#endif

#define W 96
#define H 72

static Display *dpy;
static Window root;
static int depth24;
static int failures = 0, passes = 0;

/* Known differences, the Qt backend's own wide lines and arcs (X: miwideline.c, miarc.c, not
   ported yet): reported as KNOWN while they stay within the pixel count found at 3b-M4.5; more
   than that is a FAIL (something else broke).
   [patched] CowKit 0.37.15 (tier 3a-M4), requested by Forrest Cowcat: none left -- wide lines, wide
   rectangles, filled arcs and zero-width arcs are now drawn by the X server's own mi rasterizers
   (core/mi), and all 25 cases are the X server's pixels.  The table stays (empty) for the next
   difference that has a reason; a case that differs now is a FAIL. */
static const struct { const char *name; int maxPixels; const char *why; } known[] = {
    { "", 0, "" },   /* none (C wants at least one entry; no case is called "") */
};
static int knownCount = 0;

typedef struct {
    const char *name;
    int priority;
    const char *what;            /* what it draws, with which GC: printed when it fails */
    int bitmap;                  /* draws on a depth-1 pixmap */
    void (*draw)(Drawable d, GC gc);
} Case;

/* ---- files: MSVC wants fopen_s (no C4996) */
static FILE *openFile(const char *path, const char *mode)
{
#ifdef _MSC_VER
    FILE *f = NULL;
    if (fopen_s(&f, path, mode) != 0)
        return NULL;
    return f;
#else
    return fopen(path, mode);
#endif
}

static void put16(unsigned char *p, unsigned v) { p[0] = (unsigned char) v; p[1] = (unsigned char) (v >> 8); }
static void put32(unsigned char *p, unsigned long v)
{
    p[0] = (unsigned char) v; p[1] = (unsigned char) (v >> 8);
    p[2] = (unsigned char) (v >> 16); p[3] = (unsigned char) (v >> 24);
}
static unsigned long get32(const unsigned char *p)
{
    return (unsigned long) p[0] | ((unsigned long) p[1] << 8) | ((unsigned long) p[2] << 16) | ((unsigned long) p[3] << 24);
}

/* 24-bit BMP, rgb = W * H values 0xRRGGBB, top row first */
static int writeBmp(const char *path, const unsigned long *rgb)
{
    unsigned char hdr[54];
    int row = (W * 3 + 3) & ~3, x, y;
    unsigned char *line = (unsigned char *) calloc(1, (size_t) row);
    FILE *f = openFile(path, "wb");
    if (!f || !line) {
        if (f)
            fclose(f);
        free(line);
        return 0;
    }
    memset(hdr, 0, sizeof hdr);
    hdr[0] = 'B'; hdr[1] = 'M';
    put32(hdr + 2, 54UL + (unsigned long) row * H);
    put32(hdr + 10, 54);
    put32(hdr + 14, 40);
    put32(hdr + 18, W);
    put32(hdr + 22, H);
    put16(hdr + 26, 1);
    put16(hdr + 28, 24);
    put32(hdr + 34, (unsigned long) row * H);
    fwrite(hdr, 1, sizeof hdr, f);
    for (y = H - 1; y >= 0; y--) {             /* BMP: bottom row first */
        for (x = 0; x < W; x++) {
            unsigned long p = rgb[y * W + x];
            line[x * 3 + 0] = (unsigned char) (p & 0xff);
            line[x * 3 + 1] = (unsigned char) ((p >> 8) & 0xff);
            line[x * 3 + 2] = (unsigned char) ((p >> 16) & 0xff);
        }
        fwrite(line, 1, (size_t) row, f);
    }
    fclose(f);
    free(line);
    return 1;
}

static int readBmp(const char *path, unsigned long *rgb)
{
    unsigned char hdr[54];
    int row = (W * 3 + 3) & ~3, x, y, ok = 1;
    unsigned char *line;
    FILE *f = openFile(path, "rb");
    if (!f)
        return 0;
    if (fread(hdr, 1, sizeof hdr, f) != sizeof hdr || hdr[0] != 'B' || hdr[1] != 'M' ||
        get32(hdr + 18) != W || get32(hdr + 22) != H || hdr[28] != 24) {
        fclose(f);
        return 0;
    }
    fseek(f, (long) get32(hdr + 10), SEEK_SET);
    line = (unsigned char *) malloc((size_t) row);
    for (y = H - 1; y >= 0 && line; y--) {
        if (fread(line, 1, (size_t) row, f) != (size_t) row) {
            ok = 0;
            break;
        }
        for (x = 0; x < W; x++)
            rgb[y * W + x] = ((unsigned long) line[x * 3 + 2] << 16) | ((unsigned long) line[x * 3 + 1] << 8) | line[x * 3];
    }
    free(line);
    fclose(f);
    return ok && line != NULL;
}

/* ---- helpers for the cases. Pixels: the 24-bit TrueColor visual both have, pixel = 0xRRGGBB */
static GC gcFor(Drawable d)
{
    return XCreateGC(dpy, d, 0, NULL);
}

/* Only calls Motif and Consed make (the 3b inventory): XChangeGC where libX11 has a shorthand
   they do not use (XSetPlaneMask, XSetTile, XSetDashes), XDrawPoint for each point */
static void setPlaneMask(GC gc, unsigned long mask)
{
    XGCValues v;
    v.plane_mask = mask;
    XChangeGC(dpy, gc, GCPlaneMask, &v);
}

static void setDash(GC gc, int offset, int length)   /* X's one-value dash list: on and off alike */
{
    XGCValues v;
    v.dash_offset = offset;
    v.dashes = (char) length;
    XChangeGC(dpy, gc, GCDashOffset | GCDashList, &v);
}

static void fill(Drawable d, GC gc, unsigned long pixel, int x, int y, int w, int h)
{
    XSetForeground(dpy, gc, pixel);
    XFillRectangle(dpy, d, gc, x, y, (unsigned) w, (unsigned) h);
}

/* a background with something under every raster op: four colour bands and a grey ramp */
static void bands(Drawable d, GC gc)
{
    static const unsigned long c[4] = { 0xffffff, 0x3366cc, 0xcc3300, 0x000000 };
    int i;
    XGCValues v;
    v.function = GXcopy;
    v.plane_mask = AllPlanes;
    XChangeGC(dpy, gc, GCFunction | GCPlaneMask, &v);
    for (i = 0; i < 4; i++)
        fill(d, gc, c[i], 0, i * (H / 4), W, H / 4);
    for (i = 0; i < W; i += 8)
        fill(d, gc, (unsigned long) (i * 2) * 0x010101UL, i, H - 6, 8, 6);
}

/* ---- P0: GXcopy */
static void c_fill_rects(Drawable d, GC gc)
{
    XRectangle r[3] = { { 5, 5, 20, 10 }, { 30, 8, 1, 1 }, { 40, 20, 50, 40 } };
    fill(d, gc, 0xffffff, 0, 0, W, H);
    XSetForeground(dpy, gc, 0x112233);
    XFillRectangles(dpy, d, gc, r, 3);
    fill(d, gc, 0xff0000, -5, -5, 12, 12);         /* partly outside */
    fill(d, gc, 0x00ff00, W - 4, H - 4, 20, 20);
}

static void c_draw_rects(Drawable d, GC gc)
{
    fill(d, gc, 0xffffff, 0, 0, W, H);
    XSetForeground(dpy, gc, 0x000000);
    XDrawRectangle(dpy, d, gc, 5, 5, 20, 10);       /* zero width: x .. x + w inclusive */
    XDrawRectangle(dpy, d, gc, 30, 5, 0, 0);
    XDrawRectangle(dpy, d, gc, 40, 5, 1, 1);
    XSetLineAttributes(dpy, gc, 3, LineSolid, CapButt, JoinMiter);
    XDrawRectangle(dpy, d, gc, 10, 30, 30, 20);
    XSetLineAttributes(dpy, gc, 4, LineSolid, CapButt, JoinRound);
    XDrawRectangle(dpy, d, gc, 55, 30, 30, 20);
}

static void c_points_segments(Drawable d, GC gc)
{
    XPoint p[5] = { { 2, 2 }, { 10, 3 }, { 94, 70 }, { 0, 71 }, { 50, 36 } };
    XSegment s[4] = { { 5, 10, 90, 10 }, { 5, 15, 5, 60 }, { 10, 20, 80, 60 }, { 80, 20, 20, 65 } };
    int i;
    fill(d, gc, 0xffffff, 0, 0, W, H);
    XSetForeground(dpy, gc, 0x0000ff);
    for (i = 0; i < 5; i++)
        XDrawPoint(dpy, d, gc, p[i].x, p[i].y);
    XSetForeground(dpy, gc, 0x000000);
    XDrawSegments(dpy, d, gc, s, 4);
}

static void c_thin_lines(Drawable d, GC gc)
{
    /* zero-width lines in every octant (X leaves their exact pixels to the server; Consed's
       traces are drawn this way, so the real server's choice is the one to match) */
    int i;
    fill(d, gc, 0xffffff, 0, 0, W, H);
    XSetForeground(dpy, gc, 0x000000);
    for (i = 0; i < 16; i++) {
        int dx = (i % 4) * 7 - 10, dy = (i / 4) * 5 - 8;
        XDrawLine(dpy, d, gc, 48, 36, 48 + dx * 3, 36 + dy * 3);
    }
}

static void c_thin_more(Drawable d, GC gc)
{
    XPoint tri[4] = { { 5, 5 }, { 40, 10 }, { 15, 30 }, { 5, 5 } };
    XPoint tri2[4] = { { 50, 5 }, { 90, 12 }, { 60, 32 }, { 50, 5 } };
    XRectangle clips[2] = { { 0, 0, 70, 20 }, { 0, 20, 96, 52 } };
    XSegment s[3] = { { 5, 40, 40, 40 }, { 5, 44, 40, 60 }, { 45, 40, 45, 70 } };
    XGCValues v;
    bands(d, gc);
    XSetFunction(dpy, gc, GXxor);
    XSetForeground(dpy, gc, 0xffffff);
    XDrawLines(dpy, d, gc, tri, 4, CoordModeOrigin);    /* the server's fast path: start point once */
    XSetClipRectangles(dpy, gc, 0, 0, clips, 2, YXBanded);
    XDrawLines(dpy, d, gc, tri2, 4, CoordModeOrigin);   /* two clip rectangles: its other path */
    XSetClipMask(dpy, gc, None);
    XSetFunction(dpy, gc, GXcopy);
    XSetForeground(dpy, gc, 0x000000);
    XSetLineAttributes(dpy, gc, 0, LineSolid, CapNotLast, JoinMiter);
    XDrawLine(dpy, d, gc, 60, 40, 90, 50);
    XSetLineAttributes(dpy, gc, 0, LineSolid, CapButt, JoinMiter);
    XDrawLine(dpy, d, gc, 92, 66, 92, 66);              /* length 0: one pixel */
    XSetBackground(dpy, gc, 0x00ff00);
    v.dash_offset = 2;
    v.dashes = 3;
    v.line_style = LineDoubleDash;
    XChangeGC(dpy, gc, GCDashOffset | GCDashList | GCLineStyle, &v);
    XDrawSegments(dpy, d, gc, s, 3);                    /* each segment starts the dashes again */
    XSetLineAttributes(dpy, gc, 0, LineSolid, CapButt, JoinMiter);
}

static void c_polyline(Drawable d, GC gc)
{
    XPoint p[7] = { { 5, 60 }, { 15, 10 }, { 25, 50 }, { 40, 12 }, { 55, 65 }, { 75, 20 }, { 90, 40 } };
    fill(d, gc, 0xffffff, 0, 0, W, H);
    XSetForeground(dpy, gc, 0x006600);
    XDrawLines(dpy, d, gc, p, 7, CoordModeOrigin);      /* a trace-like polyline */
}

static void c_wide_lines(Drawable d, GC gc)
{
    XPoint p[4] = { { 10, 60 }, { 30, 15 }, { 50, 60 }, { 70, 15 } };
    fill(d, gc, 0xffffff, 0, 0, W, H);
    XSetForeground(dpy, gc, 0x000000);
    XSetLineAttributes(dpy, gc, 1, LineSolid, CapButt, JoinMiter);
    XDrawLine(dpy, d, gc, 5, 5, 90, 5);
    XSetLineAttributes(dpy, gc, 2, LineSolid, CapNotLast, JoinMiter);
    XDrawLine(dpy, d, gc, 5, 9, 90, 9);
    XSetLineAttributes(dpy, gc, 5, LineSolid, CapProjecting, JoinBevel);
    XDrawLines(dpy, d, gc, p, 4, CoordModeOrigin);
    XSetLineAttributes(dpy, gc, 5, LineSolid, CapRound, JoinRound);
    XSetForeground(dpy, gc, 0xcc0000);
    XDrawLine(dpy, d, gc, 80, 20, 85, 60);
}

/* ---- P0: GXxor and the other raster ops */
static void c_xor(Drawable d, GC gc)
{
    XPoint p[5] = { { 5, 5 }, { 90, 20 }, { 10, 40 }, { 85, 66 }, { 5, 66 } };
    bands(d, gc);
    XSetFunction(dpy, gc, GXxor);
    XSetForeground(dpy, gc, 0xffffff);
    XFillRectangle(dpy, d, gc, 10, 10, 30, 50);
    XSetForeground(dpy, gc, 0x00ff00);
    XDrawLines(dpy, d, gc, p, 5, CoordModeOrigin);    /* crossing itself: X draws each pixel once per request */
    XSetFunction(dpy, gc, GXcopy);
}

static void c_xor_twice(Drawable d, GC gc)
{
    /* drawn twice with GXxor: everything back as it was (Consed's cursors and rubber bands) */
    XPoint p[6] = { { 5, 60 }, { 20, 5 }, { 35, 60 }, { 50, 5 }, { 65, 60 }, { 90, 10 } };
    int i;
    bands(d, gc);
    XSetFunction(dpy, gc, GXxor);
    XSetForeground(dpy, gc, 0xffffff);
    for (i = 0; i < 2; i++) {
        XDrawLines(dpy, d, gc, p, 6, CoordModeOrigin);
        XDrawRectangle(dpy, d, gc, 30, 20, 40, 30);
        XFillRectangle(dpy, d, gc, 70, 40, 20, 20);
        XDrawLine(dpy, d, gc, 0, 36, 95, 36);
    }
    XSetFunction(dpy, gc, GXcopy);
}

static void c_raster_ops(Drawable d, GC gc)
{
    int f;
    bands(d, gc);
    XSetForeground(dpy, gc, 0x5a9f3c);
    for (f = 0; f < 16; f++) {                         /* GXclear .. GXset, a column each */
        XSetFunction(dpy, gc, f);
        XFillRectangle(dpy, d, gc, f * 6, 4, 5, H - 12);
    }
    XSetFunction(dpy, gc, GXcopy);
}

/* ---- P0: plane masks */
static void c_plane_mask(Drawable d, GC gc)
{
    bands(d, gc);
    XSetForeground(dpy, gc, 0x000000);
    setPlaneMask(gc, 0x00ff00);                  /* only green changes */
    XFillRectangle(dpy, d, gc, 5, 5, 25, 60);
    XSetForeground(dpy, gc, 0xffffff);
    setPlaneMask(gc, 0xff00ff);
    XFillRectangle(dpy, d, gc, 35, 5, 25, 60);
    XSetFunction(dpy, gc, GXxor);
    setPlaneMask(gc, 0x0000f0);
    XFillRectangle(dpy, d, gc, 65, 5, 25, 60);
    XSetFunction(dpy, gc, GXcopy);
    setPlaneMask(gc, AllPlanes);
}

/* ---- P0: clipping */
static void c_clip_rects(Drawable d, GC gc)
{
    XRectangle r[2] = { { 0, 0, 30, 20 }, { 40, 25, 25, 30 } };
    fill(d, gc, 0xffffff, 0, 0, W, H);
    XSetClipRectangles(dpy, gc, 10, 5, r, 2, Unsorted);
    XSetForeground(dpy, gc, 0x993399);
    XFillRectangle(dpy, d, gc, 0, 0, W, H);
    XSetForeground(dpy, gc, 0x000000);
    XSetLineAttributes(dpy, gc, 3, LineSolid, CapButt, JoinMiter);
    XDrawLine(dpy, d, gc, 0, 0, W, H);
    XSetClipOrigin(dpy, gc, 20, 30);                   /* the same rectangles moved */
    XSetForeground(dpy, gc, 0x00cccc);
    XFillRectangle(dpy, d, gc, 0, 0, W, H);
    XSetClipMask(dpy, gc, None);
    XSetLineAttributes(dpy, gc, 0, LineSolid, CapButt, JoinMiter);
}

static void c_clip_mask(Drawable d, GC gc)
{
    static unsigned char bits[] = {   /* 16 x 16 checker of 4 x 4 squares, a diagonal through it */
        0x0f, 0x0f, 0x0f, 0x0f, 0x0f, 0x0f, 0x0f, 0x0f, 0xf0, 0xf0, 0xf0, 0xf0, 0xf0, 0xf0, 0xf0, 0xf0,
        0x0f, 0x0f, 0x0f, 0x0f, 0x0f, 0x0f, 0x0f, 0x0f, 0xf0, 0xf0, 0xf0, 0xf0, 0xf0, 0xf0, 0xf1, 0xf0 };
    Pixmap m = XCreateBitmapFromData(dpy, d, (char *) bits, 16, 16);
    fill(d, gc, 0xffffff, 0, 0, W, H);
    XSetClipMask(dpy, gc, m);
    XSetClipOrigin(dpy, gc, 10, 10);
    XSetForeground(dpy, gc, 0x0033cc);
    XFillRectangle(dpy, d, gc, 0, 0, W, H);
    XSetClipOrigin(dpy, gc, 50, 30);
    XSetForeground(dpy, gc, 0xcc3300);
    XFillRectangle(dpy, d, gc, 40, 20, 40, 40);
    XSetClipMask(dpy, gc, None);
    XFreePixmap(dpy, m);
}

/* ---- P0: dashes */
static void c_dashes(Drawable d, GC gc)
{
    fill(d, gc, 0xffffff, 0, 0, W, H);
    XSetForeground(dpy, gc, 0x000000);
    XSetBackground(dpy, gc, 0xff9900);
    XSetLineAttributes(dpy, gc, 0, LineOnOffDash, CapButt, JoinMiter);
    XDrawLine(dpy, d, gc, 2, 4, 93, 4);                /* the default dashes: 4 on 4 off */
    setDash(gc, 0, 2);
    XDrawLine(dpy, d, gc, 2, 8, 93, 8);
    setDash(gc, 3, 2);                                 /* dash offset */
    XDrawLine(dpy, d, gc, 2, 12, 93, 12);
    setDash(gc, 0, 1);                                 /* Motif's List: dotted focus line */
    XDrawLine(dpy, d, gc, 2, 16, 93, 16);
    setDash(gc, 0, 3);
    XDrawLine(dpy, d, gc, 2, 20, 93, 20);
    setDash(gc, 5, 6);
    XDrawLine(dpy, d, gc, 2, 24, 93, 24);
    XDrawLine(dpy, d, gc, 4, 28, 4, 70);               /* vertical */
    XDrawRectangle(dpy, d, gc, 10, 30, 30, 20);        /* the dashes go on round the corners */
    XSetLineAttributes(dpy, gc, 0, LineDoubleDash, CapButt, JoinMiter);
    setDash(gc, 0, 4);
    XDrawLine(dpy, d, gc, 45, 32, 93, 32);
    XDrawLine(dpy, d, gc, 45, 36, 93, 60);
    XSetLineAttributes(dpy, gc, 3, LineOnOffDash, CapButt, JoinMiter);
    XDrawLine(dpy, d, gc, 10, 62, 93, 62);
    XSetLineAttributes(dpy, gc, 0, LineSolid, CapButt, JoinMiter);
}

/* ---- P0: XCopyArea, XCopyPlane, XPutImage */
static void c_copy_area(Drawable d, GC gc)
{
    Pixmap src = XCreatePixmap(dpy, d, 40, 30, (unsigned) depth24);
    GC g2 = gcFor(src);
    fill(src, g2, 0x0066ff, 0, 0, 40, 30);
    fill(src, g2, 0xffff00, 10, 5, 20, 10);
    fill(src, g2, 0xff0000, 0, 0, 2, 2);
    bands(d, gc);
    XCopyArea(dpy, src, d, gc, 0, 0, 40, 30, 5, 5);
    XCopyArea(dpy, src, d, gc, 20, 10, 40, 30, 50, 5);   /* source partly outside */
    XCopyArea(dpy, d, d, gc, 5, 5, 30, 20, 15, 12);      /* overlapping, inside one drawable */
    XSetFunction(dpy, gc, GXxor);
    XCopyArea(dpy, src, d, gc, 0, 0, 40, 30, 50, 40);
    XSetFunction(dpy, gc, GXcopy);
    XFreeGC(dpy, g2);
    XFreePixmap(dpy, src);
}

static void c_copy_plane(Drawable d, GC gc)
{
    static unsigned char bits[] = { 0x81, 0x42, 0x24, 0x18, 0x18, 0x24, 0x42, 0x81 };
    Pixmap b = XCreateBitmapFromData(dpy, d, (char *) bits, 8, 8);
    int i;
    bands(d, gc);
    XSetForeground(dpy, gc, 0x00aa00);
    XSetBackground(dpy, gc, 0xeeeeee);
    for (i = 0; i < 8; i++)
        XCopyPlane(dpy, b, d, gc, 0, 0, 8, 8, 4 + i * 11, 10 + i * 6, 1);
    XFreePixmap(dpy, b);
}

static void c_put_image(Drawable d, GC gc)
{
    XImage *img = XGetImage(dpy, d, 0, 0, 1, 1, AllPlanes, ZPixmap);   /* the server's own format */
    XImage *im;
    int x, y;
    fill(d, gc, 0xffffff, 0, 0, W, H);
    if (!img)
        return;
    im = XCreateImage(dpy, DefaultVisual(dpy, DefaultScreen(dpy)), (unsigned) depth24, ZPixmap, 0, NULL,
                      30, 20, img->bitmap_pad, 0);
    im->data = (char *) malloc((size_t) im->bytes_per_line * 20);
    for (y = 0; y < 20; y++)
        for (x = 0; x < 30; x++)
            XPutPixel(im, x, y, (unsigned long) (x * 8) << 16 | (unsigned long) (y * 12) << 8 | 0x40);
    XPutImage(dpy, d, gc, im, 0, 0, 5, 5, 30, 20);
    XPutImage(dpy, d, gc, im, 10, 5, 50, 30, 20, 15);   /* a part of it */
    XDestroyImage(im);
    XDestroyImage(img);
}

/* ---- P0: depth-1 drawing (bitmaps: stipples, masks, Consed's icons) */
static void c_bitmap(Drawable d, GC gc)
{
    XSetForeground(dpy, gc, 0);
    XFillRectangle(dpy, d, gc, 0, 0, W, H);
    XSetForeground(dpy, gc, 1);
    XFillRectangle(dpy, d, gc, 5, 5, 20, 20);
    XDrawLine(dpy, d, gc, 0, 70, 95, 0);
    XSetFunction(dpy, gc, GXxor);
    XFillRectangle(dpy, d, gc, 15, 15, 40, 30);
    XSetFunction(dpy, gc, GXcopy);
}

/* ---- P1: stipples, tiles */
static void c_stipple(Drawable d, GC gc)
{
    static unsigned char bits[] = { 0x11, 0x22, 0x44, 0x88, 0x11, 0x22, 0x44, 0x88 };
    Pixmap s = XCreateBitmapFromData(dpy, d, (char *) bits, 8, 8);
    bands(d, gc);
    XSetStipple(dpy, gc, s);
    XSetForeground(dpy, gc, 0x000000);
    XSetBackground(dpy, gc, 0xffcc00);
    XSetFillStyle(dpy, gc, FillStippled);
    XFillRectangle(dpy, d, gc, 5, 5, 40, 30);
    XSetFillStyle(dpy, gc, FillOpaqueStippled);
    XFillRectangle(dpy, d, gc, 50, 5, 40, 30);
    XSetTSOrigin(dpy, gc, 3, 1);
    XFillRectangle(dpy, d, gc, 5, 40, 40, 25);
    XSetFillStyle(dpy, gc, FillStippled);
    XSetLineAttributes(dpy, gc, 4, LineSolid, CapButt, JoinMiter);
    XDrawLine(dpy, d, gc, 50, 45, 90, 65);
    XSetLineAttributes(dpy, gc, 0, LineSolid, CapButt, JoinMiter);
    XSetFillStyle(dpy, gc, FillSolid);
    XSetTSOrigin(dpy, gc, 0, 0);
    XFreePixmap(dpy, s);
}

static void c_tile(Drawable d, GC gc)
{
    Pixmap t = XCreatePixmap(dpy, d, 6, 5, (unsigned) depth24);
    GC g2 = gcFor(t);
    fill(t, g2, 0x2244aa, 0, 0, 6, 5);
    fill(t, g2, 0xeeee00, 0, 0, 3, 2);
    fill(t, g2, 0xcc0000, 5, 4, 1, 1);
    fill(d, gc, 0xffffff, 0, 0, W, H);
    {
        XGCValues v;
        v.tile = t;
        XChangeGC(dpy, gc, GCTile, &v);
    }
    XSetFillStyle(dpy, gc, FillTiled);
    XFillRectangle(dpy, d, gc, 5, 5, 40, 30);
    XSetTSOrigin(dpy, gc, 2, 3);
    XFillRectangle(dpy, d, gc, 50, 5, 40, 30);
    XSetTSOrigin(dpy, gc, 0, 0);
    XSetFillStyle(dpy, gc, FillSolid);
    XFreeGC(dpy, g2);
    XFreePixmap(dpy, t);
}

/* ---- P1: arcs, polygons */
static void c_arcs(Drawable d, GC gc)
{
    fill(d, gc, 0xffffff, 0, 0, W, H);
    XSetForeground(dpy, gc, 0x000000);
    XDrawArc(dpy, d, gc, 4, 4, 20, 20, 0, 360 * 64);
    XDrawArc(dpy, d, gc, 30, 4, 21, 13, 0, 360 * 64);
    XDrawArc(dpy, d, gc, 58, 4, 30, 30, 45 * 64, 200 * 64);
    XSetForeground(dpy, gc, 0x3366cc);
    XFillArc(dpy, d, gc, 4, 36, 24, 24, 0, 360 * 64);
    XSetArcMode(dpy, gc, ArcPieSlice);
    XFillArc(dpy, d, gc, 34, 36, 26, 26, 30 * 64, 250 * 64);
    XSetArcMode(dpy, gc, ArcChord);
    XFillArc(dpy, d, gc, 64, 36, 26, 26, 30 * 64, 250 * 64);
    XSetArcMode(dpy, gc, ArcPieSlice);
}

/* [patched] CowKit 0.37.16 (tier 3a-M5), requested by Forrest Cowcat: wide arcs (the X server's miarc.c
   in cowkit_x11 since 0.37.16; before that the backend drew them and no case covered them) */
static void c_wide_arcs(Drawable d, GC gc)
{
    XArc joined[2] = { { 52, 38, 30, 30, 90 * 64, 90 * 64 }, { 52, 38, 30, 30, 180 * 64, 120 * 64 } };
    fill(d, gc, 0xffffff, 0, 0, W, H);
    XSetForeground(dpy, gc, 0x000000);
    XSetLineAttributes(dpy, gc, 1, LineSolid, CapButt, JoinMiter);
    XDrawArc(dpy, d, gc, 3, 3, 18, 18, 0, 360 * 64);
    XSetLineAttributes(dpy, gc, 3, LineSolid, CapButt, JoinMiter);
    XDrawArc(dpy, d, gc, 26, 3, 26, 15, 0, 360 * 64);
    XSetForeground(dpy, gc, 0x3366cc);
    XSetLineAttributes(dpy, gc, 6, LineSolid, CapRound, JoinRound);
    XDrawArc(dpy, d, gc, 60, 5, 28, 24, 30 * 64, 200 * 64);
    XSetForeground(dpy, gc, 0xaa2200);
    XSetLineAttributes(dpy, gc, 5, LineSolid, CapProjecting, JoinMiter);
    XDrawArc(dpy, d, gc, 6, 30, 30, 30, 200 * 64, -150 * 64);
    XSetForeground(dpy, gc, 0x226600);
    XSetLineAttributes(dpy, gc, 4, LineSolid, CapButt, JoinMiter);
    XDrawArcs(dpy, d, gc, joined, 2);                      /* two arcs meeting at 180 degrees: a join */
    XSetForeground(dpy, gc, 0x000000);
    XSetLineAttributes(dpy, gc, 5, LineSolid, CapProjecting, JoinMiter);
    XDrawRectangle(dpy, d, gc, 88, 62, 0, 0);              /* 0 x 0, wide: a line of length 0 (its cap) */
    XSetLineAttributes(dpy, gc, 5, LineSolid, CapButt, JoinMiter);
    XDrawRectangle(dpy, d, gc, 88, 50, 0, 0);              /* the same with CapButt */
    XSetLineAttributes(dpy, gc, 0, LineSolid, CapButt, JoinMiter);
}

static void c_wide_arcs_dash_xor(Drawable d, GC gc)
{
    bands(d, gc);
    XSetForeground(dpy, gc, 0x000000);
    XSetBackground(dpy, gc, 0xff9900);
    setDash(gc, 0, 5);
    XSetLineAttributes(dpy, gc, 3, LineOnOffDash, CapButt, JoinMiter);
    XDrawArc(dpy, d, gc, 4, 4, 40, 28, 0, 360 * 64);
    XSetLineAttributes(dpy, gc, 4, LineDoubleDash, CapRound, JoinRound);
    XDrawArc(dpy, d, gc, 50, 4, 40, 40, 10 * 64, 300 * 64);
    XSetFunction(dpy, gc, GXxor);                           /* the X server's scratch-bitmap path: each pixel once */
    XSetForeground(dpy, gc, 0xffffff);
    XSetLineAttributes(dpy, gc, 7, LineSolid, CapRound, JoinRound);
    XDrawArc(dpy, d, gc, 8, 34, 36, 30, 20 * 64, 320 * 64);
    XSetLineAttributes(dpy, gc, 9, LineSolid, CapButt, JoinMiter);
    XDrawArc(dpy, d, gc, 56, 40, 26, 26, 0, 360 * 64);     /* a full wide circle with GXxor */
    XSetFunction(dpy, gc, GXcopy);
    XSetLineAttributes(dpy, gc, 0, LineSolid, CapButt, JoinMiter);
    setDash(gc, 0, 4);
    XSetBackground(dpy, gc, 0xffffff);
}

static void c_polygons(Drawable d, GC gc)
{
    XPoint star[5] = { { 24, 4 }, { 38, 60 }, { 2, 24 }, { 46, 24 }, { 10, 60 } };
    XPoint tri[3] = { { 55, 5 }, { 92, 30 }, { 60, 45 } };
    XPoint rel[4] = { { 55, 50 }, { 30, 0 }, { 0, 15 }, { -30, 0 } };
    fill(d, gc, 0xffffff, 0, 0, W, H);
    XSetForeground(dpy, gc, 0xaa2200);
    XSetFillRule(dpy, gc, EvenOddRule);
    XFillPolygon(dpy, d, gc, star, 5, Complex, CoordModeOrigin);
    XSetFillRule(dpy, gc, WindingRule);
    XSetForeground(dpy, gc, 0x226600);
    XFillPolygon(dpy, d, gc, tri, 3, Convex, CoordModeOrigin);
    XFillPolygon(dpy, d, gc, rel, 4, Convex, CoordModePrevious);
    XSetFillRule(dpy, gc, EvenOddRule);
}

static void c_winding(Drawable d, GC gc)
{
    XPoint star[5] = { { 48, 4 }, { 70, 68 }, { 14, 28 }, { 82, 28 }, { 26, 68 } };
    fill(d, gc, 0xffffff, 0, 0, W, H);
    XSetForeground(dpy, gc, 0x442288);
    XSetFillRule(dpy, gc, WindingRule);
    XFillPolygon(dpy, d, gc, star, 5, Complex, CoordModeOrigin);
    XSetFillRule(dpy, gc, EvenOddRule);
}

/* ---- P2: text with "fixed" (6x13: cowkit_x11 has it built in, X servers as a built-in font) */
static void c_text(Drawable d, GC gc)
{
    XFontStruct *fs = XLoadQueryFont(dpy, "fixed");
    fill(d, gc, 0xffffff, 0, 0, W, H);
    if (!fs)
        return;
    XSetFont(dpy, gc, fs->fid);
    XSetForeground(dpy, gc, 0x000000);
    XSetBackground(dpy, gc, 0xccddff);
    XDrawString(dpy, d, gc, 2, 12, "ACGT acgt", 9);
    XDrawImageString(dpy, d, gc, 2, 30, "Consed 29", 9);
    XSetForeground(dpy, gc, 0xcc0000);
    XDrawString(dpy, d, gc, 2, 48, "0123456789!", 11);
    XSetFunction(dpy, gc, GXxor);
    XSetForeground(dpy, gc, 0xffffff);
    XDrawString(dpy, d, gc, 2, 64, "xor", 3);
    XSetFunction(dpy, gc, GXcopy);
    XFreeFont(dpy, fs);
}

/* [patched] CowKit 0.37.17 (tier 3a-M6), requested by Forrest Cowcat: text with the GC's other state (core/text.cpp fills
   through the glyphs, so every fill rule applies) and the other fonts; the X server needs X.Org's misc fonts on its
   font path for these (xdiff_make_reference.sh) */
static void c_text_gc(Drawable d, GC gc)
{
    static unsigned char sbits[] = { 0x55, 0xaa, 0x55, 0xaa, 0x55, 0xaa, 0x55, 0xaa };
    static unsigned char mbits[] = { 0xff, 0x00, 0xff, 0x00, 0xff, 0x00, 0xff, 0x00, 0xff, 0x00, 0xff, 0x00, 0xff, 0x00, 0xff, 0x00,
                                     0xff, 0x00, 0xff, 0x00, 0xff, 0x00, 0xff, 0x00, 0xff, 0x00, 0xff, 0x00, 0xff, 0x00, 0xff, 0x00 };
    XFontStruct *fs = XLoadQueryFont(dpy, "-misc-fixed-bold-r-normal--13-120-75-75-c-70-iso8859-1");
    Pixmap st = XCreateBitmapFromData(dpy, d, (char *) sbits, 8, 8);
    Pixmap cm = XCreateBitmapFromData(dpy, d, (char *) mbits, 16, 16);
    XRectangle cr[2] = { { 0, 0, 30, 20 }, { 40, 0, 30, 20 } };
    bands(d, gc);
    if (fs) {
        XSetFont(dpy, gc, fs->fid);
        XSetForeground(dpy, gc, 0x000000);
        XSetBackground(dpy, gc, 0xffcc00);
        XSetStipple(dpy, gc, st);
        XSetFillStyle(dpy, gc, FillStippled);                  /* stippled text */
        XDrawString(dpy, d, gc, 2, 12, "Stipple", 7);
        XSetFillStyle(dpy, gc, FillOpaqueStippled);
        XDrawString(dpy, d, gc, 52, 12, "Opq", 3);
        XSetFillStyle(dpy, gc, FillSolid);
        XDrawImageString(dpy, d, gc, 2, 28, "Image\177x", 7);  /* + a character the font lacks (default char) */
        XSetClipRectangles(dpy, gc, 2, 30, cr, 2, Unsorted);   /* clipped text and image text */
        XSetForeground(dpy, gc, 0x00ff00);
        XDrawImageString(dpy, d, gc, 0, 42, "ClippedImageText", 16);
        XSetClipMask(dpy, gc, cm);                              /* through a clip mask */
        XSetClipOrigin(dpy, gc, 60, 34);
        XSetForeground(dpy, gc, 0xffffff);
        XDrawString(dpy, d, gc, 58, 46, "Mask", 4);
        XSetClipMask(dpy, gc, None);
        setPlaneMask(gc, 0x00ff00);                              /* plane mask */
        XSetForeground(dpy, gc, 0x000000);
        XDrawString(dpy, d, gc, 2, 58, "Planes", 6);
        setPlaneMask(gc, AllPlanes);
        XSetFunction(dpy, gc, GXxor);                            /* xor, overlapping itself */
        XSetForeground(dpy, gc, 0xffffff);
        XDrawString(dpy, d, gc, 50, 60, "XOR", 3);
        XDrawString(dpy, d, gc, 52, 61, "XOR", 3);
        XSetFunction(dpy, gc, GXcopy);
        XFreeFont(dpy, fs);
    }
    XFreePixmap(dpy, st);
    XFreePixmap(dpy, cm);
}

static void c_text_fonts(Drawable d, GC gc)
{
    static const char *names[] = {
        "-misc-fixed-medium-r-normal--10-100-75-75-c-60-iso8859-1", "-misc-fixed-medium-r-normal--13-120-75-75-c-70-iso8859-1",
        "-misc-fixed-medium-r-normal--13-120-75-75-c-80-iso8859-1", "-misc-fixed-medium-r-normal--15-140-75-75-c-90-iso8859-1" };
    int i, y = 0;
    fill(d, gc, 0xffffff, 0, 0, W, H);
    XSetForeground(dpy, gc, 0x000000);
    XSetBackground(dpy, gc, 0xccddff);
    for (i = 0; i < 4; i++) {
        XFontStruct *fs = XLoadQueryFont(dpy, names[i]);
        XChar2b s16[3];
        if (!fs)
            continue;
        y += fs->ascent + 1;
        XSetFont(dpy, gc, fs->fid);
        XDrawImageString(dpy, d, gc, 1, y, "Ag\351\337", 4);
        s16[0].byte1 = 0; s16[0].byte2 = 'q';
        s16[1].byte1 = 1; s16[1].byte2 = 'q';                    /* not in the font */
        s16[2].byte1 = 0; s16[2].byte2 = 0xfe;
        XDrawString16(dpy, d, gc, 40, y, s16, 3);
        XDrawImageString16(dpy, d, gc, 66, y, s16, 3);
        y += fs->descent + 2;
        XFreeFont(dpy, fs);
    }
}

static const Case cases[] = {
    { "fill_rects",       0, "XFillRectangle(s) with GXcopy, partly outside the drawable", 0, c_fill_rects },
    { "draw_rects",       0, "XDrawRectangle, line width 0 / 3 (JoinMiter) / 4 (JoinRound); sizes 0 and 1", 0, c_draw_rects },
    { "points_segments",  0, "XDrawPoint (corners), XDrawSegments, line width 0", 0, c_points_segments },
    { "thin_more",        0, "width 0: GXxor closed triangle, unclipped and with 2 clip rectangles; CapNotLast; a 0-length line; LineDoubleDash segments, dash offset 2", 0, c_thin_more },
    { "thin_lines",       0, "XDrawLine width 0 in 16 directions from one point", 0, c_thin_lines },
    { "polyline",         0, "XDrawLines width 0, a trace-like polyline", 0, c_polyline },
    { "wide_lines",       0, "XDrawLine(s) width 1 CapButt, 2 CapNotLast, 5 CapProjecting JoinBevel, 5 CapRound JoinRound", 0, c_wide_lines },
    { "xor",              0, "GXxor fill (white) and a self-crossing polyline (green) on colour bands", 0, c_xor },
    { "xor_twice",        0, "GXxor polyline, rectangle, fill, line, each twice: the bands as they were", 0, c_xor_twice },
    { "raster_ops",       0, "XFillRectangle with each of the 16 GC functions (GXclear .. GXset), fg 0x5a9f3c", 0, c_raster_ops },
    { "plane_mask",       0, "GXcopy black, plane mask 0x00ff00; GXcopy white, 0xff00ff; GXxor, 0x0000f0", 0, c_plane_mask },
    { "clip_rects",       0, "XSetClipRectangles (2, origin 10,5) fill + wide line, then origin 20,30 fill", 0, c_clip_rects },
    { "clip_mask",        0, "a 16x16 bitmap clip mask at origins 10,10 and 50,30", 0, c_clip_mask },
    { "dashes",           0, "LineOnOffDash default 4 / 2 / 2 offset 3 / 1 / 3 / 6 offset 5, vertical, rectangle; LineDoubleDash 4 bg orange; width 3 dashed", 0, c_dashes },
    { "copy_area",        0, "XCopyArea pixmap->pixmap, source partly outside, overlapping self copy, GXxor copy", 0, c_copy_area },
    { "copy_plane",       0, "XCopyPlane of an 8x8 bitmap, fg green bg light grey", 0, c_copy_plane },
    { "put_image",        0, "XPutImage of a 30x20 ZPixmap ramp, whole and a part", 0, c_put_image },
    { "bitmap",           0, "depth-1 pixmap: fills, a line, a GXxor fill", 1, c_bitmap },
    { "stipple",          1, "FillStippled / FillOpaqueStippled 8x8 diagonal, ts origin 3,1, a wide stippled line", 0, c_stipple },
    { "tile",             1, "FillTiled with a 6x5 tile, ts origin 0,0 and 2,3", 0, c_tile },
    { "arcs",             1, "XDrawArc circle / ellipse / part; XFillArc circle, PieSlice, Chord", 0, c_arcs },
    { "wide_arcs",        1, "XDrawArc(s) width 1 / 3 / 6 CapRound / 5 CapProjecting, negative extent, two arcs joined (width 4); XDrawRectangle 0 x 0 width 5 CapProjecting / CapButt", 0, c_wide_arcs },
    { "wide_arcs_dash_xor", 1, "wide arcs LineOnOffDash 5 width 3, LineDoubleDash width 4 bg orange; GXxor width 7 part and width 9 circle on colour bands", 0, c_wide_arcs_dash_xor },
    { "polygons",         1, "XFillPolygon Complex EvenOdd star, Convex triangle, CoordModePrevious", 0, c_polygons },
    { "winding",          1, "XFillPolygon Complex WindingRule star", 0, c_winding },
    { "text",             2, "XDrawString / XDrawImageString / GXxor string with font \"fixed\"", 0, c_text },
    { "text_gc",          2, "7x13B text: FillStippled, FillOpaqueStippled, image text with a missing character, 2 clip rectangles, a clip mask, plane mask 0x00ff00, GXxor twice", 0, c_text_gc },
    { "text_fonts",       2, "6x10, 7x13, 8x13, 9x15: XDrawImageString with Latin-1, XDrawString16 / XDrawImageString16 with byte1 1 (missing)", 0, c_text_fonts },
};
#define NCASES ((int) (sizeof cases / sizeof cases[0]))

/* ---- windows: ClipByChildren / IncludeInferiors, XClearArea (drawn on a mapped window) */
static Window parentWin;

static void waitMapped(Window w)
{
    XEvent ev;
    XSync(dpy, False);
    do
        XWindowEvent(dpy, w, ExposureMask | StructureNotifyMask, &ev);
    while (ev.type != MapNotify);
    XSync(dpy, False);
}

/* read a drawable back as 0xRRGGBB (bitmaps: 0 / 0xffffff) */
static int readBack(Drawable d, int bitmap, unsigned long *rgb)
{
    XImage *img = XGetImage(dpy, d, 0, 0, W, H, AllPlanes, ZPixmap);
    Visual *v = DefaultVisual(dpy, DefaultScreen(dpy));
    int x, y;
    if (!img)
        return 0;
    for (y = 0; y < H; y++)
        for (x = 0; x < W; x++) {
            unsigned long p = XGetPixel(img, x, y);
            if (bitmap)
                rgb[y * W + x] = (p & 1) ? 0xffffff : 0;
            else
                rgb[y * W + x] = p & (v->red_mask | v->green_mask | v->blue_mask);   /* checked: 0xRRGGBB */
        }
    XDestroyImage(img);
    return 1;
}

static void drawWindowCase(Window w)
{
    GC gc = gcFor(w);
    Window child;
    XSetWindowAttributes a;
    XClearWindow(dpy, w);
    a.background_pixel = 0x99cc99;
    a.border_pixel = 0x663300;
    child = XCreateWindow(dpy, w, 20, 15, 30, 25, 2, CopyFromParent, InputOutput, CopyFromParent,
                          CWBackPixel | CWBorderPixel, &a);
    XSelectInput(dpy, child, ExposureMask | StructureNotifyMask);
    XMapWindow(dpy, child);
    waitMapped(child);
    XSetForeground(dpy, gc, 0x3355ff);
    XFillRectangle(dpy, w, gc, 10, 10, 30, 50);            /* ClipByChildren: not on the child */
    XSetSubwindowMode(dpy, gc, IncludeInferiors);
    XSetForeground(dpy, gc, 0xff5533);
    XFillRectangle(dpy, w, gc, 45, 10, 20, 50);            /* over the child and its border */
    XSetSubwindowMode(dpy, gc, ClipByChildren);
    XClearArea(dpy, w, 70, 20, 20, 20, False);             /* the parent's background */
    XCopyArea(dpy, w, w, gc, 0, 0, 30, 20, 60, 45);        /* window to itself, child area not copied over */
    XSync(dpy, False);
    XFreeGC(dpy, gc);
}

/* ---- main */
static int differing(const unsigned long *ref, const unsigned long *act)
{
    int i, n = 0;
    for (i = 0; i < W * H; i++)
        if (ref[i] != act[i])
            n++;
    return n;
}

static void diffReport(const char *name, const unsigned long *ref, const unsigned long *act, const char *outDir, const char *what)
{
    unsigned long diff[W * H];
    int x, y, n = 0, shown = 0;
    char path[512];
    for (y = 0; y < H; y++)
        for (x = 0; x < W; x++) {
            int i = y * W + x;
            if (ref[i] != act[i]) {
                diff[i] = 0xff0000;
                if (shown < 8) {
                    printf("       (%d,%d) reference %06lx, cowkit_x11 %06lx\n", x, y, ref[i], act[i]);
                    shown++;
                }
                n++;
            } else {
                unsigned long g = ((ref[i] >> 16 & 0xff) + (ref[i] >> 8 & 0xff) + (ref[i] & 0xff)) / 6 + 0x60;
                diff[i] = g << 16 | g << 8 | g;
            }
        }
    printf("       %d pixels differ; it draws: %s\n", n, what);
    MAKE_DIR(outDir);   /* there already: fine */
    snprintf(path, sizeof path, "%s/%s_reference.bmp", outDir, name);
    writeBmp(path, ref);
    snprintf(path, sizeof path, "%s/%s_actual.bmp", outDir, name);
    writeBmp(path, act);
    snprintf(path, sizeof path, "%s/%s_diff.bmp", outDir, name);
    writeBmp(path, diff);
}

static void runOne(const char *name, int priority, const char *what, const unsigned long *act,
                   const char *refDir, const char *outDir, const char *makeDir)
{
    char path[512];
    static unsigned long ref[W * H];
    if (makeDir) {
        MAKE_DIR(makeDir);
        snprintf(path, sizeof path, "%s/%s.bmp", makeDir, name);
        printf("  %-18s P%d %s\n", name, priority, writeBmp(path, act) ? "written" : "NOT WRITTEN");
        return;
    }
    snprintf(path, sizeof path, "%s/%s.bmp", refDir, name);
    if (!readBmp(path, ref)) {
        printf("  %-18s P%d no reference (%s)\n", name, priority, path);
        failures++;
        return;
    }
    if (memcmp(ref, act, sizeof ref) == 0) {
        printf("  %-18s P%d ok\n", name, priority);
        passes++;
    } else {
        int k, n = differing(ref, act);
        for (k = 0; k < (int) (sizeof known / sizeof known[0]); k++)
            if (strcmp(known[k].name, name) == 0 && n <= known[k].maxPixels) {
                printf("  %-18s P%d KNOWN (%d pixels; at most %d): %s\n", name, priority, n, known[k].maxPixels, known[k].why);
                knownCount++;
                return;
            }
        printf("  %-18s P%d FAIL\n", name, priority);
        diffReport(name, ref, act, outDir, what);
        failures++;
    }
}

int main(int argc, char **argv)
{
    /* [patched] CowKit 0.37.4, requested by Forrest Cowcat: the reference folder's full path comes
     * from CMake (XDIFF_REF_DIR), so the program finds it from any working folder. */
#ifdef XDIFF_REF_DIR
    const char *refDir = XDIFF_REF_DIR, *outDir = "xdiff_out", *makeDir = NULL;
#else
    const char *refDir = "tests/xdiff_ref", *outDir = "xdiff_out", *makeDir = NULL;
#endif
    static unsigned long act[W * H];
    int i, only = -1;
    Visual *v;

    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--ref") == 0 && i + 1 < argc)
            refDir = argv[++i];
        else if (strcmp(argv[i], "--out") == 0 && i + 1 < argc)
            outDir = argv[++i];
        else if (strcmp(argv[i], "--make-reference") == 0 && i + 1 < argc)
            makeDir = argv[++i];
        else if (strcmp(argv[i], "--case") == 0 && i + 1 < argc) {
            int k;
            for (k = 0; k < NCASES; k++)
                if (strcmp(cases[k].name, argv[i + 1]) == 0)
                    only = k;
            i++;
        } else if (strcmp(argv[i], "--list") == 0) {
            for (i = 0; i < NCASES; i++)
                printf("%-18s P%d %s\n", cases[i].name, cases[i].priority, cases[i].what);
            printf("%-18s P0 %s\n", "window", "a child window: ClipByChildren / IncludeInferiors fills, XClearArea, XCopyArea window to itself");
            return 0;
        }
    }
    dpy = XOpenDisplay(NULL);
    if (!dpy) {
        printf("xdifftest: no display\n");
        return 2;
    }
    root = DefaultRootWindow(dpy);
    v = DefaultVisual(dpy, DefaultScreen(dpy));
    depth24 = DefaultDepth(dpy, DefaultScreen(dpy));
    printf("xdifftest (tier 3b M4.5): %s, depth %d, %s\n", ServerVendor(dpy), depth24,
           makeDir ? "writing the reference" : "comparing with the reference");
    if (depth24 != 24 || v->red_mask != 0xff0000 || v->green_mask != 0x00ff00 || v->blue_mask != 0x0000ff) {
        printf("xdifftest: needs a 24-bit TrueColor 0xRRGGBB screen (Xvfb -screen 0 640x480x24)\n");
        return 2;
    }
    if (makeDir && strstr(ServerVendor(dpy), "CowKit")) {
        printf("xdifftest: the reference comes from a real X server, not from cowkit_x11\n");
        return 2;
    }

    for (i = 0; i < NCASES; i++) {
        Pixmap p;
        GC gc;
        if (only >= 0 && i != only)
            continue;
        p = XCreatePixmap(dpy, root, W, H, cases[i].bitmap ? 1U : (unsigned) depth24);
        gc = gcFor(p);
        cases[i].draw(p, gc);
        XSync(dpy, False);
        if (!readBack(p, cases[i].bitmap, act)) {
            printf("  %-18s XGetImage failed\n", cases[i].name);
            failures++;
        } else {
            runOne(cases[i].name, cases[i].priority, cases[i].what, act, refDir, outDir, makeDir);
        }
        XFreeGC(dpy, gc);
        XFreePixmap(dpy, p);
    }

    if (only < 0) {
        XSetWindowAttributes a;
        XSizeHints hints;
        a.background_pixel = 0xf0e0d0;
        a.override_redirect = True;                       /* no window manager: exactly where asked */
        parentWin = XCreateWindow(dpy, root, 40, 40, W, H, 0, CopyFromParent, InputOutput, CopyFromParent,
                                  CWBackPixel | CWOverrideRedirect, &a);
        hints.flags = USPosition | USSize;
        hints.x = 40; hints.y = 40; hints.width = W; hints.height = H;
        XSetWMNormalHints(dpy, parentWin, &hints);
        XSelectInput(dpy, parentWin, ExposureMask | StructureNotifyMask);
        XMapRaised(dpy, parentWin);
        waitMapped(parentWin);
        drawWindowCase(parentWin);
        if (readBack(parentWin, 0, act))
            runOne("window", 0, "child window: ClipByChildren fill, IncludeInferiors fill, XClearArea, XCopyArea window->window",
                   act, refDir, outDir, makeDir);
        XDestroyWindow(dpy, parentWin);
    }

    XCloseDisplay(dpy);
    if (!makeDir) {
        printf("XDIFFTEST RESULT: %s (%d same as the real X server, %d known differences, %d failed)\n",
               failures ? "FAIL" : "PASS", passes, knownCount, failures);
        if (failures)
            printf("  pictures of each difference in the folder %s (reference, actual, diff)\n", outDir);
    }
    return failures ? 1 : 0;
}
