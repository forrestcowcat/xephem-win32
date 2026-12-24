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
/* marswin_w.cpp: the Mars view's windows of the Windows interface (marsmenu.cpp's widgets and
 * callbacks); the drawing is marsscene_w.cpp's.  53, requested by Forrest Cowcat.
 */

#include "w32.h"	/* first: see there */

#include <math.h>
#include <stdio.h>
#include <string.h>

#include <algorithm>

#include <cowkit_motif/Xm/ScrolledW_win32.h>
#include "host.h"
#include "mainmodel.h"
#include "marsscene_w.h"
#include "moonview.h"
#include "xedata.h"
#include "dlg_w.h"
#include "tools_w.h"
#include "printwin_w.h"
#include "viewwin_w.h"

using namespace cowkit::motif;

namespace {

enum { MA_PRINT = 100, MA_ANN, MA_ML, MA_CLOSE, MA_HALF, MA_FLIPTB, MA_FLIPLR, MA_GRID, MA_FEATURES, MA_INFO, MA_MOONS,
    MA_HELP };
enum { IN_APPLY = 200, IN_CLOSE, IN_SLT, IN_CML, IN_SEE };
enum { FT_OK = 300, FT_APPLY, FT_TOGGLE, FT_ALL, FT_NONE, FT_CLOSE, FT_LIST, FT_TYPE };	/* FT_TYPE on: the types' toggles */

class MarsWin : public ViewWin
{
    public:
	MarsWin () : ViewWin("Mars", "MarsViewUp") {}

	void update (Now *np, int how_much) override;
	void newres (void) override;

    protected:
	void create (void) override;
	void command (int id) override;
	void popdown (void) override;

    private:
	std::unique_ptr<MarsScene> s;
	HWND info = NULL, lat_w = NULL, lng_w = NULL, slt_w = NULL, slts = NULL, cml_w = NULL, cmls = NULL, see_w = NULL,
	    sees = NULL, date = NULL, apply = NULL;
	HWND feat = NULL, flist = NULL;
	std::vector<HWND> tb;		/* the Features window's toggles, by type */

	void redo (int newim);
	void logged (void);			/* 63: what the tools may want */
	void show (void) { win32::drawingAreaShow (area); }
	void input (const win32::DrawingInput &e);
	void makeInfo (void);
	void fillInfo (void);
	void makeFeatures (void);
	void setList (void);
	void newpos (double l, double L);
};

std::string
dm (double a)
{
	char buf[64];

	fs_dm_angle (buf, a);
	return (buf);
}

void
toggle (HWND w)
{
	if (w)
	    ShowWindow (w, IsWindowVisible (w) ? SW_HIDE : SW_SHOW);
}

void
MarsWin::create ()
{
	std::string err;

	s = std::make_unique<MarsScene>();
	HCURSOR old = SetCursor (LoadCursor (NULL, IDC_WAIT));
	bool ok = s->load (err);
	SetCursor (old);
	if (!ok) {
	    /* all for nothing without the file and features db: tried again next time */
	    s.reset();
	    xehost().message (1, err.c_str());
	    return;
	}
	std::vector<ViewMenu> m = {
	    {"&Control", {
		{"&Print...", "Print the current Mars map", MA_PRINT, NULL, 0, 0},
		{"&User annotation...", "Open window to create and manage your own annotation", VW_ANNOT, NULL, 0, 0},
		{"Add to &movie...\tCtrl+M", "Add this scene to the movie loop", VW_MOVIE, NULL, 0, 0},
		{NULL, NULL, 0, NULL, 0, 0},
		{"&Close", "Close this and all supporting dialogs", MA_CLOSE, NULL, 0, 0}}},
	    {"&View", {
		{"&Half size", "Display map at half size", MA_HALF, &s->halfsize, 0, 0},
		{"&Flip T/B", "Flip the map top-to-bottom", MA_FLIPTB, &s->flip_tb, 0, 0},
		{"Flip &L/R", "Flip the map left-to-right", MA_FLIPLR, &s->flip_lr, 0, 0},
		{"&Grid", "Overlay a 15 degree grid and mark Sub-Earth location", MA_GRID, &s->grid, 0, 0},
		{NULL, NULL, 0, NULL, 0, 0},
		{"F&eatures...", "Display labeled features", MA_FEATURES, NULL, 0, 0},
		{"&More info...", "Display additional information and controls", MA_INFO, NULL, 0, 0},
		{"Moon &view...", "Display schematic view of Mars and its moons", MA_MOONS, NULL, 0, 0}}},
	    {"&Help", {
		{"&Intro...", NULL, MA_HELP, NULL, 0, 0},
		{"on &Mouse...", NULL, MA_HELP + 1, NULL, 0, 0},
		{"on &Control...", NULL, MA_HELP + 2, NULL, 0, 0},
		{"on &View...", NULL, MA_HELP + 3, NULL, 0, 0}}},
	};
	makeWindow ("xephem Mars view", m, 580, 650);
	vw_help (hwnd, MA_HELP, "Mars");
	vw_help (hwnd, MA_HELP + 1, "Mars_mouse");
	vw_help (hwnd, MA_HELP + 2, "Mars_control");
	vw_help (hwnd, MA_HELP + 3, "Mars_view");
	s->stats (&mainmodel().now);

	win32::DrawingAreaCallbacks cb;
	cb.resize = [this] (int, int) {
	    if (isUp())
		redo (1);
	};
	cb.input = [this] (const win32::DrawingInput &e) { input (e); };
	mapname = "MarsMap";
	makeScrolledBody (&s->main, cb, s->size(), s->size(), NULL, 0);
	win32::scrolledWindowCenter (scrolled);
}

void
MarsWin::redo (int newim)
{
	HCURSOR old = newim ? SetCursor (LoadCursor (NULL, IDC_WAIT)) : NULL;

	s->redraw (newim);
	if (newim)
	    SetCursor (old);
	show();
	if (apply)
	    EnableWindow (apply, FALSE);	/* Apply button is no longer useful */
}

/* 66: *_newres */
void
MarsWin::newres ()
{
	if (!s)
	    return;
	s->colors();
	if (hwnd)
	    update (&mainmodel().now, 1);
}

/* mars_update */
void
MarsWin::update (Now *np, int)
{
	if (!hwnd || (!isUp() && !fieldhub().ison()))
	    return;
	s->stats (np);
	logged();
	if (!isUp())
	    return;
	redo (1);
	stamp (vr_timestamp (np));
	fillInfo();
}

void
MarsWin::logged ()
{
	DtCell c;

	dc_dm_angle (c, s->mv.slt);
	fieldhub().log ("Mars.SubLat", c);
	dc_dm_angle (c, s->mv.cml);
	fieldhub().log ("Mars.CML", c);
}

void
MarsWin::popdown ()
{
	if (info)
	    ShowWindow (info, SW_HIDE);
	if (feat)
	    ShowWindow (feat, SW_HIDE);
}

void
MarsWin::command (int id)
{
	if (id == MA_PRINT) {		/* 67 */
	    print_ask ("Mars View", [this] (PSOut &out) { s->print (out); },
		[this] () { return (isUp()); }, "Mars must be open to print.");
	    return;
	}
	switch (id) {
	case MA_CLOSE:
	    close();
	    break;
	case MA_HALF:
	    s->setsize();
	    win32::scrolledWindowSetWork (scrolled, area, s->size(), s->size());	/* draws */
	    break;
	case MA_FLIPTB:
	case MA_FLIPLR:
	    s->flipped (id == MA_FLIPTB);
	    redo (1);
	    break;
	case MA_GRID:
	    if (s->grid) {
		s->addgrid();
		show();
	    } else
		redo (0);
	    break;
	case MA_FEATURES:
	    if (!feat)
		makeFeatures();
	    toggle (feat);
	    break;
	case MA_INFO:
	    if (!info)
		makeInfo();
	    fillInfo();
	    toggle (info);
	    break;
	case MA_MOONS:
	    moonswin (MV_MARS)->open();
	    break;
	}
}

/* m_pointer_eh: the magnifying glass and the popup */
void
MarsWin::input (const win32::DrawingInput &e)
{
	bool b1p = e.type == win32::DrawingInput::ButtonPress && e.button == 1;
	bool b1r = e.type == win32::DrawingInput::ButtonRelease && e.button == 1;
	bool m1 = e.type == win32::DrawingInput::Motion && (e.state & 0x100);
	double lt, lg;

	if (e.type == win32::DrawingInput::ButtonPress && (e.button == 4 || e.button == 5)) {
	    win32::scrolledWindowScroll (scrolled, 0, e.button == 4 ? -60 : 60);
	    return;
	}
	/* 59: button 1 moves the picture in its window, when there is more of it than fits; with Shift, or
	 * when all of it is there, it is the original's magnifying glass */
	if (b1p && !(e.state & 1) && win32::scrolledWindowRoom (scrolled))
	    hand.press (e.x, e.y);
	if (hand.down && (b1p || m1 || b1r)) {
	    int dx, dy;
	    SetCursor (win32::handCursor());
	    if (m1 && hand.move (e.x, e.y, dx, dy))	/* the picture moves under the pointer: x0, y0 stay */
		win32::scrolledWindowScroll (scrolled, hand.x0 - e.x, hand.y0 - e.y);
	    if (b1r)
		hand.release();
	    if (!b1p)
		return;
	}
	if (b1p || m1 || b1r) {
	    if (b1r)
		s->noglass();
	    else if (!hand.down)
		s->glass (e.x, e.y);
	    show();
	    if (info) {				/* m_reportloc */
		bool on = s->where (e.x, e.y, &lt, &lg);
		vw_settext (lat_w, on ? dm (lt) : std::string());
		vw_settext (lng_w, on ? dm (lg) : std::string());
	    }
	}
	if (e.type == win32::DrawingInput::ButtonPress && e.button == 3) {
	    std::vector<ViewPopLine> l;
	    for (const std::string &t : s->popup (e.x, e.y))
		l.push_back (ViewPopLine {t, 0, -1});
	    if (l.empty())
		return;
	    l.push_back (ViewPopLine {"", 0, -1});
	    l.push_back (ViewPopLine {"Point", 1, -1});
	    if (popup (area, e.x, e.y, l) == 1 && s->where (e.x, e.y, &lt, &lg))
		newpos (lt, lg);
	}
}

/* m_setnewpos: install a new lat/long with pa 0 */
void
MarsWin::newpos (double l, double L)
{
	mars_view_newpos (s->mv, l, L);
	fillInfo();
	redo (1);
}

/* m_create_msform */
void
MarsWin::makeInfo ()
{
	const int W = 330;
	int y = 8;

	info = vw_window (hwnd, "xephem Mars info", WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_CLIPCHILDREN, W, 100,
	    [this] (HWND, UINT m, WPARAM w, LPARAM, bool &done) -> LRESULT {
		if (m != WM_COMMAND)
		    return (0);
		if (LOWORD (w) == IN_CLOSE || LOWORD (w) == IDCANCEL) {
		    ShowWindow (info, SW_HIDE);
		    done = true;
		} else if (LOWORD (w) == IN_APPLY) {	/* m_apply_cb */
		    MarsView &mv = s->mv;
		    mv.cml = degrad(win32::scaleGetValue (cmls));
		    mv.slt = degrad(win32::scaleGetValue (slts));
		    mv.sslt = sin(mv.slt);
		    mv.cslt = cos(mv.slt);
		    mv.seeing = win32::scaleGetValue (sees);
		    vw_settext (cml_w, dm (mv.cml));
		    vw_settext (slt_w, dm (mv.slt));
		    logged();
		    mv.fakepos = 1;
		    redo (1);
		    done = true;
		}
		return (0);
	    });
	auto pair = [&] (const char *l, const char *tip) {
	    vw_control (info, L"STATIC", l, 0, 10, y, 170, 16, 0, NULL);
	    HWND v = vw_control (info, L"STATIC", "", SS_RIGHT, 190, y, W - 200, 16, 0, tip);
	    y += 20;
	    return (v);
	};
	auto scale = [&] (int id, int lo, int hi, int v, int mult, const wchar_t *tip, const std::function<void (int)> &f) {
	    win32::ScaleArgs a;
	    a.vertical = false;
	    a.minimum = lo;
	    a.maximum = hi;
	    a.value = v;
	    a.multiple = mult;
	    a.tip = tip;
	    a.drag = a.valueChanged = [this, f] (int n) {
		f (n);
		EnableWindow (apply, TRUE);	/* Apply button is now useful */
	    };
	    HWND h = win32::createScale (info, id, a);
	    int t = win32::scaleThickness (h);
	    MoveWindow (h, 10, y, W - 20, t, FALSE);
	    y += t + 8;
	    return (h);
	};
	auto line = [&] () {
	    vw_control (info, L"STATIC", "", SS_ETCHEDHORZ, 6, y + 2, W - 12, 2, 0, NULL);
	    y += 12;
	};

	vw_control (info, L"STATIC", "Under Cursor:", 0, 10, y, 200, 16, 0, NULL);
	y += 20;
	lat_w = pair ("Latitude +N:", "Martian Latitude under cursor");
	lng_w = pair ("Longitude +W:", "Martian Longitude under cursor");
	line();
	slt_w = pair ("Sub Earth Lat (+N):", "Martian latitude at center of map");
	dlg::field (slt_w, [] () { return (std::string ("Mars.SubLat")); });
	slts = scale (IN_SLT, -90, 90, 0, 10, L"Set arbitrary central latitude, then use Apply",
	    [this] (int v) { vw_settext (slt_w, dm (degrad((double)v))); });
	cml_w = pair ("Central M Long (+W):", "Martian longitude at center of map");
	dlg::field (cml_w, [] () { return (std::string ("Mars.CML")); });
	cmls = scale (IN_CML, 0, 359, 0, 10, L"Set arbitrary central longitude, then use Apply",
	    [this] (int v) { vw_settext (cml_w, dm (degrad((double)v))); });
	see_w = pair ("Seeing (arc seconds):", "Image is blurred to simulate this seeing value");
	auto see = [this] (int v) {
	    char b[32];
	    snprintf (b, sizeof(b), "%4.1f", v/10.0);
	    vw_settext (see_w, b);
	};
	see (s->mv.seeing);
	sees = scale (IN_SEE, 0, 50, s->mv.seeing, 1, L"Set desired seeing, then use Apply", see);
	date = vw_control (info, L"STATIC", "", SS_CENTER, 0, y, W, 16, 0, "Date and Time for which data are computed");
	y += 20;
	line();
	apply = vw_control (info, L"BUTTON", "Apply", BS_PUSHBUTTON | WS_TABSTOP | WS_DISABLED, W/2 - 90, y, 80, 24, IN_APPLY,
								"Apply the new values");
	vw_control (info, L"BUTTON", "Close", BS_PUSHBUTTON | WS_TABSTOP, W/2 + 10, y, 80, 24, IN_CLOSE, "Close this dialog");
	vw_fit (info, W, y + 32);
}

/* m_stats' half in the info window */
void
MarsWin::fillInfo ()
{
	if (!info)
	    return;
	vw_settext (cml_w, dm (s->mv.cml));
	win32::scaleSetValue (cmls, (int)(raddeg(s->mv.cml)));
	vw_settext (slt_w, dm (s->mv.slt));
	win32::scaleSetValue (slts, (int)(raddeg(s->mv.slt)));
	vw_settext (date, vr_timestamp (&mainmodel().now));
}

/* m_create_mfform */
void
MarsWin::makeFeatures ()
{
	const std::vector<MarsFeatureType> &t = s->feats.t;
	std::vector<int> order;
	const int NB = 6;
	int y = 8, rows, cw[2] = {270, 270};

	/* the feature types sorted by type, down two columns, each as wide as its longest line */
	for (int i = 0; i < (int)t.size(); i++)
	    order.push_back (i);
	std::sort (order.begin(), order.end(), [&] (int a, int b) { return (strcmp (t[(size_t)a].type, t[(size_t)b].type) < 0); });
	rows = (int)(t.size() + 1)/2;
	auto line = [&t] (int i) {
	    char buf[256];
	    snprintf (buf, sizeof(buf), "%4d %s", t[(size_t)i].n, t[(size_t)i].type);
	    return (std::string (buf));
	};
	HDC dc = GetDC (NULL);
	HGDIOBJ of = SelectObject (dc, vw_font());
	for (int k = 0; k < (int)order.size(); k++) {
	    std::wstring l = vw_latin (line (order[(size_t)k]));
	    SIZE z = {0, 0};
	    GetTextExtentPoint32W (dc, l.c_str(), (int)l.size(), &z);
	    cw[k/rows] = std::min (std::max (cw[k/rows], (int)z.cx + 30), 600);
	}
	SelectObject (dc, of);
	ReleaseDC (NULL, dc);
	const int W = 20 + cw[0] + cw[1];

	feat = vw_window (hwnd, "xephem Mars features", WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_CLIPCHILDREN, W, 100,
	    [this] (HWND, UINT m, WPARAM w, LPARAM, bool &done) -> LRESULT {
		int id = LOWORD (w);
		if (m != WM_COMMAND)
		    return (0);
		done = true;
		auto all = [this] (int v) {		/* -1: swap */
		    for (size_t i = 0; i < tb.size(); i++) {
			s->typeset[i] = (char)(v < 0 ? !s->typeset[i] : v);
			SendMessageW (tb[i], BM_SETCHECK, s->typeset[i] ? BST_CHECKED : BST_UNCHECKED, 0);
		    }
		};
		if (id == FT_OK || id == FT_APPLY) {
		    s->setselected();
		    setList();
		    redo (0);
		    if (id == FT_OK)
			ShowWindow (feat, SW_HIDE);
		} else if (id == FT_ALL)
		    all (1);
		else if (id == FT_NONE)
		    all (0);
		else if (id == FT_TOGGLE)
		    all (-1);
		else if (id == FT_CLOSE || id == IDCANCEL)
		    ShowWindow (feat, SW_HIDE);
		else if (id == FT_LIST && HIWORD (w) == LBN_SELCHANGE) {	/* m_list_cb */
		    int n = 0, last = 0;
		    for (size_t i = 0; i < s->selected.size(); i++) {
			s->selected[i] = SendMessageW (flist, LB_GETSEL, i, 0) > 0;
			if (s->selected[i]) {
			    n++;
			    last = (int)i;
			}
		    }
		    if (n == 1)
			newpos (s->feats.f[(size_t)last].lt, s->feats.f[(size_t)last].lg);
		    else
			redo (0);
		} else if (id >= FT_TYPE && (size_t)(id - FT_TYPE) < tb.size()) {
		    size_t i = (size_t)(id - FT_TYPE);
		    s->typeset[i] = SendMessageW (tb[i], BM_GETCHECK, 0, 0) == BST_CHECKED;
		} else
		    done = false;
		return (0);
	    });

	tb.resize (t.size());
	for (int k = 0; k < (int)order.size(); k++) {
	    int i = order[(size_t)k];
	    tb[(size_t)i] = vw_control (feat, L"BUTTON", line (i).c_str(), BS_AUTOCHECKBOX | WS_TABSTOP, 10 + (k/rows)*cw[0],
						    y + (k%rows)*20, cw[k/rows] - 4, 18, FT_TYPE + i, NULL);
	    SendMessageW (tb[(size_t)i], BM_SETCHECK, s->typeset[(size_t)i] ? BST_CHECKED : BST_UNCHECKED, 0);
	}
	y += rows*20 + 6;
	flist = vw_control (feat, L"LISTBOX", "", LBS_NOTIFY | LBS_MULTIPLESEL | LBS_NOINTEGRALHEIGHT | WS_VSCROLL | WS_BORDER |
							WS_TABSTOP, 10, y, W - 20, 200, FT_LIST, NULL);
	for (const MarsFeature &f : s->feats.f)
	    SendMessageW (flist, LB_ADDSTRING, 0, (LPARAM)vw_latin (f.name).c_str());
	setList();
	y += 208;

	static const struct { const char *label; int id; const char *tip; } b[NB] = {
	    {"Ok", FT_OK, "Draw the chosen features and close this dialog"},
	    {"Apply", FT_APPLY, "Draw the chosen features"},
	    {"Toggle", FT_TOGGLE, "Swap features on/off"},
	    {"All", FT_ALL, "Turn all features on"},
	    {"None", FT_NONE, "Turn all features off"},
	    {"Close", FT_CLOSE, "Close this dialog"},
	};
	const int bw = (W - 20)/(NB + 1);
	for (int i = 0; i < NB; i++)
	    vw_control (feat, L"BUTTON", b[i].label, BS_PUSHBUTTON | WS_TABSTOP, 10 + i*bw, y, bw - 4, 24, b[i].id, b[i].tip);
	dlg::helpButton (feat, 10 + NB*bw, y, bw - 4, 24, "Mars_features");
	vw_fit (feat, W, y + 32);
}

void
MarsWin::setList ()
{
	SendMessageW (flist, WM_SETREDRAW, FALSE, 0);
	for (size_t i = 0; i < s->selected.size(); i++)
	    SendMessageW (flist, LB_SETSEL, s->selected[i] ? TRUE : FALSE, (LPARAM)i);
	SendMessageW (flist, LB_SETTOPINDEX, 0, 0);
	SendMessageW (flist, WM_SETREDRAW, TRUE, 0);
	InvalidateRect (flist, NULL, TRUE);
}

} // namespace

ViewWin *
marswin (void)
{
	static MarsWin w;

	return (&w);
}
