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
/* look_w.h: how the Windows interface looks (54, requested by Forrest Cowcat): the Glass theme
 * (Cowcat Blue) and modern fonts, both on until turned off in the Preferences menu; each choice is
 * kept for the next start.  The work is CowKit's (cowkit_motif/Xm/Theme_win32, Xlib/XText_win32).
 * XEphem.CowcatBlue is the Motif program's, off by default there: these have names of their own.
 */
#ifndef LOOK_W_H
#define LOOK_W_H

#include <windows.h>

extern void look_start (void);		/* after the resources, before the first window */
/* a setting into the user's resource file at once; def: its value when it is not there */
extern void look_keep (const char *name, const char *value, const char *def);
extern bool look_glass (void);		/* XEphem.Win32Glass */
extern bool look_modern (void);		/* XEphem.Win32ModernFonts */
extern void look_setglass (bool on);
extern void look_setmodern (bool on);
extern bool look_night (void);		/* 66: Colors > Night mode: everything on black, in XEphem.NightColor */
extern void look_setnight (bool on);	/* until the next look_newres() or start: the resource is the Colors window's */
extern void look_newres (void);		/* 66: the resources of fonts and colours changed: all windows again */
extern HFONT look_font (void);		/* the controls': Windows' message font, or the classic one */

#endif /* LOOK_W_H */
