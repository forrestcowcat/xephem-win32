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
/* PanedW_win32.h: the sash of XmPanedWindow for a native Windows program: a horizontal bar between two
 * windows, one above the other, that can be dragged.  CowKit 0.37.35.12, requested by Forrest Cowcat.
 * The program keeps the two windows' heights; the bar says how far it was moved.
 */
#ifndef COWKIT_MOTIF_XM_PANEDW_WIN32_H
#define COWKIT_MOTIF_XM_PANEDW_WIN32_H

#include <windows.h>

#include <functional>

namespace cowkit::motif::win32 {

/* moved (dy, done): the pointer is dy pixels lower than the bar; the program moves the bar with its windows.
 * done: the button is up.  With the keyboard: the Up and Down keys while it has the focus.
 */
HWND createSash (HWND parent, int id, const std::function<void (int dy, bool done)> &moved);

} // namespace cowkit::motif::win32

#endif /* COWKIT_MOTIF_XM_PANEDW_WIN32_H */
