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
/* PSPage_win32.h: show a page of simple PostScript on a Windows device context.
 * CowKit 0.37.35.15, found porting XEphem, requested by Forrest Cowcat.  An X program prints by writing
 * PostScript and piping it to lpr; a Windows printer seldom knows PostScript, and Windows has nothing
 * that reads it.  This reads what such programs write -- paths, curves, text, 8-bit images, their own
 * procedures -- and draws it with GDI: it is not a full interpreter (no filters, forms, patterns or
 * clipping to a path, images only with currentfile readhexstring; fonts are Windows' nearest).
 */
#ifndef COWKIT_MOTIF_XM_PSPAGE_WIN32_H
#define COWKIT_MOTIF_XM_PSPAGE_WIN32_H

#include <windows.h>

#include <string>

namespace cowkit::motif::win32 {

/* draw the first page of ps, its point (0, 0) at [x0, y0] of dc (the lower left corner of the paper)
 * and sx, sy device pixels to a point.  false: err says what it did not understand */
bool psPage (HDC dc, const std::string &ps, double x0, double y0, double sx, double sy, std::string &err);

/* Windows' print dialog, with A4 or Letter paper to begin with, then the first page of ps on the printer
 * the user chose.  0: cancelled, 1: printed, -1: err says why not */
int psPrint (HWND owner, const std::string &ps, const wchar_t *docname, bool a4, std::string &err);

} // namespace cowkit::motif::win32

#endif /* COWKIT_MOTIF_XM_PSPAGE_WIN32_H */
