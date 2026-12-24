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
/* annot_w.h: the user annotation (annotmenu.cpp) in the scenes of the Windows interface: which there
 * are, and drawing them.  The window that makes them is annotwin_w.cpp.  68, requested by Forrest Cowcat.
 * No Windows headers.
 */
#ifndef ANNOT_W_H
#define ANNOT_W_H

#include "annot.h"
#include "xcanvas.h"

extern Annots &annots (void);
/* ano_draw: those of the drawing area win (its name in the Motif program, so that their files fit both) */
extern void annot_draw (const char *win, XCanvas &cv, const Annots::Conv &conv, int arg = 0);
extern XPen annot_pen (void);
/* pixels stay pixels: the views that have no better coordinates */
extern int annot_pixels (double *ap, double *bp, int *xp, int *yp, int w2x, int arg);

#endif /* ANNOT_W_H */
