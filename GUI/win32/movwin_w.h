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
/* movwin_w.h: the two windows every view of the Windows interface can use: the user annotation
 * (annotmenu.cpp) and the movie loop (moviemenu.cpp).  68, requested by Forrest Cowcat.  After w32.h.
 */
#ifndef MOVWIN_W_H
#define MOVWIN_W_H

#include <string>

#include "xcanvas.h"

/* annotwin_w.cpp */
extern void annot_open (void);				/* ano_manage */
/* annotation can be put on this drawing area; name: a literal, the area's in the Motif program */
extern void annot_area (HWND area, const char *name);

/* moviewin_w.cpp */
extern void movie_open (void);				/* ml_manage */
/* the picture as the movie's next frame, with stamp (not when empty) under it */
extern void movie_add (const XCanvas &cv, const std::string &stamp);

#endif /* MOVWIN_W_H */
