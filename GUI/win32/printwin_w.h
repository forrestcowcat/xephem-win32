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
/* printwin_w.h: the Print window of every view, 67, requested by Forrest Cowcat.  After w32.h.
 */
#ifndef PRINTWIN_W_H
#define PRINTWIN_W_H

#include <functional>

#include "psout.h"

/* XPSAsk: ask for a file or the printer; then go writes the page.  isup: the view still shows something to
 * print, else notup is said (NULL: print anyway) */
extern void print_ask (const char *apname, const std::function<void (PSOut &)> &go, const std::function<bool ()> &isup = nullptr,
    const char *notup = nullptr);

#endif /* PRINTWIN_W_H */
