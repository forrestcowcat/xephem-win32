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
/* winopen.h: [patched] 10 -- Windows only (winopen.cpp), requested by Forrest Cowcat */
#ifndef WINOPEN_H
#define WINOPEN_H
#if defined(_WIN32) || defined(XEPHEM_YOURS)
extern int xe_shell_open (const char *what);		/* 0 if Windows opened it */
extern int xe_has_url_handler (const char *scheme);	/* e.g. "spotify" */
#endif
#endif
