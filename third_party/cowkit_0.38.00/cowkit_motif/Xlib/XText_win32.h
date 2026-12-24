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
/* XText_win32.h: an XTextEngine that draws with a Windows font (GDI, anti-aliased): the size, weight
 * and slant an X font name (XLFD) asks for, in the typeface of Windows' own dialogs (Segoe UI).
 * CowKit 0.37.35.06, requested by Forrest Cowcat.
 */
#ifndef COWKIT_MOTIF_XLIB_XTEXT_WIN32_H
#define COWKIT_MOTIF_XLIB_XTEXT_WIN32_H

#include <windows.h>

#include <cowkit_motif/Xlib/XCanvas.h>

namespace cowkit::motif::win32 {

/* there is one; XCanvas::setTextEngine (windowsText()) turns it on.  Symbol fonts stay X's. */
XTextEngine *windowsText (void);

/* 0.37.35.14: the Windows font for an X font's name, for WM_SETFONT; NULL for X's own (symbols).  Kept. */
HFONT windowsFont (const std::string &xlfd);

} // namespace cowkit::motif::win32

#endif /* COWKIT_MOTIF_XLIB_XTEXT_WIN32_H */
