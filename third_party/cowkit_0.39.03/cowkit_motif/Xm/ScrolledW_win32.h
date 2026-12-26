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
/* ScrolledW_win32.h: XmScrolledWindow (XmAUTOMATIC) for a native Windows program: a child window
 * that shows part of a larger one, with scroll bars when it does not fit.  CowKit 0.37.35.05,
 * requested by Forrest Cowcat.  The work window is a child of this one and has its full size; it is
 * moved, as Motif moves it, so it needs to know nothing.
 */
#ifndef COWKIT_MOTIF_XM_SCROLLEDW_WIN32_H
#define COWKIT_MOTIF_XM_SCROLLEDW_WIN32_H

#include <windows.h>

namespace cowkit::motif::win32 {

HWND createScrolledWindow (HWND parent, int id);
/* XmNworkWindow, created with the scrolled window as its parent, and its size */
void scrolledWindowSetWork (HWND sw, HWND work, int w, int h);
/* the middle of the work window in the middle */
void scrolledWindowCenter (HWND sw);
void scrolledWindowScroll (HWND sw, int dx, int dy);	/* by so many pixels, as far as it goes */
bool scrolledWindowRoom (HWND sw);	/* there is something to scroll (0.37.35.09) */

} // namespace cowkit::motif::win32

#endif /* COWKIT_MOTIF_XM_SCROLLEDW_WIN32_H */
