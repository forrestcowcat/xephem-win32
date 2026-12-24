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
/* skydlg_w.cpp: the windows around the Sky View in the Windows interface: filter (skyfiltmenu.cpp),
 * horizon (hznmenu.cpp), eyepieces (skyeyep.cpp), history (skyhist.cpp).  57, requested by Forrest
 * Cowcat.
 */

#include "w32.h"	/* first: see there */

#include <math.h>
#include <string.h>

#include <algorithm>

#include <cowkit_motif/Xm/Theme_win32.h>
#include "dlg_w.h"
#include "eyeps_w.h"
#include "hznprof_w.h"
#include "host.h"
#include "preferences.h"
#include "xedata.h"
#include "skywin_w.h"

using namespace cowkit::motif;
using namespace dlg;

/* a window of ours: popdown() hides it.  res: its x and y */
HWND
SkyWin::dialog (const char *title, const char *r, int cw, int ch, const VWProc &fn)
{
	HWND w = vw_window (hwnd, title, WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_CLIPCHILDREN, cw, ch, fn);
	std::string x = vr_res ({r, "x"}), y = vr_res ({r, "y"});

	if (!x.empty() && !y.empty())
	    SetWindowPos (w, NULL, atoi (x.c_str()), atoi (y.c_str()), 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
	dialogs.push_back (w);
	vw_keepgeo (w, r);
	return (w);
}

void
SkyWin::up (HWND w)
{
	ShowWindow (w, SW_SHOW);
	SetForegroundWindow (w);
}

bool
SkyWin::ask (const std::string &q)
{
	return (pref_get (PREF_CONFIRM) != PREF_CONFIRMON ||
	    dlg::ask (GetActiveWindow() ? GetActiveWindow() : hwnd, q, {"Yes", "No"}, 1) == 0);	/* 72: in the theme */
}

void
SkyWin::later (const char *what, int round)
{
	std::string t = std::string (what) + ": not in the Windows interface yet (planned for release " + std::to_string (round) + ").";

	tip (t.c_str());
	host_msg (0, "%s", t.c_str());
}

/* ---- the filter ---- */

enum { FI_OK = 10, FI_APPLY, FI_TOGGLE, FI_ALL, FI_RESET, FI_CLOSE, FI_HELP, FI_SCALE = 30, FI_CAT = 40, FI_ITEM = 100 };
static const int BMAGLIMIT = -28, FMAGLIMIT = 30, MAXMAGSTP = 30;	/* skyfiltmenu.cpp's */
static const int FSYM = 17;			/* the symbols' pictures */

/* svf_create */
void
SkyWin::makeFilter ()
{
	if (filt)
	    return;
	const int M = 10, CW = 214, RH = 19;
	const std::vector<SkyFilterCat> &cats = skyfilters();

	filt = dialog ("xephem Sky view Filter", "SkyFilter", 2*CW + 3*M, 300,
	    [this] (HWND, UINT m, WPARAM w, LPARAM, bool &done) -> LRESULT {
		if (m == WM_COMMAND && HIWORD (w) == BN_CLICKED) {
		    done = true;
		    filterCmd (LOWORD (w));
		}
		return (0);
	    });

	int id = FI_ITEM, by = 0;
	static const struct { const char *name; const wchar_t *tip; int col; } sc[4] = {
	    {"Stars Lim Mag", L"Faint limit for stars.", 1},
	    {"Sol Sys Lim Mag", L"Faint limit for solar system objects", 0},
	    {"Deep Sky Lim Mag", L"Faint limit for deep sky objects.", 1},
	    {"Mag dot step", L"Select magnitude change for each dot size step", 0}};
	for (int col = 0; col < 2; col++) {
	    int x = M + col*(CW + M), y = M;
	    size_t half = cats.size()/2;
	    for (size_t c = col ? half : 0; c < (col ? cats.size() : half); c++) {
		vw_control (filt, L"STATIC", cats[c].title, LB, x, y, CW - 66, 20, 0, cats[c].tip);
		vw_control (filt, L"BUTTON", "Toggle", PB, x + CW - 62, y, 62, 20, FI_CAT + (int)c,
								"Toggle all selections in this category");
		y += 23;
		for (size_t i = 0; i < cats[c].items.size(); i++) {
		    int ix = x + (int)(i % 2)*(CW/2), iy = y + (int)(i/2)*RH;
		    fsyms.push_back (vw_control (filt, L"STATIC", "", SS_BITMAP, ix, iy, FSYM, FSYM, 0, NULL));
		    vw_control (filt, L"BUTTON", cats[c].items[i].label, CB, ix + FSYM + 3, iy, CW/2 - FSYM - 5, RH - 1, id++, NULL);
		}
		y += (int)(cats[c].items.size() + 1)/2*RH + 8;
	    }
	    for (int k = 0; k < 4; k++) {
		if (sc[k].col != col)
		    continue;
		int kk = k;
		fscale[k] = scale (filt, FI_SCALE + k, k == 3 ? 1 : BMAGLIMIT, k == 3 ? MAXMAGSTP : FMAGLIMIT, 1, true, k != 3,
		    sc[k].tip, [this, kk] (int) {
			if (kk != 3 && s->want_automag) {	/* svf_magdrag_cb: by hand from now on */
			    s->amagoff();
			    fillTools();
			    fillOptions();
			}
		    });
		int th = win32::scaleThickness (fscale[k]);
		MoveWindow (fscale[k], x, y, CW, th, FALSE);
		vw_control (filt, L"STATIC", sc[k].name, LB, x, y + th, CW, 16, 0, NULL);
		y += th + 22;
	    }
	    by = std::max (by, y);
	}
	static const struct { const char *label, *tip; } b[] = {
	    {"Ok", "Apply changes and close"},
	    {"Apply", "Apply changes and stay up"},
	    {"Toggle", "Toggle all selections on->off and off->on"},
	    {"All", "Turn all selections on"},
	    {"Reset", "Restore settings to what is now in effect"},
	    {"Close", "Make no changes and close"},
	    {"Help", "Display additional information"}};
	int bw = (2*CW + M - 6*4)/7;
	for (int i = 0; i < 7; i++)
	    vw_control (filt, L"BUTTON", b[i].label, PB, M + i*(bw + 4), by, bw, 24, FI_OK + i, b[i].tip);
	vw_help (filt, FI_HELP, "SkyView_filter");
	vw_fit (filt, 2*CW + 3*M, by + 24 + M);
	filterSymbols();
	fillFilter (true);
}

/* svf_da_exp_cb: what each kind looks like in the map */
void
SkyWin::filterSymbols ()
{
	size_t n = 0;
	const win32::Theme *t = win32::theme();
	auto rgb = [] (COLORREF c) { return ((uint32_t)GetRValue (c) << 16 | (uint32_t)GetGValue (c) << 8 | GetBValue (c)); };
	XPen bg, fg;

	if (!filt)
	    return;
	bg.fg = rgb (t ? t->window : GetSysColor (COLOR_BTNFACE));
	fg.fg = rgb (t ? t->text : GetSysColor (COLOR_BTNTEXT));
	for (const SkyFilterCat &c : skyfilters())
	    for (const SkyFilterItem &i : c.items) {
		XCanvas cv (FSYM, FSYM);
		Obj o;
		memset (&o, 0, sizeof(o));
		o.o_type = (unsigned char)i.type;
		if (i.type == BINARYSTAR)
		    o.b_nbp = 1;	/* it wants to see something */
		else if (i.type == FIXED) {
		    o.f_class = (char)i.cls;
		    set_ratio (&o, 2, 1);
		    set_pa (&o, PI/2);
		} else if (i.type == PLANET)
		    o.s_phase = 100;
		cv.fillRectangle (bg, 0, 0, FSYM, FSYM);
		s->symbol (cv, fg, &o, FSYM/2 - 1, FSYM/2 - 1, FSYM - 2);

		BITMAPINFO bi;
		ZeroMemory (&bi, sizeof(bi));
		bi.bmiHeader.biSize = sizeof(bi.bmiHeader);
		bi.bmiHeader.biWidth = FSYM;
		bi.bmiHeader.biHeight = -FSYM;
		bi.bmiHeader.biPlanes = 1;
		bi.bmiHeader.biBitCount = 32;
		HDC dc = GetDC (NULL);
		HBITMAP b = CreateDIBitmap (dc, &bi.bmiHeader, CBM_INIT, cv.pixels(), &bi, DIB_RGB_COLORS);
		ReleaseDC (NULL, dc);
		if (HGDIOBJ old = (HGDIOBJ)SendMessageW (fsyms[n++], STM_SETIMAGE, IMAGE_BITMAP, (LPARAM)b))
		    DeleteObject (old);
	    }
}

/* svf_reset: the filter in effect.  Unless always: only if it changed since it was shown last, so
 * that what is being chosen here stays */
void
SkyWin::fillFilter (bool always)
{
	if (!filt || (!always && !memcmp (Fshown.type_table, s->F.type_table, sizeof(Fshown.type_table)) &&
		!memcmp (Fshown.fclass_table, s->F.fclass_table, sizeof(Fshown.fclass_table)) && Fshown.stmag == s->F.stmag &&
		Fshown.ssmag == s->F.ssmag && Fshown.dsmag == s->F.dsmag && Fshown.magstp == s->F.magstp))
	    return;
	Fshown = s->F;
	int id = FI_ITEM;
	for (const SkyFilterCat &c : skyfilters())
	    for (const SkyFilterItem &i : c.items)
		set (filt, id++, s->filterOn (i));
	win32::scaleSetValue (fscale[0], s->F.stmag);
	win32::scaleSetValue (fscale[1], s->F.ssmag);
	win32::scaleSetValue (fscale[2], s->F.dsmag);
	win32::scaleSetValue (fscale[3], s->F.magstp);
}

void
SkyWin::filterCmd (int id)
{
	const std::vector<SkyFilterCat> &cats = skyfilters();
	auto each = [&] (int cat, auto f) {	/* -1: all */
	    int i = FI_ITEM;
	    for (size_t c = 0; c < cats.size(); c++)
		for (const SkyFilterItem &it : cats[c].items) {
		    if (cat < 0 || cat == (int)c)
			f (it, i);
		    i++;
		}
	};
	auto toggle = [this] (const SkyFilterItem &, int i) { set (filt, i, !isset (filt, i)); };

	switch (id) {
	case FI_OK:
	case FI_APPLY:
	case IDOK:			/* svf_apply */
	    each (-1, [this] (const SkyFilterItem &it, int i) { s->filterSet (it, isset (filt, i)); });
	    s->setmaglimits (win32::scaleGetValue (fscale[0]), win32::scaleGetValue (fscale[1]), win32::scaleGetValue (fscale[2]),
							win32::scaleGetValue (fscale[3]));
	    Fshown = s->F;
	    if (id == FI_OK)
		ShowWindow (filt, SW_HIDE);
	    busy ([this] () { s->all(); });
	    break;
	case FI_TOGGLE: each (-1, toggle); break;
	case FI_ALL: each (-1, [this] (const SkyFilterItem &, int i) { set (filt, i, true); }); break;
	case FI_RESET: fillFilter (true); break;
	case FI_CLOSE:
	case IDCANCEL: ShowWindow (filt, SW_HIDE); break;
	default:
	    if (id >= FI_CAT && id < FI_CAT + (int)cats.size())
		each (id - FI_CAT, toggle);
	}
}

/* ---- the horizon ---- */

enum { HZ_CONST = 10, HZ_DISPL, HZ_FILE, HZ_NAME, HZ_BROWSE, HZ_SAVE, HZ_EDIT, HZ_CLOSE, HZ_HELP };

/* hzn_create */
void
SkyWin::makeHorizon ()
{
	if (hzn)
	    return;
	const int W = 330, M = 10, LW = 100;
	int y = M;

	horizon().start();
	hzn = dialog ("xephem Sky Horizon setup", "Horizon", W, 200,
	    [this] (HWND, UINT m, WPARAM w, LPARAM, bool &done) -> LRESULT {
		if (m == WM_COMMAND && HIWORD (w) == BN_CLICKED) {
		    done = true;
		    horizonCmd (LOWORD (w), HIWORD (w));
		} else if (m == WM_SHOWWINDOW && !w)
		    horizon().editing = false;		/* hzn_unmap_cb */
		return (0);
	    });
	vw_control (hzn, L"STATIC", "Define the local horizon:", LB, M, y, W - 2*M, 18, 0, NULL);
	y += 24;
	vw_control (hzn, L"BUTTON", "Constant \260:", RB | WS_GROUP, M, y, LW, 20, HZ_CONST, "Define horizon with one altitude at all azimuths");
	SendMessageW (vw_control (hzn, L"EDIT", horizon().displ.c_str(), ED | WS_GROUP, M + LW, y, 70, 21, HZ_DISPL,
	    "Angle of Horizon cutoff above local horizontal"), EM_SETLIMITTEXT, 20, 0);
	y += 28;
	vw_control (hzn, L"BUTTON", "File name:", RB, M, y, LW, 20, HZ_FILE, "Define horizon as a table of altitudes and azimuths");
	vw_control (hzn, L"EDIT", horizon().file.c_str(), ED | WS_GROUP, M + LW, y, W - 2*M - LW, 21, HZ_NAME,
	    "Name of file containing horizon table");
	y += 26;
	vw_control (hzn, L"BUTTON", "Browse...", PB | WS_GROUP, M + LW, y, 84, 23, HZ_BROWSE, "Select a file containing a horizon profile");
	vw_control (hzn, L"BUTTON", "Save", PB, M + LW + 90, y, 70, 23, HZ_SAVE, "Save current horizon drawing to the file");
	y += 32;
	vw_control (hzn, L"BUTTON", "Edit with mouse", CB, M + LW, y, 160, 20, HZ_EDIT, "Draw the horizon in the Sky View with the left mouse button");
	y += 30;
	vw_control (hzn, L"BUTTON", "Close", PB, W/2 - 90, y, 80, 24, HZ_CLOSE, "Close this window");
	vw_control (hzn, L"BUTTON", "Help", PB, W/2 + 10, y, 80, 24, HZ_HELP, "More info about this window");
	vw_help (hzn, HZ_HELP, "Horizon");
	vw_fit (hzn, W, y + 24 + M);
	fillHorizon();
}

void
SkyWin::fillHorizon ()
{
	if (!hzn)
	    return;
	set (hzn, HZ_CONST, horizon().usedispl != 0);
	set (hzn, HZ_FILE, !horizon().usedispl);
	set (hzn, HZ_EDIT, horizon().editing);
	if (GetFocus() != GetDlgItem (hzn, HZ_NAME))
	    vw_settext (GetDlgItem (hzn, HZ_NAME), horizon().file);
}

void
SkyWin::horizonCmd (int id, int)
{
	HorizonProfile &h = horizon();
	auto choose = [&] (int d) {		/* hzn_choose */
	    h.displ = text (GetDlgItem (hzn, HZ_DISPL));
	    h.file = text (GetDlgItem (hzn, HZ_NAME));
	    h.choose (d);
	    fillHorizon();
	    busy ([this] () { s->update(); });
	};
	auto mapOn = [this] () {		/* sv_hznOn: public service feature */
	    if (!s->want_hznmap) {
		s->want_hznmap = 1;
		busy ([this] () { s->option (&s->want_hznmap); });
	    }
	};

	switch (id) {
	case HZ_CONST: choose (1); break;
	case HZ_FILE: choose (0); break;
	case IDOK:				/* Enter, in either field */
	    if (GetFocus() == GetDlgItem (hzn, HZ_DISPL))
		choose (1);
	    else if (GetFocus() == GetDlgItem (hzn, HZ_NAME))
		choose (0);
	    break;
	case HZ_BROWSE:
	    {
		std::vector<std::string> n = files ({".hzn"});
		std::vector<ViewPopLine> l;
		for (size_t i = 0; i < n.size(); i++)
		    l.push_back (ViewPopLine {n[i], (int)i + 1, -1});
		if (l.empty())
		    l.push_back (ViewPopLine {"(no .hzn files)", 0, -1});
		if (int k = popup (GetDlgItem (hzn, HZ_BROWSE), 0, 23, l)) {
		    vw_settext (GetDlgItem (hzn, HZ_NAME), n[(size_t)k - 1]);
		    choose (0);
		    h.editing = false;
		    fillHorizon();
		    mapOn();
		}
	    }
	    break;
	case HZ_SAVE:
	    h.file = text (GetDlgItem (hzn, HZ_NAME));
	    h.save();
	    fillHorizon();
	    break;
	case HZ_EDIT:
	    h.editing = isset (hzn, HZ_EDIT);
	    if (h.editing) {
		mapOn();
		h.usedispl = 0;
		fillHorizon();
	    }
	    break;
	case HZ_CLOSE:
	case IDCANCEL: ShowWindow (hzn, SW_HIDE); break;
	}
}

/* ---- the eyepieces ---- */

enum { EY_LOCK = 10, EY_TELRAD, EY_ELL, EY_RECT, EY_SOLID, EY_OUTL, EY_W, EY_H, EY_A, EY_WL, EY_HL, EY_AL,
    EY_C1A = 30, EY_C1B, EY_C1R, EY_C1W, EY_C1H, EY_C2A = 40, EY_C2B, EY_C2C, EY_C2R, EY_C2W, EY_C2H,
    EY_ADD = 50, EY_LOADD, EY_SAVED, EY_DEFF, EY_LOADP, EY_SAVEP, EY_POSF, EY_DELALL, EY_CLOSE, EY_HELP,
    EY_DEL0 = 1000, EY_USE0 = 2000, EY_NAME0 = 3000 };

/* se_create_eyep_w */
void
SkyWin::makeEyep ()
{
	Eyepieces &e = eyepieces();

	if (e.start() && isUp())		/* it read eyepieces to show */
	    busy ([this] () { s->all(); });
	if (eyep)
	    return;
	const int W = 430, M = 10, IW = W - 2*M;
	int y = M;

	eyep = dialog ("xephem Eyepiece Setup", "SkyEyep", W, 500,
	    [this] (HWND, UINT m, WPARAM w, LPARAM, bool &done) -> LRESULT {
		if (m == WM_COMMAND) {
		    done = true;
		    eyepCmd (LOWORD (w), HIWORD (w));
		}
		return (0);
	    });
	auto head = [&] (const char *t) {
	    vw_control (eyep, L"STATIC", t, LB, M, y, IW, 18, 0, NULL);
	    y += 22;
	};
	auto rule = [&] () {
	    vw_control (eyep, L"STATIC", "", SS_ETCHEDHORZ, M/2, y + 2, W - M, 2, 0, NULL);
	    y += 9;
	};

	head ("Set next eyepiece size, angle, shape and style:");
	struct { HWND *w; int id, lid, max, v; const wchar_t *tip; } sc[3] = {
	    {&eyew, EY_W, EY_WL, Eyepieces::scaleMax(), e.wscale, L"Slide to desired width of eyepiece, D:M"},
	    {&eyeh, EY_H, EY_HL, Eyepieces::scaleMax(), e.hscale, L"Slide to desired height of eyepiece, D:M"},
	    {&eyea, EY_A, EY_AL, 360, e.pa, L"Rotation angle of eyepiece, from Z if Alt/Az else from NCP"}};
	for (int i = 0; i < 3; i++) {
	    vw_control (eyep, L"STATIC", "", LB, M, y, 78, 17, sc[i].lid, NULL);
	    *sc[i].w = scale (eyep, sc[i].id, 0, sc[i].max, sc[i].v, false, false, sc[i].tip, [this, i] (int v) {
		Eyepieces &p = eyepieces();
		(i == 0 ? p.wscale : i == 1 ? p.hscale : p.pa) = v;
		if (i < 2 && p.lock) {		/* slave the other one */
		    (i ? p.wscale : p.hscale) = v;
		    p.telrad = 0;
		}
		eyepSizes();
	    });
	    MoveWindow (*sc[i].w, M + 80, y, IW - 80, 17, FALSE);
	    y += 21;
	}
	y += 3;
	vw_control (eyep, L"BUTTON", "Lock W and H together", CB | WS_GROUP, M, y, IW, 19, EY_LOCK, "When on, width and height scales move as one");
	y += 20;
	vw_control (eyep, L"BUTTON", "Telrad circles of 0.5, 2 and 4\260 diameter", CB, M, y, IW, 19, EY_TELRAD,
	    "When on, next eyepiece will be 3 open circles matching the Telrad.");
	y += 24;
	vw_control (eyep, L"STATIC", "Shape:", LB, M, y, 50, 18, 0, NULL);
	vw_control (eyep, L"BUTTON", "Elliptical", RB | WS_GROUP, M + 50, y, 76, 18, EY_ELL, "Make the next eyepiece elliptical");
	vw_control (eyep, L"BUTTON", "Rectangular", RB, M + 128, y, 88, 18, EY_RECT, "Make the next eyepiece rectangular");
	vw_control (eyep, L"STATIC", "Style:", LB, M + 226, y, 42, 18, 0, NULL);
	vw_control (eyep, L"BUTTON", "Solid", RB | WS_GROUP, M + 268, y, 56, 18, EY_SOLID, "Make the next eyepiece solid");
	vw_control (eyep, L"BUTTON", "Outline", RB, M + 326, y, 70, 18, EY_OUTL, "Make the next eyepiece just a border");
	y += 24;
	rule();

	/* the calculators */
	head ("Field-of-View Calculators:");
	auto field = [&] (int x, int id, const char *label, const char *res, const char *tp) {
	    std::string v = vr_res ({"SkyEyep", res, "value"});
	    vw_control (eyep, L"STATIC", label, LB, x, y, 128, 17, 0, NULL);
	    keep ({"SkyEyep", res, "value"}, vw_control (eyep, L"EDIT", v.c_str(), ED | WS_GROUP, x, y + 18, 118, 21, id, tp));
	};
	auto result = [&] (int id) {
	    vw_control (eyep, L"STATIC", "Sky angle D:M:S", LB, M, y, 104, 22, 0, NULL);
	    vw_control (eyep, L"STATIC", "", LB, M + 106, y, 90, 22, id, NULL);
	    vw_control (eyep, L"BUTTON", "Set W", PB, M + 200, y, 60, 22, id + 1, "Set eyepiece width scale to this Sky angle");
	    vw_control (eyep, L"BUTTON", "Set H", PB, M + 264, y, 60, 22, id + 2, "Set eyepiece height scale to this Sky angle");
	};
	field (M, EY_C1A, "Focal length (mm) m in", "FocalLength", "Focal length: mm by default, or add m or in");
	field (M + 136, EY_C1B, "F Plane Size (\265m) mm in", "FPlaneSize", "Size at the focal plane: \265m by default, or add mm or in");
	y += 43;
	result (EY_C1R);
	y += 30;
	field (M, EY_C2A, "Apparent FOV, \260", "ApparentFOV", "Eyepiece's apparent field of view, degrees");
	field (M + 136, EY_C2B, "Eyepiece FL, mm", "EyepieceFL", "Eyepiece's focal length, mm");
	field (M + 272, EY_C2C, "Mirror FL (mm) m in", "MirrorFL", "Mirror's focal length: mm by default, or add m or in");
	y += 43;
	result (EY_C2R);
	y += 28;
	rule();

	/* the definitions */
	vw_control (eyep, L"STATIC", "Eyepieces Definitions:", LB, M, y, 160, 22, 0, NULL);
	vw_control (eyep, L"BUTTON", "Add current", PB, W - M - 100, y, 100, 22, EY_ADD, "Add the current settings as a new definition");
	y += 26;
	eyefavs = rows (eyep, M, y, IW, 100);
	y += 104;
	auto fileRow = [&] (int load, int savef, int f, const std::string &name, const char *lt, const char *st, const char *ft) {
	    vw_control (eyep, L"BUTTON", "Load file...", PB, M, y, 90, 22, load, lt);
	    vw_control (eyep, L"BUTTON", "Save to:", PB, M + 96, y, 74, 22, savef, st);
	    vw_control (eyep, L"EDIT", name.c_str(), ED | WS_GROUP, M + 176, y, IW - 176, 22, f, ft);
	    y += 28;
	};
	fileRow (EY_LOADD, EY_SAVED, EY_DEFF, e.deffile, "Choose a file of eyepiece definitions", "Save these definitions to this file",
	    "Name of file to save definitions");
	rule();

	/* those in the view */
	head ("Current Sky View Eyepieces:");
	fileRow (EY_LOADP, EY_SAVEP, EY_POSF, e.posfile, "Choose a file of placed eyepieces", "Save the placed eyepieces to this file",
	    "Name of file to save eyepiece placements");
	vw_control (eyep, L"BUTTON", "Delete all placed eyepieces", PB, M, y, 200, 23, EY_DELALL, "Delete all eyepieces in the Sky View");
	y += 28;
	rule();
	vw_control (eyep, L"BUTTON", "Close", PB, W/2 - 90, y, 80, 24, EY_CLOSE, "Close this window");
	vw_control (eyep, L"BUTTON", "Help", PB, W/2 + 10, y, 80, 24, EY_HELP, "More info about this window");
	vw_help (eyep, EY_HELP, "SkyView_eyepieces");
	vw_fit (eyep, W, y + 24 + M);
	eyepFavs();
	eyepSizes();
	eyepCmd (EY_C1A, EN_CHANGE);
	eyepCmd (EY_C2A, EN_CHANGE);
}

/* se_scale_fmt, the toggles, what Telrad turns off */
void
SkyWin::eyepSizes ()
{
	Eyepieces &e = eyepieces();
	char b[64];

	if (!eyep)
	    return;
	win32::scaleSetValue (eyew, e.wscale);
	win32::scaleSetValue (eyeh, e.hscale);
	win32::scaleSetValue (eyea, e.pa);
	fs_sexa (b, raddeg(Eyepieces::angle (e.wscale)), 3, 60);
	vw_settext (GetDlgItem (eyep, EY_WL), std::string ("W") + b);
	fs_sexa (b, raddeg(Eyepieces::angle (e.hscale)), 3, 60);
	vw_settext (GetDlgItem (eyep, EY_HL), std::string ("H") + b);
	snprintf (b, sizeof(b), "A  %4d", e.pa);
	vw_settext (GetDlgItem (eyep, EY_AL), b);
	set (eyep, EY_LOCK, e.lock != 0);
	set (eyep, EY_TELRAD, e.telrad != 0);
	set (eyep, EY_ELL, e.round != 0);
	set (eyep, EY_RECT, !e.round);
	set (eyep, EY_SOLID, e.solid != 0);
	set (eyep, EY_OUTL, !e.solid);
	for (int id : {EY_LOCK, EY_ELL, EY_RECT, EY_SOLID, EY_OUTL, EY_W, EY_H, EY_A})
	    EnableWindow (GetDlgItem (eyep, id), !e.telrad);
	EnableWindow (GetDlgItem (eyep, EY_DELALL), !e.placed.empty());
}

/* the rows of the definitions */
void
SkyWin::eyepFavs ()
{
	Eyepieces &e = eyepieces();
	char a[32], b[32];
	int y = 2;
	RECT r;

	if (!eyep)
	    return;
	rowsClear (eyefavs);
	GetClientRect (eyefavs, &r);
	for (size_t i = 0; i < e.favs.size(); i++) {
	    const FavEyeP &f = e.favs[i];
	    fs_sexa (a, raddeg(f.w), 3, 60);
	    fs_sexa (b, raddeg(f.h), 3, 60);
	    vw_control (eyefavs, L"BUTTON", "Del", PB, 0, y, 36, 21, EY_DEL0 + (int)i, "Delete this definition");
	    vw_control (eyefavs, L"BUTTON", "Use", PB, 38, y, 36, 21, EY_USE0 + (int)i, "Use this definition for the next eyepiece");
	    HWND n = vw_control (eyefavs, L"EDIT", f.name.c_str(), ED, 78, y, r.right - 78 - 130, 21, EY_NAME0 + (int)i,
								"Name of this definition, may be edited");
	    SendMessageW (n, EM_SETLIMITTEXT, Eyepieces::MAXNAME - 1, 0);
	    vw_control (eyefavs, L"STATIC", (std::string (a) + " " + b + "  " + (f.isE ? "E " : "R ") + (f.isS ? "S" : "O")).c_str(), LB,
								r.right - 126, y, 124, 21, 0, NULL);
	    y += 23;
	}
	rowsHeight (eyefavs, y);
}

/* they changed elsewhere */
void
SkyWin::fillEyep ()
{
	eyepSizes();
}

void
SkyWin::eyepCmd (int id, int code)
{
	Eyepieces &e = eyepieces();
	auto get = [this] (int i) { return (text (GetDlgItem (eyep, i))); };

	if (code == EN_CHANGE) {
	    if (id >= EY_NAME0 && id < EY_NAME0 + (int)e.favs.size())
		e.favs[(size_t)(id - EY_NAME0)].name = text (GetDlgItem (eyefavs, id));
	    else if (id >= EY_C1A && id <= EY_C2C) {
		bool one = id < EY_C2A;
		std::string r = one ? Eyepieces::calc1 (get (EY_C1A), get (EY_C1B)) :
				Eyepieces::calc2 (get (EY_C2A), get (EY_C2B), get (EY_C2C));
		if (!r.empty())
		    vw_settext (GetDlgItem (eyep, one ? EY_C1R : EY_C2R), r);
	    }
	    return;
	}
	if (code != BN_CLICKED)
	    return;

	switch (id) {
	case EY_LOCK: e.lock = isset (eyep, EY_LOCK); break;
	case EY_TELRAD: e.telrad = isset (eyep, EY_TELRAD); break;
	case EY_ELL: case EY_RECT: e.round = id == EY_ELL; break;
	case EY_SOLID: case EY_OUTL: e.solid = id == EY_SOLID; break;
	case EY_C1W: case EY_C1H: case EY_C2W: case EY_C2H:	/* se_skyW_cb, se_skyH_cb */
	    {
		std::string t = get (id < EY_C2A ? EY_C1R : EY_C2R);
		double a;
		int v;
		if (t.empty() || f_scansexa (t.c_str(), &a) < 0 || !Eyepieces::scaleFor (degrad(a), v))
		    break;
		if (id == EY_C1W || id == EY_C2W || e.lock)
		    e.wscale = v;
		if (id == EY_C1H || id == EY_C2H || e.lock)
		    e.hscale = v;
	    }
	    break;
	case EY_ADD:					/* se_addfav_cb */
	    e.favs.push_back (FavEyeP {"My eyepiece #" + std::to_string (e.favs.size() + 1), Eyepieces::angle (e.wscale),
							Eyepieces::angle (e.hscale), e.round, e.solid});
	    eyepFavs();
	    break;
	case EY_LOADD: case EY_LOADP:
	    {
		bool defs = id == EY_LOADD;
		std::vector<std::string> n = files ({defs ? Eyepieces::defsuffix : Eyepieces::possuffix});
		std::vector<ViewPopLine> l;
		for (size_t i = 0; i < n.size(); i++)
		    l.push_back (ViewPopLine {n[i], (int)i + 1, -1});
		if (l.empty())
		    l.push_back (ViewPopLine {std::string ("(no ") + (defs ? Eyepieces::defsuffix : Eyepieces::possuffix) + " files)", 0, -1});
		int k = popup (GetDlgItem (eyep, id), 0, 22, l);
		if (k && defs && e.loadDefs (n[(size_t)k - 1]))
		    eyepFavs();
		else if (k && !defs && e.loadPos (n[(size_t)k - 1]))
		    busy ([this] () { s->all(); });
	    }
	    break;
	case EY_SAVED: case EY_SAVEP:
	    {
		bool defs = id == EY_SAVED;
		const char *suf = defs ? Eyepieces::defsuffix : Eyepieces::possuffix;
		std::string f = get (defs ? EY_DEFF : EY_POSF);
		if (f.find (suf) == std::string::npos) {
		    f += suf;
		    vw_settext (GetDlgItem (eyep, defs ? EY_DEFF : EY_POSF), f);
		}
		if (defs)
		    e.saveDefs (f);
		else
		    e.savePos (f);
	    }
	    break;
	case EY_DELALL:					/* se_delall_cb */
	    {
		size_t n = e.placed.size();
		if (n && ask (n == 1 ? "Delete the placed eyepiece?" : n == 2 ? "Delete both placed eyepieces?" :
						"Delete all " + std::to_string (n) + " placed eyepieces?")) {
		    e.placed.clear();
		    busy ([this] () { s->all(); });
		}
	    }
	    break;
	case EY_CLOSE: case IDCANCEL: ShowWindow (eyep, SW_HIDE); return;
	default:
	    if (id >= EY_DEL0 && id < EY_DEL0 + (int)e.favs.size()) {
		e.favs.erase (e.favs.begin() + (id - EY_DEL0));
		eyepFavs();
	    } else if (id >= EY_USE0 && id < EY_USE0 + (int)e.favs.size()) {	/* se_usefav_cb */
		const FavEyeP &f = e.favs[(size_t)(id - EY_USE0)];
		int v;
		if (Eyepieces::scaleFor (f.w, v))
		    e.wscale = v;
		if (Eyepieces::scaleFor (f.h, v))
		    e.hscale = v;
		e.round = f.isE;
		e.solid = f.isS;
		e.telrad = e.lock = 0;
	    }
	}
	eyepSizes();
}

/* ---- the history ---- */

enum { HI_ADD = 10, HI_SAVE, HI_LOAD, HI_CLOSE, HI_HELP, HI_APPLY = 1000, HI_UP = 2000, HI_DOWN = 3000, HI_DEL = 4000,
    HI_REPL = 5000, HI_NAME = 6000 };

/* svh_goto */
void
SkyWin::histGoto (size_t i)
{
	if (i >= hist.list.size())
	    return;
	SkyHist h = hist.list[i];
	h.put (*s);
	resizeTo (h.winw, h.winh);
}

/* the History menu below its Edit entry */
void
SkyWin::fillHistMenu (HMENU m)
{
	while (GetMenuItemCount (m) > 1)
	    DeleteMenu (m, 1, MF_BYPOSITION);
	if (!hist.list.empty())
	    AppendMenuW (m, MF_SEPARATOR, 0, NULL);
	for (size_t i = 0; i < hist.list.size() && SK_HIST0 + i < SK_DYNEND; i++) {
	    std::string t;
	    for (char c : hist.list[i].label)
		t += c == '&' ? std::string ("&&") : std::string (1, c);
	    AppendMenuW (m, MF_STRING, SK_HIST0 + i, vw_latin (t.empty() ? " " : t).c_str());
	}
}

void
SkyWin::makeHist ()
{
	if (histw)
	    return;
	const int W = 640, M = 10, H = 250;

	histw = dialog ("Sky history", "SkyHist", W, H + 60,
	    [this] (HWND, UINT m, WPARAM w, LPARAM, bool &done) -> LRESULT {
		if (m == WM_COMMAND) {
		    done = true;
		    histCmd (LOWORD (w), HIWORD (w));
		}
		return (0);
	    });
	histrows = rows (histw, M, M, W - 2*M, H);
	static const struct { const char *label, *tip; } b[] = {
	    {"Add", "Append current Sky View settings to History list"},
	    {"Save", "Save the History list to a disk file"},
	    {"Load", "Load the History list from disk file"},
	    {"Close", "Close this window"},
	    {"Help", "More info about this window"}};
	for (int i = 0; i < 5; i++)
	    vw_control (histw, L"BUTTON", b[i].label, PB, M + i*(W - 2*M)/5 + 14, H + 2*M, (W - 2*M)/5 - 28, 24, HI_ADD + i, b[i].tip);
	vw_help (histw, HI_HELP, "SkyView_history");
	vw_fit (histw, W, H + 2*M + 24 + M);
	fillHist();
}

void
SkyWin::fillHist ()
{
	int y = 2;
	RECT r;

	if (!histw)
	    return;
	rowsClear (histrows);
	GetClientRect (histrows, &r);
	for (size_t i = 0; i < hist.list.size(); i++) {
	    static const struct { const char *label; int id, w; const char *tip; } b[] = {
		{"Apply", HI_APPLY, 48, "Set Sky View to these settings"},
		{"Up", HI_UP, 30, "Move this row up one position"},
		{"Down", HI_DOWN, 44, "Move this row down one position"},
		{"Delete", HI_DEL, 50, "Delete this row"},
		{"Replace", HI_REPL, 58, "Replace this row with current Sky View settings"}};
	    int x = 0;
	    for (const auto &k : b) {
		HWND w = vw_control (histrows, L"BUTTON", k.label, PB, x, y, k.w, 21, k.id + (int)i, k.tip);
		if ((k.id == HI_UP && i == 0) || (k.id == HI_DOWN && i + 1 == hist.list.size()))
		    EnableWindow (w, FALSE);
		x += k.w + 2;
	    }
	    std::string sum = hist.list[i].summary();
	    vw_control (histrows, L"STATIC", sum.c_str(), LB, x + 4, y, 206, 21, 0, NULL);
	    vw_control (histrows, L"EDIT", hist.list[i].label.c_str(), ED, x + 212, y, r.right - x - 214, 21, HI_NAME + (int)i,
								"Enter any desired label for this row");
	    y += 24;
	}
	rowsHeight (histrows, y);
}

void
SkyWin::histCmd (int id, int code)
{
	std::vector<SkyHist> &l = hist.list;
	auto row = [&] (int base) { return (id >= base && id < base + 1000 && (size_t)(id - base) < l.size()); };
	size_t i = (size_t)(id % 1000);

	if (code == EN_CHANGE) {
	    if (row (HI_NAME))
		l[i].label = text (GetDlgItem (histrows, id));
	    return;
	}
	if (code != BN_CLICKED)
	    return;
	switch (id) {
	case HI_ADD: hist.add (*s); fillHist(); return;
	case HI_SAVE: hist.save(); return;
	case HI_LOAD: hist.load(); fillHist(); return;
	case HI_CLOSE: case IDCANCEL: ShowWindow (histw, SW_HIDE); return;
	}
	if (row (HI_APPLY))
	    histGoto (i);
	else if (row (HI_UP) && i > 0) {
	    std::swap (l[i], l[i-1]);
	    fillHist();
	} else if (row (HI_DOWN) && i + 1 < l.size()) {
	    std::swap (l[i], l[i+1]);
	    fillHist();
	} else if (row (HI_DEL) && ask ("Delete \"" + l[i].label + "\"?")) {
	    l.erase (l.begin() + (ptrdiff_t)i);
	    fillHist();
	} else if (row (HI_REPL) && ask ("Replace \"" + l[i].label + "\"?")) {
	    l[i].get (*s);
	    fillHist();
	}
}
