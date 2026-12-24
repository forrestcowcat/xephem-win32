/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_motif, the half without Qt (0.37.35.03): things Motif, Xt and Xlib give a program and
 * Win32 does not, written for Forrest Cowcat's native Windows version of XEphem. No Motif code is
 * used, in namespace cowkit::motif. No Qt, no X server; portable C++17.
 *
 * 如果我是dj 你会爱我吗
 * If I were a DJ, would you love me?
 *
 * @forrestcowcat | Spotify: ... | ASOT 1251: ...
 * https://open.spotify.com/artist/3eb84Zpkfx3p3G3XPa1Gjz
 * https://www.youtube.com/watch?v=rkD7QUqlqDw
 * "To John Ioannidis, your code fire burns forever in this repository."
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy of this software
 * and associated documentation files, to deal in the software without restriction, subject to
 * the conditions in LICENSE. THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND.
 */
/* ThemeBars_win32.h: a window's own scroll bars (WS_VSCROLL, WS_HSCROLL) in the theme's colours.  CowKit
 * 0.37.35.14, requested by Forrest Cowcat.  For Theme_win32.cpp; a program needs Theme_win32.h only.
 */
#ifndef COWKIT_MOTIF_XM_THEMEBARS_WIN32_H
#define COWKIT_MOTIF_XM_THEMEBARS_WIN32_H

#include <windows.h>

namespace cowkit::motif::win32 {

/* before the window sees the message: true: it was for the bars, r is the answer */
bool barsBefore (HWND h, UINT m, WPARAM w, LPARAM l, LRESULT &r);
/* after it: Windows may have painted the bars its own way */
void barsAfter (HWND h, UINT m);
void barsGone (HWND h);			/* WM_NCDESTROY */

} // namespace cowkit::motif::win32

#endif /* COWKIT_MOTIF_XM_THEMEBARS_WIN32_H */
