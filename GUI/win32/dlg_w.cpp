/*
 * C++17 port portions Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * Based on XEphem 4.3.0, Copyright (c) 1990-2025 Elwood Charles Downey, MIT License.
 * Third-party libraries in this tree (libjpeg, libpng, zlib, the AIPS WCS code in libip,
 * liblilxml) keep their own licenses.
 *
 * 如果我是dj 你会爱我吗
 * If I were a DJ, would you love me?
 *
 * @forrestcowcat
 * https://open.spotify.com/artist/3eb84Zpkfx3p3G3XPa1Gjz
 * https://www.youtube.com/watch?v=rkD7QUqlqDw
 * "To John Ioannidis, your code fire burns forever in this repository."
 */
/* dlg_w.cpp: see dlg_w.h.  62, requested by Forrest Cowcat; the first half was skydlg_w.cpp's (57). */

#include "w32.h"	/* first: see there */

#include <ctype.h>
#include <dirent.h>
#include <string.h>

#include <algorithm>

#include <cowkit_motif/Xm/Theme_win32.h>
#include "astro.h"
#include "dlg_w.h"
#include "look_w.h"
#include "tools_w.h"
#include "host.h"
#include "xedata.h"

using namespace cowkit::motif;

namespace dlg {

bool
isset (HWND dlg, int id)
{
	return (SendMessageW (GetDlgItem (dlg, id), BM_GETCHECK, 0, 0) == BST_CHECKED);
}

void
set (HWND dlg, int id, bool on)
{
	HWND c = GetDlgItem (dlg, id);

	if (isset (dlg, id) != on)
	    SendMessageW (c, BM_SETCHECK, on ? BST_CHECKED : BST_UNCHECKED, 0);
	/* Tab goes to the chosen one of a group: a radio button that gets the focus is clicked */
	DWORD st = (DWORD)GetWindowLongW (c, GWL_STYLE);
	if ((st & BS_TYPEMASK) == BS_RADIOBUTTON)
	    SetWindowLongW (c, GWL_STYLE, (LONG)(on ? st | WS_TABSTOP : st & ~(DWORD)WS_TABSTOP));
}

/* a text field's text, for data/ */
std::string
text (HWND c)
{
	wchar_t b[1024];
	std::string s;

	GetWindowTextW (c, b, 1024);
	for (const wchar_t *p = b; *p; p++)
	    s += *p < 256 ? (char)*p : '?';
	return (s);
}

/* the files *suf in the user's directory and in sdir (XmPixmap-less file menus of the Motif program) */
std::vector<std::string>
files (const std::vector<const char *> &sufs, const char *sdir)
{
	std::vector<std::string> names;

	for (const std::string &d : {std::string (xehost().privateDir()), std::string (getShareDir()) + "/" + sdir})
	    if (DIR *dp = opendir (d.c_str())) {
		while (struct dirent *e = readdir (dp)) {
		    std::string n = e->d_name;
		    for (const char *suf : sufs) {
			size_t l = strlen (suf);
			if (n.size() > l && !strcasecmp (n.c_str() + n.size() - l, suf))
			    names.push_back (n);
		    }
		}
		closedir (dp);
	    }
	std::sort (names.begin(), names.end());
	names.erase (std::unique (names.begin(), names.end()), names.end());
	return (names);
}

/* a child window for rows of controls, with a scroll bar when they are too many (XmScrolledWindow);
 * their WM_COMMANDs go to its parent */
HWND
rows (HWND parent, int x, int y, int w, int h)
{
	HWND p = vw_window (parent, "", WS_CHILD | WS_VISIBLE | WS_VSCROLL | WS_CLIPCHILDREN, w, h,
	    [] (HWND me, UINT m, WPARAM wp, LPARAM l, bool &done) -> LRESULT {
		if (m == WM_COMMAND) {
		    done = true;
		    return (SendMessageW (GetParent (me), m, wp, l));
		}
		if (m == WM_VSCROLL || m == WM_MOUSEWHEEL) {
		    SCROLLINFO si;
		    ZeroMemory (&si, sizeof(si));
		    si.cbSize = sizeof(si);
		    si.fMask = SIF_ALL;
		    GetScrollInfo (me, SB_VERT, &si);
		    int o = si.nPos, n = o;
		    if (m == WM_MOUSEWHEEL)
			n -= GET_WHEEL_DELTA_WPARAM (wp)*48/WHEEL_DELTA;
		    else
			switch (LOWORD (wp)) {
			case SB_LINEUP: n -= 24; break;
			case SB_LINEDOWN: n += 24; break;
			case SB_PAGEUP: n -= (int)si.nPage; break;
			case SB_PAGEDOWN: n += (int)si.nPage; break;
			case SB_THUMBTRACK: case SB_THUMBPOSITION: n = win32::themeTrackPos (me, si.nTrackPos); break;
			}
		    n = std::max (std::min (n, si.nMax - (int)si.nPage + 1), 0);
		    if (n != o) {
			si.fMask = SIF_POS;
			si.nPos = n;
			SetScrollInfo (me, SB_VERT, &si, TRUE);
			ScrollWindowEx (me, 0, o - n, NULL, NULL, NULL, NULL, SW_SCROLLCHILDREN | SW_INVALIDATE | SW_ERASE);
		    }
		    done = true;
		}
		return (0);
	    });

	SetWindowLongPtrW (p, GWL_EXSTYLE, 0);
	SetWindowPos (p, NULL, x, y, w, h, SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
	return (p);
}

/* empty it; its new contents come to h pixels */
void
rowsClear (HWND p)
{
	while (HWND c = GetWindow (p, GW_CHILD))
	    DestroyWindow (c);
}

void
rowsHeight (HWND p, int h)
{
	SCROLLINFO si;
	RECT r;

	GetClientRect (p, &r);
	ZeroMemory (&si, sizeof(si));
	si.cbSize = sizeof(si);
	si.fMask = SIF_ALL;
	si.nMax = std::max (h - 1, 0);
	si.nPage = (UINT)r.bottom;
	SetScrollInfo (p, SB_VERT, &si, TRUE);
	win32::themeBars (p);		/* 66 */
	InvalidateRect (p, NULL, TRUE);
}

HWND
scale (HWND d, int id, int lo, int hi, int v, bool showv, bool maxleft, const wchar_t *tip, const std::function<void (int)> &f)
{
	win32::ScaleArgs a;

	a.vertical = false;
	a.minimum = lo;
	a.maximum = hi;
	a.value = v;
	a.multiple = 1;
	a.showValue = showv;
	a.maxOnLeft = maxleft;
	a.tip = tip;
	a.valueChanged = f;
	a.drag = f;
	HWND w = win32::createScale (d, id, a);
	SendMessageW (w, WM_SETFONT, (WPARAM)vw_font(), FALSE);
	return (w);
}

bool
match (const char *p, const char *n)
{
	for (; *p; p++, n++) {
	    if (*p == '*') {
		for (; ; n++) {
		    if (match (p + 1, n))
			return (true);
		    if (!*n)
			return (false);
		}
	    }
	    if (!*n || (*p != '?' && tolower ((unsigned char)*p) != tolower ((unsigned char)*n)))
		return (false);
	}
	return (!*n);
}

void
keep (const std::vector<std::string> &path, HWND c)
{
	wchar_t cls[16] = L"";

	GetClassNameW (c, cls, 16);
	if (!lstrcmpiW (cls, L"Button"))
	    vr_bind (path, [c] () { return (std::string (SendMessageW (c, BM_GETCHECK, 0, 0) == BST_CHECKED ? "True" : "False")); });
	else
	    vr_bind (path, [c] () { return (text (c)); });
}

HFONT
fixed ()
{
	return ((HFONT)GetStockObject (ANSI_FIXED_FONT));
}

SIZE
cell (HFONT f)
{
	HDC dc = GetDC (NULL);
	HGDIOBJ old = SelectObject (dc, f);
	TEXTMETRICW tm;
	SIZE z = {8, 16};

	if (GetTextMetricsW (dc, &tm)) {
	    z.cx = tm.tmAveCharWidth;
	    z.cy = tm.tmHeight + tm.tmExternalLeading;
	}
	SelectObject (dc, old);
	ReleaseDC (NULL, dc);
	return (z);
}

void
lines (HWND w, const std::string &t, bool top)
{
	std::string e;
	int at = (int)SendMessageW (w, EM_GETFIRSTVISIBLELINE, 0, 0);

	for (char c : t) {
	    if (c == '\n')
		e += '\r';
	    e += c;
	}
	vw_settext (w, e);
	if (!top)
	    SendMessageW (w, EM_LINESCROLL, 0, at - (int)SendMessageW (w, EM_GETFIRSTVISIBLELINE, 0, 0));
}

/* 72: the size of a text in the dialogs' font, its lines broken at about maxw (a longer word is not) */
static SIZE
textSize (const std::wstring &t, int maxw)
{
	HDC dc = GetDC (NULL);
	HGDIOBJ old = SelectObject (dc, vw_font());
	RECT r = {0, 0, maxw, 0};

	DrawTextW (dc, t.c_str(), -1, &r, DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX | DT_EXPANDTABS);
	SelectObject (dc, old);
	ReleaseDC (NULL, dc);
	return (SIZE {r.right, r.bottom});
}

/* a small window with a text, a field for *typed unless NULL, and buttons; the button chosen.
 * def: the button that has the keyboard; icon: left of the text, or NULL; owner NULL: every window waits */
static int
modal (HWND owner, const wchar_t *title, const std::wstring &text, const std::vector<const char *> &buttons,
    std::string *typed, int def, const wchar_t *icon)
{
	const int BW = 84, M = 12, n = (int)buttons.size(), IW = icon && !look_night() ? 32 + M : 0;
	const SIZE need = textSize (text, 460);
	const int TW = std::max (std::max (n*(BW + 8) - 8, 300) - IW, (int)need.cx + 4), W = TW + IW + 2*M;
	static constexpr int FIELD = 50, FIRST = 100;	/* 71: static: MSVC wants a plain const captured (C3493) */
	int r = -1, y = M;
	int th = std::max (icon ? 0 : 18*(1 + (int)std::count (text.begin(), text.end(), L'\n')), (int)need.cy);
	HWND back = owner ? owner : GetActiveWindow();
	std::vector<HWND> waiting;		/* disabled until we are done */

	if (IW)
	    th = std::max (th, 32);
	if (owner)
	    waiting.push_back (owner);
	else {
	    if (!back)
		back = w32_main;
	    if (!IsIconic (back))		/* or it would hide us */
		owner = back;
	    EnumThreadWindows (GetCurrentThreadId(), [] (HWND h, LPARAM l) -> BOOL {
		if (IsWindowVisible (h) && IsWindowEnabled (h))
		    ((std::vector<HWND> *)l)->push_back (h);
		return (TRUE);
	    }, (LPARAM)&waiting);
	}
	HWND w = vw_window (owner, "", WS_POPUP | WS_CAPTION | WS_SYSMENU, W, 100,
	    [&r, n, typed] (HWND, UINT m, WPARAM wp, LPARAM, bool &done) -> LRESULT {
		int focus = GetDlgCtrlID (GetFocus());
		if (m == WM_CLOSE || (m == WM_COMMAND && LOWORD (wp) == IDCANCEL))
		    r = n - 1;
		else if (m == WM_COMMAND && (LOWORD (wp) >= FIRST || (typed && LOWORD (wp) == IDOK)))
		    r = LOWORD (wp) >= FIRST ? LOWORD (wp) - FIRST : 0;
		else if (m == WM_COMMAND && LOWORD (wp) == IDOK && focus >= FIRST && focus < FIRST + n)
		    r = focus - FIRST;		/* 72: Return */
		else
		    return (0);
		done = true;
		return (0);
	    });
	SetWindowTextW (w, title);
	if (IW) {
	    HWND i = vw_control (w, L"STATIC", "", SS_ICON, M, y, 32, 32, 0, NULL);
	    SendMessageW (i, STM_SETICON, (WPARAM)LoadIconW (NULL, icon), 0);
	}
	HWND label = vw_control (w, L"STATIC", "", (typed || icon ? SS_LEFT : SS_CENTER) | SS_NOPREFIX, M + IW, y, TW, th, 0, NULL);
	SetWindowTextW (label, text.c_str());
	y += th + (typed ? 2 : M);
	HWND first = NULL;
	if (typed) {
	    first = vw_control (w, L"EDIT", typed->c_str(), ED, M, y, W - 2*M, 22, FIELD, NULL);
	    SendMessageW (first, EM_SETSEL, 0, -1);
	    y += 22 + M;
	}
	for (int i = 0, x = (W - n*(BW + 8) + 8)/2; i < n; i++, x += BW + 8) {
	    HWND b = vw_control (w, L"BUTTON", buttons[(size_t)i], PB, x, y, BW, 26, FIRST + i, NULL);
	    if (!first || (!typed && i == def))
		first = b;
	}
	vw_fit (w, W, y + 26 + M);
	RECT o, me;
	GetWindowRect (w, &me);
	if (owner)
	    GetWindowRect (owner, &o);
	else
	    SystemParametersInfoW (SPI_GETWORKAREA, 0, &o, 0);
	SetWindowPos (w, NULL, std::max (0, (int)(o.left + o.right - me.right + me.left)/2),
	    std::max (0, (int)(o.top + o.bottom - me.bottom + me.top)/2), 0, 0, SWP_NOSIZE | SWP_NOZORDER);

	for (HWND h : waiting)
	    EnableWindow (h, FALSE);
	ShowWindow (w, SW_SHOW);
	SetForegroundWindow (w);
	SetFocus (first);
	while (r < 0) {
	    MSG msg;
	    if (GetMessageW (&msg, NULL, 0, 0) <= 0) {
		PostQuitMessage ((int)msg.wParam);
		r = n - 1;
		break;
	    }
	    if (!IsDialogMessageW (w, &msg)) {
		TranslateMessage (&msg);
		DispatchMessageW (&msg);
	    }
	}
	if (typed)
	    *typed = dlg::text (first);
	for (HWND h : waiting)
	    if (IsWindow (h))
		EnableWindow (h, TRUE);
	DestroyWindow (w);
	SetForegroundWindow (back);
	return (r);
}

int
ask (HWND owner, const std::string &text, const std::vector<const char *> &buttons, int def)
{
	return (modal (owner, L"xephem", vw_latin (text), buttons, NULL, def, NULL));
}

void
tell (HWND owner, const wchar_t *title, const std::wstring &text, const wchar_t *icon)
{
	(void) modal (owner, title, text, {"Ok"}, NULL, 0, icon);
}

std::string
askText (HWND owner, const char *title, const char *label, const std::string &def)
{
	std::string s = def;

	return (modal (owner, vw_latin (title).c_str(), vw_latin (label), {"Ok", "Cancel"}, &s, 0, NULL) == 0 ? s : "");
}

const char *
appendTo (HWND owner, const std::string &fn, bool exists)
{
	if (!exists || pref_get (PREF_CONFIRM) != PREF_CONFIRMON)
	    return ("w");
	int r = ask (owner, fn + " exists:\nAppend or Overwrite?", {"Append", "Overwrite", "Cancel"});
	return (r == 0 ? "a" : r == 1 ? "w" : NULL);
}

HWND
filesBox (HWND parent, int x, int y, int w, int id, const char *tip)
{
	return (vw_control (parent, L"COMBOBOX", "", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, x, y, w, 240, id, tip));
}

std::string
filesChosen (HWND box, int code, const std::vector<const char *> &sufs, const char *sdir)
{
	if (code == CBN_DROPDOWN) {
	    wchar_t cur[256];
	    GetWindowTextW (box, cur, 256);
	    SendMessageW (box, CB_RESETCONTENT, 0, 0);
	    for (const std::string &f : files (sufs, sdir))
		SendMessageW (box, CB_ADDSTRING, 0, (LPARAM)vw_latin (f).c_str());
	    SendMessageW (box, CB_SELECTSTRING, (WPARAM)-1, (LPARAM)cur);
	} else if (code == CBN_SELENDOK) {
	    LRESULT i = SendMessageW (box, CB_GETCURSEL, 0, 0);
	    if (i >= 0) {
		wchar_t b[260];
		std::string s;
		SendMessageW (box, CB_GETLBTEXT, (WPARAM)i, (LPARAM)b);
		for (const wchar_t *p = b; *p; p++)
		    s += (char)*p;
		return (s);
	    }
	}
	return ("");
}

static LRESULT CALLBACK
returnProc (HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR, DWORD_PTR id)
{
	if (m == WM_GETDLGCODE && l && ((MSG *)l)->wParam == VK_RETURN)	/* not for the default button */
	    return (DefSubclassProc (h, m, w, l) | DLGC_WANTALLKEYS);
	if (m == WM_KEYDOWN && w == VK_RETURN) {
	    PostMessageW (GetParent (h), WM_COMMAND, MAKEWPARAM (id, BN_CLICKED), 0);
	    return (0);
	}
	if (m == WM_CHAR && w == '\r')
	    return (0);
	return (DefSubclassProc (h, m, w, l));
}

void
returnPresses (HWND edit, int id)
{
	SetWindowSubclass (edit, returnProc, 1, (DWORD_PTR)id);
}

/* where the resources say (sr_reg: Plot.x ...) */
void
place (HWND w, const char *res)
{
	std::string x = vr_res ({res, "x"}), y = vr_res ({res, "y"});

	if (!x.empty() && !y.empty())
	    SetWindowPos (w, NULL, atoi (x.c_str()), atoi (y.c_str()), 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
	vw_keepgeo (w, res);
}

void
helpButton (HWND d, int x, int y, int w, int h, const char *tag)
{
	vw_control (d, L"BUTTON", "Help", PB, x, y, w, h, IDHELP, "More info about this window");
	vw_help (d, IDHELP, tag);
}

void
raise (HWND w)
{
	if (IsIconic (w))
	    ShowWindow (w, SW_RESTORE);
	ShowWindow (w, SW_SHOW);
	SetForegroundWindow (w);
}

bool
confirm ()
{
	return (pref_get (PREF_CONFIRM) == PREF_CONFIRMON);
}

namespace {

struct Field { HWND w; std::function<std::string ()> name; };
std::vector<Field *> fields;

void
fieldLook (HWND w)
{
	LONG st = GetWindowLongW (w, GWL_STYLE), n = fieldhub().selecting() ? st | (LONG)WS_BORDER : st & ~(LONG)WS_BORDER;

	if (n != st) {
	    SetWindowLongW (w, GWL_STYLE, n);
	    SetWindowPos (w, NULL, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED);
	    InvalidateRect (w, NULL, TRUE);
	}
}

LRESULT CALLBACK
fieldProc (HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR ref)
{
	Field *f = (Field *)(intptr_t)ref;

	if (fieldhub().selecting()) {
	    if (m == WM_NCHITTEST)
		return (HTCLIENT);
	    if (m == WM_SETCURSOR) {
		SetCursor (LoadCursor (NULL, IDC_HAND));
		return (TRUE);
	    }
	    if (m == WM_LBUTTONDOWN || m == WM_LBUTTONDBLCLK) {
		fieldhub().selected (f->name());
		return (0);
	    }
	}
	if (m == WM_NCDESTROY) {
	    RemoveWindowSubclass (h, fieldProc, id);
	    fields.erase (std::find (fields.begin(), fields.end(), f));
	    delete f;
	}
	return (DefSubclassProc (h, m, w, l));
}

} // namespace

void
field (HWND w, const std::function<std::string ()> &name)
{
	static bool told;

	if (!told) {
	    told = true;
	    fieldhub().modeChanged.push_back ([] () {
		for (Field *f : fields)
		    fieldLook (f->w);
	    });
	}
	fields.push_back (new Field {w, name});
	SetWindowSubclass (w, fieldProc, 63, (DWORD_PTR)fields.back());
	fieldLook (w);
}

} // namespace dlg
