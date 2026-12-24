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
/* rottext_w.h: text at any angle and size on an XCanvas (54, requested by Forrest Cowcat):
 * GUI/xephem/rotated.cpp's XRotDrawAlignedString (xvertext 5.0, Copyright (c) 1993 Alan Richardson;
 * its notice is in rotated.cpp) as ps.cpp's XPSRotDrawAlignedString calls it, bit for bit.  The
 * trails' time stamps and the Sky View's grid labels use it.
 */
#ifndef ROTTEXT_W_H
#define ROTTEXT_W_H

#include <string>

#include "xcanvas.h"

/* where [x,y] is on the text; rotated.h's numbers */
enum { RT_NONE, RT_TLEFT, RT_TCENTRE, RT_TRIGHT, RT_MLEFT, RT_MCENTRE, RT_MRIGHT, RT_BLEFT, RT_BCENTRE, RT_BRIGHT };

/* angle: degrees counterclockwise about [x,y]; mag: how much larger than font */
extern void rt_draw (XCanvas &cv, const XPen &gc, const std::string &font, double angle, double mag, int x,
    int y, const char *text, int align);

#endif /* ROTTEXT_W_H */
