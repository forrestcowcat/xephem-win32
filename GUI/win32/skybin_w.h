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
/* skybin_w.h: the binary system map of the Windows interface without its window (57, requested by
 * Forrest Cowcat), from GUI/xephem/skybinary.cpp: the orbit of a BINARYSTAR and its table.  No
 * Windows headers.
 */
#ifndef SKYBIN_W_H
#define SKYBIN_W_H

#include <string>

#include "astro.h"
#include "xcanvas.h"

/* draw the binary system op, now at np, on all of cv (bs_update); the table's text */
extern std::string skb_draw (Now *np, Obj op, XCanvas &cv);

/* 67: the same, into the file */
class PSOut;
extern void skb_print (Now *np, const Obj &op, XCanvas &cv, PSOut &out);

#endif /* SKYBIN_W_H */
