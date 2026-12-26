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
/* Scale_win32.cpp: see Scale_win32.h.  CowKit 0.37.35.04, requested by Forrest Cowcat. */

#include "Scale_win32.h"

#include <commctrl.h>
#include <windowsx.h>

#include <cstdio>
#include <cstdlib>

#include "Palette_win32.h"

namespace cowkit::motif::win32 {

namespace {

const wchar_t cls[] = L"CowKitXmScale";
const int TROUGH = 16, SLIDER = 30;	/* XmNscaleWidth, the slider's length */
const UINT_PTR kRepeat = 1;

struct Scale {
    ScaleArgs a;
    HFONT font = NULL;
    HWND tip = NULL;
    bool dragging = false;
    int off = 0;		/* pointer - slider start while dragging */
    int dir = 0, mx = 0, my = 0;	/* trough click being repeated */
};

Scale *
scale (HWND h)
{
	return ((Scale *)GetWindowLongPtrW (h, GWLP_USERDATA));
}

int
clamp (const Scale *s, int v)
{
	return (v < s->a.minimum ? s->a.minimum : v > s->a.maximum ? s->a.maximum : v);
}

void
text (const Scale *s, int v, wchar_t *buf, int n)
{
	int d = std::min (std::max ((int)s->a.decimalPoints, 0), 9), p = 1;	/* what an int has */
	char c[32];

	for (int i = 0; i < d; i++)
	    p *= 10;
	if (d > 0)
	    std::snprintf (c, sizeof(c), "%s%d.%0*d", v < 0 ? "-" : "", std::abs (v)/p, d, std::abs (v)%p);
	else
	    std::snprintf (c, sizeof(c), "%d", v);
	int i = 0;
	for (; c[i] && i < n - 1; i++)
	    buf[i] = (wchar_t)c[i];
	buf[i] = 0;
}

SIZE
textSize (HWND h, const Scale *s)
{
	wchar_t a[32], b[32];
	SIZE sa, sb;
	HDC dc = GetDC (h);
	HGDIOBJ old = SelectObject (dc, s->font);

	text (s, s->a.minimum, a, 32);
	text (s, s->a.maximum, b, 32);
	GetTextExtentPoint32W (dc, a, lstrlenW (a), &sa);
	GetTextExtentPoint32W (dc, b, lstrlenW (b), &sb);
	SelectObject (dc, old);
	ReleaseDC (h, dc);
	return (sa.cx > sb.cx ? sa : sb);
}

/* the trough, and the slider in it */
void
layout (HWND h, const Scale *s, RECT &tr, RECT &sl)
{
	int range = s->a.maximum - s->a.minimum, len, pos;

	GetClientRect (h, &tr);
	if (s->a.vertical)
	    tr.left = tr.right - TROUGH;
	else
	    tr.top = tr.bottom - TROUGH;
	sl = tr;
	InflateRect (&sl, -2, -2);
	if (range <= 0)
	    range = 1;
	if (s->a.vertical) {
	    len = sl.bottom - sl.top - SLIDER;
	    pos = MulDiv (len, s->a.maximum - s->a.value, range);
	    sl.top += pos;
	    sl.bottom = sl.top + SLIDER;
	} else {
	    len = sl.right - sl.left - SLIDER;
	    pos = MulDiv (len, s->a.maxOnLeft ? s->a.maximum - s->a.value : s->a.value - s->a.minimum, range);
	    sl.left += pos;
	    sl.right = sl.left + SLIDER;
	}
}

void
paint (HWND h, Scale *s, HDC dc)
{
	RECT all, tr, sl;

	GetClientRect (h, &all);
	layout (h, s, tr, sl);
	Palette pal = palette();
	fillColor (dc, all, pal.background);
	fillColor (dc, tr, pal.trough);
	drawShadow (dc, tr, false, 1);
	fillColor (dc, sl, pal.slider == CLR_INVALID ? pal.background : pal.slider);
	drawShadow (dc, sl, true);
	/* the line across the slider */
	RECT ln = sl;
	if (s->a.vertical) {
	    ln.left += 2;
	    ln.right -= 2;
	    ln.top = (sl.top + sl.bottom)/2 - 1;
	    ln.bottom = ln.top + 2;
	} else {
	    ln.top += 2;
	    ln.bottom -= 2;
	    ln.left = (sl.left + sl.right)/2 - 1;
	    ln.right = ln.left + 2;
	}
	drawShadow (dc, ln, false, 1);
	if (s->a.showValue) {
	    wchar_t buf[32];
	    SIZE z;
	    HGDIOBJ old = SelectObject (dc, s->font);
	    int x, y;
	    text (s, s->a.value, buf, 32);
	    GetTextExtentPoint32W (dc, buf, lstrlenW (buf), &z);
	    if (s->a.vertical) {
		x = tr.left - 2 - z.cx;
		y = (sl.top + sl.bottom - z.cy)/2;
	    } else {
		x = (sl.left + sl.right - z.cx)/2;
		x = x + z.cx > all.right ? all.right - z.cx : x < 0 ? 0 : x;
		y = tr.top - 1 - z.cy;
	    }
	    SetBkMode (dc, TRANSPARENT);
	    SetTextColor (dc, IsWindowEnabled (h) ? pal.foreground : RGB((GetRValue (pal.foreground) + GetRValue (pal.background))/2,
		(GetGValue (pal.foreground) + GetGValue (pal.background))/2, (GetBValue (pal.foreground) + GetBValue (pal.background))/2));
	    TextOutW (dc, x, y, buf, lstrlenW (buf));
	    SelectObject (dc, old);
	}
	if (GetFocus() == h)
	    DrawFocusRect (dc, &sl);
}

/* move there; tell: valueChanged */
void
moveTo (HWND h, Scale *s, int v, bool tell)
{
	v = clamp (s, v);
	if (v == s->a.value)
	    return;
	s->a.value = v;
	InvalidateRect (h, NULL, FALSE);
	UpdateWindow (h);
	if (tell && s->a.valueChanged) {
	    std::function<void (int)> f = s->a.valueChanged;
	    f (v);
	}
}

int
multiple (const Scale *s)
{
	int m = s->a.multiple > 0 ? s->a.multiple : (s->a.maximum - s->a.minimum)/10;

	return (m > 0 ? m : 1);
}

/* one step of a held click in the trough, not past the pointer */
void
troughStep (HWND h, Scale *s)
{
	RECT tr, sl;
	POINT p = {s->mx, s->my};

	layout (h, s, tr, sl);
	bool before = s->a.vertical ? p.y < sl.top : p.x < sl.left;
	bool after = s->a.vertical ? p.y >= sl.bottom : p.x >= sl.right;
	const int first = s->a.vertical || s->a.maxOnLeft ? 1 : -1;	/* the larger values come first */
	int d = before ? first : after ? -first : 0;
	if (d == 0 || (s->dir && d != s->dir))
	    return;
	s->dir = d;
	moveTo (h, s, s->a.value + d*multiple (s), true);
}

LRESULT CALLBACK
proc (HWND h, UINT m, WPARAM w, LPARAM l)
{
	Scale *s = scale (h);

	if (m == WM_NCCREATE) {
	    s = (Scale *)((CREATESTRUCTW *)l)->lpCreateParams;
	    SetWindowLongPtrW (h, GWLP_USERDATA, (LONG_PTR)s);
	}
	if (!s)
	    return (DefWindowProcW (h, m, w, l));

	switch (m) {
	case WM_SETFONT:
	    s->font = (HFONT)w;
	    InvalidateRect (h, NULL, FALSE);
	    return (0);
	case WM_GETFONT:
	    return ((LRESULT)s->font);
	case WM_SIZE:
	    InvalidateRect (h, NULL, FALSE);
	    return (0);
	case WM_ERASEBKGND:
	    return (1);
	case WM_PAINT:
	    {
		PAINTSTRUCT ps;
		RECT r;
		HDC dc = BeginPaint (h, &ps);
		GetClientRect (h, &r);
		/* by way of a bitmap: no flicker while dragging */
		HDC mem = CreateCompatibleDC (dc);
		HBITMAP bm = CreateCompatibleBitmap (dc, r.right > 0 ? r.right : 1, r.bottom > 0 ? r.bottom : 1);
		HGDIOBJ old = SelectObject (mem, bm);
		paint (h, s, mem);
		BitBlt (dc, 0, 0, r.right, r.bottom, mem, 0, 0, SRCCOPY);
		SelectObject (mem, old);
		DeleteObject (bm);
		DeleteDC (mem);
		EndPaint (h, &ps);
	    }
	    return (0);
	case WM_ENABLE:
	case WM_SETFOCUS:
	case WM_KILLFOCUS:
	    InvalidateRect (h, NULL, FALSE);
	    return (0);
	case WM_LBUTTONDOWN:
	case WM_LBUTTONDBLCLK:
	    {
		RECT tr, sl;
		POINT p = {GET_X_LPARAM (l), GET_Y_LPARAM (l)};
		SetFocus (h);
		layout (h, s, tr, sl);
		if (!PtInRect (&tr, p))
		    return (0);
		SetCapture (h);
		s->mx = p.x;
		s->my = p.y;
		s->dir = 0;
		if (PtInRect (&sl, p)) {
		    s->dragging = true;
		    s->off = s->a.vertical ? p.y - sl.top : p.x - sl.left;
		} else {
		    SetTimer (h, kRepeat, 250, NULL);
		    troughStep (h, s);		/* last: it may destroy the window */
		}
	    }
	    return (0);
	case WM_MOUSEMOVE:
	    s->mx = GET_X_LPARAM (l);
	    s->my = GET_Y_LPARAM (l);
	    if (s->dragging) {
		RECT r;
		GetClientRect (h, &r);
		int len = (s->a.vertical ? r.bottom : r.right) - 4 - SLIDER;
		int pos = (s->a.vertical ? s->my : s->mx) - s->off - 2;
		int range = s->a.maximum - s->a.minimum;
		if (len < 1)
		    return (0);
		pos = pos < 0 ? 0 : pos > len ? len : pos;
		int v = MulDiv (pos, range, len);
		int old = s->a.value;
		moveTo (h, s, s->a.vertical || s->a.maxOnLeft ? s->a.maximum - v : s->a.minimum + v, false);
		if (s->a.value != old) {
		    if (s->a.drag) {
			std::function<void (int)> f = s->a.drag;
			f (s->a.value);
		    }
		}
	    }
	    return (0);
	case WM_LBUTTONUP:
	    KillTimer (h, kRepeat);
	    if (GetCapture() == h)
		ReleaseCapture();
	    if (s->dragging) {
		s->dragging = false;
		if (s->a.valueChanged) {
		    std::function<void (int)> f = s->a.valueChanged;
		    f (s->a.value);
		}
	    }
	    return (0);
	case WM_CAPTURECHANGED:
	    KillTimer (h, kRepeat);
	    return (0);
	case WM_TIMER:
	    SetTimer (h, kRepeat, 50, NULL);
	    troughStep (h, s);
	    return (0);
	case WM_MOUSEWHEEL:
	    moveTo (h, s, s->a.value + (GET_WHEEL_DELTA_WPARAM (w) > 0 ? 1 : -1) *
			(GET_KEYSTATE_WPARAM (w) & MK_CONTROL ? multiple (s) : 1), true);
	    return (0);
	case WM_GETDLGCODE:
	    return (DLGC_WANTARROWS);
	case WM_KEYDOWN:
	    {
		int d = GetKeyState (VK_CONTROL) < 0 ? multiple (s) : 1;
		switch (w) {
		case VK_UP: moveTo (h, s, s->a.value + d, true); return (0);
		case VK_DOWN: moveTo (h, s, s->a.value - d, true); return (0);
		case VK_RIGHT: moveTo (h, s, s->a.value + (s->a.maxOnLeft ? -d : d), true); return (0);
		case VK_LEFT: moveTo (h, s, s->a.value - (s->a.maxOnLeft ? -d : d), true); return (0);
		case VK_PRIOR: moveTo (h, s, s->a.value + multiple (s), true); return (0);
		case VK_NEXT: moveTo (h, s, s->a.value - multiple (s), true); return (0);
		case VK_HOME: moveTo (h, s, s->a.minimum, true); return (0);
		case VK_END: moveTo (h, s, s->a.maximum, true); return (0);
		}
	    }
	    break;
	case WM_NCDESTROY:
	    SetWindowLongPtrW (h, GWLP_USERDATA, 0);
	    delete s;
	    return (0);
	}
	return (DefWindowProcW (h, m, w, l));
}

} // namespace

HWND
createScale (HWND parent, int id, const ScaleArgs &args)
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
	Scale *s = new Scale;
	s->a = args;
	s->a.value = clamp (s, args.value);
	s->a.tip = nullptr;
	s->font = (HFONT)GetStockObject (DEFAULT_GUI_FONT);
	HWND h = CreateWindowExW (0, cls, L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP, 0, 0, 0, 0, parent,
								(HMENU)(INT_PTR)id, inst, s);
	if (h && args.tip) {
	    TOOLINFOW ti;
	    s->tip = CreateWindowExW (WS_EX_TOPMOST, TOOLTIPS_CLASSW, NULL, WS_POPUP | TTS_ALWAYSTIP,
			    0, 0, 0, 0, h, NULL, inst, NULL);
	    ZeroMemory (&ti, sizeof(ti));
	    ti.cbSize = TTTOOLINFOW_V1_SIZE;
	    ti.uFlags = TTF_IDISHWND | TTF_SUBCLASS;
	    ti.hwnd = h;
	    ti.uId = (UINT_PTR)h;
	    ti.lpszText = (LPWSTR)args.tip;
	    SendMessageW (s->tip, TTM_ADDTOOLW, 0, (LPARAM)&ti);
	}
	return (h);
}

int
scaleGetValue (HWND h)
{
	Scale *s = scale (h);

	return (s ? s->a.value : 0);
}

void
scaleSetValue (HWND h, int value)
{
	Scale *s = scale (h);

	if (s)
	    moveTo (h, s, value, false);
}

void
scaleSetRange (HWND h, int minimum, int maximum)
{
	Scale *s = scale (h);

	if (!s || maximum <= minimum)
	    return;
	s->a.minimum = minimum;
	s->a.maximum = maximum;
	s->a.value = clamp (s, s->a.value);
	InvalidateRect (h, NULL, FALSE);
}

void
scaleSetMaxOnLeft (HWND h, bool left)
{
	Scale *s = scale (h);

	if (s && s->a.maxOnLeft != left) {
	    s->a.maxOnLeft = left;
	    InvalidateRect (h, NULL, FALSE);
	}
}

int
scaleThickness (HWND h)
{
	Scale *s = scale (h);

	if (!s)
	    return (0);
	if (!s->a.showValue)
	    return (TROUGH);
	SIZE z = textSize (h, s);
	return (TROUGH + 3 + (int)(s->a.vertical ? z.cx : z.cy));
}

} // namespace cowkit::motif::win32
