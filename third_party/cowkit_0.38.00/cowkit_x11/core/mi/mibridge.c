/*
 * mibridge.c -- [patched] CowKit 0.37.15 (tier 3a-M4), requested by Forrest Cowcat.  See mibridge.h.
 * Makes a server-style drawable and GC (shim/mi_shim.h) for one call and runs the X.Org server's own
 * rasterizer on it: miWideLine / miWideDash (miwideline.c), miPolyRectangle (mipolyrect.c),
 * miPolyFillArc (mifillarc.c), miPolyArc (mizerarc.c / miarc.c).  Their output goes to the sink.
 * [patched] 0.37.16 (tier 3a-M5), requested by Forrest Cowcat: miarc.c's scratch GC and bitmap (a byte
 * per pixel; ops on it write there instead of the sink, PushPixels hands its 1 pixels on as spans).
 *
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * In memory of John Ioannidis, who first tried to bring Consed to Windows.
 */
#include "shim/mi_shim.h"
#include "mibridge.h"
#include "mizerarc.h"   /* 0.37.35.02 */

#include <string.h>

typedef struct BridgeState {
    const CowkitMiSink *sink;
    unsigned char dash[2];
} BridgeState;

static const CowkitMiSink *sinkOf(GCPtr pGC) { return ((BridgeState *)pGC->cowkit)->sink; }

/* 0.37.16: drawing into miarc.c's scratch bitmap (its GC is GXcopy, foreground 1 or 0) */
static void bitsRun(DrawablePtr d, int x, int y, int w, unsigned long v)
{
    int x2 = x + w;
    if (y < 0 || y >= d->height)
        return;
    if (x < 0)
        x = 0;
    if (x2 > d->width)
        x2 = d->width;
    if (x2 > x)
        memset(d->cowkitBits + (size_t)y * d->width + (size_t)x, v ? 1 : 0, (size_t)(x2 - x));
}

static void bFillSpans(DrawablePtr d, GCPtr pGC, int n, DDXPointPtr pts, int *widths, int sorted)
{
    const CowkitMiSink *s;
    int *xy, i;
    (void)sorted;
    if (n <= 0)
        return;
    if (d->cowkitBits) {
        for (i = 0; i < n; ++i)
            bitsRun(d, pts[i].x, pts[i].y, widths[i], pGC->fgPixel);
        return;
    }
    s = sinkOf(pGC);
    xy = (int *)malloc(sizeof(int) * 2 * (size_t)n);
    if (!xy)
        return;
    for (i = 0; i < n; ++i) {
        xy[2 * i] = pts[i].x;
        xy[2 * i + 1] = pts[i].y;
    }
    s->spans(s->ctx, n, xy, widths, pGC->fgPixel);
    free(xy);
}

static void bPolyPoint(DrawablePtr d, GCPtr pGC, int mode, int n, DDXPointPtr pts)
{
    const CowkitMiSink *s;
    int *xywh, i, x = 0, y = 0;
    if (n <= 0)
        return;
    if (d->cowkitBits) {
        for (i = 0; i < n; ++i) {
            if (mode == CoordModePrevious && i > 0) { x += pts[i].x; y += pts[i].y; }
            else { x = pts[i].x; y = pts[i].y; }
            bitsRun(d, x, y, 1, pGC->fgPixel);
        }
        return;
    }
    s = sinkOf(pGC);
    xywh = (int *)malloc(sizeof(int) * 4 * (size_t)n);
    if (!xywh)
        return;
    for (i = 0; i < n; ++i) {
        if (mode == CoordModePrevious && i > 0) { x += pts[i].x; y += pts[i].y; }
        else { x = pts[i].x; y = pts[i].y; }
        xywh[4 * i] = x;
        xywh[4 * i + 1] = y;
        xywh[4 * i + 2] = 1;
        xywh[4 * i + 3] = 1;
    }
    s->rects(s->ctx, n, xywh, pGC->fgPixel);
    free(xywh);
}

static void bPolyFillRect(DrawablePtr d, GCPtr pGC, int n, xRectangle *r)
{
    const CowkitMiSink *s;
    int *xywh, i;
    if (n <= 0)
        return;
    if (d->cowkitBits) {
        int row;
        for (i = 0; i < n; ++i)
            for (row = 0; row < r[i].height; ++row)
                bitsRun(d, r[i].x, r[i].y + row, r[i].width, pGC->fgPixel);
        return;
    }
    s = sinkOf(pGC);
    xywh = (int *)malloc(sizeof(int) * 4 * (size_t)n);
    if (!xywh)
        return;
    for (i = 0; i < n; ++i) {
        xywh[4 * i] = r[i].x;
        xywh[4 * i + 1] = r[i].y;
        xywh[4 * i + 2] = r[i].width;
        xywh[4 * i + 3] = r[i].height;
    }
    s->rects(s->ctx, n, xywh, pGC->fgPixel);
    free(xywh);
}

/* what the server's Polylines does: wide (here) or zero-width (back to cowkit_x11's xraster.cpp) */
static void bPolylines(DrawablePtr d, GCPtr pGC, int mode, int n, DDXPointPtr pts)
{
    if (pGC->lineWidth == 0) {
        const CowkitMiSink *s = sinkOf(pGC);
        int *xy = (int *)malloc(sizeof(int) * 2 * (size_t)(n > 0 ? n : 1)), i, x = 0, y = 0;
        if (!xy)
            return;
        for (i = 0; i < n; ++i) {
            if (mode == CoordModePrevious && i > 0) { x += pts[i].x; y += pts[i].y; }
            else { x = pts[i].x; y = pts[i].y; }
            xy[2 * i] = x;
            xy[2 * i + 1] = y;
        }
        s->zeroLines(s->ctx, n, xy, pGC->fgPixel);
        free(xy);
    } else if (pGC->lineStyle == LineSolid) {
        miWideLine(d, pGC, mode, n, pts);
    } else {
        miWideDash(d, pGC, mode, n, pts);
    }
}

/* 0.37.16: miarc.c's PushPixels -- the bitmap's 1 pixels, drawn with the real GC at x, y, as spans */
static void bPushPixels(GCPtr pGC, PixmapPtr bitmap, DrawablePtr dst, int w, int h, int x, int y)
{
    const CowkitMiSink *s = sinkOf(pGC);
    int row, col, n = 0, cap = 64;
    int *xy, *widths;
    (void)dst;
    if (!bitmap->cowkitBits || w <= 0 || h <= 0)
        return;
    xy = (int *)malloc(sizeof(int) * 2 * (size_t)cap);
    widths = (int *)malloc(sizeof(int) * (size_t)cap);
    if (!xy || !widths) {
        free(xy);
        free(widths);
        return;
    }
    if (w > bitmap->width)
        w = bitmap->width;
    if (h > bitmap->height)
        h = bitmap->height;
    for (row = 0; row < h; ++row) {
        const unsigned char *line = bitmap->cowkitBits + (size_t)row * bitmap->width;
        for (col = 0; col < w;) {
            int start;
            if (!line[col]) {
                ++col;
                continue;
            }
            start = col;
            while (col < w && line[col])
                ++col;
            if (n == cap) {
                int *nxy, *nw;
                cap *= 2;
                nxy = (int *)realloc(xy, sizeof(int) * 2 * (size_t)cap);
                if (nxy)
                    xy = nxy;
                nw = (int *)realloc(widths, sizeof(int) * (size_t)cap);
                if (nw)
                    widths = nw;
                if (!nxy || !nw) {
                    free(xy);
                    free(widths);
                    return;
                }
            }
            xy[2 * n] = x + start;
            xy[2 * n + 1] = y + row;
            widths[n] = col - start;
            ++n;
        }
    }
    if (n)
        s->spans(s->ctx, n, xy, widths, pGC->fgPixel);
    free(xy);
    free(widths);
}

static const GCOps bridgeOps = { bFillSpans, bPolyPoint, bPolyFillRect, bPolylines, bPushPixels };

/* 0.37.16: miarc.c's scratch bitmap and GC */
static DrawablePtr bCreatePixmap(ScreenPtr pScreen, int width, int height, int depth, unsigned usage)
{
    DrawablePtr d;
    (void)depth;
    (void)usage;
    if (width <= 0 || height <= 0 || width > 32767 || height > 32767)
        return NULL;
    d = (DrawablePtr)calloc(1, sizeof(DrawableRec));
    if (!d)
        return NULL;
    d->cowkitBits = (unsigned char *)calloc((size_t)width * (size_t)height, 1);
    if (!d->cowkitBits) {
        free(d);
        return NULL;
    }
    d->type = 1;   /* DRAWABLE_PIXMAP */
    d->width = (unsigned short)width;
    d->height = (unsigned short)height;
    d->pScreen = pScreen;
    return d;
}

void cowkitMiDestroyPixmap(PixmapPtr p, unsigned long id)
{
    (void)id;
    if (p) {
        free(p->cowkitBits);
        free(p);
    }
}

void cowkitMiClearDrawable(DrawablePtr d, GCPtr pGC)
{
    (void)pGC;
    if (d && d->cowkitBits)
        memset(d->cowkitBits, 0, (size_t)d->width * (size_t)d->height);
}

GCPtr cowkitMiGetScratchGC(unsigned depth, ScreenPtr pScreen)
{
    GCPtr gc = (GCPtr)calloc(1, sizeof(GC));
    if (!gc)
        return NULL;
    gc->pScreen = pScreen;
    gc->depth = (unsigned char)depth;
    gc->alu = GXcopy;
    gc->fgPixel = 1;
    gc->lineStyle = LineSolid;
    gc->miTranslate = 1;
    gc->ops = &bridgeOps;
    gc->cowkit = NULL;   /* never reaches the sink: it only draws into the scratch bitmap */
    return gc;
}

void cowkitMiFreeScratchGC(GCPtr pGC) { free(pGC); }

static void setUp(const CowkitMiParams *p, const CowkitMiSink *sink, BridgeState *b, DrawableRec *d, GC *gc)
{
    static ScreenRec screen = { bCreatePixmap };
    memset(d, 0, sizeof *d);
    d->x = 0;
    d->y = 0;
    d->width = (unsigned short)(p->drawW > 0 && p->drawW < 32767 ? p->drawW : 32767);   /* 0.37.16 */
    d->height = (unsigned short)(p->drawH > 0 && p->drawH < 32767 ? p->drawH : 32767);
    d->pScreen = &screen;
    memset(gc, 0, sizeof *gc);
    b->sink = sink;
    b->dash[0] = b->dash[1] = (unsigned char)(p->dashLength > 0 && p->dashLength < 256 ? p->dashLength : 4);
    gc->pScreen = &screen;
    gc->depth = 24;
    gc->alu = (unsigned char)p->alu;
    gc->lineWidth = (unsigned short)p->lineWidth;
    gc->dashOffset = (unsigned short)(p->dashOffset > 0 ? p->dashOffset : 0);
    gc->numInDashList = 2;
    gc->dash = b->dash;
    gc->lineStyle = (unsigned)p->lineStyle & 3u;
    gc->capStyle = (unsigned)p->capStyle & 3u;
    gc->joinStyle = (unsigned)p->joinStyle & 3u;
    gc->fillStyle = (unsigned)p->fillStyle & 3u;
    gc->arcMode = (unsigned)p->arcMode & 1u;
    gc->miTranslate = 1;
    gc->fgPixel = p->fg;
    gc->bgPixel = p->bg;
    gc->ops = &bridgeOps;
    gc->cowkit = b;
}

/* the server's ChangeGC, for what the rasterizers change: the foreground (double dashes); 0.37.16: and
   what miarc.c sets on its scratch GC.  The values come in the order of the mask's bits, as the server's. */
int cowkitMiChangeGC(void *client, GCPtr pGC, unsigned long mask, ChangeGCVal *pval)
{
    unsigned long bit;
    (void)client;
    for (bit = 1; bit && bit <= mask; bit <<= 1) {
        unsigned int v;
        if (!(mask & bit))
            continue;
        v = (pval++)->val;
        switch (bit) {
        case GCFunction: pGC->alu = (unsigned char)v; break;
        case GCForeground: pGC->fgPixel = v; break;
        case GCBackground: pGC->bgPixel = v; break;
        case GCLineWidth: pGC->lineWidth = (unsigned short)v; break;
        case GCLineStyle: pGC->lineStyle = v & 3u; break;
        case GCCapStyle: pGC->capStyle = v & 3u; break;
        case GCJoinStyle: pGC->joinStyle = v & 3u; break;
        default: break;   /* nothing else is changed by the rasterizers */
        }
    }
    return 0;
}

void *cowkitMiReallocarray(void *p, size_t n, size_t s)
{
    if (s && n > ((size_t)-1) / s)
        return NULL;
    return realloc(p, (n && s) ? n * s : 1);
}

static DDXPointPtr toPoints(int n, const int *xy)
{
    DDXPointPtr p = (DDXPointPtr)malloc(sizeof(DDXPointRec) * (size_t)(n > 0 ? n : 1));
    int i;
    if (p)
        for (i = 0; i < n; ++i) {
            p[i].x = (short)xy[2 * i];
            p[i].y = (short)xy[2 * i + 1];
        }
    return p;
}

void cowkitMiWideLines(const CowkitMiParams *prm, const CowkitMiSink *sink, int n, const int *xy)
{
    BridgeState b;
    DrawableRec d;
    GC gc;
    DDXPointPtr p;
    if (n <= 0)
        return;
    setUp(prm, sink, &b, &d, &gc);
    p = toPoints(n, xy);
    if (!p)
        return;
    bPolylines(&d, &gc, CoordModeOrigin, n, p);
    free(p);
}

void cowkitMiRectangles(const CowkitMiParams *prm, const CowkitMiSink *sink, int n, const int *xywh)
{
    BridgeState b;
    DrawableRec d;
    GC gc;
    xRectangle *r;
    int i;
    if (n <= 0)
        return;
    setUp(prm, sink, &b, &d, &gc);
    r = (xRectangle *)malloc(sizeof(xRectangle) * (size_t)n);
    if (!r)
        return;
    for (i = 0; i < n; ++i) {
        r[i].x = (short)xywh[4 * i];
        r[i].y = (short)xywh[4 * i + 1];
        r[i].width = (unsigned short)xywh[4 * i + 2];
        r[i].height = (unsigned short)xywh[4 * i + 3];
    }
    miPolyRectangle(&d, &gc, n, r);
    free(r);
}

static xArc *toArcs(int n, const int *a)
{
    xArc *r = (xArc *)malloc(sizeof(xArc) * (size_t)(n > 0 ? n : 1));
    int i;
    if (r)
        for (i = 0; i < n; ++i) {
            r[i].x = (short)a[6 * i];
            r[i].y = (short)a[6 * i + 1];
            r[i].width = (unsigned short)a[6 * i + 2];
            r[i].height = (unsigned short)a[6 * i + 3];
            r[i].angle1 = (short)a[6 * i + 4];
            r[i].angle2 = (short)a[6 * i + 5];
        }
    return r;
}

void cowkitMiFillArcs(const CowkitMiParams *prm, const CowkitMiSink *sink, int n, const int *xywhaa)
{
    BridgeState b;
    DrawableRec d;
    GC gc;
    xArc *a;
    if (n <= 0)
        return;
    setUp(prm, sink, &b, &d, &gc);
    a = toArcs(n, xywhaa);
    if (!a)
        return;
    miPolyFillArc(&d, &gc, n, a);
    free(a);
}

/* [patched] 0.37.35.02, found while porting XEphem (its Windows interface's XCanvas against Xvfb):
   a zero-width, solid arc inside the clip is drawn by the server's fb itself (fb/fbarc.c fbPolyArc ->
   fbbits.h ARC), not by mizerarc.c.  The two differ in one thing: for a whole circle of even diameter
   mizerarc.c's miZeroArcPts drops the last four points when they repeat the four before them (the
   points on the diagonals), fbbits.h's ARC puts them twice.  With GXcopy nothing shows; with GXxor
   (XEphem's rubber bands and markers) the four pixels are left as they were.  So: put them again. */
static void fbArcRepeats(DrawablePtr dr, GCPtr gc, xArc *arc)
{
    miZeroArcRec info;
    int x, y, k1, k3, a, b, d, dx, dy;
    int haveB = 0, bx = 0, by = 0;
    int yorgh, xorghp;
    DDXPointRec pts[4];
    if (arc->width != arc->height || (arc->width & 1) || !miZeroArcSetup(arc, &info, TRUE))
        return;
    MIARCSETUP();
    (void)dx; (void)dy;
    yorgh = info.yorg + info.h;
    xorghp = info.xorg + info.h;
    for (;;) {
        pts[0].x = (short)(info.xorg + x); pts[0].y = (short)(info.yorg + y);
        pts[1].x = (short)(info.xorg - x); pts[1].y = (short)(info.yorg + y);
        pts[2].x = (short)(info.xorg - x); pts[2].y = (short)(info.yorgo - y);
        pts[3].x = (short)(info.xorg + x); pts[3].y = (short)(info.yorgo - y);
        if (a < 0)
            break;
        bx = xorghp - y;   /* the last of the second four: (xorghp - y, yorgh + x) */
        by = yorgh + x;
        haveB = 1;
        MIARCCIRCLESTEP(;);
    }
    if (x > 1 && haveB && pts[3].x == bx && pts[3].y == by)
        (*gc->ops->PolyPoint)(dr, gc, CoordModeOrigin, 4, pts);
}

void cowkitMiArcs(const CowkitMiParams *prm, const CowkitMiSink *sink, int n, const int *xywhaa)
{
    BridgeState b;
    DrawableRec d;
    GC gc;
    xArc *a;
    if (n <= 0)
        return;
    setUp(prm, sink, &b, &d, &gc);
    a = toArcs(n, xywhaa);
    if (!a)
        return;
    miPolyArc(&d, &gc, n, a);   /* 0.37.16: zero width -> mizerarc.c, wide -> miarc.c */
    if (prm->fbArc && n == 1)
        fbArcRepeats(&d, &gc, a);   /* 0.37.35.02 */
    free(a);
}

/* what miwideline.c's miPolylines calls; cowkit_x11 never sends zero-width lines here (xraster.cpp
   draws them), but keep the server's routing.  0.37.16: miWideArc is miarc.c's own now. */
void miZeroLine(DrawablePtr d, GCPtr pGC, int mode, int n, DDXPointPtr pts) { bPolylines(d, pGC, mode, n, pts); }
void miZeroDashLine(DrawablePtr d, GCPtr pGC, int mode, int n, DDXPointPtr pts) { bPolylines(d, pGC, mode, n, pts); }
