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
/* wxmap.h: the live weather map of the Earth view.  67: moved here from GUI/xephem/earthmenu3.cpp.
 */
#ifndef WXMAP_H
#define WXMAP_H

#include <vector>

/* e_getwxgif: the gif file as it is on the server (or in /tmp/latest_cmoll.gif, to test).
 * return 0 if ok, else -1 and a message */
extern int wx_getgif (std::vector<unsigned char> &gif);

#endif /* WXMAP_H */
