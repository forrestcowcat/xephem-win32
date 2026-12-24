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
/* PanedW_win32.cpp: see PanedW_win32.h.  CowKit 0.37.35.12, requested by Forrest Cowcat. */

#include "PanedW_win32.h"
#include "Palette_win32.h"

namespace cowkit::motif::win32 {

namespace {

const wchar_t cls[] = L"CowKitXmSash";
const int kStep = 10;		/* pixels of one key press */

struct Sash {
    std::function<void (int, bool)> moved;
    int y0 = 0;			/* where in the bar the button went down */
    bool down = false;
};

LRESULT CALLBACK
sashProc (HWND h, UINT m, WPARAM w, LPARAM l)
{
	Sash *s = (Sash *)GetWindowLongPtrW (h, GWLP_USERDATA);

	switch (m) {
	case WM_NCCREATE:
	    SetWindowLongPtrW (h, GWLP_USERDATA, (LONG_PTR)((CREATESTRUCTW *)l)->lpCreateParams);
	    break;
	case WM_NCDESTROY:
	    SetWindowLongPtrW (h, GWLP_USERDATA, 0);
	    delete s;
	    break;
	case WM_LBUTTONDOWN:
	    s->down = true;
	    s->y0 = (short)HIWORD (l);
	    SetFocus (h);
	    SetCapture (h);
	    return (0);
	case WM_MOUSEMOVE:
	    if (s->down && (short)HIWORD (l) != s->y0)
		s->moved ((short)HIWORD (l) - s->y0, false);
	    return (0);
	case WM_LBUTTONUP:
	    if (s->down)
		ReleaseCapture();
	    return (0);
	case WM_CAPTURECHANGED:
	    if (s->down) {
		s->down = false;
		s->moved (0, true);
	    }
	    return (0);
	case WM_GETDLGCODE:
	    return (DLGC_WANTARROWS);
	case WM_KEYDOWN:
	    if (w == VK_UP || w == VK_DOWN)
		s->moved (w == VK_UP ? -kStep : kStep, true);
	    return (0);
	case WM_SETFOCUS:
	case WM_KILLFOCUS:
	    InvalidateRect (h, NULL, TRUE);
	    return (0);
	case WM_ERASEBKGND:
	    return (1);
	case WM_PAINT:
	    {
		PAINTSTRUCT ps;
		RECT r;
		const Palette p = palette();
		HDC dc = BeginPaint (h, &ps);
		GetClientRect (h, &r);
		fillColor (dc, r, p.background);
		/* a line across, and the grip at the right end, as Motif's */
		int y = r.bottom/2;
		drawShadow (dc, RECT {0, y - 1, r.right, y + 1}, false, 1);
		RECT g = {r.right - 26, 0, r.right - 10, r.bottom};
		fillColor (dc, g, GetFocus() == h ? p.trough : p.background);
		drawShadow (dc, g, true, 1);
		EndPaint (h, &ps);
	    }
	    return (0);
	}
	return (DefWindowProcW (h, m, w, l));
}

} // namespace

HWND
createSash (HWND parent, int id, const std::function<void (int, bool)> &moved)
{
	static bool first = true;
	HINSTANCE inst = GetModuleHandleW (NULL);

	if (first) {
	    WNDCLASSEXW wc;
	    ZeroMemory (&wc, sizeof(wc));
	    wc.cbSize = sizeof(wc);
	    wc.style = CS_HREDRAW | CS_VREDRAW;
	    wc.lpfnWndProc = sashProc;
	    wc.hInstance = inst;
	    wc.hCursor = LoadCursorW (NULL, (LPCWSTR)IDC_SIZENS);
	    wc.lpszClassName = cls;
	    if (!RegisterClassExW (&wc))
		return (NULL);
	    first = false;
	}
	Sash *s = new Sash;
	s->moved = moved;
	return (CreateWindowExW (0, cls, L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP, 0, 0, 0, 0, parent, (HMENU)(INT_PTR)id, inst, s));
}

} // namespace cowkit::motif::win32
