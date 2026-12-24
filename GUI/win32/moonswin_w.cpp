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
/* moonswin_w.cpp: the Jupiter, Saturn, Uranus and Mars moons windows (52, requested by Forrest
 * Cowcat): jupmenu.cpp, satmenu.cpp, uranusmenu.cpp and marsmmenu.cpp's widgets and callbacks
 * around moonsview_w.cpp's scene.  Printing, the user's annotation, field stars, the telescope and
 * the movie loop come with their own windows.
 */

#include "w32.h"	/* first: see there */
#include "net.h"
#include "telwin_w.h"	/* 68 */

#include <stdio.h>
#include <string.h>

#include "xedata.h"
#include "datawins_w.h"
#include "host.h"
#include "mainmodel.h"
#include "moonsview_w.h"
#include "dlg_w.h"
#include "tools_w.h"
#include "printwin_w.h"
#include "viewwin_w.h"
#include "movwin_w.h"

using namespace cowkit::motif;

namespace {

enum { MW_PRINT = 100, MW_ANNOT, MW_FS, MW_GOTO, MW_ANIM, MW_ML, MW_CLOSE, MW_TOP, MW_SKY, MW_BRIGHT,
    MW_TAGS, MW_FLIPTB, MW_FLIPLR, MW_INFO, MW_HELP };
enum { INFO_LIST = 200, INFO_GRS, INFO_CLOSE };

class MoonsWin : public ViewWin
{
    public:
	explicit MoonsWin (const MoonsKind &kd) : ViewWin(kd.res, kd.upres), k(kd) {}

	void update (Now *np, int how_much) override;
	void newres (void) override;

    protected:
	void create (void) override;
	LRESULT
	message (UINT m, WPARAM, LPARAM, bool &) override
	{
	    if (m == WM_INITMENUPOPUP)
		enable (MW_GOTO, tel_on());	/* 68 */
	    return (0);
	}
	void command (int id) override;
	void popdown (void) override;

    private:
	const MoonsKind &k;
	std::unique_ptr<MoonsScene> s;
	const char *extraName (int i) const {		/* 63: extra[i]'s for the tools */
	    return (k.kind == MV_JUPITER ? (i ? "Jupiter.CMLII" : "Jupiter.CMLI") : k.kind == MV_SATURN ? (i ? "Saturn.STilt" : "Saturn.ETilt") : NULL);
	}
	HWND top = NULL, topda = NULL, info = NULL, list = NULL, extra_w[2] = {NULL, NULL}, grs = NULL, date = NULL;

	void redo (void) { update (&mainmodel().now, 1); }
	void input (int ontop, const win32::DrawingInput &e);
	void showTop (void);
	void trackSize (void);
	void makeInfo (void);
	void fillInfo (void);
};

void
MoonsWin::create ()
{
	s = std::make_unique<MoonsScene> (k);
	std::vector<ViewMenu> m = {
	    {"&Control", {
		{"&Print...", "Print front view and detail table", MW_PRINT, NULL, 0, 0},
		{"&User annotation...", "Open window to create and manage your own annotation", VW_ANNOT, NULL, 0, 0},
		{"&Field Stars...", "Define where GSC and PPM catalogs are to be found", MW_FS, NULL, 0, 0},
		{"Telescope &GoTo", "Send position to external application", MW_GOTO, NULL, 0, 0},
		{"&Animation demo", "Start/Stop a fun time-lapse animation", MW_ANIM, NULL, 0, 0},
		{"Add to &movie...\tCtrl+M", "Add this scene to the movie loop", VW_MOVIE, NULL, 0, 0},
		{NULL, NULL, 0, NULL, 0, 0},
		{"&Close", "Close this and all supporting dialogs", MW_CLOSE, NULL, 0, 0}}},
	    {"&View", {
		{"&Top view", "When on, show view looking from high above N pole", MW_TOP, &s->topview, 0, 0},
		{"&Sky background", "When on, sky will include database objects and Field Stars", MW_SKY, &s->skybkg, 0, 0},
		{"&Bright moons", "Display moons disproportionately bright, even if below limit", MW_BRIGHT, &s->brmoons, 0, 0},
		{"T&ags", "Label each moon with its Roman Numeral sequence number", MW_TAGS, &s->tags, 0, 0},
		{"&Flip T/B", "Flip the display top-to-bottom", MW_FLIPTB, &s->flip_tb, 0, 0},
		{"Flip &L/R", "Flip the display left-to-right", MW_FLIPLR, &s->flip_lr, 0, 0},
		{NULL, NULL, 0, NULL, 0, 0},
		{"&More info...", "Display additional details", MW_INFO, NULL, 0, 0}}},
	    {"&Help", {
		{"&Intro...", NULL, MW_HELP, NULL, 0, 0},
		{"on &Mouse...", NULL, MW_HELP + 1, NULL, 0, 0},
		{"on &Control...", NULL, MW_HELP + 2, NULL, 0, 0},
		{"on &View...", NULL, MW_HELP + 3, NULL, 0, 0}}},
	};
	makeWindow (k.title, m, 350, 350);
	static const char *const tags[][4] = {
	    {"Jupiter", "Jupiter_mouse", "Jupiter_control", "Jupiter_view"}, {"Saturn", "Saturn_mouse", "Saturn_control", "Saturn_view"},
	    {"Uranus", "Uranus_mouse", "Uranus_control", "Uranus_view"}, {"MarsMoons", "MarsMoons_mouse", "MarsMoons_control", "MarsMoons_view"}};
	const int p = k.kind == MV_JUPITER ? 0 : k.kind == MV_SATURN ? 1 : k.kind == MV_URANUS ? 2 : 3;
	for (int i = 0; i < 4; i++)
	    vw_help (hwnd, MW_HELP + i, tags[p][i]);

	win32::ScaleArgs sc, lm;
	sc.maximum = 100;
	sc.value = s->scale;
	sc.multiple = 10;
	sc.tip = L"Zoom in and out";
	sc.drag = sc.valueChanged = [this] (int v) { s->scale = v; redo(); };
	lm.maximum = 20;
	lm.value = s->limmag;
	lm.multiple = 1;
	lm.showValue = true;
	lm.tip = L"Adjust the brightness and limiting magnitude";
	lm.drag = lm.valueChanged = [this] (int v) { s->limmag = v; redo(); };
	win32::DrawingAreaCallbacks cb;
	cb.resize = [this] (int, int) {
	    if (isUp()) {
		if (s->topview)
		    trackSize();
		redo();
	    }
	};
	cb.input = [this] (const win32::DrawingInput &e) { input (0, e); };
	mapname = s->k.mapwin;
	makeBody (&sc, &lm, &s->main, cb);
}

/* 66: *_newres */
void
MoonsWin::newres ()
{
	if (!s)
	    return;
	s->colors();
	if (hwnd)
	    update (&mainmodel().now, 1);
}

/* *_update */
void
MoonsWin::update (Now *np, int)
{
	if (!hwnd)
	    return;
	bool up = isUp();
	if (!up && !fieldhub().ison())
	    return;
	s->update (np, up);
	/* 63: what the tools may want */
	for (int i = 0; i < k.nmoons; i++)
	    for (int c = 0; c < MC_N; c++)
		if (i > 0 || !mooncols[c].moononly)
		    fieldhub().log (s->name[i] + "." + mooncols[c].suffix, s->cell[i][c]);
	for (int i = 0; i < 2; i++)
	    if (extraName (i))
		fieldhub().log (extraName (i), s->extra[i]);
	if (!up)
	    return;
	win32::drawingAreaShow (area);
	if (s->topview && topda)
	    win32::drawingAreaShow (topda);
	stamp (s->stamp);
	if (info && IsWindowVisible (info))
	    fillInfo();
}

/* *_da_input_cb: button 3 near something */
void
MoonsWin::input (int ontop, const win32::DrawingInput &e)
{
	if (e.type != win32::DrawingInput::ButtonPress || e.button != 3)
	    return;
	std::vector<std::string> l = s->pick (ontop, e.x, e.y);
	if (!l.empty()) {
	    ReleaseCapture();
	    popup (ontop ? topda : area, e.x, e.y, l);
	}
}

void
MoonsWin::command (int id)
{
	if (id == MW_PRINT) {		/* 67 */
	    static const char *names[4][2] = {{"Jupiter", "Jupiter must be open to save a file."}, {"Saturn", "Saturn must be open to save a file."},
		{"Uranus", "Uranus must be open to save a file."}, {"Martian moons", "Mars moons must be open to save a file."}};
	    int n = k.kind == MV_JUPITER ? 0 : k.kind == MV_SATURN ? 1 : k.kind == MV_URANUS ? 2 : 3;
	    print_ask (names[n][0], [this] (PSOut &out) { s->print (out); }, [this] () { return (isUp()); }, names[n][1]);
	    return;
	}
	switch (id) {
	case MW_GOTO:			/* 68 */
	    tel_goto (db_basic (k.planet));
	    return;
	case MW_FS:
	    fs_open();
	    return;
	case MW_CLOSE:
	    close();
	    return;
	case MW_ANIM:
	    /* best effect if turn off worrying about the sky background */
	    s->skybkg = 0;
	    checks();
	    mainmodel().movieloop (k.moviestep);
	    return;
	case MW_INFO:
	    if (!info)
		makeInfo();
	    if (IsWindowVisible (info))
		ShowWindow (info, SW_HIDE);
	    else {
		fillInfo();
		ShowWindow (info, SW_SHOW);
	    }
	    return;
	case MW_TOP:
	    showTop();
	    break;
	}
	redo();
}

void
MoonsWin::popdown ()
{
	s->stars.clear();
	if (info)
	    ShowWindow (info, SW_HIDE);
	if (top && s->topview) {
	    s->topview = 0;
	    showTop();
	    checks();
	}
	/* stop movie that might be running */
	mainmodel().movieloop (0.0);
}

void
MoonsWin::showTop ()
{
	if (!s->topview) {
	    if (top)
		ShowWindow (top, SW_HIDE);
	    return;
	}
	if (!top) {
	    int h = vr_int ({k.tv, k.topda, "height"}, 300);
	    top = vw_window (hwnd, k.toptitle, WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_THICKFRAME | WS_CLIPCHILDREN, 300, h,
		[this] (HWND, UINT m, WPARAM, LPARAM l, bool &done) -> LRESULT {
		    if (m == WM_SIZE && topda) {
			MoveWindow (topda, 0, 0, LOWORD (l), HIWORD (l), TRUE);
			done = true;
		    } else if (m == WM_CLOSE) {		/* *t_unmap_cb */
			s->topview = 0;
			checks();
			showTop();
			done = true;
		    }
		    return (0);
		});
	    win32::DrawingAreaCallbacks cb;
	    cb.resize = [this] (int, int) {
		if (top && IsWindowVisible (top))
		    redo();
	    };
	    cb.input = [this] (const win32::DrawingInput &e) { input (1, e); };
	    topda = win32::createDrawingArea (top, 2, &s->top, cb);
	    annot_area (topda, s->k.topda);
	    RECT r;
	    GetClientRect (top, &r);
	    MoveWindow (topda, 0, 0, r.right, r.bottom, FALSE);
	}
	trackSize();
	ShowWindow (top, SW_SHOWNA);
}

/* *t_track_size: the width of the main view's drawing area, above it */
void
MoonsWin::trackSize ()
{
	RECT a, t, m;

	if (!top)
	    return;
	GetWindowRect (area, &a);
	GetWindowRect (hwnd, &m);
	GetClientRect (top, &t);
	RECT r = {0, 0, a.right - a.left, t.bottom};
	AdjustWindowRectEx (&r, (DWORD)GetWindowLongW (top, GWL_STYLE), FALSE, WS_EX_TOOLWINDOW);
	int h = r.bottom - r.top, y = m.top - h;
	SetWindowPos (top, NULL, a.left + r.left, y > 0 ? y : 0, r.right - r.left, h, SWP_NOZORDER | SWP_NOACTIVATE);
}

/* *_create_*sform_w: the numbers */
void
MoonsWin::makeInfo ()
{
	int y = 8, n = 0;
	const int W = 760;

	info = vw_window (hwnd, k.infotitle, WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_CLIPCHILDREN, W, 100,
	    [this] (HWND, UINT m, WPARAM w, LPARAM l, bool &done) -> LRESULT {
		if (m == WM_COMMAND && (LOWORD (w) == INFO_CLOSE || LOWORD (w) == IDCANCEL)) {
		    ShowWindow (info, SW_HIDE);
		    done = true;
		} else if (m == WM_COMMAND && LOWORD (w) == INFO_GRS && HIWORD (w) == EN_CHANGE) {
		    wchar_t b[32];
		    GetWindowTextW (grs, b, 32);
		    s->grsl = w32_utf8 (b);
		    if (isUp())
			redo();
		    done = true;
		}
		else if (m == WM_NOTIFY && list && ((NMHDR *)l)->hwndFrom == list && ((NMHDR *)l)->code == NM_CLICK &&
								    fieldhub().selecting()) {	/* 63 */
		    LVHITTESTINFO ht;
		    ZeroMemory (&ht, sizeof(ht));
		    ht.pt = ((NMITEMACTIVATE *)l)->ptAction;
		    SendMessageW (list, LVM_SUBITEMHITTEST, 0, (LPARAM)&ht);
		    int c = ht.iSubItem - 2, i = ht.iItem;
		    if (i >= 0 && i < k.nmoons && c >= 0 && c < MC_N && (i > 0 || !mooncols[c].moononly))
			fieldhub().selected (s->name[i] + "." + mooncols[c].suffix);
		    done = true;
		}
		return (0);
	    });
	auto add = [&] (const wchar_t *cls, const std::string &t, DWORD st, int x, int yy, int w, int h, int id) {
	    HWND c = CreateWindowExW (0, cls, vw_latin (t).c_str(), WS_CHILD | WS_VISIBLE | st, x, yy, w, h, info,
							(HMENU)(INT_PTR)id, w32_inst, NULL);
	    SendMessageW (c, WM_SETFONT, (WPARAM)vw_font(), FALSE);
	    return (c);
	};

	if (k.kind == MV_JUPITER) {
	    add (L"STATIC", "Central Meridian Longitudes (degs):", SS_CENTER, 0, y, W, 16, 0);
	    y += 20;
	    add (L"STATIC", "Sys I:", SS_RIGHT, 100, y + 2, 60, 16, 0);
	    extra_w[0] = add (L"STATIC", "", SS_NOTIFY, 168, y + 2, 70, 16, 0);
	    vw_tooltip (extra_w[0], "Longitude currently facing Earth, in system I coordinates");
	    add (L"STATIC", "Sys II:", SS_RIGHT, 240, y + 2, 60, 16, 0);
	    extra_w[1] = add (L"STATIC", "", SS_NOTIFY, 308, y + 2, 70, 16, 0);
	    vw_tooltip (extra_w[1], "Longitude currently facing Earth, in system II coordinates");
	    add (L"STATIC", "GRS Sys II Long:", SS_RIGHT, 400, y + 2, 130, 16, 0);
	    std::string g = s->grsl;		/* making the field tells us it changed */
	    grs = add (L"EDIT", g, WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL, 536, y, 70, 20, INFO_GRS);
	    vw_tooltip (grs, "Enter GRS location in System II coordinates");
	    y += 28;
	} else if (k.kind == MV_SATURN) {
	    add (L"STATIC", "Ring tilt (degrees, front +S)", SS_CENTER, 0, y, W, 16, 0);
	    y += 20;
	    add (L"STATIC", "From Earth:", SS_RIGHT, 180, y, 80, 16, 0);
	    extra_w[0] = add (L"STATIC", "", SS_NOTIFY, 268, y, 80, 16, 0);
	    vw_tooltip (extra_w[0], "Ring tilt as seen from Earth");
	    add (L"STATIC", "From Sun:", SS_RIGHT, 380, y, 80, 16, 0);
	    extra_w[1] = add (L"STATIC", "", SS_NOTIFY, 468, y, 80, 16, 0);
	    vw_tooltip (extra_w[1], "Ring tilt as seen from Sun");
	    y += 24;
	}
	for (int i = 0; i < 2; i++)
	    if (extra_w[i])
		dlg::field (extra_w[i], [this, i] () { return (std::string (extraName (i))); });
	add (L"STATIC", std::string ("Moon Positions (") + k.radii + ")", SS_CENTER, 0, y, W, 16, 0);
	y += 20;

	list = add (WC_LISTVIEWW, "", LVS_REPORT | LVS_NOSORTHEADER | LVS_SINGLESEL | WS_BORDER | WS_TABSTOP, 6, y, W - 12, 100,
									    INFO_LIST);
	SendMessageW (list, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
	auto col = [&] (const char *l, int w, int right) {
	    std::wstring t = vw_latin (l);
	    LVCOLUMNW c;
	    ZeroMemory (&c, sizeof(c));
	    c.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_FMT;
	    c.fmt = right ? LVCFMT_RIGHT : LVCFMT_LEFT;
	    c.cx = w;
	    c.pszText = &t[0];
	    SendMessageW (list, LVM_INSERTCOLUMNW, (WPARAM)n++, (LPARAM)&c);
	};
	static const int cw[MC_N] = {24, 24, 24, 24, 76, 76, 76, 98, 98, 48};
	col ("Tag", 44, 0);
	col ("Name", 86, 0);
	for (int i = 0; i < MC_N; i++)
	    col (mooncols[i].label, cw[i], 1);
	/* the columns' tips, as the header's */
	HWND hd = (HWND)SendMessageW (list, LVM_GETHEADER, 0, 0);
	std::string all = "E: Whether geometrically visible from Earth; S: Whether in Sun light; "
	    "P: Whether shadow falls on planet; T: Whether moon is transitting face of planet";
	vw_tooltip (hd, all.c_str());

	for (int i = 0; i < k.nmoons; i++) {
	    LVITEMW it;
	    wchar_t none[] = L"";
	    ZeroMemory (&it, sizeof(it));
	    it.mask = LVIF_TEXT;
	    it.iItem = i;
	    it.pszText = none;
	    SendMessageW (list, LVM_INSERTITEMW, 0, (LPARAM)&it);
	}
	RECT r0, rh;
	r0.left = LVIR_BOUNDS;
	SendMessageW (list, LVM_GETITEMRECT, 0, (LPARAM)&r0);
	GetWindowRect (hd, &rh);
	int lh = (rh.bottom - rh.top) + k.nmoons*(r0.bottom - r0.top) + 6;
	MoveWindow (list, 6, y, W - 12, lh, FALSE);
	y += lh + 6;
	date = add (L"STATIC", "", SS_CENTER, 0, y, W, 16, 0);
	y += 22;
	HWND c = add (L"BUTTON", "Close", BS_PUSHBUTTON | WS_TABSTOP, W/2 - 40, y, 80, 24, INFO_CLOSE);
	vw_tooltip (c, "Close this dialog");
	y += 32;
	RECT r = {0, 0, W, y};
	AdjustWindowRectEx (&r, (DWORD)GetWindowLongW (info, GWL_STYLE), FALSE, WS_EX_TOOLWINDOW);
	SetWindowPos (info, NULL, 0, 0, r.right - r.left, r.bottom - r.top, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
}

void
MoonsWin::fillInfo ()
{
	auto set = [&] (int row, int c, const std::string &t) {
	    std::wstring v = vw_latin (t);
	    wchar_t old[64];
	    LVITEMW it;
	    ZeroMemory (&it, sizeof(it));
	    it.iSubItem = c;
	    it.pszText = old;
	    it.cchTextMax = 64;
	    old[0] = 0;
	    SendMessageW (list, LVM_GETITEMTEXTW, (WPARAM)row, (LPARAM)&it);
	    if (v == old)
		return;		/* no flicker while time runs */
	    it.pszText = &v[0];
	    SendMessageW (list, LVM_SETITEMTEXTW, (WPARAM)row, (LPARAM)&it);
	};

	for (int i = 0; i < k.nmoons; i++) {
	    set (i, 0, s->tag[i]);
	    set (i, 1, s->name[i]);
	    for (int c = 0; c < MC_N; c++)
		set (i, 2 + c, s->cell[i][c].s);
	}
	for (int i = 0; i < 2; i++)
	    if (extra_w[i])
		SetWindowTextW (extra_w[i], vw_latin (s->extra[i].s).c_str());
	SetWindowTextW (date, vw_latin (s->stamp).c_str());
}

} // namespace

ViewWin *
moonswin (int kind)
{
	/* in all_update's order */
	static MoonsWin mars (moonskinds[MV_MARS]), jup (moonskinds[MV_JUPITER]), sat (moonskinds[MV_SATURN]),
	    ura (moonskinds[MV_URANUS]);

	return (kind == MV_MARS ? &mars : kind == MV_JUPITER ? &jup : kind == MV_SATURN ? &sat : &ura);
}
