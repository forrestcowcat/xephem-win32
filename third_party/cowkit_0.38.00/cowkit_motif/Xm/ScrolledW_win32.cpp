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
/* ScrolledW_win32.cpp: see ScrolledW_win32.h.  CowKit 0.37.35.05, requested by Forrest Cowcat. */

#include "ScrolledW_win32.h"
#include "Palette_win32.h"
#include "Theme_win32.h"

namespace cowkit::motif::win32 {

namespace {

const wchar_t cls[] = L"CowKitXmScrolledWindow";
const int kLine = 20;		/* pixels of one step */

struct Scrolled {
    HWND work = NULL;
    int w = 0, h = 0;		/* of the work window */
    int x = 0, y = 0;		/* what is at the top left corner */
    bool busy = false;
};

Scrolled *
data (HWND h)
{
	return ((Scrolled *)GetWindowLongPtrW (h, GWLP_USERDATA));
}

int
clamp (int v, int lo, int hi)
{
	return (v > hi ? (hi > lo ? hi : lo) : v < lo ? lo : v);
}

/* which scroll bars it needs, what they say, where the work window is */
void
arrange (HWND h, Scrolled *s)
{
	const int sbw = GetSystemMetrics (SM_CXVSCROLL), sbh = GetSystemMetrics (SM_CYHSCROLL);
	RECT r;

	if (s->busy || !s->work)
	    return;
	s->busy = true;			/* showing a scroll bar changes our size */
	GetWindowRect (h, &r);
	int w = r.right - r.left, ht = r.bottom - r.top;
	bool hb = s->w > w, vb = s->h > ht - (hb ? sbh : 0);
	if (vb && !hb)
	    hb = s->w > w - sbw;
	ShowScrollBar (h, SB_HORZ, hb);
	ShowScrollBar (h, SB_VERT, vb);
	GetClientRect (h, &r);

	s->x = clamp (s->x, 0, s->w - r.right);
	s->y = clamp (s->y, 0, s->h - r.bottom);
	SCROLLINFO si;
	ZeroMemory (&si, sizeof(si));
	si.cbSize = sizeof(si);
	si.fMask = SIF_PAGE | SIF_POS | SIF_RANGE;
	if (hb) {
	    si.nMax = s->w - 1;
	    si.nPage = (UINT)r.right;
	    si.nPos = s->x;
	    SetScrollInfo (h, SB_HORZ, &si, TRUE);
	    themeBars (h);
	}
	if (vb) {
	    si.nMax = s->h - 1;
	    si.nPage = (UINT)r.bottom;
	    si.nPos = s->y;
	    SetScrollInfo (h, SB_VERT, &si, TRUE);
	    themeBars (h);			/* 0.37.35.14 */
	}
	MoveWindow (s->work, -s->x, -s->y, s->w, s->h, TRUE);
	s->busy = false;
}

void
scrolled (HWND h, Scrolled *s, int bar, int code)
{
	SCROLLINFO si;

	ZeroMemory (&si, sizeof(si));
	si.cbSize = sizeof(si);
	si.fMask = SIF_ALL;
	GetScrollInfo (h, bar, &si);
	int p = si.nPos;
	switch (code) {
	case SB_LINEUP: p -= kLine; break;		/* also LEFT, RIGHT */
	case SB_LINEDOWN: p += kLine; break;
	case SB_PAGEUP: p -= (int)si.nPage; break;
	case SB_PAGEDOWN: p += (int)si.nPage; break;
	case SB_THUMBTRACK:
	case SB_THUMBPOSITION: p = themeTrackPos (h, si.nTrackPos); break;
	case SB_TOP: p = 0; break;
	case SB_BOTTOM: p = si.nMax; break;
	default: return;
	}
	(bar == SB_HORZ ? s->x : s->y) = p;
	arrange (h, s);
}

LRESULT CALLBACK
proc (HWND h, UINT m, WPARAM w, LPARAM l)
{
	Scrolled *s = data (h);

	if (m == WM_NCCREATE) {
	    s = (Scrolled *)((CREATESTRUCTW *)l)->lpCreateParams;
	    SetWindowLongPtrW (h, GWLP_USERDATA, (LONG_PTR)s);
	}
	if (!s)
	    return (DefWindowProcW (h, m, w, l));

	switch (m) {
	case WM_ERASEBKGND:		/* 0.37.35.11: what the work window leaves free */
	    {
		RECT r;
		GetClientRect (h, &r);
		fillColor ((HDC)w, r, palette().trough);
	    }
	    return (1);
	case WM_SIZE:
	    arrange (h, s);
	    return (0);
	case WM_HSCROLL:
	    scrolled (h, s, SB_HORZ, LOWORD (w));
	    return (0);
	case WM_VSCROLL:
	    scrolled (h, s, SB_VERT, LOWORD (w));
	    return (0);
	case WM_MOUSEWHEEL:
	    scrolledWindowScroll (h, 0, (short)HIWORD (w) > 0 ? -3*kLine : 3*kLine);
	    return (0);
	case WM_NCDESTROY:
	    SetWindowLongPtrW (h, GWLP_USERDATA, 0);
	    delete s;
	    return (0);
	}
	return (DefWindowProcW (h, m, w, l));
}

} // namespace

HWND
createScrolledWindow (HWND parent, int id)
{
	HINSTANCE inst = (HINSTANCE)GetModuleHandleW (NULL);
	WNDCLASSW wc;

	if (!GetClassInfoW (inst, cls, &wc)) {
	    ZeroMemory (&wc, sizeof(wc));
	    wc.lpfnWndProc = proc;
	    wc.hInstance = inst;
	    wc.hCursor = LoadCursorW (NULL, (LPCWSTR)IDC_ARROW);
	    wc.hbrBackground = GetSysColorBrush (COLOR_APPWORKSPACE);
	    wc.lpszClassName = cls;
	    RegisterClassW (&wc);
	}
	return (CreateWindowExW (0, cls, L"", WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN | WS_CLIPSIBLINGS, 0, 0, 0, 0,
						parent, (HMENU)(INT_PTR)id, inst, new Scrolled));
}

void
scrolledWindowSetWork (HWND h, HWND work, int w, int ht)
{
	Scrolled *s = data (h);

	s->work = work;
	s->w = w;
	s->h = ht;
	arrange (h, s);
}

void
scrolledWindowCenter (HWND h)
{
	Scrolled *s = data (h);
	RECT r;

	GetClientRect (h, &r);
	s->x = (s->w - r.right)/2;
	s->y = (s->h - r.bottom)/2;
	arrange (h, s);
}

bool
scrolledWindowRoom (HWND h)
{
	Scrolled *s = data (h);
	RECT r;

	GetClientRect (h, &r);
	return (s->work && (s->w > r.right || s->h > r.bottom));
}

void
scrolledWindowScroll (HWND h, int dx, int dy)
{
	Scrolled *s = data (h);

	s->x += dx;
	s->y += dy;
	arrange (h, s);
}

} // namespace cowkit::motif::win32
