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
/* Palette_win32.cpp: see Palette_win32.h.  CowKit 0.37.35.04, requested by Forrest Cowcat. */

#include "Palette_win32.h"

namespace cowkit::motif::win32 {

static bool given;
static Palette mine;

Palette
palette (void)
{
	if (given)
	    return (mine);
	return (Palette {GetSysColor (COLOR_BTNFACE), GetSysColor (COLOR_BTNTEXT), GetSysColor (COLOR_SCROLLBAR),
			GetSysColor (COLOR_BTNHIGHLIGHT), GetSysColor (COLOR_BTNSHADOW), CLR_INVALID});
}

void
setPalette (const Palette &p)
{
	mine = p;
	given = true;
}

void
resetPalette (void)
{
	given = false;
}

void
fillColor (HDC dc, const RECT &r, COLORREF c)
{
	COLORREF old = SetBkColor (dc, c);

	ExtTextOutW (dc, 0, 0, ETO_OPAQUE, &r, L"", 0, NULL);
	SetBkColor (dc, old);
}

void
drawShadow (HDC dc, const RECT &r, bool raised, int thick)
{
	Palette p = palette();
	COLORREF tl = raised ? p.topShadow : p.bottomShadow, br = raised ? p.bottomShadow : p.topShadow;

	for (int i = 0; i < thick; i++) {
	    RECT a = {r.left + i, r.top + i, r.right - i, r.bottom - i};
	    if (a.right - a.left < 2 || a.bottom - a.top < 2)
		return;
	    fillColor (dc, RECT {a.left, a.bottom - 1, a.right, a.bottom}, br);
	    fillColor (dc, RECT {a.right - 1, a.top, a.right, a.bottom}, br);
	    fillColor (dc, RECT {a.left, a.top, a.right - 1, a.top + 1}, tl);
	    fillColor (dc, RECT {a.left, a.top, a.left + 1, a.bottom - 1}, tl);
	}
}

} // namespace cowkit::motif::win32
