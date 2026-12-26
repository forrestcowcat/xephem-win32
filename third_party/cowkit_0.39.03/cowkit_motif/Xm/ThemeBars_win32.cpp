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
/* ThemeBars_win32.cpp: see ThemeBars_win32.h.  Windows has light bars and grey ones, no others, and paints
 * them whenever their numbers change.  So they are painted again after each message that changed them, and
 * the mouse on them is ours: Windows' own dragging would paint its bars all the time.
 */
#include "ThemeBars_win32.h"
#include "Theme_win32.h"

#include <commctrl.h>
#include <algorithm>
#include <map>

namespace cowkit::motif::win32 {

namespace {

enum Part { None, Less, PageLess, Thumb, PageMore, More };

/* a bar as it is on the screen: what it was painted from */
struct Look {
    RECT r = {0, 0, 0, 0};		/* in the window's own coordinates; empty: there is none */
    int len = 0, arrow = 0, t0 = 0, t1 = 0;	/* along it: its length, an arrow's, the thumb */
    bool on = false;			/* there is something to scroll */
    int hot = None, down = None;
    bool operator== (const Look &o) const
    {
	return (EqualRect (&r, &o.r) && len == o.len && arrow == o.arrow && t0 == o.t0 && t1 == o.t1 && on == o.on && hot == o.hot &&
		down == o.down);
    }
};
struct Bars { Look seen[2]; int hot[2] = {None, None}; };	/* vertical, horizontal */
std::map<HWND, Bars> all;

struct Track {
    HWND h = NULL;
    int bar = 0, part = None;		/* pressed */
    int grab = 0;			/* where on the thumb */
    int pos = 0, start = 0;
    bool in = false;
} trk;

const UINT_PTR kTimer = 0x4263;

bool
isClass (HWND h, const wchar_t *cls)
{
	wchar_t c[64] = L"";

	GetClassNameW (h, c, 64);
	return (!lstrcmpiW (c, cls));
}

SCROLLINFO
info (HWND h, int bar)
{
	SCROLLINFO si;

	ZeroMemory (&si, sizeof(si));
	si.cbSize = sizeof(si);
	si.fMask = SIF_ALL;
	GetScrollInfo (h, bar ? SB_HORZ : SB_VERT, &si);
	return (si);
}

/* the last position */
int last (const SCROLLINFO &si) { return (std::max (si.nMin, si.nMax - std::max (0, (int)si.nPage - 1))); }

Look
look (HWND h, int bar)
{
	Look k;
	SCROLLBARINFO b;
	RECT w;

	if (!(GetWindowLongW (h, GWL_STYLE) & (bar ? WS_HSCROLL : WS_VSCROLL)))
	    return (k);
	ZeroMemory (&b, sizeof(b));
	b.cbSize = sizeof(b);
	if (!GetScrollBarInfo (h, bar ? OBJID_HSCROLL : OBJID_VSCROLL, &b) || (b.rgstate[0] & (STATE_SYSTEM_INVISIBLE | STATE_SYSTEM_OFFSCREEN)))
	    return (k);
	GetWindowRect (h, &w);
	k.r = b.rcScrollBar;
	OffsetRect (&k.r, -w.left, -w.top);
	k.len = bar ? k.r.right - k.r.left : k.r.bottom - k.r.top;
	k.arrow = std::min ((int)GetSystemMetrics (bar ? SM_CXHSCROLL : SM_CYVSCROLL), k.len/2);
	const SCROLLINFO si = info (h, bar);
	const int room = k.len - 2*k.arrow, range = si.nMax - si.nMin + 1, mx = last (si);
	k.on = !(b.rgstate[0] & STATE_SYSTEM_UNAVAILABLE) && mx > si.nMin && room > 8;
	if (k.on) {
	    int t = si.nPage ? MulDiv (room, (int)si.nPage, range) : k.arrow;
	    t = std::min (std::max (t, 16), room);
	    int p = trk.h == h && trk.bar == bar && trk.part == Thumb ? trk.pos : si.nPos;
	    k.t0 = k.arrow + MulDiv (room - t, std::min (std::max (p, si.nMin), mx) - si.nMin, mx - si.nMin);
	    k.t1 = k.t0 + t;
	}
	auto a = all.find (h);
	k.hot = a == all.end() ? None : a->second.hot[bar];
	if (trk.h == h && trk.bar == bar) {
	    k.down = trk.in || trk.part == Thumb ? trk.part : None;
	    k.hot = None;
	}
	return (k);
}

/* the part under a point of the screen */
int
partAt (HWND h, int bar, const Look &k, int x, int y)
{
	RECT w;

	GetWindowRect (h, &w);
	POINT p = {x - w.left, y - w.top};
	if (!k.on || !PtInRect (&k.r, p))
	    return (None);
	int d = bar ? p.x - k.r.left : p.y - k.r.top;
	return (d < k.arrow ? Less : d >= k.len - k.arrow ? More : d < k.t0 ? PageLess : d < k.t1 ? Thumb : PageMore);
}

void
fill (HDC dc, int x0, int y0, int x1, int y1, COLORREF c)
{
	RECT r = {x0, y0, x1, y1};

	SetBkColor (dc, c);
	ExtTextOutW (dc, 0, 0, ETO_OPAQUE, &r, NULL, 0, NULL);
}

void
paint (HWND h, int bar, const Look &k)
{
	const Theme &t = *theme();
	const int W = k.r.right - k.r.left, H = k.r.bottom - k.r.top;
	HDC wdc = GetWindowDC (h), dc = CreateCompatibleDC (wdc);
	HBITMAP bm = CreateCompatibleBitmap (wdc, W, H);
	HGDIOBJ ob = SelectObject (dc, bm);
	const COLORREF ground = t.palette.trough;

	fill (dc, 0, 0, W, H, ground);
	/* the arrows: a triangle, 4 lines high */
	for (int e = 0; e < 2; e++) {
	    const int part = e ? More : Less, a0 = e ? k.len - k.arrow : 0;
	    if (k.on && (k.hot == part || k.down == part)) {
		COLORREF c = k.down == part ? t.select1 : t.hot2;
		bar ? fill (dc, a0, 0, a0 + k.arrow, H, c) : fill (dc, 0, a0, W, a0 + k.arrow, c);
	    }
	    const int mid = (bar ? H : W)/2, a = a0 + k.arrow/2 - 2;
	    for (int i = 0; i < 4; i++) {
		int n = e ? 3 - i : i, d = a + i;
		COLORREF c = k.on ? t.text : t.disabled;
		bar ? fill (dc, d, mid - n, d + 1, mid + n + 1, c) : fill (dc, mid - n, d, mid + n + 1, d + 1, c);
	    }
	}
	if (k.on) {
	    const bool press = k.down == Thumb, hot = k.hot == Thumb;
	    RECT r = bar ? RECT {k.t0, 2, k.t1, H - 2} : RECT {2, k.t0, W - 2, k.t1};
	    HGDIOBJ op = SelectObject (dc, CreatePen (PS_SOLID, 1, press || hot ? t.hotEdge : t.edge));
	    HGDIOBJ br = SelectObject (dc, CreateSolidBrush (press ? t.select1 : hot ? t.hot1 : t.button1));
	    RoundRect (dc, r.left, r.top, r.right, r.bottom, 5, 5);
	    DeleteObject (SelectObject (dc, br));
	    DeleteObject (SelectObject (dc, op));
	}
	BitBlt (wdc, k.r.left, k.r.top, W, H, dc, 0, 0, SRCCOPY);
	SelectObject (dc, ob);
	DeleteObject (bm);
	DeleteDC (dc);
	ReleaseDC (h, wdc);
}

void
send (HWND h, int bar, int code)
{
	SendMessageW (h, bar ? WM_HSCROLL : WM_VSCROLL, MAKEWPARAM (code, code == SB_THUMBTRACK || code == SB_THUMBPOSITION ? trk.pos : 0), 0);
}

/* the thumb was dragged to trk.pos.  Windows' own controls ask Windows where it is: they are told otherwise */
void
dragged (HWND h, int bar)
{
	const int was = info (h, bar).nPos;

	if (isClass (h, L"Edit") && !bar && (GetWindowLongW (h, GWL_STYLE) & ES_MULTILINE))
	    SendMessageW (h, EM_LINESCROLL, 0, trk.pos - (int)SendMessageW (h, EM_GETFIRSTVISIBLELINE, 0, 0));
	else if ((isClass (h, L"ListBox") || isClass (h, L"ComboLBox")) && !bar)
	    SendMessageW (h, LB_SETTOPINDEX, (WPARAM)trk.pos, 0);
	else if (isClass (h, WC_LISTVIEWW)) {
	    RECT r = {LVIR_BOUNDS, 0, 0, 0};
	    int rh = !bar && SendMessageW (h, LVM_GETITEMCOUNT, 0, 0) > 0 && SendMessageW (h, LVM_GETITEMRECT, 0, (LPARAM)&r) ? r.bottom - r.top : 1;
	    SendMessageW (h, LVM_SCROLL, (WPARAM)(bar ? trk.pos - was : 0), bar ? 0 : (LPARAM)((trk.pos - was)*rh));
	} else
	    send (h, bar, SB_THUMBTRACK);
}

void
act (HWND h)
{
	switch (trk.part) {
	case Less:	send (h, trk.bar, SB_LINEUP); break;
	case More:	send (h, trk.bar, SB_LINEDOWN); break;
	case PageLess:	send (h, trk.bar, SB_PAGEUP); break;
	case PageMore:	send (h, trk.bar, SB_PAGEDOWN); break;
	}
}

void
finish (HWND h, bool release)
{
	const int bar = trk.bar;
	const bool thumb = trk.part == Thumb;

	if (trk.h != h)
	    return;
	KillTimer (h, kTimer);
	if (thumb && !isClass (h, L"Edit") && !isClass (h, L"ListBox") && !isClass (h, WC_LISTVIEWW))
	    send (h, bar, SB_THUMBPOSITION);
	trk = Track();
	if (release)
	    ReleaseCapture();
	if (IsWindow (h)) {
	    send (h, bar, SB_ENDSCROLL);
	    barsAfter (h, WM_NCPAINT);
	}
}

} // namespace

/* 0.37.35.14: where the thumb of h is dragged to; pos (SCROLLINFO's nTrackPos) when it is not */
int
themeTrackPos (HWND h, int pos)
{
	return (trk.h == h && trk.part == Thumb ? trk.pos : pos);
}

void
themeBars (HWND h)
{
	if (theme())
	    barsAfter (h, WM_NCPAINT);
}

bool
barsBefore (HWND h, UINT m, WPARAM w, LPARAM l, LRESULT &r)
{
	r = 0;
	if (trk.h == h) {
	    POINT p;
	    switch (m) {
	    case WM_MOUSEMOVE:
		{
		    GetCursorPos (&p);
		    Look k = look (h, trk.bar);
		    if (trk.part == Thumb) {
			const SCROLLINFO si = info (h, trk.bar);
			RECT wr;
			GetWindowRect (h, &wr);
			/* far away from the bar: back to where it was, as Windows' */
			const int off = trk.bar ? p.y - (wr.top + k.r.top) : p.x - (wr.left + k.r.left), th = 150;
			const int d = (trk.bar ? p.x - (wr.left + k.r.left) : p.y - (wr.top + k.r.top)) - k.arrow - trk.grab;
			const int room = k.len - 2*k.arrow - (k.t1 - k.t0), mx = last (si);
			int n = off < -th || off > th + 20 ? trk.start : room <= 0 ? si.nMin :
				    si.nMin + MulDiv (std::min (std::max (d, 0), room), mx - si.nMin, room);
			if (n != trk.pos) {
			    trk.pos = n;
			    dragged (h, trk.bar);
			}
		    } else
			trk.in = partAt (h, trk.bar, k, p.x, p.y) == trk.part;
		    barsAfter (h, m);
		}
		return (true);
	    case WM_TIMER:
		if (w != kTimer)
		    break;
		SetTimer (h, kTimer, 40, NULL);
		GetCursorPos (&p);
		trk.in = partAt (h, trk.bar, look (h, trk.bar), p.x, p.y) == trk.part;
		if (trk.in)
		    act (h);
		barsAfter (h, m);
		return (true);
	    case WM_LBUTTONUP:
		finish (h, true);
		return (true);
	    case WM_CAPTURECHANGED:
		if ((HWND)l != h)
		    finish (h, false);
		return (true);
	    }
	    return (false);
	}
	switch (m) {
	case WM_NCLBUTTONDOWN:
	case WM_NCLBUTTONDBLCLK:
	    if (w != HTVSCROLL && w != HTHSCROLL)
		return (false);
	    {
		const int bar = w == HTHSCROLL, x = (short)LOWORD (l), y = (short)HIWORD (l);
		Look k = look (h, bar);
		RECT wr;
		if (IsRectEmpty (&k.r) || isClass (h, L"ComboLBox"))
		    return (false);
		int part = partAt (h, bar, k, x, y);
		if (part == None)
		    return (true);
		GetWindowRect (h, &wr);
		if (isClass (h, L"Edit") || isClass (h, L"ListBox") || isClass (h, WC_LISTVIEWW))
		    SetFocus (h);
		trk.pos = trk.start = info (h, bar).nPos;
		trk.grab = (bar ? x - wr.left - k.r.left : y - wr.top - k.r.top) - k.t0;
		trk.bar = bar;
		trk.part = part;
		trk.in = true;
		trk.h = h;
		SetCapture (h);
		if (part != Thumb) {
		    act (h);
		    SetTimer (h, kTimer, 350, NULL);
		}
		barsAfter (h, m);
	    }
	    return (true);
	case WM_NCMOUSEMOVE:
	    if (w == HTVSCROLL || w == HTHSCROLL) {
		TRACKMOUSEEVENT t = {sizeof(t), TME_LEAVE | TME_NONCLIENT, h, 0};
		TrackMouseEvent (&t);
	    }
	    {
		int part[2] = {None, None};
		bool some = false;
		for (int b = 0; b < 2; b++) {
		    if (w == (WPARAM)(b ? HTHSCROLL : HTVSCROLL))
			part[b] = partAt (h, b, look (h, b), (short)LOWORD (l), (short)HIWORD (l));
		    some = some || part[b] != None;
		}
		if (some || all.count (h)) {
		    all[h].hot[0] = part[0];
		    all[h].hot[1] = part[1];
		}
	    }
	    /* Windows lights its bars up too */
	    return (w == HTVSCROLL || w == HTHSCROLL ? (barsAfter (h, m), true) : false);
	case WM_NCMOUSELEAVE:
	    {
		auto a = all.find (h);
		if (a != all.end())
		    a->second.hot[0] = a->second.hot[1] = None;
	    }
	    return (false);
	}
	return (false);
}

void
barsAfter (HWND h, UINT m)
{
	if (m == WM_NCHITTEST || m == WM_SETCURSOR || !theme() || !IsWindow (h) || !IsWindowVisible (h))
	    return;
	Look k[2] = {look (h, 0), look (h, 1)};
	if (IsRectEmpty (&k[0].r) && IsRectEmpty (&k[1].r))
	    return;
	Bars &b = all[h];
	/* messages after which Windows' own may be on the screen though no number changed */
	const bool force = m == WM_NCPAINT || m == WM_NCACTIVATE || m == WM_VSCROLL || m == WM_HSCROLL || m == WM_SETREDRAW || m == WM_PAINT ||
	    m == WM_SIZE || m == WM_NCMOUSELEAVE || m == WM_ENABLE || m == WM_STYLECHANGED || m == WM_MOUSEWHEEL;
	for (int i = 0; i < 2; i++)
	    if (!IsRectEmpty (&k[i].r) && (force || !(k[i] == b.seen[i])))
		paint (h, i, k[i]);
	if (!IsRectEmpty (&k[0].r) && !IsRectEmpty (&k[1].r) && (force || !(k[0] == b.seen[0]))) {	/* the corner between them */
	    HDC dc = GetWindowDC (h);
	    fill (dc, k[0].r.left, k[1].r.top, k[0].r.right, k[1].r.bottom, theme()->palette.trough);
	    ReleaseDC (h, dc);
	}
	b.seen[0] = k[0];
	b.seen[1] = k[1];
}

void
barsGone (HWND h)
{
	all.erase (h);
	if (trk.h == h)
	    trk = Track();
}

} // namespace cowkit::motif::win32
