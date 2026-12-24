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
/* mainview_w.h: the main window's contents (mainview_w.cpp, 50) for mainwin.cpp.  After w32.h. */
#ifndef MAINVIEW_W_H
#define MAINVIEW_W_H

extern SIZE mainview_create (HWND parent);	/* the controls; returns the size they need */
extern void mainview_start (void);		/* settings from the resources, first numbers */
extern void mainview_go (int dir);		/* Update / Stop 0, one step +1 or -1 */
extern void mainview_prefs (void);		/* a preference changed */
extern int mainview_message (UINT m, WPARAM wp, LPARAM lp, LRESULT *res);	/* 1: handled */

/* 54: another font for the controls */
extern void mainview_restyle (void);

#endif /* MAINVIEW_W_H */
