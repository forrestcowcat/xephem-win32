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
/* earthwin_w.cpp: the Earth view's windows of the Windows interface (earthmenu*.cpp's widgets and
 * callbacks); the drawing is earthscene_w.cpp's.  54, requested by Forrest Cowcat.
 */

#include "w32.h"	/* first: see there */

#include <string.h>

#include <cowkit_motif/Xm/ScrolledW_win32.h>
#include <cowkit_motif/Xm/Theme_win32.h>
#include "earthscene_w.h"
#include "datawins_w.h"
#include "host.h"
#include "mainmodel.h"
#include "preferences.h"
#include "printwin_w.h"
#include "xedata.h"
#include "dlg_w.h"
#include "tools_w.h"
#include "viewwin_w.h"

using namespace cowkit::motif;

namespace {

enum { EA_PRINT = 100, EA_OBJS, EA_ANNOT, EA_MLOOP, EA_SETMAIN, EA_FROMMAIN, EA_ANIM, EA_CLOSE, EA_PROJ = 110,
    EA_WXMAP = 118, EA_WANT = 120, EA_HELP = 130, EA_LAT0 = 140 };
enum { OB_CLOSE = 200, OB_WEB, OB_HELP, OB_HEAD = 210, OB_CELL = 1000 };	/* OB_CELL + 16*row + column */
const double MOVIE_SS = 5./60;		/* movie step size, hours */
const int MAXDW = 1024;			/* max dsp wdth, bewre large vir root */
const double CYLASPECT = 2.0;		/* cylndrical view w/h ratio */

/* rhd[]: the Objects window's columns */
enum { C_NAME, C_SHOW, C_LABEL, C_FOOT, C_ORBIT, C_TRAIL, C_TRACK, C_PICK, C_SLAT, C_SLNG, C_ALT, C_RANGE, C_RRATE,
    C_SUN, C_AGE, NCOLS };
const struct { const char *label; int all; int w; const char *tip; } cols[NCOLS] = {
    {"Object\n ", -1, 150, "Name of object"},
    {"Show \n ", EarthScene::SHOW, 46, "Toggle the buttons below, which control whether to display object at all"},
    {"Label\n ", EarthScene::LABEL, 46, "Toggle the buttons below, which control whether to show obj name"},
    {"Foot\nPrint", EarthScene::FOOT, 46, "Toggle the buttons below, which control whether to show footprint"},
    {"Orbit\n ", EarthScene::ORBIT, 46, "Toggle the buttons below, which control whether to show earth satellite orbit"},
    {"Trail\n ", -1, 40, "Define trail and whether to show time ticks"},
    {"Track\n ", -1, 40, "Choose one object to stay centered"},
    {"Popup\nRef", -1, 42, "Choose one object as reference in popup"},
    {"Sub\nLat", -1, 80, "Latitude of object ground track, +N"},
    {"Sub\nLong", -1, 88, "Longitude of object ground track, +W"},
    {"Alt\n ", -1, 58, "Height above sea level"},
    {"Range\n ", -1, 58, "Distance from Main Site to object"},
    {"Range\nRate", -1, 62, "Rate of change of Range"},
    {"Sun\nlit", -1, 32, "1 if object is in Sun light, 0 in shadow"},
    {"Age\ndays", -1, 52, "Age of TLE orbital element set, days"},
};
const int SWATCH = 14, ROWH = 20, HEADH = 38, MAXROWS = 20;

class EarthWin : public ViewWin
{
    public:
	EarthWin () : ViewWin("Earth", "EarthViewUp") {}

	void update (Now *np, int how_much) override;
	void newres (void) override;
	void newdb (int) override { newfavs(); }
	void newfavs (void) override;

    protected:
	void create (void) override;
	void command (int id) override;
	void popdown (void) override;

    private:
	std::unique_ptr<EarthScene> s;
	int lastx = 0, lasty = 0;		/* button 2 */
	HWND octl = NULL, ohead[NCOLS] = {}, oscr = NULL, orows = NULL, ostamp = NULL, obtn[3] = {};
	std::vector<std::vector<HWND>> cells;	/* a row each: the controls by column; [NCOLS] the colour */

	void show (void);			/* the picture and the controls that follow it */
	void input (const win32::DrawingInput &e);
	void projection (void);
	bool setArea (void);
	void makeObjs (void);
	void fillObjs (void);
	std::string fieldName (int row, int col) const;	/* 63: for the tools */
	void makeRows (void);
	void toggled (int row, int col);
};

void
EarthWin::create ()
{
	s = std::make_unique<EarthScene>();
	s->nsites = [] () { return (mainmodel().nsites()); };
	s->site = [] (int i) { return (mainmodel().site (i)); };
	if (s->wants[EarthScene::SITES] && mainmodel().nsites() <= 0) {
	    s->wants[EarthScene::SITES] = 0;
	    host_msg (0, "No Sites File found.");
	}
	int *w = s->wants;
	std::vector<ViewMenu> m = {
	    {"&Control", {
		{"&Print...", "Print the current Earth map", EA_PRINT, NULL, 0, 0},
		{"&Objects...", "Open window to define and overlay target Objects", EA_OBJS, NULL, 0, 0},
		{"&User annotation...", "Open window to create and manage your own annotation", VW_ANNOT, NULL, 0, 0},
		{"Add to &movie...\tCtrl+M", "Add scene to movie loop", VW_MOVIE, NULL, 0, 0},
		{NULL, NULL, 0, NULL, 0, 0},
		{"&Set Main", "Set location in Main menu to the current center location", EA_SETMAIN, NULL, 0, 0},
		{"Set &from Main", "Set current center location to that of the Main menu", EA_FROMMAIN, NULL, 0, 0},
		{"&Animation demo", "Start/Stop a fun time-lapse animation", EA_ANIM, NULL, 0, 0},
		{NULL, NULL, 0, NULL, 0, 0},
		{"&Close", "Close this and all supporting dialogs", EA_CLOSE, NULL, 0, 0}}},
	    {"&View", {
		{"&Cyl graphic", "Display graphical map with cylindrical projection", EA_PROJ + CYLG, &s->proj[CYLG], 1, 0},
		{"C&yl image", "Display image map with cylindrical projection", EA_PROJ + CYLI, &s->proj[CYLI], 1, 0},
		{"Sph &graphic", "Display graphical with using spherical projection", EA_PROJ + SPHG, &s->proj[SPHG], 1, 0},
		{"Sph &image", "Display image map with spherical projection", EA_PROJ + SPHI, &s->proj[SPHI], 1, 0},
		{"&Weather map", "Display graphics over a live weather map", EA_PROJ + WXMAP, &s->proj[WXMAP], 1, 0},
		{"&Reload map", "Force reloading weather map gif file", EA_WXMAP, NULL, 0, 0},
		{NULL, NULL, 0, NULL, 0, 0},
		{"G&rid", "Overlay map with Lat and Long grid spaced every 15 degrees", EA_WANT + EarthScene::GRID,
								&w[EarthScene::GRID], 0, 0},
		{"&Sites", "Mark each location in the Sites list on the map", EA_WANT + EarthScene::SITES,
								&w[EarthScene::SITES], 0, 0},
		{"S&unlight", "Draw the area currently in sunlight in a different color", EA_WANT + EarthScene::SUNLIGHT,
								&w[EarthScene::SUNLIGHT], 0, 0},
		{"&Main marker", "Mark the location currently defined in the Main window", EA_WANT + EarthScene::MAINMARKER,
								&w[EarthScene::MAINMARKER], 0, 0},
		{"&Nightside lights", "Show NASA image of lights at night seen from space", EA_WANT + EarthScene::NITELITES,
								&w[EarthScene::NITELITES], 0, 0},
		{"&Live dragging", "Update scene while dragging scales, not just when release", EA_WANT + EarthScene::LIVEDRAG,
								&w[EarthScene::LIVEDRAG], 0, 0},
		{"Inertial &frame", "Maintain current inertial reference frame", EA_WANT + EarthScene::INERTIALF,
								&w[EarthScene::INERTIALF], 0, 0}}},
	    {"&Help", {
		{"&Intro...", NULL, EA_HELP, NULL, 0, 0},
		{"on &Mouse...", NULL, EA_HELP + 1, NULL, 0, 0},
		{"on &Control...", NULL, EA_HELP + 2, NULL, 0, 0},
		{"on &View...", NULL, EA_HELP + 3, NULL, 0, 0}}},
	};
	makeWindow ("xephem Earth view", m, 545, 535);
	vw_help (hwnd, EA_HELP, "Earth");
	vw_help (hwnd, EA_HELP + 1, "Earth_mouse");
	vw_help (hwnd, EA_HELP + 2, "Earth_control");
	vw_help (hwnd, EA_HELP + 3, "Earth_view");

	/* e_latlong_cb */
	auto scale = [this] (bool vertical, int lo, int hi, int *v, bool val, const wchar_t *t) {
	    win32::ScaleArgs a;
	    a.vertical = vertical;
	    a.minimum = lo;
	    a.maximum = hi;
	    a.value = *v;
	    a.multiple = 1;
	    a.showValue = val;
	    a.tip = t;
	    a.valueChanged = [this, v] (int n) {
		*v = n;
		s->fromscales();
		show();
	    };
	    a.drag = [this, v] (int n) {
		*v = n;
		if (s->wants[EarthScene::LIVEDRAG]) {
		    s->fromscales();
		    show();
		}
	    };
	    return (a);
	};
	win32::ScaleArgs l = scale (true, 0, 100, &s->zoom, false, L"Zoom control"),
	    r = scale (true, -90, 90, &s->latsv, true, L"Latitude control (only active in Spherical projection)"),
	    b = scale (false, -180, 179, &s->longsv, true, L"Longitude control");
	b.maxOnLeft = true;		/* +W */
	win32::DrawingAreaCallbacks cb;
	cb.resize = [this] (int, int) {
	    s->resized();
	    if (isUp())
		show();
	};
	cb.input = [this] (const win32::DrawingInput &e) { input (e); };
	mapname = "EarthMap";
	makeBody (&l, &r, &s->main, cb, &b);
	canvas = &s->pm;
	makeCorner ("0:00", EA_LAT0, "Set latitude to 0 (only active in Spherical projection)");
	(void) setArea();
	projection();

	Now *np = &mainmodel().now;
	s->buildfavs();
	s->setelatlng (np->n_lat, np->n_lng);
}

void
EarthWin::show ()
{
	win32::scaleSetValue (left, s->zoom);
	win32::scaleSetValue (right, s->latsv);
	win32::scaleSetValue (bottom, s->longsv);
	checks();		/* Inertial frame goes off when an object is tracked */
	win32::drawingAreaShow (area);
	fillObjs();
}

/* 66: *_newres */
void
EarthWin::newres ()
{
	if (!s)
	    return;
	s->colors();
	if (hwnd)
	    update (&mainmodel().now, 1);
}

/* e_update */
void
EarthWin::update (Now *np, int)
{
	if (!hwnd || (!isUp() && !fieldhub().ison()))
	    return;
	HCURSOR old = SetCursor (LoadCursor (NULL, IDC_WAIT));
	s->update (np);
	/* 63: what the tools may want */
	for (int i = 0; fieldhub().ison() && i < s->nfavs; i++) {
	    EarthScene::Stats t = s->stats (i);
	    const DtCell *c[] = {&t.slat, &t.slng, &t.alt, &t.range, &t.rrate, &t.sun, &t.age};
	    for (int j = 0; j < 7; j++)
		if (c[j]->s[0])
		    fieldhub().log (fieldName (i, C_SLAT + j), *c[j]);
	}
	show();
	stamp (vr_timestamp (np));
	if (ostamp)
	    vw_settext (ostamp, vr_timestamp (np));
	SetCursor (old);
}

/* e_newfavs, e_newdb */
void
EarthWin::newfavs ()
{
	if (!s)
	    return;
	s->buildfavs();
	if (octl)
	    makeRows();
	if (isUp())
	    show();
}

void
EarthWin::popdown ()
{
	if (octl)
	    ShowWindow (octl, SW_HIDE);
	/* stop movie that might be running */
	mainmodel().movieloop (0.0);
}

/* what works in this projection */
void
EarthWin::projection ()
{
	bool sph = s->spherical();

	EnableWindow (left, sph);
	EnableWindow (right, sph);
	EnableWindow (corner, sph);
	EnableWindow (bottom, s->projection() != WXMAP);
	enable (EA_WXMAP, s->projection() == WXMAP);
}

/* e_set_dasize: the area's shape for the projection; true: it changed (and has been drawn) */
bool
EarthWin::setArea ()
{
	RECT a, w;
	int maxw = GetSystemMetrics (SM_CXSCREEN);	/* beware huge virtual screen size */

	maxw = 9*(maxw > MAXDW ? MAXDW : maxw)/10;
	GetClientRect (area, &a);
	int nh = a.bottom, nw = nh;			/* 1:1 */
	if (!s->spherical()) {				/* CYLASPECT:1 */
	    nw = (int)(nh*CYLASPECT + 0.5);
	    if (nw > maxw) {
		nw = maxw;
		nh = (int)(nw/CYLASPECT + 0.5);
	    }
	}
	if (s->projection() == WXMAP) {			/* 67: fixed size */
	    nw = EV_WXM_W;
	    nh = EV_WXM_H;
	}
	if (nw == a.right && nh == a.bottom)
	    return (false);
	fitArea (nw, nh);
	/* reposition if necessary to fit on screen */
	GetWindowRect (hwnd, &w);
	if (w.left + nw > maxw && w.right > GetSystemMetrics (SM_CXSCREEN))
	    SetWindowPos (hwnd, NULL, maxw - nw + 10, w.top, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
	return (true);
}

void
EarthWin::command (int id)
{
	if (id == EA_PRINT) {		/* 67 */
	    print_ask ("Earth", [this] (PSOut &out) { s->print (out); },
		[this] () { return (isUp()); }, "Earth must be open to save a file.");
	    return;
	}
	switch (id) {
	case EA_CLOSE:
	    close();
	    return;
	case EA_OBJS:
	    makeObjs();
	    fillObjs();
	    ShowWindow (octl, SW_SHOW);
	    SetForegroundWindow (octl);
	    return;
	case EA_SETMAIN:
	    if (const Site *sp = s->refsite())
		mainmodel().setsite (sp, 1);
	    else
		mainmodel().setll (s->lat_(), s->lng_(), 1);
	    return;
	case EA_FROMMAIN:
	    s->frommain();
	    show();
	    return;
	case EA_ANIM:
	    mainmodel().movieloop (MOVIE_SS);
	    return;
	case EA_LAT0:
	    s->lat0();
	    show();
	    return;
	}
	if (id == EA_WXMAP) {				/* e_wxreload_cb */
	    dlg::watch ([this] () {
		if (s->setupwx (true, true))
		    s->all();
	    });
	    show();
	    return;
	}
	if (id >= EA_PROJ && id < EA_PROJ + 5) {	/* e_proj_cb */
	    if (id == EA_PROJ + WXMAP) {
		bool ok = false;
		dlg::watch ([&] () { ok = s->setupwx (false, false); });
		if (!ok) {				/* it stays as it was */
		    for (int i = 0; i < 5; i++)
			s->proj[i] = i == s->projection();
		    checks();
		    return;
		}
	    }
	    s->setproj();
	    projection();
	    if (!setArea())
		s->all();
	    show();
	} else if (id >= EA_WANT && id < EA_WANT + EarthScene::NWANTS) {
	    HCURSOR old = SetCursor (LoadCursor (NULL, IDC_WAIT));
	    s->tb (id - EA_WANT);
	    SetCursor (old);
	    show();
	}
}

/* e_motion_eh: the lat/lng under the pointer; button 1 a great circle from Main, 2 turns, 3 a popup */
void
EarthWin::input (const win32::DrawingInput &e)
{
	typedef win32::DrawingInput I;
	const bool bp = e.type == I::ButtonPress, br = e.type == I::ButtonRelease, mo = e.type == I::Motion;
	const bool m1 = mo && (e.state & 0x100), m2 = mo && (e.state & 0x200);
	double lt, lg;

	if (e.type == I::KeyPress)
	    return;
	if (bp && (e.button == 4 || e.button == 5)) {	/* the wheel: zoom, as its scale */
	    if (s->spherical()) {
		int z = s->zoom + (e.button == 4 ? 2 : -2);
		s->zoom = z < 0 ? 0 : z > 100 ? 100 : z;
		s->all();
		show();
	    }
	    return;
	}
	if (e.type == I::Leave) {
	    s->untrack();
	    win32::drawingAreaShow (area);
	    return;
	}

	if (bp && e.button == 3) {
	    EarthScene::Popup p = s->popup (e.x, e.y);
	    if (p.lines.empty())
		return;
	    std::vector<ViewPopLine> l;
	    for (const std::string &t : p.lines)
		l.push_back (ViewPopLine {t, 0, -1});
	    l.push_back (ViewPopLine {"", 0, -1});
	    l.push_back (ViewPopLine {"Point", 1, -1});
	    if (popup (area, e.x, e.y, l) == 1 && isUp()) {
		s->point (p);
		show();
	    }
	    return;
	}

	if ((m2 || (bp && e.button == 2)) && s->wants[EarthScene::LIVEDRAG]) {
	    /* if first time turn off any tracking and change cursor */
	    if (bp) {
		s->noTrack();
		lastx = e.x;
		lasty = e.y;
	    }
	    SetCursor (LoadCursor (NULL, IDC_SIZEALL));
	    s->drag (e.x - lastx, e.y - lasty);
	    lastx = e.x;
	    lasty = e.y;
	    show();
	    return;
	}
	if (br && e.button == 2)
	    SetCursor (LoadCursor (NULL, IDC_ARROW));

	bool over = s->over (e.x, e.y, &lt, &lg);
	/* 59: button 1 takes hold of the globe; with Shift it is the original's great circle from Main */
	if (bp && e.button == 1 && !(e.state & 1)) {
	    hand.press (e.x, e.y);
	    hand.held = over;
	    hand.la = lt;
	    hand.lo = lg;
	    SetCursor (win32::handCursor());
	} else if (hand.down && m1) {
	    int dx, dy;
	    SetCursor (win32::handCursor());
	    if (hand.move (e.x, e.y, dx, dy)) {
		s->noTrack();
		s->grab (hand, dx, dy);
		show();
	    }
	    return;
	} else if (hand.down && br && e.button == 1) {
	    if (hand.release())
		return;
	}
	if (m1 && over && (e.state & 1))
	    s->greatCircle (lt, lg);
	if (br && e.button == 1) {
	    s->map();
	    s->untrack();
	} else if (over && !m2)
	    s->track (lt, lg);
	else
	    s->untrack();
	win32::drawingAreaShow (area);
}

/* ---- the Objects window (e_create_ctrl, e_buildfavs) ---- */

void
EarthWin::makeObjs ()
{
	int x, W = 12;

	if (octl)
	    return;
	for (const auto &c : cols)
	    W += c.w;
	W += SWATCH + GetSystemMetrics (SM_CXVSCROLL);
	octl = vw_window (hwnd, "xephem Earth objects", WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_CLIPCHILDREN, W, 200,
	    [this] (HWND, UINT m, WPARAM w, LPARAM, bool &done) -> LRESULT {
		int id = LOWORD (w);
		if (m != WM_COMMAND)
		    return (0);
		done = true;
		if (id == OB_CLOSE || id == IDCANCEL)
		    ShowWindow (octl, SW_HIDE);
		else if (id == OB_WEB)
		    webdb_open();			/* 64 */
		else if (id >= OB_HEAD && id < OB_HEAD + NCOLS && cols[id - OB_HEAD].all >= 0) {
		    s->toggleAll ((EarthScene::Column)cols[id - OB_HEAD].all);
		    show();
		} else
		    done = false;
		return (0);
	    });
	x = 6 + SWATCH;
	for (int c = 0; c < NCOLS; c++) {
	    ohead[c] = vw_control (octl, cols[c].all >= 0 ? L"BUTTON" : L"STATIC", cols[c].label,
			cols[c].all >= 0 ? BS_PUSHBUTTON | BS_MULTILINE | WS_TABSTOP : SS_CENTER | SS_NOPREFIX,
			x, cols[c].all >= 0 ? 4 : 7, cols[c].w - 2, HEADH - 4, OB_HEAD + c, cols[c].tip);
	    x += cols[c].w;
	}
	oscr = win32::createScrolledWindow (octl, 1);
	orows = vw_window (oscr, "", WS_CHILD | WS_VISIBLE | WS_CLIPCHILDREN, 10, 10,
	    [this] (HWND, UINT m, WPARAM w, LPARAM l, bool &done) -> LRESULT {
		int id = LOWORD (w) - OB_CELL;
		if (m == WM_COMMAND && id >= 0 && HIWORD (w) == BN_CLICKED) {
		    toggled (id/16, id%16);
		    done = true;
		} else if (m == WM_DRAWITEM) {		/* a row's colour */
		    const DRAWITEMSTRUCT *di = (const DRAWITEMSTRUCT *)l;
		    size_t i = (size_t)(di->CtlID - OB_CELL)/16;
		    if (di->CtlType == ODT_STATIC && i < s->objs.size()) {
			uint32_t p = s->objs[i].pix;
			win32::fillColor (di->hDC, di->rcItem, RGB((p >> 16) & 255, (p >> 8) & 255, p & 255));
			done = true;
			return (TRUE);
		    }
		}
		return (0);
	    });
	ostamp = vw_control (octl, L"STATIC", vr_timestamp (&mainmodel().now).c_str(), SS_CENTER | SS_NOPREFIX, 0, 0, W, 18, 0,
							"Date and Time for which data are computed");
	obtn[0] = vw_control (octl, L"BUTTON", "Close", WS_TABSTOP, 0, 0, 0, 0, OB_CLOSE, "Close this window");
	obtn[1] = vw_control (octl, L"BUTTON", "Web update ...", WS_TABSTOP, 0, 0, 0, 0, OB_WEB, "Update Earth satellites from web");
	obtn[2] = vw_control (octl, L"BUTTON", "Help", WS_TABSTOP, 0, 0, 0, 0, OB_HELP, "Get more info about this window");
	vw_help (octl, OB_HELP, "Earth_control_dialog");
	makeRows();

	std::string rx = vr_res ({"EarthObjs", "x"}), ry = vr_res ({"EarthObjs", "y"});
	if (!rx.empty() && !ry.empty())
	    SetWindowPos (octl, NULL, atoi (rx.c_str()), atoi (ry.c_str()), 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
	vw_keepgeo (octl, "EarthObjs");
}

/* one row for each favorite */
void
EarthWin::makeRows ()
{
	static const DWORD CB = BS_AUTOCHECKBOX | WS_TABSTOP;
	RECT r;
	int n = s->nfavs, vis = n < 1 ? 1 : n > MAXROWS ? MAXROWS : n;

	while ((int)cells.size() > n) {
	    for (HWND h : cells.back())
		if (h)
		    DestroyWindow (h);
	    cells.pop_back();
	}
	for (int i = (int)cells.size(); i < n; i++) {
	    std::vector<HWND> v (NCOLS + 1, NULL);
	    int x = SWATCH, y = i*ROWH, id = OB_CELL + 16*i;
	    v[NCOLS] = vw_control (orows, L"STATIC", "", SS_OWNERDRAW, 1, y + 4, SWATCH - 4, ROWH - 8, id + NCOLS, NULL);
	    for (int c = 0; c < NCOLS; c++) {
		if (c >= C_SHOW && c <= C_PICK)
		    v[(size_t)c] = vw_control (orows, L"BUTTON", "", CB, x + cols[c].w/2 - 8, y + 2, 16, 16, id + c, NULL);
		else
		    v[(size_t)c] = vw_control (orows, L"STATIC", "", (c == C_NAME ? SS_LEFT : SS_RIGHT) | SS_NOPREFIX, x + 2, y + 2,
											cols[c].w - 6, 16, id + c, NULL);
		x += cols[c].w;
	    }
	    cells.push_back (v);
	    for (int c = C_SLAT; c <= C_AGE; c++)
		dlg::field (v[(size_t)c], [this, i, c] () { return (fieldName (i, c)); });
	}

	GetClientRect (octl, &r);
	int y = HEADH + 4, inner = r.right - 6 - (n > MAXROWS ? GetSystemMetrics (SM_CXVSCROLL) : 0);
	MoveWindow (oscr, 6, y, r.right - 6, vis*ROWH, TRUE);
	win32::scrolledWindowSetWork (oscr, orows, inner, vis > n ? vis*ROWH : n*ROWH);
	y += vis*ROWH + 6;
	MoveWindow (ostamp, 0, y, r.right, 18, TRUE);
	y += 22;
	for (int i = 0; i < 3; i++)
	    MoveWindow (obtn[i], r.right*(10 + 30*i)/100, y, r.right*20/100, 24, TRUE);
	vw_fit (octl, r.right, y + 32);
	fillObjs();
}

/* the toggles and e_show_esat_stats's numbers */
void
EarthWin::fillObjs ()
{
	if (!octl)
	    return;
	bool english = pref_get (PREF_UNITS) == PREF_ENGLISH;
	vw_settext (ohead[C_ALT], english ? "Alt\nmiles" : "Alt\nkm");
	vw_settext (ohead[C_RANGE], english ? "Range\nmiles" : "Range\nkm");
	vw_settext (ohead[C_RRATE], english ? "Range'\nft/s" : "Range'\nm/s");
	for (int i = 0; i < (int)cells.size() && i < s->nfavs; i++) {
	    const EarthObj &o = s->objs[(size_t)i];
	    const std::vector<HWND> &v = cells[(size_t)i];
	    const int on[] = {o.show, o.wantlbl, o.wantfoot, o.wantorb, o.showtr, o.track, o.pick};
	    vw_settext (v[C_NAME], o.name);
	    for (int c = C_SHOW; c <= C_PICK; c++)
		if ((SendMessageW (v[(size_t)c], BM_GETCHECK, 0, 0) == BST_CHECKED) != (on[c - C_SHOW] != 0))
		    SendMessageW (v[(size_t)c], BM_SETCHECK, on[c - C_SHOW] ? BST_CHECKED : BST_UNCHECKED, 0);
	    ShowWindow (v[C_ORBIT], is_type (o.op, EARTHSATM) ? SW_SHOWNA : SW_HIDE);
	    EarthScene::Stats t = s->stats (i);
	    vw_settext (v[C_SLAT], t.slat.s);
	    vw_settext (v[C_SLNG], t.slng.s);
	    vw_settext (v[C_ALT], t.alt.s);
	    vw_settext (v[C_RANGE], t.range.s);
	    vw_settext (v[C_RRATE], t.rrate.s);
	    vw_settext (v[C_SUN], t.sun.s);
	    vw_settext (v[C_AGE], t.age.s);
	}
}

std::string
EarthWin::fieldName (int row, int col) const
{
	static const char *const n[] = {"SatSubLat", "SatSubLong", "SatAlt", "SatRange", "SatRangeR", "SatSunlit", "SatAge"};

	return (row >= s->nfavs ? std::string() : s->objs[(size_t)row].name + "." + n[col - C_SLAT]);
}

void
EarthWin::toggled (int row, int col)
{
	if (row >= s->nfavs || row >= (int)cells.size() || col < C_SHOW || col > C_PICK)
	    return;
	EarthObj &o = s->objs[(size_t)row];
	int *t[] = {&o.show, &o.wantlbl, &o.wantfoot, &o.wantorb, &o.showtr, &o.track, &o.pick};
	int *f = t[col - C_SHOW];

	*f = SendMessageW (cells[(size_t)row][(size_t)col], BM_GETCHECK, 0, 0) == BST_CHECKED;
	/* allow to define a trail if none */
	if (f == &o.showtr && o.showtr && s->needTrail (row)) {
	    const std::string name = o.name;
	    tr_setup_w (octl, "xephem Earth Trail setup", name.c_str(), o.trstate, [this, row, name] (TrTS *ts, TrState *sp) {
		/* the favorites may have changed since */
		if (row >= s->nfavs || s->objs[(size_t)row].name != name)
		    return (0);
		int r = s->mktrail (row, ts, sp);
		show();
		return (r);
	    });
	}
	s->changed (row, f);
	show();
}

} // namespace

ViewWin *
earthwin (void)
{
	static EarthWin w;

	return (&w);
}
