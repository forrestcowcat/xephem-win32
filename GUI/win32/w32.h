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
/* w32.h: what the files of the native Windows interface share.  48, requested by Forrest Cowcat.
 *
 * The Windows interface is a translation of GUI/xephem (Motif) to USER32 / GDI, one window at a
 * time, on the same data/ layer; views will be drawn with CowKit's Win32RHI.  Text is UTF-8
 * inside, UTF-16 only at the Windows calls (w32_wide / w32_utf8).
 */
#ifndef W32_H
#define W32_H

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
/* The rest of XEphem is built with NOGDI (11): wingdi.h's FIXED type and XEphem's FIXED object
 * type clash.  The interface needs GDI, so here wingdi's FIXED is renamed while windows.h is read.
 * Include this before astro.h: its Now shorthands (#define pressure np->n_pressure ...) would
 * rewrite the members of Windows' own structs. */
#ifdef NOGDI
#undef NOGDI
#endif
#define FIXED W32_GDI_FIXED
#include <winsock2.h>
#include <windows.h>
#include <commctrl.h>
#undef FIXED

#include <string>

#include "resdb.h"

#include "astro.h"	/* after windows.h */

#define W32_APPCLASS	"XEphem"
#define WM_XE_SOCKET	(WM_APP + 1)	/* WSAAsyncSelect: wParam = socket */

/* winmain.cpp */
extern HINSTANCE w32_inst;
extern ResDB &w32_res (void);
extern std::wstring w32_wide (const char *s);
extern std::string w32_utf8 (const wchar_t *s);
extern const char *w32_resfile (void);

/* host_win32.cpp */
extern void host_win32_install (void);
extern void host_win32_socket (WPARAM sock, LPARAM ev);
extern Now *w32_now (void);

/* mainwin.cpp */
extern HWND w32_main;
extern HWND w32_create_main (void);
extern void w32_status (const char *text);
extern void w32_status_done (void);
extern void w32_progress (int percent);		/* 63: pm_set; < 0: done (toolwin_w.cpp) */
extern int w32_translate (MSG *msg);	/* accelerators; 1 if handled */

#endif /* W32_H */
