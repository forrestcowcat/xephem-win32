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
/* setwins_w.h: the windows about the program's own settings (66, requested by Forrest Cowcat): Save,
 * Fonts, Colors, Network setup, and the user manual.  After w32.h.
 */
#ifndef SETWINS_W_H
#define SETWINS_W_H

#include <string>

/* savewin_w.cpp: saveres.cpp's sr_* */
extern void save_start (void);			/* what is in the resources now is what was last saved */
extern void save_open (void);			/* Preferences > Save: sr_manage */
extern bool save_quit (HWND main);		/* x_quit: false: do not */
extern std::string save_was (const std::string &res);	/* a resource's last-saved value */
/* lookwin_w.cpp: srf_*, src_* */
extern void fonts_open (void);			/* Preferences > Fonts */
extern void colors_open (void);			/* Preferences > Colors */
extern void colors_start (void);		/* night vision, the controls' own colours and fonts (sr_chknightv) */
/* netwin_w.cpp */
extern void net_start (void);			/* what the resources say: net_create, net_setup, net_save */
extern void net_open (void);			/* File > Network setup: net_manage */
/* helpwin_w.cpp */
extern void help_open (const char *tag);	/* hlp_dialog */
extern void help_config (void);			/* hlp_config */
extern void help_context (void);		/* hlp_onContext */

#endif /* SETWINS_W_H */
