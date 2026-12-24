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
/* viewwin_w.cpp: see viewwin_w.h.  52, requested by Forrest Cowcat. */

#include "w32.h"	/* first: see there */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host.h"
#include "look_w.h"
#include "mainmodel.h"
#include <cowkit_motif/Xm/ScrolledW_win32.h>
#include <algorithm>
#include "viewwin_w.h"
#include "movwin_w.h"

using namespace cowkit::motif;

static const wchar_t vcls[] = L"XEphemView";
static const wchar_t dcls[] = L"XEphemViewDialog";	/* not XEphemDialog: that is mainview_w's */

static std::vector<ViewWin *> &
views (void)
{
	static std::vector<ViewWin *> v;

	return (v);
}

std::wstring
vw_latin (const std::string &s)
{
	std::wstring w;

	for (char c : s)
	    w += (wchar_t)(unsigned char)c;
	return (w);
}

HFONT
vw_font (void)
{
	return (look_font());
}

static LRESULT CALLBACK
geoProc (HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR ref)
{
	std::string *res = (std::string *)(intptr_t)ref;

	if (m == WM_EXITSIZEMOVE && !IsIconic (h) && !IsZoomed (h)) {
	    RECT r, c;
	    GetWindowRect (h, &r);
	    GetClientRect (h, &c);
	    const struct { const char *n; long v; } g[] = {{"x", r.left}, {"y", r.top}, {"width", c.right}, {"height", c.bottom}};
	    for (const auto &e : g) {
		std::vector<std::string> path;
		if (!res->empty())
		    path.push_back (*res);
		path.push_back (e.n);
		vr_setres (path, std::to_string (e.v));
	    }
	}
	if (m == WM_NCDESTROY) {
	    RemoveWindowSubclass (h, geoProc, id);
	    delete res;
	}
	return (DefSubclassProc (h, m, w, l));
}

void
vw_keepgeo (HWND w, const std::string &res)
{
	SetWindowSubclass (w, geoProc, 66, (DWORD_PTR)new std::string (res));
}

void
vw_tooltip (HWND control, const char *text)
{
	std::wstring t = vw_latin (text);
	HWND tt = CreateWindowExW (WS_EX_TOPMOST, TOOLTIPS_CLASSW, NULL, WS_POPUP | TTS_ALWAYSTIP, 0, 0, 0, 0,
				    control, NULL, w32_inst, NULL);
	TOOLINFOW ti;

	ZeroMemory (&ti, sizeof(ti));
	ti.cbSize = TTTOOLINFOW_V1_SIZE;
	ti.uFlags = TTF_IDISHWND | TTF_SUBCLASS;
	ti.hwnd = control;
	ti.uId = (UINT_PTR)control;
	ti.lpszText = &t[0];
	SendMessageW (tt, TTM_ADDTOOLW, 0, (LPARAM)&ti);
}

HWND
vw_control (HWND parent, const wchar_t *cls, const char *text, DWORD style, int x, int y, int w, int h, int id,
    const char *tip)
{
	if (tip && !lstrcmpiW (cls, L"STATIC"))
	    style |= SS_NOTIFY;
	HWND c = CreateWindowExW (0, cls, vw_latin (text).c_str(), WS_CHILD | WS_VISIBLE | style, x, y, w, h, parent,
							(HMENU)(INT_PTR)id, w32_inst, NULL);
	SendMessageW (c, WM_SETFONT, (WPARAM)vw_font(), FALSE);
	if (tip)
	    vw_tooltip (c, tip);
	return (c);
}

void
vw_settext (HWND control, const std::string &s)
{
	std::wstring t = vw_latin (s);
	wchar_t old[256];

	GetWindowTextW (control, old, 256);
	if (t != old)
	    SetWindowTextW (control, t.c_str());
}

void
vw_fit (HWND dialog, int cw, int ch)
{
	RECT r = {0, 0, cw, ch};

	AdjustWindowRectEx (&r, (DWORD)GetWindowLongW (dialog, GWL_STYLE), FALSE, WS_EX_TOOLWINDOW);
	int w = r.right - r.left, h = r.bottom - r.top;
	SetWindowPos (dialog, NULL, 0, 0, w, h, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
	if (!IsWindowVisible (dialog) && !(GetWindowLongW (dialog, GWL_STYLE) & WS_CHILD)) {	/* 63: wholly on its screen */
	    MONITORINFO mi;
	    ZeroMemory (&mi, sizeof(mi));
	    mi.cbSize = sizeof(mi);
	    GetWindowRect (dialog, &r);
	    GetMonitorInfoW (MonitorFromWindow (GetWindow (dialog, GW_OWNER), MONITOR_DEFAULTTONEAREST), &mi);
	    const RECT &a = mi.rcWork;
	    SetWindowPos (dialog, NULL, std::max ((int)a.left, std::min ((int)r.left, (int)a.right - w)),
		std::max ((int)a.top, std::min ((int)r.top, (int)a.bottom - h)), 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
	}
}

static LRESULT CALLBACK
dialog_proc (HWND h, UINT m, WPARAM w, LPARAM l)
{
	VWProc *fn = (VWProc *)GetWindowLongPtrW (h, GWLP_USERDATA);
	bool done = false;
	LRESULT r = 0;

	if (m == WM_NCCREATE) {
	    fn = (VWProc *)((CREATESTRUCTW *)l)->lpCreateParams;
	    SetWindowLongPtrW (h, GWLP_USERDATA, (LONG_PTR)fn);
	}
	if (m == WM_NCDESTROY) {
	    SetWindowLongPtrW (h, GWLP_USERDATA, 0);
	    delete fn;
	    return (0);
	}
	if (fn)
	    r = (*fn) (h, m, w, l, done);
	if (done)
	    return (r);
	if (m == WM_CLOSE) {
	    ShowWindow (h, SW_HIDE);
	    return (0);
	}
	return (DefWindowProcW (h, m, w, l));
}

static void
register_class (const wchar_t *name, WNDPROC proc)
{
	WNDCLASSEXW wc = {};

	if (GetClassInfoExW (w32_inst, name, &wc))
	    return;
	wc = {};
	wc.cbSize = sizeof(wc);
	wc.lpfnWndProc = proc;
	wc.hInstance = w32_inst;
	wc.hCursor = LoadCursor (NULL, IDC_ARROW);
	wc.hIcon = LoadIcon (w32_inst, MAKEINTRESOURCE (1));	/* 72: xephem.rc */
	wc.hbrBackground = GetSysColorBrush (COLOR_BTNFACE);
	wc.lpszClassName = name;
	RegisterClassExW (&wc);
}

HWND
vw_window (HWND owner, const char *title, DWORD style, int cw, int ch, const VWProc &fn)
{
	RECT r = {0, 0, cw, ch};

	register_class (dcls, dialog_proc);
	AdjustWindowRectEx (&r, style, FALSE, WS_EX_TOOLWINDOW);
	int x = 0, y = 0;
	if (owner && !(style & WS_CHILD)) {	/* 63: Windows puts a popup in the corner of the screen */
	    RECT o;
	    GetWindowRect (owner, &o);
	    x = owner == w32_main ? o.right + 8 : o.left + 40;
	    y = owner == w32_main ? o.top : o.top + 60;
	}
	return (CreateWindowExW (WS_EX_TOOLWINDOW, dcls, vw_latin (title).c_str(), style, x, y, r.right - r.left, r.bottom - r.top,
	    owner, NULL, w32_inst, new VWProc (fn)));
}

ViewWin::ViewWin (const char *r, const char *up) : res(r), upres(up)
{
	views().push_back (this);
}

ViewWin::~ViewWin () {}

void
ViewWin::newdb (int)
{
	if (isUp())
	    update (&mainmodel().now, 1);
}

bool
ViewWin::isUp () const
{
	return (hwnd && IsWindowVisible (hwnd));
}

void
ViewWin::open ()
{
	if (!hwnd)
	    create();
	if (!hwnd)
	    return;		/* it has said why */
	if (IsIconic (hwnd))
	    ShowWindow (hwnd, SW_RESTORE);
	bool was = isUp();
	ShowWindow (hwnd, SW_SHOW);
	SetForegroundWindow (hwnd);
	if (!was) {
	    DrawMenuBar (hwnd);			/* 63: its end was white */
	    update (&mainmodel().now, 1);
	}

	/* register we are now up */
	if (upres)
	    xehost().setRes (upres, "1");
}

void
ViewWin::close ()
{
	if (!isUp())
	    return;
	popdown();
	ShowWindow (hwnd, SW_HIDE);
	if (upres)
	    xehost().setRes (upres, "0");
}

void
ViewWin::atLeast (int cw, int ch)
{
	RECT c, r;

	GetClientRect (hwnd, &c);
	GetWindowRect (hwnd, &r);
	if (c.right < cw || c.bottom < ch)
	    SetWindowPos (hwnd, NULL, 0, 0, r.right - r.left + std::max (0, cw - (int)c.right),
		r.bottom - r.top + std::max (0, ch - (int)c.bottom), SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
}

void
ViewWin::allUpdate (Now *np, int how_much)
{
	for (ViewWin *v : views())
	    v->update (np, how_much);
}

void
ViewWin::allNewdb (int appended)
{
	for (ViewWin *v : views())
	    v->newdb (appended);
}

void
ViewWin::allNewres ()
{
	vr_newobjcolors();
	for (ViewWin *v : views())
	    v->newres();
}

void
ViewWin::allNewfavs ()
{
	for (ViewWin *v : views())
	    v->newfavs();
}

void
ViewWin::allRestyle ()
{
	for (ViewWin *v : views())
	    v->restyle();
}

void
ViewWin::restyle ()
{
	if (!hwnd)
	    return;
	RECT c;
	GetClientRect (hwnd, &c);
	layout (c.right, c.bottom);		/* the scales' numbers may be wider */
	if (isUp())
	    update (&mainmodel().now, 1);
}

void
ViewWin::openAtStart ()
{
	for (ViewWin *v : views()) {
	    const char *s = v->upres ? xehost().getRes (v->upres, "0") : "0";
	    if (atoi (s))
		v->open();
	}
}

const ViewItem *
ViewWin::item (int id) const
{
	for (const ViewMenu &m : menus)
	    for (const ViewItem &it : m.items)
		if (it.label && it.id == id)
		    return (&it);
	return (NULL);
}

void
ViewWin::checks ()
{
	for (const ViewMenu &m : menus)
	    for (const ViewItem &it : m.items)
		if (it.label && it.flag)
		    CheckMenuItem (bar, (UINT)it.id, MF_BYCOMMAND | (*it.flag ? MF_CHECKED : MF_UNCHECKED));
}

void
ViewWin::enable (int id, bool on)
{
	EnableMenuItem (bar, (UINT)id, MF_BYCOMMAND | (on ? MF_ENABLED : MF_GRAYED));
}

void
ViewWin::makeWindow (const char *title, const std::vector<ViewMenu> &m, int defw, int defh)
{
	const DWORD style = WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN;

	menus = m;
	bar = CreateMenu();
	for (const ViewMenu &vm : menus) {
	    HMENU pd = CreatePopupMenu();
	    for (const ViewItem &it : vm.items) {
		if (!it.label) {
		    AppendMenuW (pd, MF_SEPARATOR, 0, NULL);
		    continue;
		}
		AppendMenuW (pd, MF_STRING, (UINT_PTR)it.id, vw_latin (it.label).c_str());
		if (it.radio) {
		    MENUITEMINFOW mi;
		    ZeroMemory (&mi, sizeof(mi));
		    mi.cbSize = sizeof(mi);
		    mi.fMask = MIIM_FTYPE;
		    mi.fType = MFT_STRING | MFT_RADIOCHECK;
		    SetMenuItemInfoW (pd, (UINT)it.id, FALSE, &mi);
		}
	    }
	    AppendMenuW (bar, MF_POPUP, (UINT_PTR)pd, vw_latin (vm.label).c_str());
	}

	/* the resources give the size inside, as for the Motif shell */
	RECT r = {0, 0, vr_int ({res, "width"}, defw), vr_int ({res, "height"}, defh)};
	AdjustWindowRectEx (&r, style, TRUE, 0);
	std::string x = vr_res ({res, "x"}), y = vr_res ({res, "y"});
	register_class (vcls, proc);
	CreateWindowExW (0, vcls, vw_latin (title).c_str(), style, x.empty() ? CW_USEDEFAULT : atoi (x.c_str()),
	    x.empty() || y.empty() ? CW_USEDEFAULT : atoi (y.c_str()), r.right - r.left, r.bottom - r.top, NULL,
	    bar, w32_inst, this);
	vw_keepgeo (hwnd, res);
	stamp_w = CreateWindowExW (0, L"STATIC", L"", WS_CHILD | WS_VISIBLE | SS_CENTER | SS_NOPREFIX |
	    SS_CENTERIMAGE, 0, 0, 0, 0, hwnd, NULL, w32_inst, NULL);
	SendMessageW (stamp_w, WM_SETFONT, (WPARAM)vw_font(), FALSE);
	checks();
}

void
ViewWin::makeBody (const win32::ScaleArgs *l, const win32::ScaleArgs *r, XCanvas *cv,
    const win32::DrawingAreaCallbacks &cb, const win32::ScaleArgs *b)
{
	RECT c;

	if (l) {
	    left = win32::createScale (hwnd, 1, *l);
	    SendMessageW (left, WM_SETFONT, (WPARAM)vw_font(), FALSE);
	}
	area = win32::createDrawingArea (hwnd, 2, cv, cb);
	canvas = cv;
	if (mapname)
	    annot_area (area, mapname);
	win32::drawingAreaGraphics (area, true, centerDisplay());	/* 58 */
	if (r) {
	    right = win32::createScale (hwnd, 3, *r);
	    SendMessageW (right, WM_SETFONT, (WPARAM)vw_font(), FALSE);
	}
	if (b) {
	    bottom = win32::createScale (hwnd, 4, *b);
	    SendMessageW (bottom, WM_SETFONT, (WPARAM)vw_font(), FALSE);
	}
	GetClientRect (hwnd, &c);
	layout (c.right, c.bottom);
}

void
ViewWin::makeCorner (const char *label, int id, const char *t)
{
	RECT c;

	corner = vw_control (hwnd, L"BUTTON", label, BS_PUSHBUTTON | WS_TABSTOP, 0, 0, 0, 0, id, t);
	GetClientRect (hwnd, &c);
	layout (c.right, c.bottom);
}

void
ViewWin::fitArea (int w, int h)
{
	RECT a, r;

	GetWindowRect (area, &a);
	GetWindowRect (hwnd, &r);
	int dw = w - (a.right - a.left), dh = h - (a.bottom - a.top);
	if (dw || dh)
	    SetWindowPos (hwnd, NULL, 0, 0, r.right - r.left + dw, r.bottom - r.top + dh,
							SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
}

void
ViewWin::makeScrolledBody (XCanvas *cv, const win32::DrawingAreaCallbacks &cb, int w, int h, HWND side, int sw)
{
	RECT c;

	right = side;
	sidew = sw;
	scrolled = win32::createScrolledWindow (hwnd, 1);
	area = win32::createDrawingArea (scrolled, 2, cv, cb);
	canvas = cv;
	if (mapname)
	    annot_area (area, mapname);
	win32::drawingAreaGraphics (area, true, centerDisplay());	/* 58 */
	GetClientRect (hwnd, &c);
	layout (c.right, c.bottom);
	win32::scrolledWindowSetWork (scrolled, area, w, h);
}

void
ViewWin::layout (int w, int h)
{
	const int SH = 20;			/* the stamp's height */
	int l = left ? win32::scaleThickness (left) + 1 : 0;
	int r = !right ? 0 : sidew ? sidew + 1 : win32::scaleThickness (right) + 1;
	int m = h - SH, cw = corner ? 46 : 0;

	MoveWindow (stamp_w, 0, m, w - cw, SH, TRUE);
	if (corner)
	    MoveWindow (corner, w - cw, m, cw, SH, TRUE);
	if (bottom) {
	    int t = win32::scaleThickness (bottom);
	    m -= t + 1;
	    MoveWindow (bottom, 0, m + 1, w, t, TRUE);
	}
	if (left)
	    MoveWindow (left, 0, 0, l - 1, m, TRUE);
	if (right)
	    MoveWindow (right, w - r + 1, 0, r - 1, m, TRUE);
	if (HWND a = scrolled ? scrolled : area)
	    MoveWindow (a, l, 0, w - l - r, m, TRUE);
}

void
ViewWin::stamp (const std::string &s)
{
	stamp_ = s;
	SetWindowTextW (stamp_w, vw_latin (s).c_str());
}

void
ViewWin::tip (const char *s)
{
	SetWindowTextW (stamp_w, vw_latin (s ? std::string (s) : stamp_).c_str());
}

/* a menu of plain lines under the pointer (the Motif popups hold labels) */
void
ViewWin::popup (HWND from, int x, int y, const std::vector<std::string> &lines)
{
	std::vector<ViewPopLine> l;

	for (const std::string &s : lines)
	    l.push_back (ViewPopLine {s, 0, -1});
	(void) popup (from, x, y, l);
}

/* 57: lines that are only to be read get ids too, so that their tips are found */
static const int POP_READ = 0x7000;

HMENU
ViewWin::popmenu (const std::vector<ViewPopLine> &lines)
{
	HMENU pm = CreatePopupMenu();

	for (const ViewPopLine &l : lines) {
	    std::string s;
	    if (l.text.empty()) {
		AppendMenuW (pm, MF_SEPARATOR, 0, NULL);
		continue;
	    }
	    for (char c : l.text)
		s += c == '&' ? std::string ("&&") : std::string (1, c);
	    if (!l.sub.empty()) {
		AppendMenuW (pm, MF_POPUP | MF_STRING, (UINT_PTR)popmenu (l.sub), vw_latin (s).c_str());
		continue;
	    }
	    int id = l.id ? l.id : POP_READ + (int)popids.size();
	    popids.push_back (id);
	    poptips.push_back (l.tip);
	    AppendMenuW (pm, (UINT)(MF_STRING | (l.checked > 0 ? MF_CHECKED : 0)), (UINT_PTR)id, vw_latin (s).c_str());
	}
	return (pm);
}

int
ViewWin::popup (HWND from, int x, int y, const std::vector<ViewPopLine> &lines)
{
	POINT p = {x, y};

	popids.clear();
	poptips.clear();
	HMENU pm = popmenu (lines);
	ReleaseCapture();
	ClientToScreen (from, &p);
	int id = TrackPopupMenu (pm, TPM_LEFTALIGN | TPM_TOPALIGN | TPM_RETURNCMD | TPM_LEFTBUTTON |
							TPM_RIGHTBUTTON, p.x, p.y, 0, hwnd, NULL);
	DestroyMenu (pm);		/* and those in it */
	popids.clear();
	poptips.clear();
	return (id >= POP_READ ? 0 : id);
}

LRESULT
ViewWin::message (UINT, WPARAM, LPARAM, bool &)
{
	return (0);
}

/* *_movie_cb: ml_add */
void
ViewWin::toMovie ()
{
	if (canvas)
	    movie_add (*canvas, moviestamp ? stamp_ : std::string());
}

bool
ViewWin::accel (MSG *msg)
{
	if (msg->message != WM_KEYDOWN || msg->wParam != 'M' || GetKeyState (VK_CONTROL) >= 0 || GetKeyState (VK_MENU) < 0)
	    return (false);
	HWND top = GetAncestor (msg->hwnd, GA_ROOT);
	for (ViewWin *v : views())
	    if (v->hwnd == top && v->item (VW_MOVIE)) {
		v->toMovie();
		return (true);
	    }
	return (false);
}

LRESULT CALLBACK
ViewWin::proc (HWND h, UINT m, WPARAM w, LPARAM l)
{
	ViewWin *v = (ViewWin *)GetWindowLongPtrW (h, GWLP_USERDATA);
	bool done = false;
	LRESULT r;

	if (m == WM_NCCREATE) {
	    v = (ViewWin *)((CREATESTRUCTW *)l)->lpCreateParams;
	    SetWindowLongPtrW (h, GWLP_USERDATA, (LONG_PTR)v);
	    v->hwnd = h;
	}
	if (!v)
	    return (DefWindowProcW (h, m, w, l));
	r = v->message (m, w, l, done);
	if (done)
	    return (r);

	switch (m) {
	case WM_SIZE:
	    if (w != SIZE_MINIMIZED && v->stamp_w)
		v->layout (LOWORD (l), HIWORD (l));
	    return (0);
	case WM_EXITMENULOOP:
	    /* Wine with Direct3D: the menu stayed on the picture until it was drawn again */
	    if (v->area)
		InvalidateRect (v->area, NULL, FALSE);
	    return (0);
	case WM_MENUSELECT:
	    {
		const ViewItem *it = (HIWORD (w) & MF_POPUP) ? NULL : v->item (LOWORD (w));
		bool closed = HIWORD (w) == 0xffff && l == 0;
		const char *t = it && it->tip ? it->tip : "";
		if (!v->popids.empty()) {		/* 57: a popup's; its ids are its own */
		    t = "";
		    for (size_t i = 0; i < v->popids.size(); i++)
			if (!(HIWORD (w) & MF_POPUP) && v->popids[i] == LOWORD (w) && v->poptips[i])
			    t = v->poptips[i];
		}
		v->tip (closed ? NULL : t);
	    }
	    return (0);
	case WM_COMMAND:
	    if (l && (HWND)l == v->corner) {
		if (HIWORD (w) == BN_CLICKED)
		    v->command (LOWORD (w));
		return (0);
	    }
	    if (l == 0 || HIWORD (w) == 0) {
		const ViewItem *it = v->item (LOWORD (w));
		if (!it)
		    break;
		if (it->round) {
		    std::string s;
		    for (const char *p = it->label; *p; p++)
			if (*p != '&')
			    s += *p;
		    char buf[256];
		    snprintf (buf, sizeof(buf), "%s: not in the Windows interface yet (planned for release %d).",
							s.c_str(), it->round);
		    v->tip (buf);
		    xehost().message (0, buf);
		    return (0);
		}
		if (it->flag) {
		    if (it->radio) {
			for (const ViewMenu &vm : v->menus)
			    for (const ViewItem &o : vm.items)
				if (o.label && o.flag && o.radio == it->radio)
				    *o.flag = &o == it;
		    } else
			*it->flag = !*it->flag;
		    v->checks();
		}
		if (it->id == VW_ANNOT)
		    annot_open();
		else if (it->id == VW_MOVIE)
		    v->toMovie();
		else
		    v->command (it->id);
		return (0);
	    }
	    break;
	case WM_CLOSE:
	    v->close();
	    return (0);
	}
	return (DefWindowProcW (h, m, w, l));
}
