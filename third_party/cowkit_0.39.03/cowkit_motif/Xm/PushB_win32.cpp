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
/* PushB_win32.cpp: see PushB_win32.h.  CowKit 0.37.35.07, requested by Forrest Cowcat. */

#include "PushB_win32.h"

#include <commctrl.h>

#include <cstdint>
#include <string>
#include <vector>

#include "Palette_win32.h"
#include "Theme_win32.h"

namespace cowkit::motif::win32 {

namespace {

const wchar_t cls[] = L"CowKitXmPixmapButton";
const int FRAME = 2;		/* XmNshadowThickness */

struct Button {
    PixmapButtonArgs a;
    bool set = false, armed = false, down = false, hot = false;
};

Button *
button (HWND h)
{
	return ((Button *)GetWindowLongPtrW (h, GWLP_USERDATA));
}

COLORREF
middle (COLORREF a, COLORREF b)
{
	return (RGB((GetRValue (a) + GetRValue (b))/2, (GetGValue (a) + GetGValue (b))/2, (GetBValue (a) + GetBValue (b))/2));
}

void
paint (HWND h, const Button *b, HDC dc)
{
	const Palette pal = palette();
	const Theme *t = theme();
	const bool on = IsWindowEnabled (h) != 0, in = b->set != b->down;	/* a set toggle held down comes out */
	COLORREF bg = pal.background, fg = pal.foreground;
	RECT r;

	GetClientRect (h, &r);
	if (b->a.kind != PixmapButtonArgs::Label) {
	    if (in) {
		bg = t ? t->select1 : middle (pal.background, pal.trough);
		fg = t ? t->selectText : fg;
	    } else if (t)
		bg = b->hot && on ? t->hot2 : t->button2;
	}
	fillColor (dc, r, bg);
	if (b->a.kind != PixmapButtonArgs::Label)
	    drawShadow (dc, r, !in, FRAME - 1);

	/* the bitmap: least significant bit first, rows of whole bytes */
	const int w = b->a.width, ht = b->a.height, row = (w + 7)/8;
	const unsigned char *bits = !on && b->a.insensitive ? b->a.insensitive : b->a.bits;
	if (!bits || w <= 0 || ht <= 0)
	    return;
	auto rgb = [] (COLORREF c) { return ((uint32_t)GetRValue (c) << 16 | (uint32_t)GetGValue (c) << 8 | GetBValue (c)); };
	const uint32_t f = rgb (on ? fg : middle (fg, bg)), k = rgb (bg);
	std::vector<uint32_t> px ((size_t)w*(size_t)ht);
	for (int y = 0; y < ht; y++)
	    for (int x = 0; x < w; x++) {
		bool set = (bits[y*row + x/8] >> (x%8)) & 1;
		if (!on && !b->a.insensitive && ((x + y) & 1))
		    set = false;
		px[(size_t)(y*w + x)] = set ? f : k;
	    }
	BITMAPINFO bi;
	ZeroMemory (&bi, sizeof(bi));
	bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
	bi.bmiHeader.biWidth = w;
	bi.bmiHeader.biHeight = -ht;		/* from the top */
	bi.bmiHeader.biPlanes = 1;
	bi.bmiHeader.biBitCount = 32;
	bi.bmiHeader.biCompression = BI_RGB;
	SetDIBitsToDevice (dc, (r.right - w)/2, (r.bottom - ht)/2, (DWORD)w, (DWORD)ht, 0, 0, 0, (UINT)ht, px.data(), &bi, DIB_RGB_COLORS);
}

void
notify (HWND h)
{
	SendMessageW (GetParent (h), WM_COMMAND, MAKEWPARAM (GetDlgCtrlID (h), BN_CLICKED), (LPARAM)h);
}

LRESULT CALLBACK
proc (HWND h, UINT m, WPARAM w, LPARAM l)
{
	Button *b = button (h);

	if (m == WM_NCCREATE) {
	    b = (Button *)((CREATESTRUCTW *)l)->lpCreateParams;
	    SetWindowLongPtrW (h, GWLP_USERDATA, (LONG_PTR)b);
	}
	if (!b)
	    return (DefWindowProcW (h, m, w, l));

	switch (m) {
	case WM_ERASEBKGND:
	    return (1);
	case WM_ENABLE:
	    b->armed = b->down = false;
	    InvalidateRect (h, NULL, FALSE);
	    return (0);
	case WM_SIZE:
	    InvalidateRect (h, NULL, FALSE);
	    return (0);
	case WM_PAINT:
	    {
		PAINTSTRUCT ps;
		paint (h, b, BeginPaint (h, &ps));
		EndPaint (h, &ps);
	    }
	    return (0);
	case WM_LBUTTONDOWN:
	case WM_LBUTTONDBLCLK:
	    if (b->a.kind != PixmapButtonArgs::Label) {
		b->armed = b->down = true;
		SetCapture (h);
		InvalidateRect (h, NULL, FALSE);
	    }
	    return (0);
	case WM_MOUSEMOVE:
	    {
		POINT p = {(short)LOWORD (l), (short)HIWORD (l)};
		RECT r;
		GetClientRect (h, &r);
		bool over = PtInRect (&r, p) != 0;
		if (b->armed && over != b->down) {
		    b->down = over;
		    InvalidateRect (h, NULL, FALSE);
		}
		if (!b->hot) {
		    TRACKMOUSEEVENT t = {sizeof(t), TME_LEAVE, h, 0};
		    b->hot = TrackMouseEvent (&t) != 0;
		    InvalidateRect (h, NULL, FALSE);
		}
	    }
	    return (0);
	case WM_MOUSELEAVE:
	    b->hot = false;
	    InvalidateRect (h, NULL, FALSE);
	    return (0);
	case WM_LBUTTONUP:
	    if (b->armed) {
		const bool used = b->down;
		b->armed = b->down = false;
		if (used && b->a.kind == PixmapButtonArgs::Toggle)
		    b->set = !b->set;
		InvalidateRect (h, NULL, FALSE);
		ReleaseCapture();
		if (used) {
		    UpdateWindow (h);	/* what it starts may take a while */
		    notify (h);		/* may destroy it */
		}
	    }
	    return (0);
	case WM_CAPTURECHANGED:
	    if (b->armed) {
		b->armed = b->down = false;
		InvalidateRect (h, NULL, FALSE);
	    }
	    return (0);
	case WM_NCDESTROY:
	    SetWindowLongPtrW (h, GWLP_USERDATA, 0);
	    delete b;
	    return (0);
	}
	return (DefWindowProcW (h, m, w, l));
}

} // namespace

HWND
createPixmapButton (HWND parent, int id, const PixmapButtonArgs &a)
{
	HINSTANCE inst = (HINSTANCE)GetModuleHandleW (NULL);
	WNDCLASSW wc;

	if (!GetClassInfoW (inst, cls, &wc)) {
	    ZeroMemory (&wc, sizeof(wc));
	    wc.style = CS_DBLCLKS;
	    wc.lpfnWndProc = proc;
	    wc.hInstance = inst;
	    wc.hCursor = LoadCursorW (NULL, (LPCWSTR)IDC_ARROW);
	    wc.lpszClassName = cls;
	    RegisterClassW (&wc);
	}
	Button *b = new Button;
	b->a = a;
	b->a.tip = nullptr;		/* the caller's text need not stay */
	HWND h = CreateWindowExW (0, cls, L"", WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS, 0, 0, a.width + 2*FRAME,
				a.height + 2*FRAME, parent, (HMENU)(INT_PTR)id, inst, b);
	if (h && a.tip) {
	    std::wstring t = a.tip;
	    HWND tt = CreateWindowExW (WS_EX_TOPMOST, TOOLTIPS_CLASSW, NULL, WS_POPUP | TTS_ALWAYSTIP, 0, 0, 0, 0, h, NULL,
									inst, NULL);
	    TOOLINFOW ti;
	    ZeroMemory (&ti, sizeof(ti));
	    ti.cbSize = TTTOOLINFOW_V1_SIZE;
	    ti.uFlags = TTF_IDISHWND | TTF_SUBCLASS;
	    ti.hwnd = h;
	    ti.uId = (UINT_PTR)h;
	    ti.lpszText = &t[0];
	    SendMessageW (tt, TTM_ADDTOOLW, 0, (LPARAM)&ti);
	}
	return (h);
}

bool
pixmapButtonIsSet (HWND h)
{
	Button *b = button (h);

	return (b && b->set);
}

void
pixmapButtonSet (HWND h, bool on)
{
	Button *b = button (h);

	if (b && b->set != on) {
	    b->set = on;
	    InvalidateRect (h, NULL, FALSE);
	}
}

SIZE
pixmapButtonSize (HWND h)
{
	Button *b = button (h);

	return (b ? SIZE {b->a.width + 2*FRAME, b->a.height + 2*FRAME} : SIZE {0, 0});
}

} // namespace cowkit::motif::win32
