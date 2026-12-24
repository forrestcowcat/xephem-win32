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
/* pngfile.h: a picture as a .png file.  68: moved here from GUI/xephem/moviemenu.cpp, for the Win32
 * front end too.
 */
#ifndef PNGFILE_H
#define PNGFILE_H

#include <string>

/* rgb: 3 bytes a pixel.  0, or -1 with msg */
extern int png_write (const char *fn, const unsigned char *rgb, int w, int h, std::string &msg);

#endif /* PNGFILE_H */
