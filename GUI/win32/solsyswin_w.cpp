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
/* solsyswin_w.cpp: the Solar System view's windows of the Windows interface (solsysmenu.cpp's widgets
 * and callbacks); the drawing is solsysscene_w.cpp's.  54, requested by Forrest Cowcat.
 */

#include "w32.h"	/* first: see there */

#include <math.h>
#include <string.h>

#include <algorithm>

#include "datawins_w.h"
#include "host.h"
#include "mainmodel.h"
#include "preferences.h"
#include "printwin_w.h"
#include "solsysscene_w.h"
#include "xedata.h"
#include "viewwin_w.h"
#include "movwin_w.h"

using namespace cowkit::motif;

namespace {

enum { SS_PRINT = 100, SS_FAVS, SS_ANNOT, SS_TRAILS, SS_ANIM, SS_MLOOP, SS_LIVEDRAG, SS_STEREO, SS_CLOSE, SS_VIEW, SS_HELP = 120 };
const double MOVIE_STEPSZ = 120.0;	/* movie step size, hours */

class SolSysWin : public ViewWin
{
    public:
	SolSysWin () : ViewWin("SolarSystem", "SolSysViewUp") {}

	void update (Now *np, int how_much) override;
	void newres (void) override;

    protected:
	void create (void) override;
	void command (int id) override;
	void popdown (void) override;

    private:
	std::unique_ptr<SolSysScene> s;
	HWND st = NULL, starea = NULL, parallax = NULL;		/* the stereo pair's window */
	bool undrawn = false;			/* turned by hand, but not drawn yet */

	void draw (void);			/* ss_all */
	void input (int which, const win32::DrawingInput &e);
	void changed (int *what, int v, bool last);
	void showStereo (void);
	void trackSize (void);
};

void
SolSysWin::create ()
{
	s = std::make_unique<SolSysScene>();
	std::vector<ViewMenu> m = {
	    {"&Control", {
		{"&Print...", "Print this view", SS_PRINT, NULL, 0, 0},
		{"&Favorites...", "Bring up the Favorites window", SS_FAVS, NULL, 0, 0},
		{"&User annotation...", "Open window to create and manage your own annotation", VW_ANNOT, NULL, 0, 0},
		{"Create &Trails...", "Set up to display object locations over time", SS_TRAILS, NULL, 0, 0},
		{"&Animation demo", "Start/Stop a fun time-lapse animation", SS_ANIM, NULL, 0, 0},
		{"Add to &movie...\tCtrl+M", "Add this scene to the movie loop", VW_MOVIE, NULL, 0, 0},
		{NULL, NULL, 0, NULL, 0, 0},
		{"&Live Dragging", "Update scene while dragging scales, not just when release", SS_LIVEDRAG, &s->dragtoo, 0, 0},
		{"&Stereo pair", "Open another window showing view for 2nd eye", SS_STEREO, &s->stereo, 0, 0},
		{NULL, NULL, 0, NULL, 0, 0},
		{"&Close", "Close this and all supporting dialogs", SS_CLOSE, NULL, 0, 0}}},
	    {"&View", {
		{"&Trails", "Display trails, if currently defined", SS_VIEW, &s->trails, 0, 0},
		{"&Ecliptic", "Display sun-centered circles to mark the ecliptic plane", SS_VIEW + 1, &s->ecliptic, 0, 0},
		{"&Labels", "Label Favorites with their names ", SS_VIEW + 2, &s->nametags, 0, 0},
		{"Le&gs", "Connect objects to the ecliptic to depict height", SS_VIEW + 3, &s->legs, 0, 0},
		{"&DB too", "Display all loaded solar system objects, not just favorites", SS_VIEW + 4, &s->dbtoo, 0, 0}}},
	    {"&Help", {
		{"&Intro...", NULL, SS_HELP, NULL, 0, 0},
		{"on &Scales...", NULL, SS_HELP + 1, NULL, 0, 0},
		{"on &Mouse...", NULL, SS_HELP + 2, NULL, 0, 0},
		{"on &Control...", NULL, SS_HELP + 3, NULL, 0, 0},
		{"on &View...", NULL, SS_HELP + 4, NULL, 0, 0}}},
	};
	makeWindow ("xephem Solar System view", m, 400, 400);
	vw_help (hwnd, SS_HELP, "Solsys");
	vw_help (hwnd, SS_HELP + 1, "Solsys_scales");
	vw_help (hwnd, SS_HELP + 2, "Solsys_mouse");
	vw_help (hwnd, SS_HELP + 3, "Solsys_control");
	vw_help (hwnd, SS_HELP + 4, "Solsys_view");

	auto scale = [this] (bool vertical, int lo, int hi, int *v, bool show, const wchar_t *t) {
	    win32::ScaleArgs a;
	    a.vertical = vertical;
	    a.minimum = lo;
	    a.maximum = hi;
	    a.value = *v;
	    a.multiple = 1;
	    a.showValue = show;
	    a.tip = t;
	    a.drag = [this, v] (int n) { changed (v, n, false); };
	    a.valueChanged = [this, v] (int n) { changed (v, n, true); };
	    return (a);
	};
	win32::ScaleArgs l = scale (true, 0, 100, &s->dist, false, L"Zoom in and out"),
	    r = scale (true, -90, 90, &s->hlat, true, L"Set heliocentric latitude of vantage point"),
	    b = scale (false, 0, 359, &s->hlng, true, L"Set heliocentric longitude of vantage point");
	win32::DrawingAreaCallbacks cb;
	cb.resize = [this] (int, int) {
	    if (isUp())
		draw();
	    trackSize();
	};
	cb.input = [this] (const win32::DrawingInput &e) { input (0, e); };
	mapname = "SolSysMap";
	makeBody (&l, &r, &s->main, cb, &b);
}

void
SolSysWin::draw ()
{
	s->redraw (0);
	win32::drawingAreaShow (area);
	if (s->stereo && st && IsWindowVisible (st)) {
	    s->redraw (1);
	    win32::drawingAreaShow (starea);
	}
}

/* 66: *_newres */
void
SolSysWin::newres ()
{
	if (!s)
	    return;
	s->colors();
	if (isUp())
	    draw();		/* no reset(): the trails stay */
}

/* ss_update */
void
SolSysWin::update (Now *np, int)
{
	if (!isUp())
	    return;
	if (s->stereo && !(st && IsWindowVisible (st)))
	    showStereo();		/* BUGFIXES 23: Stereo.set True: its window too, once ours is up */
	s->reset (np);
	draw();
	stamp (vr_timestamp (np));
}

/* ss_changed_cb: no redrawing while dragging when "DB too" is on, unless wanted */
void
SolSysWin::changed (int *what, int v, bool last)
{
	*what = v;
	if (!s->dbtoo || s->dragtoo || last)
	    draw();
}

void
SolSysWin::popdown ()
{
	if (st)
	    ShowWindow (st, SW_HIDE);
	s->stereo = 0;
	checks();
	/* stop movie that might be running */
	mainmodel().movieloop (0.0);
}

void
SolSysWin::command (int id)
{
	if (id == SS_PRINT) {		/* 67 */
	    print_ask ("Solar System", [this] (PSOut &out) { s->print (out); },
		[this] () { return (isUp()); }, "Solar System View must be open to print.");
	    return;
	}
	switch (id) {
	case SS_FAVS:			/* 64 */
	    favs_open();
	    break;
	case SS_CLOSE:
	    close();
	    break;
	case SS_TRAILS:
	    tr_setup_w (hwnd, "xephem Solar System trails setup", "Solar System", s->trstate, [this] (TrTS *ts, TrState *sp) {
		int r = s->newtrail (ts, sp);
		checks();			/* it turns Trails on */
		draw();
		return (r);
	    });
	    break;
	case SS_ANIM:
	    mainmodel().movieloop (MOVIE_STEPSZ);
	    break;
	case SS_STEREO:
	    showStereo();
	    break;
	case SS_LIVEDRAG:
	    break;
	default:
	    draw();				/* one of View's */
	    break;
	}
}

/* ss_da_input_cb, ss_shortcuts */
void
SolSysWin::input (int which, const win32::DrawingInput &e)
{
	if (e.type == win32::DrawingInput::KeyPress) {
	    static const struct { int k1, k2, what, one, shifted; } keys[] = {
		{VK_LEFT, VK_NUMPAD4, 0, -2, -10}, {VK_RIGHT, VK_NUMPAD6, 0, 2, 10},
		{VK_UP, VK_NUMPAD8, 1, 2, 10}, {VK_DOWN, VK_NUMPAD2, 1, -2, -10},
		{VK_ADD, VK_ADD, 2, 2, 10}, {VK_SUBTRACT, VK_SUBTRACT, 2, -2, -10},
		{VK_MULTIPLY, VK_MULTIPLY, 3, 1, 1}, {VK_DIVIDE, VK_DIVIDE, 3, -1, -1}};
	    for (const auto &k : keys)
		if (e.key == k.k1 || e.key == k.k2) {
		    s->shortcut (k.what, e.state & 1 ? k.shifted : k.one);
		    win32::scaleSetValue (left, s->dist);
		    win32::scaleSetValue (right, s->hlat);
		    win32::scaleSetValue (bottom, s->hlng);
		    if (parallax)
			win32::scaleSetValue (parallax, s->parallax);
		    draw();
		    return;
		}
	    return;
	}
	if (e.type == win32::DrawingInput::ButtonPress && (e.button == 4 || e.button == 5)) {
	    s->shortcut (2, e.button == 4 ? 2 : -2);	/* the wheel: zoom */
	    win32::scaleSetValue (left, s->dist);
	    draw();
	    return;
	}
	/* 59: button 1 turns it; the scales go along */
	if (e.type == win32::DrawingInput::ButtonPress && e.button == 1) {
	    hand.press (e.x, e.y);
	    hand.la = s->hlat;
	    hand.lo = s->hlng;
	    SetCursor (win32::handCursor());
	    return;
	}
	if (e.type == win32::DrawingInput::Motion && (e.state & 0x100) && hand.down) {
	    int dx, dy;
	    RECT r;
	    GetClientRect (which ? starea : area, &r);
	    SetCursor (win32::handCursor());
	    if (hand.move (e.x, e.y, dx, dy) && r.right > 0 && r.bottom > 0) {	/* across the window: half a turn */
		int nlo = (int)floor (hand.lo - (e.x - hand.x0)*180.0/std::min (r.right, r.bottom) + 0.5);
		int nla = (int)floor (hand.la + (e.y - hand.y0)*180.0/std::min (r.right, r.bottom) + 0.5);
		nlo = ((nlo % 360) + 360) % 360;
		nla = std::min (std::max (nla, -90), 90);
		if (nlo != s->hlng || nla != s->hlat) {
		    s->hlng = nlo;
		    s->hlat = nla;
		    win32::scaleSetValue (right, s->hlat);
		    win32::scaleSetValue (bottom, s->hlng);
		    if ((undrawn = s->dbtoo && !s->dragtoo) == false)	/* as when a scale is dragged */
			draw();
		}
	    }
	    return;
	}
	if (e.type == win32::DrawingInput::ButtonRelease && e.button == 1) {
	    hand.release();
	    if (undrawn)
		draw();
	    undrawn = false;
	}
	if (e.type != win32::DrawingInput::ButtonPress || e.button != 3)
	    return;

	SolSysScene::Pick p = s->pick (which, e.x, e.y);
	if (!p.op)
	    return;
	enum { LABEL = 1, FAV };
	std::vector<ViewPopLine> l;
	for (const std::string &t : s->popup (p))
	    l.push_back (ViewPopLine {t, 0, -1});
	l.push_back (ViewPopLine {"", 0, -1});
	l.push_back (ViewPopLine {"Persistent Label", LABEL, !!(p.op->o_flags & FUSER2)});
	if (!p.fav)
	    l.push_back (ViewPopLine {"Add to Favorites", FAV, -1});
	const std::string name = p.op->o_name;
	int id = popup (which ? starea : area, e.x, e.y, l);
	if (!id || !isUp())
	    return;
	/* time may have run on while the menu was up: the objects are new then */
	p = s->pick (which, e.x, e.y);
	if (!p.op || name != p.op->o_name)
	    return;
	if (id == LABEL) {			/* ap_label_cb */
	    p.op->o_flags ^= FUSER2;
	    draw();
	} else {				/* ss_fav_cb; Earth is really MOON: SUN stands for it */
	    Obj *op = is_planet (p.op, MOON) ? db_basic (SUN) : p.op;
	    xehost().favAdd (op);
	}
}

/* st_create_form */
void
SolSysWin::showStereo ()
{
	if (!s->stereo) {
	    if (st)
		ShowWindow (st, SW_HIDE);
	    return;
	}
	if (!st) {
	    st = vw_window (hwnd, "xephem Stereo Solar System", WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_CLIPCHILDREN, 100, 100,
		[this] (HWND, UINT m, WPARAM, LPARAM l, bool &done) -> LRESULT {
		    if (m == WM_SIZE && starea && parallax) {
			int t = win32::scaleThickness (parallax), w = LOWORD (l), h = HIWORD (l);
			MoveWindow (starea, 0, 0, w, h - t - 1, TRUE);
			MoveWindow (parallax, 0, h - t, w, t, TRUE);
			done = true;
		    } else if (m == WM_CLOSE) {		/* st_unmap_cb */
			s->stereo = 0;
			checks();
			ShowWindow (st, SW_HIDE);
			done = true;
		    }
		    return (0);
		});
	    win32::DrawingAreaCallbacks cb;
	    cb.resize = [this] (int, int) {
		if (IsWindowVisible (st)) {
		    s->redraw (1);
		    win32::drawingAreaShow (starea);
		}
	    };
	    cb.input = [this] (const win32::DrawingInput &e) { input (1, e); };
	    starea = win32::createDrawingArea (st, 2, &s->second, cb);
	    annot_area (starea, "SSStereo");
	    /* the value is the offset of the sun (at a=0), in pixels */
	    win32::ScaleArgs a;
	    a.vertical = false;
	    a.minimum = -20;
	    a.maximum = 20;
	    a.multiple = 2;
	    a.value = s->parallax;
	    a.drag = a.valueChanged = [this] (int v) {
		s->parallax = v;
		draw();
	    };
	    parallax = win32::createScale (st, 3, a);
	}
	trackSize();
	ShowWindow (st, SW_SHOWNA);
	s->redraw (1);
	win32::drawingAreaShow (starea);
}

/* st_track_size: the main view's drawing area again, left of it */
void
SolSysWin::trackSize ()
{
	RECT a, m;

	if (!st)
	    return;
	GetClientRect (area, &a);
	GetWindowRect (hwnd, &m);
	RECT r = {0, 0, a.right, a.bottom + win32::scaleThickness (parallax) + 1};
	AdjustWindowRectEx (&r, (DWORD)GetWindowLongW (st, GWL_STYLE), FALSE, WS_EX_TOOLWINDOW);
	int w = r.right - r.left, x = m.left - w - 30;
	SetWindowPos (st, NULL, x > 0 ? x : 0, m.top, w, r.bottom - r.top, SWP_NOZORDER | SWP_NOACTIVATE);
}

} // namespace

ViewWin *
solsyswin (void)
{
	static SolSysWin w;

	return (&w);
}
