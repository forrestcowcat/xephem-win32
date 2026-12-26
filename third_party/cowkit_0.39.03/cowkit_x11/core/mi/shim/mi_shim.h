/*
 * mi_shim.h -- [patched] CowKit 0.37.15 (tier 3a-M4), requested by Forrest Cowcat.
 * The few X server types and calls that the X.Org server's mi rasterizers (copied unchanged next to
 * this folder: miwideline.c, mifillarc.c, mizerarc.c, midash.c, mipolyrect.c, and miarc.c since
 * 0.37.16 -- MIT licence, their notices kept) need, so they compile inside cowkit_x11 with no X server.  A GC here is only what
 * those files read; FillSpans / PolyPoint / PolyFillRect go back to cowkit_x11 (core/midraw.cpp), which
 * hands every span to the backend's fillRects -- the same pixels the X server would touch.
 *
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * In memory of John Ioannidis, who first tried to bring Consed to Windows.
 */
#ifndef COWKIT_X11_MI_SHIM_H
#define COWKIT_X11_MI_SHIM_H

#include <X11/X.h>
#include <X11/Xproto.h>
#include <X11/Xprotostr.h>
#include <X11/Xfuncproto.h>
#include <stdlib.h>
#include <stddef.h>
#include <limits.h>
#include <string.h>
#include <stdint.h>   /* int64_t (miwideline.c) */

#ifndef TRUE
#define TRUE 1
#define FALSE 0
#endif
typedef int Bool;
#ifndef MAXSHORT
#define MAXSHORT 32767
#define MINSHORT -32768
#endif
typedef unsigned long Pixel;

typedef struct _DDXPoint { short x, y; } DDXPointRec, *DDXPointPtr;
typedef struct _Box { short x1, y1, x2, y2; } BoxRec, *BoxPtr;

#ifndef min
#define min(a, b) (((a) < (b)) ? (a) : (b))
#define max(a, b) (((a) > (b)) ? (a) : (b))
#endif

struct _Drawable;
typedef struct _Screen {
    /* [patched] 0.37.16: miarc.c's scratch bitmap (a byte per pixel, mibridge.c) */
    struct _Drawable *(*CreatePixmap)(struct _Screen *, int width, int height, int depth, unsigned usage);
} ScreenRec, *ScreenPtr;
#define CREATE_PIXMAP_USAGE_SCRATCH 1

typedef struct _Drawable {
    unsigned char type;
    short x, y;                 /* always 0 here: the backend adds the drawable's place */
    unsigned short width, height;
    ScreenPtr pScreen;
    unsigned long serialNumber;
    unsigned char *cowkitBits;  /* [patched] 0.37.16: set only on miarc.c's scratch bitmap: width * height bytes, 0 / 1 */
} DrawableRec, *DrawablePtr;
typedef DrawableRec PixmapRec, *PixmapPtr;
typedef DrawableRec WindowRec, *WindowPtr;

struct _GC;
typedef struct _GCOps {
    void (*FillSpans)(DrawablePtr, struct _GC *, int n, DDXPointPtr pts, int *widths, int sorted);
    void (*PolyPoint)(DrawablePtr, struct _GC *, int mode, int n, DDXPointPtr pts);
    void (*PolyFillRect)(DrawablePtr, struct _GC *, int n, xRectangle *rects);
    void (*Polylines)(DrawablePtr, struct _GC *, int mode, int n, DDXPointPtr pts);   /* mipolyrect.c */
    /* [patched] 0.37.16, miarc.c: the scratch bitmap's 1 pixels drawn with this GC at x, y */
    void (*PushPixels)(struct _GC *, PixmapPtr bitmap, DrawablePtr dst, int w, int h, int x, int y);
} GCOps;

typedef struct _GC {
    ScreenPtr pScreen;
    unsigned char depth;
    unsigned char alu;
    unsigned short lineWidth;
    unsigned short dashOffset;
    unsigned short numInDashList;
    unsigned char *dash;
    unsigned int lineStyle:2;
    unsigned int capStyle:2;
    unsigned int joinStyle:2;
    unsigned int fillStyle:2;
    unsigned int fillRule:1;
    unsigned int arcMode:1;
    unsigned int miTranslate:1;
    Pixel fgPixel;
    Pixel bgPixel;
    unsigned long serialNumber;
    const GCOps *ops;
    void *cowkit;               /* cowkit_x11's own state for the call (core/midraw.cpp) */
} GC, *GCPtr;

typedef union { unsigned int val; void *ptr; } ChangeGCVal;
#define NullClient ((void *)0)
int cowkitMiChangeGC(void *client, GCPtr pGC, unsigned long mask, ChangeGCVal *pval);
#define ChangeGC cowkitMiChangeGC
#define ValidateGC(pDraw, pGC) ((void)0)

/* [patched] 0.37.16, miarc.c: its scratch GC and bitmap for functions that read the destination */
GCPtr cowkitMiGetScratchGC(unsigned depth, ScreenPtr pScreen);
void cowkitMiFreeScratchGC(GCPtr pGC);
void cowkitMiClearDrawable(DrawablePtr pDraw, GCPtr pGC);
void cowkitMiDestroyPixmap(PixmapPtr pPixmap, unsigned long id);
#define GetScratchGC cowkitMiGetScratchGC
#define FreeScratchGC cowkitMiFreeScratchGC
#define miClearDrawable cowkitMiClearDrawable
#define dixDestroyPixmap cowkitMiDestroyPixmap

#define xallocarray(n, s) reallocarray(NULL, (n), (s))
void *cowkitMiReallocarray(void *p, size_t n, size_t s);
#undef reallocarray
#define reallocarray cowkitMiReallocarray

#ifndef _X_EXPORT
#define _X_EXPORT
#endif
#ifndef _X_INLINE
#define _X_INLINE inline
#endif
#ifndef _X_COLD
#define _X_COLD
#endif

/* the mi entry points cowkit_x11 calls (core/midraw.cpp) */
void miWideLine(DrawablePtr, GCPtr, int mode, int npt, DDXPointPtr pPts);
void miWideDash(DrawablePtr, GCPtr, int mode, int npt, DDXPointPtr pPts);
void miPolyFillArc(DrawablePtr, GCPtr, int narcs, xArc *parcs);
void miZeroPolyArc(DrawablePtr, GCPtr, int narcs, xArc *parcs);
void miPolyRectangle(DrawablePtr, GCPtr, int nrects, xRectangle *pRects);
void miZeroLine(DrawablePtr, GCPtr, int mode, int npt, DDXPointPtr pPts);
void miZeroDashLine(DrawablePtr, GCPtr, int mode, int npt, DDXPointPtr pPts);
void miWideArc(DrawablePtr, GCPtr, int narcs, xArc *parcs);     /* miarc.c since 0.37.16 */
void miPolyArc(DrawablePtr, GCPtr, int narcs, xArc *parcs);
void miStepDash(int dist, int *pDashIndex, unsigned char *pDash, int numInDashList, int *pDashOffset);

#endif
