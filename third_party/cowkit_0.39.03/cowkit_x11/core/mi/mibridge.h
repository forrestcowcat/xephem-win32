/*
 * mibridge.h -- [patched] CowKit 0.37.15 (tier 3a-M4), requested by Forrest Cowcat.
 * Between cowkit_x11 (core/midraw.cpp, which includes Xlib's headers: its GC is Xlib's) and the X.Org
 * server's mi rasterizers (the .c files in core/mi, whose GC is the server's, see shim/mi_shim.h).  Plain C types
 * only, so neither side sees the other's GC.  Everything the rasterizers draw comes back as spans,
 * rectangles or zero-width lines through the sink, in drawable coordinates, with the foreground pixel
 * the server would draw them in (double dashes change it).
 * [patched] 0.37.16 (tier 3a-M5), requested by Forrest Cowcat: arcs of any width (miarc.c); the sink's
 * otherArc and cowkitMiZeroArcs are gone (cowkitMiArcs), the drawable's size is passed (drawW / drawH).
 *
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * In memory of John Ioannidis, who first tried to bring Consed to Windows.
 */
#ifndef COWKIT_X11_MIBRIDGE_H
#define COWKIT_X11_MIBRIDGE_H

#ifdef __cplusplus
extern "C" {
#endif

typedef struct CowkitMiParams {
    int lineWidth, lineStyle, capStyle, joinStyle, fillStyle, alu, arcMode;
    unsigned long fg, bg;
    int dashLength, dashOffset;     /* the GC's dashes as cowkit_x11 keeps them: one length, on and off alike */
    int drawW, drawH;               /* 0.37.16: the drawable's size (miarc.c's scratch bitmap stops there); 0: unknown */
    int fbArc;                      /* 0.37.35.02: cowkitMiArcs with one arc that the server's fb draws itself (fbArc32) */
} CowkitMiParams;

typedef struct CowkitMiSink {
    void *ctx;
    void (*spans)(void *ctx, int n, const int *xy, const int *widths, unsigned long fg);   /* xy: x0 y0 x1 y1 ... */
    void (*rects)(void *ctx, int n, const int *xywh, unsigned long fg);
    void (*zeroLines)(void *ctx, int n, const int *xy, unsigned long fg);                 /* a polyline, absolute */
} CowkitMiSink;

/* mode is always CoordModeOrigin here: cowkit_x11 has made the points absolute */
void cowkitMiWideLines(const CowkitMiParams *, const CowkitMiSink *, int n, const int *xy);
void cowkitMiRectangles(const CowkitMiParams *, const CowkitMiSink *, int n, const int *xywh);
void cowkitMiFillArcs(const CowkitMiParams *, const CowkitMiSink *, int n, const int *xywhaa);
void cowkitMiArcs(const CowkitMiParams *, const CowkitMiSink *, int n, const int *xywhaa);   /* any width (miPolyArc) */

#ifdef __cplusplus
}
#endif

#endif
