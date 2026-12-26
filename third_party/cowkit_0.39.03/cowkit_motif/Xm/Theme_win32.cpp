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
/* Theme_win32.cpp: see Theme_win32.h.  CowKit 0.37.35.06, requested by Forrest Cowcat. */

#include "Theme_win32.h"
#include "ThemeBars_win32.h"

#include <commctrl.h>

#include <set>
#include <string>
#include <vector>

namespace cowkit::motif::win32 {

namespace {

const UINT_PTR kSub = 0x436f774b;	/* our window subclass */
const Theme *cur;
HFONT ctlFont;
ThemeFonts fonts;			/* 0.37.35.14 */

enum Kind { NotOurs, Window, Button, Static, Field, Status, Tip, Bars, Table, Header, Meter, Combo };	/* 0.37.35.11: the last four */

Kind
kindOf (HWND h)
{
	wchar_t c[64], rc[64];

	c[0] = rc[0] = 0;
	GetClassNameW (h, c, 64);
	if (c[0] == L'#' || !wcsncmp (c, L"Qt", 2) || !lstrcmpiW (c, L"IME") || !wcsncmp (c, L"MSCTFIME", 8))
	    return (NotOurs);
	if (!lstrcmpiW (c, TOOLTIPS_CLASSW))
	    return (Tip);
	HWND root = GetAncestor (h, GA_ROOT);
	if (root != h) {
	    GetClassNameW (root, rc, 64);
	    if (rc[0] == L'#' || !wcsncmp (rc, L"Qt", 2))
		return (NotOurs);
	}
	if (!lstrcmpiW (c, L"Button"))
	    return (Button);
	if (!lstrcmpiW (c, L"Static"))
	    return (Static);
	if (!lstrcmpiW (c, L"Edit") || !lstrcmpiW (c, L"ListBox"))
	    return (Field);
	if (!lstrcmpiW (c, STATUSCLASSNAMEW))
	    return (Status);
	if (!lstrcmpiW (c, WC_LISTVIEWW))
	    return (Table);
	if (!lstrcmpiW (c, WC_HEADERW))
	    return (Header);
	if (!lstrcmpiW (c, PROGRESS_CLASSW))
	    return (Meter);
	if (!lstrcmpiW (c, WC_COMBOBOXW))
	    return ((GetWindowLongW (h, GWL_STYLE) & 3) == CBS_DROPDOWNLIST ? Combo : Window);
	if (!wcsncmp (c, L"CowKitXmScrolled", 16))
	    return (Bars);
	if (!wcsncmp (c, L"CowKit", 6))
	    return (NotOurs);		/* they have the palette */
	return (Window);
}

/* 0.37.35.14: the colour of one kind of control, or everybody's */
inline COLORREF own (COLORREF c, COLORREF all) { return (c == CLR_INVALID ? all : c); }

bool
isToggle (HWND h)
{
	const DWORD type = (DWORD)GetWindowLongW (h, GWL_STYLE) & BS_TYPEMASK;

	return (type == BS_CHECKBOX || type == BS_AUTOCHECKBOX || type == BS_RADIOBUTTON || type == BS_AUTORADIOBUTTON ||
				    type == BS_3STATE || type == BS_AUTO3STATE);
}

bool
isClass (HWND h, const wchar_t *cls)
{
	wchar_t c[64] = L"";

	GetClassNameW (h, c, 64);
	return (!lstrcmpiW (c, cls));
}

/* a text field of many lines, or a text in one (read only ones ask as a STATIC does) */
bool isEdit (HWND h) { return (isClass (h, L"Edit")); }
bool isBox (HWND h) { return (isEdit (h) && (GetWindowLongW (h, GWL_STYLE) & ES_MULTILINE)); }

/* what a control that asks its window gets: its text's colour and its ground */
void
colours (HWND c, bool base, COLORREF &fg, COLORREF &bg)
{
	const Theme &t = *cur;

	fg = t.text;
	bg = base ? t.base : t.window;
	if (!c)
	    return;
	if (isEdit (c)) {
	    fg = own (isBox (c) ? t.boxText : t.fieldText, t.text);
	    if (base)
		bg = own (isBox (c) ? t.box : t.field, t.base);
	} else if (base) {
	    fg = own (t.listText, t.text);
	    bg = own (t.list, t.base);
	} else
	    fg = own (kindOf (c) == Button ? t.toggleText : t.labelText, t.text);
	if (!IsWindowEnabled (c))
	    fg = t.disabled;
}

/* the font a control gets in place of ctlFont */
HFONT
fontOf (HWND h)
{
	HFONT f = NULL;

	switch (kindOf (h)) {
	case Button:	f = isToggle (h) ? fonts.toggle : fonts.button; break;
	case Combo:	f = fonts.button; break;	/* (XmOptionMenu) */
	case Static:	f = fonts.label; break;
	case Field:	f = !isEdit (h) ? fonts.list : isBox (h) ? fonts.box : fonts.field; break;
	case Table:	f = fonts.list; break;
	case Tip:	f = fonts.tip; break;
	default:	if (isClass (h, L"CowKitXmScale")) f = fonts.scale; break;
	}
	return (f ? f : ctlFont);
}

/* ---- the system libraries that need not be there ---- */

typedef HRESULT (WINAPI *SetThemeFn) (HWND, LPCWSTR, LPCWSTR);
typedef HRESULT (WINAPI *DwmFn) (HWND, DWORD, LPCVOID, DWORD);

template <class F> F
symbol (const wchar_t *dll, const char *name)
{
	HMODULE m = LoadLibraryW (dll);

	return (m ? (F)(void *)GetProcAddress (m, name) : (F)NULL);
}

void
visualStyle (HWND h, const wchar_t *app, const wchar_t *ids)
{
	static SetThemeFn f = symbol<SetThemeFn> (L"uxtheme.dll", "SetWindowTheme");

	if (f)
	    (void) f (h, app, ids);
}

void
titleBar (HWND h)
{
	static DwmFn f = symbol<DwmFn> (L"dwmapi.dll", "DwmSetWindowAttribute");

	if (!f)
	    return;
	/* DWMWA_USE_IMMERSIVE_DARK_MODE; Windows 11: _BORDER_COLOR, _CAPTION_COLOR, _TEXT_COLOR.  Older
	 * ones say no */
	BOOL dark = cur && cur->dark;
	const DWORD def = 0xffffffff;		/* DWMWA_COLOR_DEFAULT */
	DWORD edge = cur ? cur->edge : def, cap = cur ? cur->window : def, txt = cur ? cur->text : def;
	(void) f (h, 20, &dark, sizeof(dark));
	(void) f (h, 34, &edge, sizeof(edge));
	(void) f (h, 35, &cap, sizeof(cap));
	(void) f (h, 36, &txt, sizeof(txt));
}

/* ---- painting ---- */

HBRUSH
brush (COLORREF c)		/* the few a theme has; kept */
{
	static std::vector<std::pair<COLORREF, HBRUSH>> all;

	for (const auto &b : all)
	    if (b.first == c)
		return (b.second);
	all.push_back ({c, CreateSolidBrush (c)});
	return (all.back().second);
}

COLORREF
mix (COLORREF a, COLORREF b, int i, int n)
{
	auto m = [i, n] (int x, int y) { return (n > 0 ? x + (y - x)*i/n : x); };

	return (RGB(m (GetRValue (a), GetRValue (b)), m (GetGValue (a), GetGValue (b)), m (GetBValue (a), GetBValue (b))));
}

void
gradient (HDC dc, const RECT &r, COLORREF a, COLORREF b, bool across)
{
	int n = across ? r.right - r.left : r.bottom - r.top;

	for (int i = 0; i < n; i++)
	    fillColor (dc, across ? RECT {r.left + i, r.top, r.left + i + 1, r.bottom} :
				    RECT {r.left, r.top + i, r.right, r.top + i + 1}, mix (a, b, i, n - 1));
}

void
outline (HDC dc, const RECT &r, COLORREF c, int round)
{
	HGDIOBJ op = SelectObject (dc, CreatePen (PS_SOLID, 1, c)), ob = SelectObject (dc, GetStockObject (NULL_BRUSH));

	if (round)
	    RoundRect (dc, r.left, r.top, r.right, r.bottom, round, round);
	else
	    Rectangle (dc, r.left, r.top, r.right, r.bottom);
	SelectObject (dc, ob);
	DeleteObject (SelectObject (dc, op));
}

void
polyline (HDC dc, const POINT *p, int n, COLORREF c, int width)
{
	HGDIOBJ op = SelectObject (dc, CreatePen (PS_SOLID, width, c));

	Polyline (dc, p, n);
	DeleteObject (SelectObject (dc, op));
}

void
tick (HDC dc, int cx, int cy, COLORREF c)
{
	POINT p[3] = {{cx - 4, cy}, {cx - 1, cy + 3}, {cx + 4, cy - 4}};

	polyline (dc, p, 3, c, 2);
}

void
dot (HDC dc, int cx, int cy, int r, COLORREF fill, COLORREF edge)
{
	HGDIOBJ op = SelectObject (dc, CreatePen (PS_SOLID, 1, edge)), ob = SelectObject (dc, brush (fill));

	Ellipse (dc, cx - r, cy - r, cx + r + 1, cy + r + 1);
	SelectObject (dc, ob);
	DeleteObject (SelectObject (dc, op));
}

std::wstring
textOf (HWND h)
{
	std::vector<wchar_t> b ((size_t)GetWindowTextLengthW (h) + 1);

	GetWindowTextW (h, b.data(), (int)b.size());
	return (b.data());
}

const wchar_t kHot[] = L"CowKitHot";
const wchar_t kEdge[] = L"CowKitEdge";
const wchar_t kGrid[] = L"CowKitGrid";	/* a table that has lines without the theme */

void
paintButton (HWND h, HDC dc)
{
	const Theme &t = *cur;
	const DWORD st = (DWORD)GetWindowLongW (h, GWL_STYLE), type = st & BS_TYPEMASK;
	const LRESULT state = SendMessageW (h, BM_GETSTATE, 0, 0);
	const bool on = IsWindowEnabled (h) != 0, down = (state & BST_PUSHED) != 0, hot = on && GetPropW (h, kHot);
	const bool focus = GetFocus() == h && !(SendMessageW (h, WM_QUERYUISTATE, 0, 0) & UISF_HIDEFOCUS);
	std::wstring s = textOf (h);
	RECT r;

	GetClientRect (h, &r);
	HGDIOBJ of = SelectObject (dc, (HFONT)SendMessageW (h, WM_GETFONT, 0, 0));
	SetBkMode (dc, TRANSPARENT);
	SetTextColor (dc, !on ? t.disabled : own (type == BS_GROUPBOX ? t.labelText : isToggle (h) ? t.toggleText : t.buttonText, t.text));

	if (type == BS_GROUPBOX) {
	    SIZE z = {0, 0};
	    TEXTMETRICW tm;
	    /* what is in it was made before it and is above it, where it is clipped to that */
	    if (st & WS_CLIPSIBLINGS)
		fillColor (dc, r, t.window);
	    GetTextMetricsW (dc, &tm);
	    GetTextExtentPoint32W (dc, s.c_str(), (int)s.size(), &z);
	    outline (dc, RECT {r.left, r.top + tm.tmHeight/2, r.right, r.bottom}, t.edge, 8);
	    if (!s.empty()) {
		RECT x = {8, 0, 8 + z.cx + 6, tm.tmHeight};
		fillColor (dc, x, t.window);
		x.left += 3;
		DrawTextW (dc, s.c_str(), -1, &x, DT_LEFT | DT_SINGLELINE);
	    }
	} else if (isToggle (h)) {
	    const bool radio = type == BS_RADIOBUTTON || type == BS_AUTORADIOBUTTON, set = (state & 3) != 0;
	    const int cy = (r.top + r.bottom)/2;
	    const COLORREF edge = hot ? t.hotEdge : t.edge, fill = set ? t.highlight : t.base;
	    fillColor (dc, r, t.window);
	    if (radio) {
		dot (dc, r.left + 6, cy, 6, t.base, edge);
		if (set)
		    dot (dc, r.left + 6, cy, 3, on ? t.highlight : t.disabled, on ? t.highlight : t.disabled);
	    } else {
		RECT b = {r.left, cy - 6, r.left + 13, cy + 7};
		fillColor (dc, b, on ? fill : t.window);
		outline (dc, b, edge, 0);
		if (set)
		    tick (dc, r.left + 6, cy, on ? t.selectText : t.disabled);
	    }
	    RECT x = {r.left + 18, r.top, r.right, r.bottom};
	    DrawTextW (dc, s.c_str(), -1, &x, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
	    if (focus && !s.empty()) {
		x.left -= 2;
		outline (dc, x, t.hotEdge, 0);
	    }
	} else {
	    fillColor (dc, r, t.window);	/* the corners */
	    HRGN rg = CreateRoundRectRgn (r.left, r.top, r.right + 1, r.bottom + 1, 7, 7);
	    SelectClipRgn (dc, rg);
	    DeleteObject (rg);
	    if (down)
		gradient (dc, r, t.select1, t.select2, true);
	    else
		gradient (dc, r, hot ? t.hot1 : t.button1, hot ? t.hot2 : t.button2, false);
	    SelectClipRgn (dc, NULL);
	    outline (dc, r, focus || hot ? t.hotEdge : type == BS_DEFPUSHBUTTON ? t.defaultEdge : t.edge, 7);
	    if (down)
		SetTextColor (dc, t.selectText);
	    UINT f = (st & BS_CENTER) == BS_LEFT ? DT_LEFT : (st & BS_CENTER) == BS_RIGHT ? DT_RIGHT : DT_CENTER;
	    RECT x = {r.left + 5, r.top, r.right - 5, r.bottom};
	    if ((st & BS_MULTILINE) || s.find (L'\n') != std::wstring::npos) {
		RECT c = x;
		DrawTextW (dc, s.c_str(), -1, &c, f | DT_CALCRECT);
		x.top += ((x.bottom - x.top) - (c.bottom - c.top))/2;
		DrawTextW (dc, s.c_str(), -1, &x, f);
	    } else {
		SIZE z;
		GetTextExtentPoint32W (dc, s.c_str(), (int)s.size(), &z);
		if (z.cx > x.right - x.left) {		/* a narrow one: up to its edges */
		    x.left = r.left + 1;
		    x.right = r.right - 1;
		}
		DrawTextW (dc, s.c_str(), -1, &x, f | DT_VCENTER | DT_SINGLELINE);
	    }
	}
	SelectObject (dc, of);
}

/* by way of a bitmap, over what is there now (a group box is see-through) */
template <class F> void
buffered (HWND h, HDC dc, bool keep, const F &f)
{
	RECT r;

	GetClientRect (h, &r);
	if (r.right <= 0 || r.bottom <= 0)
	    return;
	if (keep) {
	    f (dc);
	    return;
	}
	HDC mem = CreateCompatibleDC (dc);
	HBITMAP bm = CreateCompatibleBitmap (dc, r.right, r.bottom);
	HGDIOBJ old = SelectObject (mem, bm);
	f (mem);
	BitBlt (dc, 0, 0, r.right, r.bottom, mem, 0, 0, SRCCOPY);
	SelectObject (mem, old);
	DeleteObject (bm);
	DeleteDC (mem);
}

void
paintStatus (HWND h, HDC dc)
{
	RECT r;
	int len = LOWORD (SendMessageW (h, SB_GETTEXTLENGTHW, 0, 0));
	std::vector<wchar_t> b ((size_t)len + 1);

	GetClientRect (h, &r);
	SendMessageW (h, SB_GETTEXTW, 0, (LPARAM)b.data());
	fillColor (dc, r, cur->window);
	fillColor (dc, RECT {r.left, r.top, r.right, r.top + 1}, cur->separator);
	HGDIOBJ of = SelectObject (dc, (HFONT)SendMessageW (h, WM_GETFONT, 0, 0));
	SetBkMode (dc, TRANSPARENT);
	SetTextColor (dc, cur->text);
	r.left += 6;
	r.top += 1;
	DrawTextW (dc, b.data(), -1, &r, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
	SelectObject (dc, of);
}

/* 0.37.35.11: a table's column names */
void
paintHeader (HWND h, HDC dc)
{
	RECT r;
	int n = (int)SendMessageW (h, HDM_GETITEMCOUNT, 0, 0);

	GetClientRect (h, &r);
	gradient (dc, r, cur->button1, cur->button2, false);
	fillColor (dc, RECT {r.left, r.bottom - 1, r.right, r.bottom}, cur->edge);
	HGDIOBJ of = SelectObject (dc, (HFONT)SendMessageW (h, WM_GETFONT, 0, 0));
	SetBkMode (dc, TRANSPARENT);
	SetTextColor (dc, cur->text);
	for (int i = 0; i < n; i++) {
	    wchar_t b[260] = L"";
	    HDITEMW it;
	    RECT c;
	    ZeroMemory (&it, sizeof(it));
	    it.mask = HDI_TEXT | HDI_FORMAT;
	    it.pszText = b;
	    it.cchTextMax = 260;
	    SendMessageW (h, HDM_GETITEMW, (WPARAM)i, (LPARAM)&it);
	    SendMessageW (h, HDM_GETITEMRECT, (WPARAM)i, (LPARAM)&c);
	    fillColor (dc, RECT {c.right - 1, c.top + 3, c.right, c.bottom - 3}, cur->edge);
	    c.left += 6;
	    c.right -= 6;
	    int just = it.fmt & HDF_JUSTIFYMASK;
	    DrawTextW (dc, b, -1, &c, (just == HDF_RIGHT ? DT_RIGHT : just == HDF_CENTER ? DT_CENTER : DT_LEFT) | DT_VCENTER |
						DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
	}
	SelectObject (dc, of);
}

/* 0.37.35.11: a drop-down list, closed */
void
paintCombo (HWND h, HDC dc)
{
	const bool on = IsWindowEnabled (h) != 0, focus = GetFocus() == h;
	std::wstring s = textOf (h);
	RECT r;

	GetClientRect (h, &r);
	gradient (dc, r, cur->button1, cur->button2, false);
	outline (dc, r, focus ? cur->hotEdge : cur->edge, 0);
	HGDIOBJ of = SelectObject (dc, (HFONT)SendMessageW (h, WM_GETFONT, 0, 0));
	SetBkMode (dc, TRANSPARENT);
	SetTextColor (dc, on ? own (cur->buttonText, cur->text) : cur->disabled);
	RECT t = {r.left + 6, r.top, r.right - 20, r.bottom};
	DrawTextW (dc, s.c_str(), -1, &t, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
	SelectObject (dc, of);
	const int x = r.right - 11, y = (r.top + r.bottom)/2 + 2;
	const POINT p[3] = {{x - 4, y - 4}, {x, y}, {x + 4, y - 4}};
	polyline (dc, p, 3, on ? cur->text : cur->disabled, 1);
}

/* ---- menus: drawn by us, their texts kept here ---- */

struct Entry {
    std::wstring text;		/* "&Label\tCtrl+F" */
    bool bar;			/* of a menu bar */
    bool operator< (const Entry &o) const { return (bar != o.bar ? bar < o.bar : text < o.text); }
};

std::set<Entry> &
entries (void)
{
	static std::set<Entry> e;	/* the same few again and again: nothing is thrown away */

	return (e);
}

const Entry *
entry (ULONG_PTR data)
{
	for (const Entry &e : entries())
	    if ((ULONG_PTR)&e == data)
		return (&e);
	return (NULL);
}

HFONT
menuFont (void)
{
	return (fonts.menu ? fonts.menu : ctlFont ? ctlFont : (HFONT)GetStockObject (DEFAULT_GUI_FONT));
}

void
dressMenu (HMENU m, bool bar)
{
	int n = m ? GetMenuItemCount (m) : 0;

	for (int i = 0; i < n; i++) {
	    MENUITEMINFOW mi;
	    wchar_t buf[512];
	    ZeroMemory (&mi, sizeof(mi));
	    mi.cbSize = sizeof(mi);
	    mi.fMask = MIIM_FTYPE | MIIM_DATA | MIIM_STRING;
	    mi.dwTypeData = buf;
	    mi.cch = 512;
	    buf[0] = 0;
	    if (!GetMenuItemInfoW (m, (UINT)i, TRUE, &mi))
		continue;
	    const Entry *e = (mi.fType & MFT_OWNERDRAW) ? entry (mi.dwItemData) : NULL;
	    if (cur && !(mi.fType & MFT_OWNERDRAW)) {
		if (mi.fType & MFT_BITMAP)
		    continue;
		Entry ne = {(mi.fType & MFT_SEPARATOR) ? L"" : buf, bar};
		mi.fMask = MIIM_FTYPE | MIIM_DATA;
		mi.fType |= MFT_OWNERDRAW;
		mi.dwItemData = (ULONG_PTR)&*entries().insert (ne).first;
		SetMenuItemInfoW (m, (UINT)i, TRUE, &mi);
	    } else if (!cur && e) {
		mi.fMask = MIIM_FTYPE | MIIM_DATA;
		mi.fType &= ~(UINT)MFT_OWNERDRAW;
		mi.dwItemData = 0;
		if (!(mi.fType & MFT_SEPARATOR)) {
		    mi.fMask |= MIIM_STRING;
		    mi.dwTypeData = const_cast<wchar_t *>(e->text.c_str());
		}
		SetMenuItemInfoW (m, (UINT)i, TRUE, &mi);
	    }
	}
	if (n > 0) {
	    MENUINFO in;
	    ZeroMemory (&in, sizeof(in));
	    in.cbSize = sizeof(in);
	    in.fMask = MIM_BACKGROUND;
	    in.hbrBack = !cur ? NULL : brush (bar ? cur->window : cur->menu);
	    SetMenuInfo (m, &in);
	}
}

bool
measureMenu (HWND h, MEASUREITEMSTRUCT *mi)
{
	const Entry *e = entry (mi->itemData);

	if (mi->CtlType != ODT_MENU || !e)
	    return (false);
	if (e->text.empty()) {
	    mi->itemHeight = 9;
	    mi->itemWidth = 20;
	    return (true);
	}
	HDC dc = GetDC (h);
	HGDIOBJ of = SelectObject (dc, menuFont());
	RECT r = {0, 0, 0, 0};
	DrawTextW (dc, e->text.c_str(), -1, &r, DT_CALCRECT | DT_SINGLELINE | DT_EXPANDTABS);
	SelectObject (dc, of);
	ReleaseDC (h, dc);
	mi->itemWidth = (UINT)(e->bar ? r.right + 4 : r.right + 26 + 18);	/* Windows adds its check mark's width */
	mi->itemHeight = (UINT)(r.bottom + (e->bar ? 4 : 8));
	return (true);
}

bool
drawMenu (const DRAWITEMSTRUCT *di)
{
	const Entry *e = entry (di->itemData);

	if (di->CtlType != ODT_MENU || !e || !cur)
	    return (false);
	const Theme &t = *cur;
	const bool sel = (di->itemState & (ODS_SELECTED | ODS_HOTLIGHT)) != 0, grey = (di->itemState & (ODS_GRAYED | ODS_DISABLED)) != 0;
	HDC dc = di->hDC;
	RECT r = di->rcItem;
	int saved = SaveDC (dc);

	fillColor (dc, r, e->bar ? t.window : t.menu);
	if (e->text.empty()) {
	    int y = (r.top + r.bottom)/2;
	    fillColor (dc, RECT {r.left + 8, y, r.right - 8, y + 1}, t.separator);
	} else {
	    if (sel && !grey)
		gradient (dc, r, t.select1, t.select2, true);
	    SelectObject (dc, menuFont());
	    SetBkMode (dc, TRANSPARENT);
	    COLORREF c = grey ? t.disabled : sel ? t.selectText : own (t.menuText, t.text);
	    SetTextColor (dc, c);
	    UINT f = DT_VCENTER | DT_SINGLELINE | (di->itemState & ODS_NOACCEL ? DT_HIDEPREFIX : 0);
	    if (e->bar)
		DrawTextW (dc, e->text.c_str(), -1, &r, f | DT_CENTER);
	    else {
		size_t tab = e->text.find (L'\t');
		RECT x = {r.left + 26, r.top, r.right - 18, r.bottom};
		DrawTextW (dc, e->text.substr (0, tab).c_str(), -1, &x, f | DT_LEFT);
		if (tab != std::wstring::npos)
		    DrawTextW (dc, e->text.substr (tab + 1).c_str(), -1, &x, f | DT_RIGHT | DT_NOCLIP);

		MENUITEMINFOW mi;
		ZeroMemory (&mi, sizeof(mi));
		mi.cbSize = sizeof(mi);
		mi.fMask = MIIM_FTYPE | MIIM_SUBMENU;
		HMENU m = (HMENU)di->hwndItem;
		/* by position: a submenu's id is its handle */
		for (int i = GetMenuItemCount (m); --i >= 0; ) {
		    MENUITEMINFOW ii = mi;
		    ii.fMask |= MIIM_ID;
		    if (GetMenuItemInfoW (m, (UINT)i, TRUE, &ii) && (ii.wID == di->itemID || (ii.hSubMenu &&
							(UINT)(ULONG_PTR)ii.hSubMenu == di->itemID))) {
			mi = ii;
			break;
		    }
		}
		int cy = (r.top + r.bottom)/2;
		if (di->itemState & ODS_CHECKED) {
		    if (mi.fType & MFT_RADIOCHECK)
			dot (dc, r.left + 13, cy, 3, c, c);
		    else
			tick (dc, r.left + 13, cy, c);
		}
		if (mi.hSubMenu) {
		    POINT p[3] = {{r.right - 11, cy - 4}, {r.right - 7, cy}, {r.right - 11, cy + 4}};
		    polyline (dc, p, 3, c, 1);
		}
	    }
	}
	RestoreDC (dc, saved);
	if (!e->bar)		/* or Windows draws its own arrow over ours */
	    ExcludeClipRect (dc, r.left, r.top, r.right, r.bottom);
	return (true);
}

/* Alt and a letter: Windows does not read an owner-drawn entry's */
LRESULT
menuChar (HMENU m, wchar_t c)
{
	int n = GetMenuItemCount (m);

	for (int i = 0; i < n; i++) {
	    MENUITEMINFOW mi;
	    ZeroMemory (&mi, sizeof(mi));
	    mi.cbSize = sizeof(mi);
	    mi.fMask = MIIM_DATA | MIIM_FTYPE;
	    const Entry *e = GetMenuItemInfoW (m, (UINT)i, TRUE, &mi) && (mi.fType & MFT_OWNERDRAW) ? entry (mi.dwItemData) : NULL;
	    size_t p = e ? e->text.find (L'&') : std::wstring::npos;
	    if (p != std::wstring::npos && p + 1 < e->text.size() && towlower (e->text[p + 1]) == towlower (c))
		return (MAKELRESULT (i, MNC_EXECUTE));
	}
	return (0);
}

/* Windows leaves a light line between the menu bar and the window; Wine the bar's rest too */
void
menuLine (HWND h)
{
	MENUBARINFO mb;
	RECT w;

	ZeroMemory (&mb, sizeof(mb));
	mb.cbSize = sizeof(mb);
	if (!GetMenu (h) || !GetMenuBarInfo (h, OBJID_MENU, 0, &mb))
	    return;
	GetWindowRect (h, &w);
	OffsetRect (&mb.rcBar, -w.left, -w.top);
	HDC dc = GetWindowDC (h);
	RECT it;
	int n = GetMenuItemCount (GetMenu (h));
	if (n > 0 && GetMenuItemRect (h, GetMenu (h), (UINT)(n - 1), &it) && it.right - w.left < mb.rcBar.right && it.top - w.top <= mb.rcBar.top + 2)
	    fillColor (dc, RECT {it.right - w.left, mb.rcBar.top, mb.rcBar.right, mb.rcBar.bottom}, cur->window);
	fillColor (dc, RECT {mb.rcBar.left, mb.rcBar.bottom, mb.rcBar.right, mb.rcBar.bottom + 1}, cur->separator);
	ReleaseDC (h, dc);
}

/* ---- the windows ---- */

LRESULT CALLBACK proc (HWND, UINT, WPARAM, LPARAM, UINT_PTR, DWORD_PTR);

void
dress (HWND h, bool first)
{
	Kind k = kindOf (h);

	if (k == NotOurs)
	    return;
	if (first)
	    SetWindowSubclass (h, proc, kSub, (DWORD_PTR)k);
	else if (!GetWindowSubclass (h, proc, kSub, NULL))
	    return;			/* made before themeStart */
	switch (k) {
	case Window:
	    if (!(GetWindowLongW (h, GWL_STYLE) & WS_CHILD)) {
		titleBar (h);
		if (HMENU m = GetMenu (h)) {
		    dressMenu (m, true);
		    DrawMenuBar (h);
		}
	    }
	    break;
	case Button:
	case Status:
	    /* the visual style paints when it likes (fades): not while we do */
	    visualStyle (h, cur ? L"" : NULL, cur ? L"" : NULL);
	    break;
	case Field:
	case Bars:
	    visualStyle (h, cur && cur->dark ? L"DarkMode_Explorer" : NULL, NULL);
	    break;
	case Table:
	    visualStyle (h, cur && cur->dark ? L"DarkMode_Explorer" : NULL, NULL);
	    SendMessageW (h, LVM_SETBKCOLOR, 0, (LPARAM)(cur ? own (cur->list, cur->base) : GetSysColor (COLOR_WINDOW)));
	    SendMessageW (h, LVM_SETTEXTBKCOLOR, 0, (LPARAM)(cur ? own (cur->list, cur->base) : GetSysColor (COLOR_WINDOW)));
	    SendMessageW (h, LVM_SETTEXTCOLOR, 0, (LPARAM)(cur ? own (cur->listText, cur->text) : GetSysColor (COLOR_WINDOWTEXT)));
	    if (!cur && GetPropW (h, kGrid)) {
		RemovePropW (h, kGrid);
		SendMessageW (h, LVM_SETEXTENDEDLISTVIEWSTYLE, LVS_EX_GRIDLINES, LVS_EX_GRIDLINES);
	    } else if (cur)			/* made before the theme was on: proc sees the others */
		SendMessageW (h, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, SendMessageW (h, LVM_GETEXTENDEDLISTVIEWSTYLE, 0, 0));
	    break;
	case Meter:
	    visualStyle (h, cur ? L"" : NULL, cur ? L"" : NULL);
	    SendMessageW (h, PBM_SETBKCOLOR, 0, cur ? (LPARAM)cur->base : (LPARAM)CLR_DEFAULT);
	    SendMessageW (h, PBM_SETBARCOLOR, 0, cur ? (LPARAM)cur->highlight : (LPARAM)CLR_DEFAULT);
	    break;
	case Tip:
	    visualStyle (h, cur ? L"" : NULL, cur ? L"" : NULL);
	    SendMessageW (h, TTM_SETTIPBKCOLOR, cur ? cur->tip : GetSysColor (COLOR_INFOBK), 0);
	    SendMessageW (h, TTM_SETTIPTEXTCOLOR, cur ? own (cur->tipText, cur->text) : GetSysColor (COLOR_INFOTEXT), 0);
	    break;
	default:
	    break;
	}
	if (!first)
	    RedrawWindow (h, NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_FRAME);
}

LRESULT
windowMessage (HWND h, UINT m, WPARAM w, LPARAM l, bool &done)
{
	done = true;
	switch (m) {
	case WM_ERASEBKGND:
	    {
		RECT r;
		GetClientRect (h, &r);
		fillColor ((HDC)w, r, cur->window);
	    }
	    return (1);
	case WM_CTLCOLORSTATIC:
	case WM_CTLCOLORBTN:
	case WM_CTLCOLORDLG:
	case WM_CTLCOLOREDIT:
	case WM_CTLCOLORLISTBOX:
	    {
		COLORREF fg, bg;
		colours ((HWND)l, m == WM_CTLCOLOREDIT || m == WM_CTLCOLORLISTBOX, fg, bg);
		SetTextColor ((HDC)w, fg);
		SetBkColor ((HDC)w, bg);
		return ((LRESULT)brush (bg));
	    }
	case WM_MEASUREITEM:
	    if (w == 0 && measureMenu (h, (MEASUREITEMSTRUCT *)l))
		return (TRUE);
	    break;
	case WM_DRAWITEM:
	    if (w == 0 && drawMenu ((const DRAWITEMSTRUCT *)l))
		return (TRUE);
	    break;
	case WM_MENUCHAR:
	    if (LRESULT r = menuChar ((HMENU)l, (wchar_t)LOWORD (w)))
		return (r);
	    break;
	case WM_NCPAINT:
	case WM_NCACTIVATE:
	    {
		LRESULT r = DefSubclassProc (h, m, w, l);
		menuLine (h);
		return (r);
	    }
	}
	done = false;
	return (0);
}

LRESULT
buttonMessage (HWND h, UINT m, WPARAM w, LPARAM l, bool &done)
{
	const DWORD st = (DWORD)GetWindowLongW (h, GWL_STYLE);

	done = false;
	if ((st & BS_TYPEMASK) == BS_OWNERDRAW)
	    return (0);
	switch (m) {
	case WM_ERASEBKGND:
	    done = true;
	    return (1);
	case WM_PAINT:
	    {
		PAINTSTRUCT ps;
		HDC dc = w ? (HDC)w : BeginPaint (h, &ps);
		buffered (h, dc, (st & BS_TYPEMASK) == BS_GROUPBOX, [h] (HDC d) { paintButton (h, d); });
		if (!w)
		    EndPaint (h, &ps);
	    }
	    done = true;
	    return (0);
	case WM_MOUSEMOVE:
	    if (!GetPropW (h, kHot)) {
		TRACKMOUSEEVENT t = {sizeof(t), TME_LEAVE, h, 0};
		SetPropW (h, kHot, (HANDLE)1);
		TrackMouseEvent (&t);
		InvalidateRect (h, NULL, FALSE);
	    }
	    break;
	case WM_MOUSELEAVE:
	    RemovePropW (h, kHot);
	    InvalidateRect (h, NULL, FALSE);
	    break;
	case WM_SETTEXT:
	case WM_ENABLE:
	case WM_SETFOCUS:
	case WM_KILLFOCUS:
	case WM_UPDATEUISTATE:
	case BM_SETSTATE:
	case BM_SETCHECK:
	case BM_SETSTYLE:
	    {
		/* the control paints at once, without WM_PAINT: not while it seems hidden */
		LONG_PTR s = GetWindowLongPtrW (h, GWL_STYLE);
		if (s & WS_VISIBLE)
		    SetWindowLongPtrW (h, GWL_STYLE, s & ~(LONG_PTR)WS_VISIBLE);
		LRESULT r = DefSubclassProc (h, m, w, l);
		if (s & WS_VISIBLE)
		    SetWindowLongPtrW (h, GWL_STYLE, GetWindowLongPtrW (h, GWL_STYLE) | WS_VISIBLE);
		InvalidateRect (h, NULL, FALSE);
		done = true;
		return (r);
	    }
	case WM_LBUTTONDOWN:
	case WM_LBUTTONDBLCLK:
	case WM_CAPTURECHANGED:
	case WM_KEYDOWN:
	case WM_KEYUP:
	    {
		LRESULT r = DefSubclassProc (h, m, w, l);
		if (IsWindow (h)) {
		    InvalidateRect (h, NULL, FALSE);
		    UpdateWindow (h);
		}
		done = true;
		return (r);
	    }
	}
	return (0);
}

static LRESULT
message (HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR kind)
{
	bool done = false;
	LRESULT r = 0;

	if (m == WM_NCDESTROY) {
	    RemovePropW (h, kHot);
	    RemovePropW (h, kEdge);
	    RemovePropW (h, kGrid);
	    barsGone (h);
	    RemoveWindowSubclass (h, proc, id);
	    return (DefSubclassProc (h, m, w, l));
	}
	if (m == WM_INITMENUPOPUP && kind == Window && !HIWORD (l)) {	/* not the system menu */
	    r = DefSubclassProc (h, m, w, l);
	    dressMenu ((HMENU)w, false);
	    return (r);
	}
	if (m == WM_SETFONT && w && (HFONT)w == ctlFont)	/* 0.37.35.14 */
	    w = (WPARAM)fontOf (h);
	if (!cur)
	    return (DefSubclassProc (h, m, w, l));

	switch (kind) {
	case Window:
	    r = windowMessage (h, m, w, l, done);
	    break;
	case Button:
	    r = buttonMessage (h, m, w, l, done);
	    break;
	case Static:
	    if ((m == WM_PAINT || m == WM_NCPAINT) && (GetWindowLongW (h, GWL_STYLE) & SS_TYPEMASK) == SS_ETCHEDHORZ) {
		/* the line is the window's edge, or drawn inside it: over both */
		RECT c;
		GetWindowRect (h, &c);
		OffsetRect (&c, -c.left, -c.top);
		HDC dc = GetWindowDC (h);
		fillColor (dc, c, cur->window);
		c.bottom = c.top + 1;
		fillColor (dc, c, cur->separator);
		ReleaseDC (h, dc);
		if (m == WM_PAINT)
		    ValidateRect (h, NULL);
		return (0);
	    }
	    break;
	case Table:
	    /* its lines are too bright on a dark ground */
	    if (m == LVM_SETEXTENDEDLISTVIEWSTYLE && cur->dark && (l & LVS_EX_GRIDLINES) && (!w || (w & LVS_EX_GRIDLINES))) {
		SetPropW (h, kGrid, (HANDLE)1);
		l &= ~(LPARAM)LVS_EX_GRIDLINES;
	    }
	    if (m == WM_NCPAINT) {
		RECT c;
		r = DefSubclassProc (h, m, w, l);
		GetWindowRect (h, &c);
		OffsetRect (&c, -c.left, -c.top);
		HDC dc = GetWindowDC (h);
		outline (dc, c, cur->edge, 0);
		ReleaseDC (h, dc);
		return (r);
	    }
	    break;
	case Header:
	case Combo:
	    if (m == WM_ERASEBKGND)
		return (1);
	    if (m == WM_CTLCOLORLISTBOX)
		return (windowMessage (h, m, w, l, done));
	    if (m == WM_PAINT) {
		PAINTSTRUCT ps;
		HDC dc = BeginPaint (h, &ps);
		buffered (h, dc, false, [h, kind] (HDC d) { kind == Header ? paintHeader (h, d) : paintCombo (h, d); });
		EndPaint (h, &ps);
		return (0);
	    }
	    if (kind == Combo && (m == WM_SETFOCUS || m == WM_KILLFOCUS || m == CB_SETCURSEL || m == WM_ENABLE || m == CB_SELECTSTRING ||
			m == WM_KEYDOWN || m == WM_LBUTTONDOWN || m == WM_COMMAND || m == WM_MOUSEWHEEL)) {	/* these draw by themselves */
		r = DefSubclassProc (h, m, w, l);
		if (IsWindow (h))
		    InvalidateRect (h, NULL, FALSE);
		return (r);
	    }
	    break;
	case Field:
	    if ((m == WM_NCPAINT || m == WM_PAINT) && GetPropW (h, kEdge)) {	/* a text field paints its own */
		RECT c;
		r = DefSubclassProc (h, m, w, l);
		GetWindowRect (h, &c);
		OffsetRect (&c, -c.left, -c.top);
		HDC dc = GetWindowDC (h);
		outline (dc, c, cur->edge, 0);
		ReleaseDC (h, dc);
		return (r);
	    }
	    break;
	case Status:
	    if (m == WM_ERASEBKGND)
		return (1);
	    if (m == WM_PAINT) {
		PAINTSTRUCT ps;
		HDC dc = BeginPaint (h, &ps);
		buffered (h, dc, false, [h] (HDC d) { paintStatus (h, d); });
		EndPaint (h, &ps);
		return (0);
	    }
	    break;
	}
	return (done ? r : DefSubclassProc (h, m, w, l));
}

/* 0.37.35.14: around it, the scroll bars */
LRESULT CALLBACK
proc (HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR kind)
{
	LRESULT r;

	if (!cur || m == WM_NCDESTROY)
	    return (message (h, m, w, l, id, kind));
	if (barsBefore (h, m, w, l, r))
	    return (r);
	r = message (h, m, w, l, id, kind);
	barsAfter (h, m);
	return (r);
}

LRESULT CALLBACK
hook (int code, WPARAM w, LPARAM l)
{
	const CWPRETSTRUCT *c = (const CWPRETSTRUCT *)l;

	if (code == HC_ACTION && c->message == WM_CREATE && c->lResult != -1) {
	    /* a text field takes WS_BORDER out of its style and draws the border itself */
	    if (c->lParam && (((const CREATESTRUCTW *)c->lParam)->style & WS_BORDER) && kindOf (c->hwnd) == Field)
		SetPropW (c->hwnd, kEdge, (HANDLE)1);
	    dress (c->hwnd, true);
	}
	return (CallNextHookEx (NULL, code, w, l));
}

template <class F> void
everyWindow (const F &f)
{
	std::vector<HWND> all;

	EnumThreadWindows (GetCurrentThreadId(), [] (HWND h, LPARAM p) -> BOOL {
	    std::vector<HWND> &v = *(std::vector<HWND> *)p;
	    v.push_back (h);
	    EnumChildWindows (h, [] (HWND c, LPARAM q) -> BOOL {
		((std::vector<HWND> *)q)->push_back (c);
		return (TRUE);
	    }, p);
	    return (TRUE);
	}, (LPARAM)&all);
	for (HWND h : all)
	    f (h);
}

} // namespace

const Theme &
glassTheme (void)
{
	/* Theme.cpp's applyGlass; its half transparent colours are mixed with what is below them */
	static const Theme t = {
	    true,
	    RGB(22, 27, 36), RGB(230, 237, 245), RGB(107, 118, 134),
	    RGB(15, 19, 27),
	    RGB(43, 52, 67), RGB(28, 35, 48),
	    RGB(51, 64, 85), RGB(34, 43, 58),
	    RGB(50, 105, 169), RGB(78, 25, 119),
	    RGB(255, 255, 255),
	    RGB(48, 78, 100), RGB(81, 142, 182), RGB(119, 96, 200),
	    RGB(16, 20, 28), RGB(33, 52, 68),
	    RGB(16, 20, 28),
	    RGB(64, 140, 230),
	    {RGB(22, 27, 36), RGB(230, 237, 245), RGB(15, 19, 27), RGB(58, 69, 86), RGB(11, 14, 20), RGB(43, 52, 67)}
	};

	return (t);
}

const Theme *
theme (void)
{
	return (cur);
}

void
themeStart (const Theme *t)
{
	static HHOOK hk;

	if (!hk)
	    hk = SetWindowsHookExW (WH_CALLWNDPROCRET, hook, NULL, GetCurrentThreadId());
	setTheme (t);
}

void
setTheme (const Theme *t)
{
	cur = t;
	if (t)
	    setPalette (t->palette);
	else
	    resetPalette();
	everyWindow ([] (HWND h) {
	    if (kindOf (h) != NotOurs)
		dress (h, false);
	    else
		InvalidateRect (h, NULL, TRUE);		/* CowKit's: the palette */
	});
}

COLORREF
themeColor (int c)
{
	if (cur)
	    switch (c) {
	    case COLOR_BTNFACE: return (cur->window);
	    case COLOR_BTNTEXT:
	    case COLOR_WINDOWTEXT:
	    case COLOR_MENUTEXT: return (cur->text);
	    case COLOR_WINDOW: return (cur->base);
	    case COLOR_GRAYTEXT: return (cur->disabled);
	    case COLOR_HIGHLIGHT: return (cur->highlight);
	    case COLOR_HIGHLIGHTTEXT: return (cur->selectText);
	    case COLOR_BTNSHADOW: return (cur->edge);
	    }
	return (GetSysColor (c));
}

void
themeSetFonts (const ThemeFonts &f)
{
	fonts = f;
	themeSetFont (ctlFont);
}

void
themeSetFont (HFONT f)
{
	ctlFont = f;
	everyWindow ([f] (HWND h) {
	    wchar_t c[64] = L"";
	    GetClassNameW (h, c, 64);
	    Kind k = kindOf (h);
	    if (k == Button || k == Static || k == Field || k == Status || k == Tip || k == Table || k == Combo || !lstrcmpW (c, L"CowKitXmScale"))
		SendMessageW (h, WM_SETFONT, (WPARAM)(f ? fontOf (h) : f), TRUE);	/* (CowKit's have no proc of ours) */
	    if (k == Window && GetMenu (h) && cur) {
		/* the bar's entries are measured again when they change */
		const Theme *t = cur;
		cur = NULL;
		dressMenu (GetMenu (h), true);
		cur = t;
		dressMenu (GetMenu (h), true);
		DrawMenuBar (h);
	    }
	});
}

} // namespace cowkit::motif::win32
