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
/* graphics_w.h: Preferences > Graphics Settings of the Windows interface: Consed's graphics options (graphics
 * API, performance display, HDR, shadows, anti-aliasing, vertical sync).  58, requested by Forrest Cowcat.
 * CowKit does the work (cowkit_x11/graphics, cowkit_motif/Xm/GraphicsMenu_win32); here they are read
 * from and kept in the user's resource file:
 *   XEphem.Win32GraphicsAPI          auto, off, d3d11, d3d12, d3d9, opengl, vulkan
 *   XEphem.Win32PerformanceDisplay   True (as Consed: on by default)
 *   XEphem.Win32HDR                  True: where the display has it
 *   XEphem.Win32Shadows              True
 *   XEphem.Win32VerticalSync         True
 */
#ifndef GRAPHICS_W_H
#define GRAPHICS_W_H

extern void graphics_colors (void);	/* 72: from the resources */
extern void graphics_start (void);		/* before the first window */
extern void graphics_text (bool modern);	/* the display's text: Windows' font, or X's */

#endif /* GRAPHICS_W_H */
