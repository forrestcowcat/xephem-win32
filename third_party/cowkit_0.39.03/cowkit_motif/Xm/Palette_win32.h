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
/* Palette_win32.h: the five colours a Motif widget is drawn with (XmNbackground, foreground,
 * troughColor, topShadowColor, bottomShadowColor) for CowKit's Win32 controls.  CowKit 0.37.35.04,
 * requested by Forrest Cowcat.  Windows' own colours until the program sets others (a green Motif
 * look, a dark one).
 */
#ifndef COWKIT_MOTIF_XM_PALETTE_WIN32_H
#define COWKIT_MOTIF_XM_PALETTE_WIN32_H

#include <windows.h>

namespace cowkit::motif::win32 {

struct Palette {
    COLORREF background, foreground, trough, topShadow, bottomShadow;
    COLORREF slider = CLR_INVALID;	/* (0.37.35.06) XmScale's; CLR_INVALID: background, as Motif */
};

Palette palette (void);
void setPalette (const Palette &p);	/* then repaint the windows */
void resetPalette (void);		/* Windows' own again */

/* XmeDrawShadows: a frame of `thick` pixels, raised (XmSHADOW_OUT) or sunken (XmSHADOW_IN) */
void drawShadow (HDC dc, const RECT &r, bool raised, int thick = 2);
void fillColor (HDC dc, const RECT &r, COLORREF c);

} // namespace cowkit::motif::win32

#endif /* COWKIT_MOTIF_XM_PALETTE_WIN32_H */
