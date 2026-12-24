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
/* XPresenter_win32.cpp: an XCanvas shown by GDI.  CowKit 0.37.35.04, requested by Forrest Cowcat. */

#include <windows.h>

#include "XCanvas.h"
#include "XPresenter.h"

namespace cowkit::motif {

namespace {

class GdiPresenter : public XPresenter
{
    public:
	explicit GdiPresenter (HWND h) : hwnd(h) {}

	bool
	present (const XPicture &c) override
	{
	    BITMAPINFO bi;
	    HDC dc = GetDC (hwnd);
	    int w = c.w, h = c.h, n = 0;

	    if (!dc)
		return (false);
	    ZeroMemory (&bi, sizeof(bi));
	    bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
	    bi.bmiHeader.biWidth = w;
	    bi.bmiHeader.biHeight = -h;		/* rows top down */
	    bi.bmiHeader.biPlanes = 1;
	    bi.bmiHeader.biBitCount = 32;
	    bi.bmiHeader.biCompression = BI_RGB;
	    if (w > 0 && h > 0)
		n = SetDIBitsToDevice (dc, 0, 0, (DWORD)w, (DWORD)h, 0, 0, 0, (UINT)h, c.pixels, &bi,
								DIB_RGB_COLORS);
	    ReleaseDC (hwnd, dc);
	    return (n > 0 || w <= 0 || h <= 0);
	}

	std::string info (void) const override { return ("GDI"); }
	std::string api (void) const override { return ("GDI"); }

    private:
	HWND hwnd;
};

} // namespace

std::unique_ptr<XPresenter>
createPresenterWin32 (void *window)
{
	return (std::make_unique<GdiPresenter> ((HWND)window));
}

} // namespace cowkit::motif
