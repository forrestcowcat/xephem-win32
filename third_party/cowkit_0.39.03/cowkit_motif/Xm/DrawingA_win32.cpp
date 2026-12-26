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
/* DrawingA_win32.cpp: see DrawingA_win32.h.  CowKit 0.37.35.04, requested by Forrest Cowcat. */

#include "DrawingA_win32.h"

#include <windowsx.h>

#include <algorithm>
#include <memory>
#include <vector>

#include "../../cowkit_x11/graphics/gfxwin_win32.h"
#include "../Xlib/XCanvas.h"
#include "../Xlib/XPresenter.h"

namespace cowkit::motif::win32 {

namespace gfx = cowkit::graphics;

namespace {

const wchar_t cls[] = L"CowKitXmDrawingArea";
const UINT_PTR kRepaint = 1;

struct Area {
    XCanvas *canvas;
    DrawingAreaCallbacks cb;
    std::unique_ptr<XPresenter> pres;
    std::function<void (XCanvas &)> over;	/* 0.37.35.16 */
    std::unique_ptr<XCanvas> overcv;		/* the canvas with that */
    std::string why;		/* why not the way asked for */
    DWORD last = 0;		/* time of the last present */
    bool plain = false, tracking = false;
    /* 0.37.35.08: the graphics options over the picture; NULL: not for this area */
    std::unique_ptr<gfx::View> view;
    std::unique_ptr<gfx::FloatWindow> floating;
    std::unique_ptr<gfx::WindowGraphics> graphics;
};

/* the part of the area that can be seen in the window around it (an XmScrolledWindow's) */
gfx::Rect
seen (HWND h)
{
	RECT c, p;
	HWND up = GetParent (h);

	GetClientRect (h, &c);
	if (up) {
	    GetClientRect (up, &p);
	    MapWindowPoints (up, h, (POINT *)&p, 2);
	    IntersectRect (&c, &c, &p);
	}
	return (gfx::Rect {(int)c.left, (int)c.top, (int)(c.right - c.left), (int)(c.bottom - c.top)});
}

Area *
area (HWND h)
{
	return ((Area *)GetWindowLongPtrW (h, GWLP_USERDATA));
}

/* the canvas with what the graphics options lay over it; fresh: the canvas was drawn on */
bool
presentArea (HWND h, Area *a, bool fresh)
{
	const XCanvas &c = a->overcv ? *a->overcv : *a->canvas;
	static const int none[4] = {0, 0, 0, 0};

	if (!a->view)
	    return (a->pres->present (c));
	std::vector<gfx::Placed> at (1, gfx::Placed {a->view.get(), seen (h)});
	bool ok;
	std::vector<const gfx::Scene *> scenes (1, a->pres->canDraw() ? c.scene() : NULL);
	gfx::GpuFrame frame;
	if (scenes[0] && a->graphics->prepareDrawn (at, scenes, a->pres->api(), a->pres->canHdr(), true, NULL, c.width(),
					c.height(), c.width(), NULL, fresh ? -1 : 0, frame)) {
	    /* 0.37.35.10: the graphics card draws it */
	    const gfx::DisplayHdr &d = a->graphics->hdr();
	    if (!a->pres->setHdr (d.on, d.sdrWhite, d.peak)) {
		a->graphics->failed();
		return (presentArea (h, a, true));
	    }
	    ok = a->pres->presentDrawn (XPicture {NULL, c.width(), c.height(), NULL, -1}, frame);
	    if (!ok) {			/* the pixels, then, from now on */
		gfx::setGpuCapable (false);
		return (presentArea (h, a, true));
	    }
	} else if (!a->graphics->prepare (at, a->pres->api(), a->pres->canHdr(), c.pixels(), c.width(), c.height(), c.width(),
											NULL, fresh ? -1 : 0)) {
	    a->pres->setHdr (false, 1, 1);
	    ok = a->pres->present (c);
	} else {
	    const gfx::DisplayHdr &d = a->graphics->hdr();
	    if (!a->pres->setHdr (d.on, d.sdrWhite, d.peak)) {	/* not here after all: canHdr says so now */
		a->graphics->failed();
		return (presentArea (h, a, true));
	    }
	    const std::vector<gfx::Rect> &r = a->graphics->changed();
	    static_assert (sizeof (gfx::Rect) == 4*sizeof (int), "x, y, w, h");
	    ok = a->pres->present (XPicture {a->graphics->pixels(), c.width(), c.height(),
				r.empty() ? none : &r[0].x, a->graphics->all() ? -1 : (int)r.size()});
	}
	if (ok)
	    a->graphics->presented (at, fresh);
	else
	    a->graphics->failed();
	if (a->floating)
	    a->floating->refresh();
	return (ok);
}

void
show (HWND h, Area *a, bool fresh = true)
{
	std::string why;

	if (a->canvas->width() <= 0 || a->canvas->height() <= 0)
	    return;
	if (a->over && (fresh || !a->overcv)) {
	    if (!a->overcv)
		a->overcv.reset (new XCanvas);
	    a->overcv->resize (a->canvas->width(), a->canvas->height());
	    a->overcv->copyArea (XPen(), *a->canvas, 0, 0, a->canvas->width(), a->canvas->height(), 0, 0);
	    a->over (*a->overcv);
	}
	if (!a->pres) {
	    a->pres = XPresenter::create (h, a->why, a->plain);
	    if (!a->why.empty())
		XPresenter::setTrouble (a->why);
	    /* the first frame of a new swap chain is lost under Wine when other windows open over this
	     * one meanwhile, and nothing asks for it again: once more, when the program is idle */
	    if (a->pres && a->pres->flips())
		SetTimer (h, kRepaint, 200, NULL);
	    if (a->pres)
		gfx::setGpuCapable (a->pres->canDraw());
	}
	if (a->pres && !presentArea (h, a, fresh) && !a->plain) {
	    a->why = a->pres->info() + " stopped working";
	    XPresenter::setTrouble (a->why);
	    a->plain = true;
	    a->pres.reset();
	    a->pres = XPresenter::create (h, why, true);
	    if (a->pres)
		presentArea (h, a, true);
	}
	a->last = GetTickCount();
}

unsigned
state (WPARAM w)
{
	return ((w & MK_SHIFT ? 1u : 0) | (w & MK_CONTROL ? 4u : 0) | (w & MK_LBUTTON ? 0x100u : 0) |
		(w & MK_MBUTTON ? 0x200u : 0) | (w & MK_RBUTTON ? 0x400u : 0));
}

void
input (HWND h, Area *a, DrawingInput::Type t, int button, int x, int y, unsigned st, int key = 0)
{
	POINT p = {x, y};

	if (!a->cb.input)
	    return;
	ClientToScreen (h, &p);
	/* a copy: the callback may destroy the window */
	std::function<void (const DrawingInput &)> f = a->cb.input;
	f (DrawingInput {t, button, x, y, st, key, p.x, p.y});
}

LRESULT CALLBACK
proc (HWND h, UINT m, WPARAM w, LPARAM l)
{
	Area *a = area (h);

	if (m == WM_NCCREATE) {
	    a = (Area *)((CREATESTRUCTW *)l)->lpCreateParams;
	    SetWindowLongPtrW (h, GWLP_USERDATA, (LONG_PTR)a);
	}
	if (!a)
	    return (DefWindowProcW (h, m, w, l));

	if (a->view) {		/* 0.37.35.08 */
	    if (m == gfx::tickMessage()) {
		gfx::tickTaken (h);
		if (!IsWindowVisible (h) || IsIconic (GetAncestor (h, GA_ROOT))) {
		    a->graphics.reset (new gfx::WindowGraphics (h));	/* no ticks until it is shown again */
		    if (a->floating)
			a->floating->hide();
		}
		else if (a->pres)
		    show (h, a, false);
		return (0);
	    }
	    if (m == WM_MOVE && a->view->visible() && a->pres && IsWindowVisible (h)) {
		show (h, a, false);	/* scrolled: the corners stay where they are seen */
		return (0);
	    }
	    if (m >= WM_MOUSEFIRST && m <= WM_MBUTTONDBLCLK && a->view->visible()) {
		gfx::Rect r = seen (h);
		int x = GET_X_LPARAM (l) - r.x, y = GET_Y_LPARAM (l) - r.y;
		bool mine = false;
		if (m == WM_MOUSEMOVE)
		    mine = a->view->motion (x, y);
		else if (m == WM_LBUTTONDOWN || m == WM_LBUTTONDBLCLK)
		    mine = a->view->press (1, x, y);
		else if (m == WM_MBUTTONDOWN || m == WM_MBUTTONDBLCLK)
		    mine = a->view->press (2, x, y);
		else if (m == WM_RBUTTONDOWN || m == WM_RBUTTONDBLCLK)
		    mine = a->view->press (3, x, y);
		else
		    mine = a->view->release (m == WM_LBUTTONUP ? 1 : m == WM_MBUTTONUP ? 2 : 3, x, y);
		if (!IsWindow (h))
		    return (0);
		if (mine)
		    return (0);
	    }
	    if (m == WM_MOUSELEAVE)
		a->view->leave();
	    if (m == WM_SETCURSOR && a->view->hovering() && LOWORD (l) == HTCLIENT) {
		SetCursor (LoadCursorW (NULL, (LPCWSTR)IDC_HAND));
		return (TRUE);
	    }
	}

	switch (m) {
	case WM_SIZE:
	    {
		int nw = LOWORD (l), nh = HIWORD (l);
		if (nw <= 0 || nh <= 0 || (nw == a->canvas->width() && nh == a->canvas->height()))
		    return (0);
		a->canvas->resize (nw, nh);
		if (a->cb.resize)
		    a->cb.resize (nw, nh);
		InvalidateRect (h, NULL, FALSE);
	    }
	    return (0);
	case WM_ERASEBKGND:
	    return (1);
	case WM_PAINT:
	    {
		PAINTSTRUCT ps;
		BeginPaint (h, &ps);
		/* the screen keeps a flip-model swap chain's last frame.  Under Wine showing one asks
		 * for another paint, without end: again at most every 100 ms */
		if (a->pres && a->pres->flips() && GetTickCount() - a->last < 100)
		    SetTimer (h, kRepaint, 100, NULL);
		else
		    show (h, a);
		EndPaint (h, &ps);
	    }
	    return (0);
	case WM_TIMER:
	    if (w == kRepaint) {
		KillTimer (h, kRepaint);
		show (h, a);
		ValidateRect (h, NULL);
	    }
	    return (0);
	case WM_LBUTTONDOWN: case WM_MBUTTONDOWN: case WM_RBUTTONDOWN:
	case WM_LBUTTONDBLCLK: case WM_MBUTTONDBLCLK: case WM_RBUTTONDBLCLK:
	    {
		int b = m == WM_LBUTTONDOWN || m == WM_LBUTTONDBLCLK ? 1 :
			m == WM_MBUTTONDOWN || m == WM_MBUTTONDBLCLK ? 2 : 3;
		SetFocus (h);
		SetCapture (h);
		input (h, a, DrawingInput::ButtonPress, b, GET_X_LPARAM (l), GET_Y_LPARAM (l), state (w));
	    }
	    return (0);
	case WM_LBUTTONUP: case WM_MBUTTONUP: case WM_RBUTTONUP:
	    if (!(w & (MK_LBUTTON | MK_MBUTTON | MK_RBUTTON)) && GetCapture() == h)
		ReleaseCapture();
	    input (h, a, DrawingInput::ButtonRelease, m == WM_LBUTTONUP ? 1 : m == WM_MBUTTONUP ? 2 : 3,
				GET_X_LPARAM (l), GET_Y_LPARAM (l), state (w));
	    return (0);
	case WM_MOUSEMOVE:
	    if (!a->tracking) {
		TRACKMOUSEEVENT t = {sizeof(t), TME_LEAVE, h, 0};
		a->tracking = TrackMouseEvent (&t) != 0;
	    }
	    input (h, a, DrawingInput::Motion, 0, GET_X_LPARAM (l), GET_Y_LPARAM (l), state (w));
	    return (0);
	case WM_MOUSELEAVE:
	    a->tracking = false;
	    input (h, a, DrawingInput::Leave, 0, 0, 0, 0);
	    return (0);
	case WM_MOUSEWHEEL:
	    {
		POINT p = {GET_X_LPARAM (l), GET_Y_LPARAM (l)};
		ScreenToClient (h, &p);
		input (h, a, DrawingInput::ButtonPress, GET_WHEEL_DELTA_WPARAM (w) > 0 ? 4 : 5, p.x, p.y,
							state (GET_KEYSTATE_WPARAM (w)));
	    }
	    return (0);
	case WM_GETDLGCODE:
	    return (DLGC_WANTARROWS);
	case WM_KEYDOWN:
	    {
		POINT p;
		GetCursorPos (&p);
		ScreenToClient (h, &p);
		input (h, a, DrawingInput::KeyPress, 0, p.x, p.y, (GetKeyState (VK_SHIFT) < 0 ? 1u : 0) |
					(GetKeyState (VK_CONTROL) < 0 ? 4u : 0), (int)w);
	    }
	    return (0);
	case WM_DESTROY:
	    a->floating.reset();
	    a->graphics.reset();
	    a->view.reset();
	    a->pres.reset();	/* before the window, and Qt's child window with it */
	    return (0);
	case WM_NCDESTROY:
	    SetWindowLongPtrW (h, GWLP_USERDATA, 0);
	    delete a;
	    return (0);
	}
	return (DefWindowProcW (h, m, w, l));
}

} // namespace

HWND
createDrawingArea (HWND parent, int id, XCanvas *canvas, const DrawingAreaCallbacks &cb)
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
	Area *a = new Area;
	a->canvas = canvas;
	a->cb = cb;
	HWND h = CreateWindowExW (0, cls, L"", WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN | WS_CLIPSIBLINGS, 0, 0, 0, 0,
						parent, (HMENU)(INT_PTR)id, inst, a);
	return (h);
}

void
drawingAreaShow (HWND h)
{
	Area *a = area (h);

	if (a && IsWindowVisible (h)) {
	    show (h, a);
	    ValidateRect (h, NULL);
	}
}

void
drawingAreaOver (HWND h, const std::function<void (XCanvas &)> &draw)
{
	Area *a = area (h);

	if (!a || (!draw && !a->over))
	    return;
	a->over = draw;
	if (!draw)
	    a->overcv.reset();
	drawingAreaShow (h);
}

void
drawingAreaGraphics (HWND h, bool on, bool center)
{
	Area *a = area (h);

	if (!a || on == (a->view != NULL))
	    return;
	if (!on) {
	    a->floating.reset();
	    a->graphics.reset();
	    a->view.reset();
	} else {
	    a->graphics.reset (new gfx::WindowGraphics (h));
	    a->view.reset (new gfx::View);
	    a->view->setPlace (center ? gfx::View::TopCenter : gfx::View::TopRight);
	    a->view->onFrame = [h] { PostMessageW (h, gfx::tickMessage(), 0, 0); };
	    gfx::connectView (*a->view, h, a->floating, [h] { return (seen (h)); }, 1.0);
	}
}

HCURSOR
handCursor (void)
{
	static const char *const art[16] = {
	    "                ",
	    "                ",
	    "                ",
	    "    ## ## ##    ",
	    "   #..#..#..##  ",
	    "   #..#..#..#.# ",
	    "    #........#.#",
	    "   ##..........#",
	    "  #.#..........#",
	    "  #............#",
	    "  #...........# ",
	    "   #..........# ",
	    "    #........#  ",
	    "     #.......#  ",
	    "     #.......#  ",
	    "     #########  "};
	static HCURSOR c = NULL;

	if (!c) {
	    int w = GetSystemMetrics (SM_CXCURSOR), h = GetSystemMetrics (SM_CYCURSOR);
	    int k = std::max (1, std::min (w, h)/32), row = (w + 15)/16*2;	/* a pixel of it: k x k */
	    std::vector<BYTE> both ((size_t)(row*h), 0xff), either ((size_t)(row*h), 0);

	    for (int y = 0; y < 16*k && y < h; y++)
		for (int x = 0; x < 16*k && x < w; x++) {
		    char p = art[y/k][x/k];
		    size_t i = (size_t)(y*row + x/8);
		    BYTE bit = (BYTE)(0x80 >> (x & 7));
		    if (p != ' ')
			both[i] = (BYTE)(both[i] & ~bit);
		    if (p == '.')
			either[i] = (BYTE)(either[i] | bit);
		}
	    c = CreateCursor ((HINSTANCE)GetModuleHandleW (NULL), 8*k, 9*k, w, h, both.data(), either.data());
	    if (!c)
		c = LoadCursorW (NULL, (LPCWSTR)IDC_HAND);
	}
	return (c);
}

std::string
drawingAreaInfo (HWND h)
{
	Area *a = area (h);

	if (!a || !a->pres)
	    return ("not shown yet");
	return (a->pres->info() + (a->why.empty() ? "" : " (" + a->why + ")"));
}

} // namespace cowkit::motif::win32
