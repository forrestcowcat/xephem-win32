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
/* drawlist_x.h: play a DrawList (data/drawlist.h) back with X and the XPS PostScript calls.
 * [patched] 14, requested by Forrest Cowcat.
 */
#ifndef DRAWLIST_X_H
#define DRAWLIST_X_H

#include <X11/Xlib.h>
#include <X11/Intrinsic.h>

#include "drawlist.h"

struct DLXTarget {
    Display *dsp;
    Drawable win;
    GC *gcs;			/* indexed by DLOp::color */
    PickList *lists;		/* indexed by DLOp::list */
    Widget depth_w;		/* DL_IMAGE: the widget whose XmNdepth the image gets */
    unsigned long *imgpix;	/* DL_IMAGE: pixel of each index */
    unsigned long imgbg;	/* DL_IMAGE: pixel of index -1 */
    void (*hook) (const DLOp &op, Drawable win, void *arg);
    void *hookarg;
};

extern void dl_render (const DrawList &dl, const DLXTarget &t);

#endif /* DRAWLIST_X_H */
