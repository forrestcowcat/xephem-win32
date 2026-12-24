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
/* moonwin_w.cpp: the Moon view's windows of the Windows interface (moonmenu.cpp's widgets and
 * callbacks); the drawing is moonscene_w.cpp's.  53, requested by Forrest Cowcat.
 */

#include "w32.h"	/* first: see there */

#include <stdio.h>
#include <string.h>

#include <algorithm>

#include <cowkit_motif/Xm/ScrolledW_win32.h>
#include "db.h"
#include "datawins_w.h"
#include "host.h"
#include "mainmodel.h"
#include "moonscene_w.h"
#include "xedata.h"
#include "dlg_w.h"
#include "tools_w.h"
#include "printwin_w.h"
#include "viewwin_w.h"

using namespace cowkit::motif;

namespace {

enum { MO_PRINT = 100, MO_ANN, MO_FS, MO_ESHINE, MO_ANIM, MO_FORGET, MO_ML, MO_CLOSE, MO_CRAFT, MO_LABELS, MO_SKY, MO_UMBRA,
    MO_FLIPTB, MO_FLIPLR, MO_GRID, MO_INFO, MO_HELP, MO_LIST = 150, MO_SCALE = 160 };	/* MO_SCALE + shrink */
enum { DI_CLOSE = 200, DI_APPLY, DI_SCALE, LO_LIST, LO_ANN };
enum { PU_LABEL = 1, PU_COPY, PU_LO, PU_FAV };

const double MOVIE_STEPSZ = 2., MOVIE_SSTEPSZ = 1./60;	/* hours; the second with stars */

class MoonWin : public ViewWin
{
    public:
	MoonWin () : ViewWin("Moon", "MoonViewUp") {}

	void update (Now *np, int how_much) override;
	void newres (void) override;
	void newdb (int appended) override;

    protected:
	void create (void) override;
	void command (int id) override;
	void popdown (void) override;
	LRESULT message (UINT m, WPARAM w, LPARAM l, bool &done) override;

    private:
	std::unique_ptr<MoonScene> s;
	int scale[MoonScene::MAXSHRINK + 1] = {0};	/* the Scale menu's toggles, by shrink */
	HWND names = NULL;
	HWND info = NULL, title = NULL, num[MoonScene::NINFO] = {NULL}, date = NULL;
	HWND es = NULL, esscale = NULL;
	HWND lo = NULL, losw = NULL, loda = NULL, lolist = NULL, loann = NULL, locredit = NULL, loclose = NULL;
	XCanvas lopic;
	VRJpeg lojpg;

	Now *now (void) { return (&mainmodel().now); }
	void show (void) { win32::drawingAreaShow (area); }
	void redo (void);
	void input (const win32::DrawingInput &e);
	void setshrink (void);
	void listed (int dblclick);
	void makeInfo (void);
	void fillInfo (bool cursor);
	void makeEshine (void);
	FILE *loopen (const std::string &base);
	void loshow (const MoonDB *mp);
	void loload (void);
};

/* the numbers' names for the tools (XmNuserData), by MoonScene::number's order */
static const char *const moonfields[MoonScene::NINFO] = {NULL, NULL, "Moon.SunAlt", NULL, NULL, NULL, NULL, "Moon.SunRiseLng",
    "Moon.SubSolLat", "Moon.LibrLat", "Moon.LibrLong", "Moon.LibrLimb", "Moon.LibrTilt", "Moon.Age"};

void
MoonWin::create ()
{
	std::string err;

	s = std::make_unique<MoonScene>();
	if (!s->load (err)) {		/* tried again next time */
	    s.reset();
	    xehost().message (1, err.c_str());
	    return;
	}
	for (int i = 1; i <= MoonScene::MAXSHRINK; i++)
	    scale[i] = i == s->shrink;
	std::vector<ViewMenu> m = {
	    {"&Control", {
		{"&Print...", "Print the current Moon map", MO_PRINT, NULL, 0, 0},
		{"&User annotation...", "Open window to create and manage your own annotation", VW_ANNOT, NULL, 0, 0},
		{"&Field Stars...", "Define where GSC and PPM catalogs are to be found", MO_FS, NULL, 0, 0},
		{"Set &Earthshine...", "Display a dialog to set brightness of dark half of moon", MO_ESHINE, NULL, 0, 0},
		{"&Animation demo", "Start/Stop a fun time-lapse animation", MO_ANIM, NULL, 0, 0},
		{"Forget &labels", "Forget all non-spacecraft labels added to the map", MO_FORGET, NULL, 0, 0},
		{"Add to &movie...\tCtrl+M", "Add lunar image to movie loop", VW_MOVIE, NULL, 0, 0},
		{NULL, NULL, 0, NULL, 0, 0},
		{"&Close", "Close this and all supporting dialogs", MO_CLOSE, NULL, 0, 0}}},
	    {"&View", {
		{"&Spacecraft", "Label each Spacecraft landing site", MO_CRAFT, &s->spacecraft, 0, 0},
		{"L&abels", "Whether to display selected labels", MO_LABELS, &s->labels, 0, 0},
		{"Sky &background", "When on, sky will include database objects and Field Stars", MO_SKY, &s->skybkg, 0, 0},
		{"{Pen}&Umbra", "Display edges of Earth shadow (if near a lunar eclipse)", MO_UMBRA, &s->umbra, 0, 0},
		{"&Flip T/B", "Flip map top-to-bottom", MO_FLIPTB, &s->flip_tb, 0, 0},
		{"Flip &L/R", "Flip map left-to-right", MO_FLIPLR, &s->flip_lr, 0, 0},
		{"&Grid", "Overlay 15 degree grid and mark Sub-Earth location", MO_GRID, &s->grid, 0, 0},
		{NULL, NULL, 0, NULL, 0, 0},
		{"&More info...", "Display additional information", MO_INFO, NULL, 0, 0}}},
	    {"&Scale", {
		{"Scale &6 X", "Set the image size", MO_SCALE + 1, &scale[1], 1, 0},
		{"Scale &3 X", "Set the image size", MO_SCALE + 2, &scale[2], 1, 0},
		{"Scale &2 X", "Set the image size", MO_SCALE + 3, &scale[3], 1, 0},
		{"Scale &1 X", "Set the image size", MO_SCALE + 6, &scale[6], 1, 0}}},
	    {"&Help", {
		{"&Intro...", NULL, MO_HELP, NULL, 0, 0},
		{"on &Mouse...", NULL, MO_HELP + 1, NULL, 0, 0},
		{"on &Control...", NULL, MO_HELP + 2, NULL, 0, 0},
		{"on &View...", NULL, MO_HELP + 3, NULL, 0, 0},
		{"on &Scale...", NULL, MO_HELP + 4, NULL, 0, 0},
		{"on &Lunar Orbiter...", NULL, MO_HELP + 5, NULL, 0, 0}}},
	};
	makeWindow ("xephem Moon view", m, 585, 470);
	vw_help (hwnd, MO_HELP, "Moon");
	vw_help (hwnd, MO_HELP + 1, "Moon_mouse");
	vw_help (hwnd, MO_HELP + 2, "Moon_control");
	vw_help (hwnd, MO_HELP + 3, "Moon_view");
	vw_help (hwnd, MO_HELP + 4, "Moon_scale");
	vw_help (hwnd, MO_HELP + 5, "Moon_lo");

	/* m_fillSL: the names, sorted */
	std::vector<const char *> n;
	for (int i = 0; i < s->lv.nmoondb; i++)
	    n.push_back (s->lv.moondb[i].name);
	std::sort (n.begin(), n.end(), [] (const char *a, const char *b) { return (strcmp (a, b) < 0); });
	names = vw_control (hwnd, L"LISTBOX", "", LBS_NOTIFY | LBS_NOINTEGRALHEIGHT | WS_VSCROLL | WS_BORDER, 0, 0, 0, 0, MO_LIST, NULL);
	for (const char *p : n)
	    SendMessageW (names, LB_ADDSTRING, 0, (LPARAM)vw_latin (p).c_str());

	win32::DrawingAreaCallbacks cb;
	cb.resize = [this] (int, int) {
	    if (isUp())
		redo();
	};
	cb.input = [this] (const win32::DrawingInput &e) { input (e); };
	mapname = "MoonMap";
	makeScrolledBody (&s->main, cb, s->width(), s->height(), names, 170);
	win32::scrolledWindowCenter (scrolled);
}

/* m_redraw */
void
MoonWin::redo ()
{
	s->redraw (now());
	show();
	stamp (vr_timestamp (now()));
	fillInfo (true);
}

/* 66: *_newres */
void
MoonWin::newres ()
{
	if (!s)
	    return;
	s->colors();
	if (hwnd)
	    update (&mainmodel().now, 1);
}

void
MoonWin::update (Now *, int)
{
	if (!hwnd || (!isUp() && !fieldhub().ison()))
	    return;
	if (isUp())
	    redo();
	else
	    s->info (now());
	/* 63: what the tools may want */
	for (int i = 0; i < MoonScene::NINFO; i++)
	    if (moonfields[i])
		fieldhub().log (moonfields[i], s->number (i));
}

/* m_newdb */
void
MoonWin::newdb (int)
{
	if (isUp() && s->skybkg)
	    redo();
}

void
MoonWin::popdown ()
{
	s->stars.clear();
	for (HWND h : {es, info, lo})
	    if (h)
		ShowWindow (h, SW_HIDE);
	/* stop movie that might be running */
	mainmodel().movieloop (0.0);
}

/* m_shrink */
void
MoonWin::setshrink ()
{
	std::string err;

	if (!s->load (err)) {
	    xehost().message (1, err.c_str());
	    return;
	}
	win32::scrolledWindowSetWork (scrolled, area, s->width(), s->height());	/* draws */
	win32::scrolledWindowCenter (scrolled);
}

void
MoonWin::command (int id)
{
	if (id == MO_PRINT) {		/* 67 */
	    print_ask ("Moon View", [this] (PSOut &out) { s->print (out); },
		[this] () { return (isUp()); }, "Moon must be open to print.");
	    return;
	}
	if (id > MO_SCALE && id <= MO_SCALE + MoonScene::MAXSHRINK) {
	    if (id - MO_SCALE != s->shrink) {
		s->shrink = id - MO_SCALE;
		setshrink();
	    }
	    return;
	}
	switch (id) {
	case MO_FS:
	    fs_open();
	    return;
	case MO_CLOSE:
	    close();
	    break;
	case MO_ANIM:
	    mainmodel().movieloop (s->skybkg ? MOVIE_SSTEPSZ : MOVIE_STEPSZ);
	    break;
	case MO_FORGET:
	    /* turn off all persistent label flags then redraw to erase */
	    for (int i = 0; i < s->lv.nmoondb; i++)
		s->lv.moondb[i].pl = 0;
	    redo();
	    break;
	case MO_ESHINE:
	    if (!es)
		makeEshine();
	    ShowWindow (es, IsWindowVisible (es) ? SW_HIDE : SW_SHOW);
	    break;
	case MO_INFO:
	    if (!info)
		makeInfo();
	    fillInfo (true);
	    ShowWindow (info, SW_SHOW);
	    break;
	/* what only adds to the picture is drawn over it, as m_option_cb does */
	case MO_GRID:
	    if (s->grid) {
		s->addgrid();
		show();
	    } else
		redo();
	    break;
	case MO_UMBRA:
	    if (s->umbra) {
		s->addumbra (now());
		show();
	    } else
		redo();
	    break;
	case MO_CRAFT:
	case MO_LABELS:
	    if (id == MO_CRAFT ? s->spacecraft : s->labels) {
		s->addlabels();
		show();
	    } else
		redo();
	    break;
	case MO_SKY:
	    redo();
	    break;
	case MO_FLIPTB:
	case MO_FLIPLR:
	    if (!s->flipped (id == MO_FLIPTB))
		checks();
	    redo();
	    break;
	}
}

LRESULT
MoonWin::message (UINT m, WPARAM w, LPARAM l, bool &done)
{
	if (m == WM_COMMAND && l && LOWORD (w) == MO_LIST) {
	    done = true;
	    if (HIWORD (w) == LBN_SELCHANGE || HIWORD (w) == LBN_DBLCLK)
		listed (HIWORD (w) == LBN_DBLCLK);
	}
	return (0);
}

std::string
lbtext (HWND lb)
{
	int i = (int)SendMessageW (lb, LB_GETCURSEL, 0, 0);
	std::string r;

	if (i < 0)
	    return (r);
	std::wstring t ((size_t)SendMessageW (lb, LB_GETTEXTLEN, (WPARAM)i, 0) + 1, 0);
	SendMessageW (lb, LB_GETTEXT, (WPARAM)i, (LPARAM)&t[0]);
	for (wchar_t c : t)
	    if (c)
		r += (char)c;
	return (r);
}

/* m_select_cb: toggle label, and display if double-clicked */
void
MoonWin::listed (int dblclick)
{
	std::string name = lbtext (names);
	LunarView &lv = s->lv;

	for (MoonDB *mp = lv.moondb; mp < &lv.moondb[lv.nmoondb]; mp++) {
	    if (name != mp->name)
		continue;
	    if (dblclick) {
		/* display lunar orbiter image if any */
		loshow (mp);
	    } else {
		mp->pl ^= 1;
		if (mp->pl) {
		    if (!s->labels) {
			s->labels = 1;
			checks();
		    }
		    s->addlabels();
		    show();
		} else
		    redo();		/* to erase */
	    }
	    break;
	}
}

/* m_pointer_eh: the magnifying glass and the popups */
void
MoonWin::input (const win32::DrawingInput &e)
{
	bool b1p = e.type == win32::DrawingInput::ButtonPress && e.button == 1;
	bool b1r = e.type == win32::DrawingInput::ButtonRelease && e.button == 1;
	bool m1 = e.type == win32::DrawingInput::Motion && (e.state & 0x100);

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
	    double lt, lg;
	    if (b1r)
		s->noglass();
	    else if (!hand.down)
		s->glass (e.x, e.y);
	    show();
	    bool on = s->where (e.x, e.y, &lt, &lg);		/* m_reportloc */
	    if (on) {
		s->lv.minfo.curlt = lt;
		s->lv.minfo.curlg = lg;
		s->info (now());
		if (info)
		    vw_settext (title, "User cursor:");
	    }
	    fillInfo (on);
	    return;
	}
	if (e.type != win32::DrawingInput::ButtonPress || e.button != 3)
	    return;

	/* m_popup */
	std::vector<ViewPopLine> l;
	if (!s->over (e.x, e.y)) {
	    Obj *op = s->sky (e.x, e.y);
	    if (!op)
		return;
	    char buf[32];
	    snprintf (buf, sizeof(buf), "Mag: %.2f", get_mag(op));
	    l.push_back (ViewPopLine {op->o_name, 0, -1});
	    l.push_back (ViewPopLine {buf, 0, -1});
	    l.push_back (ViewPopLine {"", 0, -1});
	    l.push_back (ViewPopLine {"Add to Favorites", PU_FAV, -1});
	    if (popup (area, e.x, e.y, l) == PU_FAV)
		xehost().favAdd (op);
	    return;
	}
	MoonDB *mp = s->feature (e.x, e.y);
	for (const std::string &t : s->popup (now(), mp, e.x, e.y))
	    l.push_back (ViewPopLine {t, 0, -1});
	if (mp) {
	    l.push_back (ViewPopLine {"", 0, -1});
	    l.push_back (ViewPopLine {"Label", PU_LABEL, mp->pl != 0});
	    l.push_back (ViewPopLine {"Set info table", PU_COPY, -1});
	    FILE *fp = mp->nlofiles > 0 ? loopen ("IV-130-H1") : NULL;		/* mlo_installed */
	    if (fp) {
		fclose (fp);
		l.push_back (ViewPopLine {"Lunar Orbiter image", PU_LO, -1});
	    }
	}
	switch (popup (area, e.x, e.y, l)) {
	case PU_LABEL:
	    mp->pl = !mp->pl;
	    if (mp->pl) {
		s->addlabels();
		show();
	    } else
		redo();
	    break;
	case PU_COPY:
	    (void) lv_xy2ll (s->lv, mp->x, mp->y, &s->lv.minfo.curlt, &s->lv.minfo.curlg);
	    s->info (now());
	    if (!info)
		makeInfo();
	    vw_settext (title, mp->name);
	    fillInfo (true);
	    ShowWindow (info, SW_SHOW);
	    break;
	case PU_LO:
	    loshow (mp);
	    /* set label just to be helpful */
	    mp->pl = 1;
	    s->addlabels();
	    show();
	    break;
	}
}

/* m_create_msform */
void
MoonWin::makeInfo ()
{
	static const struct { const char *label, *tip; } it[MoonScene::NINFO] = {
	    {"Latitude +N:", "Selenographic latitude under cursor"},
	    {"Longitude +E:", "Selenographic longitude under cursor"},
	    {"Sun altitude:", "Sun angle above horizon as seen from location under cursor"},
	    {"Next Sunrise:", "Time of next sunrise as seen from location under cursor"},
	    {" ", "Date of next sunrise as seen from location under cursor"},
	    {"Next Sunset:", "Time of next sunset as seen from location under cursor"},
	    {" ", "Date of next sunset as seen from location under cursor"},
	    {"Sunrise Long:", "Selenographic longitude where sun is now rising"},
	    {"Subsolar Lat:", "Selenographic latitude at which sun is directly overhead"},
	    {"Libr in Lat:", "Current tilt in latitude from nominal `face-on' direction, + Lunar N"},
	    {"Libr in Long:", "Current tilt in longitude from nominal `face-on' direction, + Lunar E"},
	    {"Limb angle:", "Limb angle nearest Earth, + Lunar W of N"},
	    {"Tilt:", "Degrees by which nominal face is tilted towards Earth"},
	    {"Age:", "Days since new moon"},
	};
	const int W = 240;
	int y = 8;

	info = vw_window (hwnd, "xephem Moon info", WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_CLIPCHILDREN, W, 100,
	    [this] (HWND, UINT m, WPARAM w, LPARAM, bool &done) -> LRESULT {
		if (m == WM_COMMAND && (LOWORD (w) == DI_CLOSE || LOWORD (w) == IDCANCEL)) {
		    ShowWindow (info, SW_HIDE);
		    done = true;
		}
		return (0);
	    });
	auto line = [&] () {
	    vw_control (info, L"STATIC", "", SS_ETCHEDHORZ, 6, y + 2, W - 12, 2, 0, NULL);
	    y += 12;
	};
	title = vw_control (info, L"STATIC", "", 0, 10, y, W - 20, 16, 0, NULL);
	y += 20;
	for (int i = 0; i < MoonScene::NINFO; i++) {
	    if (i == MoonScene::SRLNG)
		line();
	    vw_control (info, L"STATIC", it[i].label, 0, 10, y, 110, 16, 0, NULL);
	    num[i] = vw_control (info, L"STATIC", "", SS_RIGHT, 120, y, W - 130, 16, 0, it[i].tip);
	    if (moonfields[i])
		dlg::field (num[i], [i] () { return (std::string (moonfields[i])); });
	    y += 20;
	}
	line();
	date = vw_control (info, L"STATIC", "", SS_CENTER, 0, y, W, 16, 0, "Date and Time for which data are computed");
	y += 20;
	line();
	vw_control (info, L"BUTTON", "Close", BS_PUSHBUTTON | WS_TABSTOP, W/2 - 40, y, 80, 24, DI_CLOSE, "Close this dialog");
	vw_fit (info, W, y + 32);
}

/* m_pinfo; cursor: the pointer is on the Moon */
void
MoonWin::fillInfo (bool cursor)
{
	if (!info)
	    return;
	for (int i = 0; i < MoonScene::NINFO; i++)
	    if (cursor || i >= MoonScene::SRLNG)
		vw_settext (num[i], s->number (i).s);
	    else
		vw_settext (num[i], "");
	vw_settext (date, vr_timestamp (now()));
}

/* m_create_esform */
void
MoonWin::makeEshine ()
{
	const int W = 280;
	win32::ScaleArgs a;
	int y = 8;

	es = vw_window (hwnd, "xephem Earthshine setup", WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_CLIPCHILDREN, W, 100,
	    [this] (HWND, UINT m, WPARAM w, LPARAM, bool &done) -> LRESULT {
		if (m == WM_COMMAND && (LOWORD (w) == DI_CLOSE || LOWORD (w) == IDCANCEL)) {
		    ShowWindow (es, SW_HIDE);
		    done = true;
		} else if (m == WM_COMMAND && LOWORD (w) == DI_APPLY) {
		    redo();
		    done = true;
		}
		return (0);
	    });
	vw_control (es, L"STATIC", "Earthshine Factor", SS_CENTER, 0, y, W, 16, 0, NULL);
	y += 20;
	a.vertical = false;
	a.maximum = LV_ESHINEF;
	a.value = s->eshine;
	a.multiple = 1;
	a.showValue = true;
	a.tip = L"Set to desired relative Earthshine brightness";
	a.drag = a.valueChanged = [this] (int v) { s->eshine = v; };	/* what the next drawing uses */
	esscale = win32::createScale (es, DI_SCALE, a);
	SendMessageW (esscale, WM_SETFONT, (WPARAM)vw_font(), FALSE);
	int t = win32::scaleThickness (esscale);
	MoveWindow (esscale, 10, y, W - 20, t, FALSE);
	y += t + 10;
	vw_control (es, L"BUTTON", "Apply", BS_PUSHBUTTON | WS_TABSTOP, W/2 - 90, y, 80, 24, DI_APPLY, "Make it so");
	vw_control (es, L"BUTTON", "Close", BS_PUSHBUTTON | WS_TABSTOP, W/2 + 10, y, 80, 24, DI_CLOSE, "Close this dialog");
	vw_fit (es, W, y + 32);
}

/* mlo_open: a lunar orbiter picture by its base name (they are not part of XEphem's distribution) */
FILE *
MoonWin::loopen (const std::string &base)
{
	bool ann = loann ? SendMessageW (loann, BM_GETCHECK, 0, 0) == BST_CHECKED : vr_flag ({"MoonLO", "Overlay", "set"});
	std::string fn = std::string (getShareDir()) + "/lo/" + (ann ? "amg/" : "img/") + base + ".jpg";

	return (fopen (fn.c_str(), "rb"));
}

/* mlo_create_shell, mlo_load */
void
MoonWin::loshow (const MoonDB *mp)
{
	FILE *fp = loopen ("IV-130-H1");

	if (!fp)
	    return;
	fclose (fp);
	if (!lo) {
	    lo = vw_window (hwnd, "xephem Lunar Orbiter view", WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_THICKFRAME | WS_CLIPCHILDREN,
		vr_int ({"MoonLO", "width"}, 500), vr_int ({"MoonLO", "height"}, 600),
		[this] (HWND, UINT m, WPARAM w, LPARAM l, bool &done) -> LRESULT {
		    if (m == WM_SIZE && loclose) {
			int W = LOWORD (l), H = HIWORD (l);
			MoveWindow (lolist, W - 150, H - 80, 140, 70, TRUE);
			MoveWindow (loclose, 20, H - 40, 80, 24, TRUE);
			MoveWindow (loann, 120, H - 40, 160, 24, TRUE);
			MoveWindow (locredit, 0, H - 122, W, 34, TRUE);
			MoveWindow (losw, 0, 0, W, H - 128, TRUE);
			done = true;
		    } else if (m == WM_COMMAND && (LOWORD (w) == DI_CLOSE || LOWORD (w) == IDCANCEL)) {
			ShowWindow (lo, SW_HIDE);
			done = true;
		    } else if (m == WM_COMMAND && ((LOWORD (w) == LO_LIST && HIWORD (w) == LBN_SELCHANGE) || LOWORD (w) == LO_ANN)) {
			loload();
			if (LOWORD (w) == LO_LIST)
			    win32::scrolledWindowCenter (losw);
			done = true;
		    }
		    return (0);
		});
	    losw = win32::createScrolledWindow (lo, 1);
	    win32::DrawingAreaCallbacks cb;
	    cb.resize = [this] (int w, int h) {
		std::vector<uint32_t> px;
		if (w != lojpg.w || h != lojpg.h)
		    return;
		for (unsigned char p : lojpg.pix)
		    px.push_back ((uint32_t)lojpg.r[p] << 16 | (uint32_t)lojpg.g[p] << 8 | lojpg.b[p]);
		lopic.putImage (XPen(), 0, 0, w, h, px.data());
	    };
	    loda = win32::createDrawingArea (losw, 2, &lopic, cb);
	    lolist = vw_control (lo, L"LISTBOX", "", LBS_NOTIFY | WS_VSCROLL | WS_BORDER | WS_TABSTOP, 0, 0, 0, 0, LO_LIST, NULL);
	    loann = vw_control (lo, L"BUTTON", "Overlay annotation", BS_AUTOCHECKBOX | WS_TABSTOP, 0, 0, 0, 0, LO_ANN, NULL);
	    SendMessageW (loann, BM_SETCHECK, vr_flag ({"MoonLO", "Overlay", "set"}) ? BST_CHECKED : BST_UNCHECKED, 0);
	    dlg::keep ({"MoonLO", "Overlay", "set"}, loann);
	    vw_keepgeo (lo, "MoonLO");
	    locredit = vw_control (lo, L"STATIC", "Lunar Orbiter images used by permission of\nLunar and Planetary Institute, "
						    "http://www.lpi.usra.edu", SS_CENTER, 0, 0, 0, 0, 0, NULL);
	    loclose = vw_control (lo, L"BUTTON", "Close", BS_PUSHBUTTON | WS_TABSTOP, 0, 0, 0, 0, DI_CLOSE, NULL);
	    RECT r;
	    GetClientRect (lo, &r);
	    SendMessageW (lo, WM_SIZE, 0, MAKELPARAM (r.right, r.bottom));
	}
	SendMessageW (lolist, LB_RESETCONTENT, 0, 0);
	for (int i = 0; i < mp->nlofiles; i++)
	    SendMessageW (lolist, LB_ADDSTRING, 0, (LPARAM)vw_latin (mp->lofiles[i]).c_str());
	SendMessageW (lolist, LB_SETCURSEL, 0, 0);	/* select first image and show it */
	ShowWindow (lo, SW_SHOW);
	loload();
	win32::scrolledWindowCenter (losw);
}

/* mlo_load_image */
void
MoonWin::loload ()
{
	std::string base = lbtext (lolist), err;
	FILE *fp = base.empty() ? NULL : loopen (base);

	if (base.empty())
	    return;
	if (!fp) {
	    xehost().message (1, (base + ".jpg:\n" + syserrstr()).c_str());
	    return;
	}
	fclose (fp);
	std::string fn = std::string (getShareDir()) + "/lo/" + (SendMessageW (loann, BM_GETCHECK, 0, 0) == BST_CHECKED ? "amg/" : "img/") +
									base + ".jpg";
	VRJpeg j;
	if (!vr_jpeg (fn, j, err)) {
	    xehost().message (1, err.c_str());
	    return;
	}
	lojpg = j;
	lopic.resize (0, 0);		/* so the area draws even if the size is the same */
	win32::scrolledWindowSetWork (losw, loda, j.w, j.h);
	SendMessageW (loda, WM_SIZE, 0, MAKELPARAM (j.w, j.h));
	win32::drawingAreaShow (loda);
}

} // namespace

ViewWin *
moonwin (void)
{
	static MoonWin w;

	return (&w);
}
