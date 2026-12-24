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
/* skywin_w.cpp: the Sky View's window, menus and Options dialog of the Windows interface
 * (skyviewmenu*.cpp's widgets and callbacks); see skywin_w.h.  56, requested by Forrest Cowcat.
 */

#include "w32.h"	/* first: see there */
#include "net.h"
#include "telwin_w.h"	/* 68 */

#include <dirent.h>
#include <string.h>

#include <algorithm>

#include <cowkit_motif/Xm/Theme_win32.h>
#include "favs_w.h"
#include "hznprof_w.h"
#include "datawins_w.h"
#include "host.h"
#include "look_w.h"
#include "mainmodel.h"
#include "xedata.h"
#include "skywin_w.h"
#include "printwin_w.h"
#include "toolwin_w.h"

using namespace cowkit::motif;

namespace {

/* the Options window's controls */
enum { OP_AA = 300, OP_RD, OP_SPH, OP_CYL, OP_GRID, OP_AUTO, OP_VGRID, OP_HGRID, OP_AAGRID, OP_RDGRID, OP_GRIDLBL,
    OP_CNSFILE, OP_CLOSE, OP_HELP, OP_SCALE = 330, OP_VIEW = 340, OP_CNS = 360, OP_LBLN = 370, OP_LBLM = 380 };

struct ViewOpt {
    const char *label;
    int SkyScene::*flag;
    const char *tip;
};

/* vopts[] */
const ViewOpt vopts[] = {
    {"Just dots", &SkyScene::justdots, "Draw all star types using simple dots, not typed symbols"},
    {"Flip Left/Right", &SkyScene::flip_lr, "Flip display left-to-right"},
    {"Flip Top/Bottom", &SkyScene::flip_tb, "Flip display top-to-bottom"},
    {"Equatorial plane", &SkyScene::want_eq, "Draw the Celestial Equator as a 1:2 dotted line"},
    {"Ecliptic plane", &SkyScene::want_ec, "Draw the Ecliptic as a 1:3 dotted line, and mark anti-solar location"},
    {"Galactic plane", &SkyScene::want_ga, "Draw the galactic equator as a 1:4 dotted line, and mark the pole"},
    {"Eyepieces", &SkyScene::want_eyep, "Display eyepieces in current view, if any"},
    {"Magnitude key", &SkyScene::want_magscale, "Display table of dot sizes vs. star magnitudes in lower corner"},
    {"Compass rose", &SkyScene::want_compass, "Display compass rose showing directions at center of chart"},
    {"Auto magnitude", &SkyScene::want_automag, "Maintain a reasonable faint magnitude based on Field of View"},
    {"Field stars", &SkyScene::want_fs, "Auto load and show Field Stars when position changes)"},
    {"Live dragging", &SkyScene::want_livedrag, "Update scene while dragging, not just when release"},
    {"Horizon map", &SkyScene::want_hznmap, "Draw horizon map from Az/Alt profile in .hzn file"},
    {"Clipping", &SkyScene::want_clipping, "Don't draw objects which are below horizon, if a horizon is drawn"},
    {"Live report", &SkyScene::want_report, "Live report in corners"},
};

/* cnsopts[] */
const ViewOpt cnsopts[] = {
    {"Figures", &SkyScene::want_conf, "Draw constellation figures from above file"},
    {"Boundaries", &SkyScene::want_conb, "Draw constellation boundaries"},
    {"Full names", &SkyScene::want_conn, "Label constellations with full name centered in figure"},
    {"Abbreviations", &SkyScene::want_cona, "Label constellations with abbreviation centered in figure"},
};

/* lblnbr[] */
const struct { int k; const char *label, *ntip, *mtip, *stip; } lblopts[] = {
    {SVL_ST, "Stars", "Whether Name is in label for stars", "Whether Magnitude is in label for stars",
	"Number of the brightest catalog stars to label"},
    {SVL_FS, "Field stars", "Whether Name is in label for field stars", "Whether Magnitude is in label for stars",
	"Number of the brightest field stars to label"},
    {SVL_SS, "Sol Sys", "Whether Name is in label for Solar System objects",
	"Whether Magnitude is in label for Solar System objects", "Number of the brightest solar system objects to label"},
    {SVL_DS, "Deep Sky", "Whether Name is in label for Deep Sky objects",
	"Whether Magnitude is in label for Deep Sky objects", "Number of the brightest deep sky objects to lablel"},
};
const int MAXBRLBLS = 100;		/* most to label, by brightness */
const int GRIDLEN = 9;			/* useable chars in grid size TF */
const UINT_PTR TEL_TIMER = 2;
const UINT_PTR FS_TIMER = 1;		/* fs_timer: once a second */

} // namespace

void
SkyWin::create ()
{
	s = std::make_unique<SkyScene>();
	background();

	std::vector<ViewMenu> m = {
	    {"&Control", {
		{"&Options...", "List of several viewing options", SK_OPTIONS, NULL, 0, 0},
		{"&Filter...", "Dialog to select type and brightness of objects", SK_FILTER, NULL, 0, 0},
		{"&Print...", "Print the current Sky View map", SK_PRINT, NULL, 0, 0},
		{"&List...", "Create a file listing all objects in the current view", SK_LIST, NULL, 0, 0},
		{"&Horizon...", "Define local horizon shape", SK_HORIZON, NULL, 0, 0},
		{"Field &Stars...", "Setup for GSC and other big catalogs", SK_FSTARS, NULL, 0, 0},
		{"Fa&vorites...", "Manage the list of Favorites", SK_FAVS, NULL, 0, 0},
		{"&Eyepieces...", "Setup Eyepiece parameters", SK_EYEP, NULL, 0, 0},
		{"Coord&inates...", "Handy coordinates converter", SK_COORDS, NULL, 0, 0},
		{"&User annotation...", "Open window to create and manage your own annotation", VW_ANNOT, NULL, 0, 0},
		{"Add to &movie...\tCtrl+M", "Add the current Sky View frame to the movie loop", VW_MOVIE, NULL, 0, 0},
		{NULL, NULL, 0, NULL, 0, 0},
		{"&Tracking", "When on, Sky View stays locked onto an object", SK_TRACK, &tracking, 0, 0},
		{NULL, NULL, 0, NULL, 0, 0},
		{"&Close", "Close this and all supporting dialogs", SK_CLOSE, NULL, 0, 0}}},
	    {"&Images", {
		{"&Load and save...", "Open and Save FITS files and download DSS images", SK_FITS, NULL, 0, 0},
		{"&Analysis tools...", "Image analysis functions", SK_IPTOOLS, NULL, 0, 0},
		{"&Registration...", "Align one or more images to a reference image.", SK_IMREG, NULL, 0, 0},
		{"&WCS solver...", "Pattern match with field stars to find WCS solution", SK_WCS, NULL, 0, 0}}},
	    {"&Favorites", {
		{"(none)", "Center on a Favorite", SK_NOFAVS, NULL, 0, 0}}},
	    {"&Telescope", {
		{"&Configure...", "Open the telescope configuration window", SK_TELCONF, NULL, 0, 0},
		{"&INDI panel...", "Open the INDI control panel", SK_INDI, NULL, 0, 0},
		{"&Keep visible", "Whether to move view to keep telescope marker visible", SK_KEEPTEL, &s->want_keeptelvis, 0, 0},
		{NULL, NULL, 0, NULL, 0, 0},
		{"GoTo History", NULL, SK_TELHIST, NULL, 0, 0},
		{"&Erase", "Erase all GoTo History entries", SK_TELERASE, NULL, 0, 0}}},
	    {"&History", {
		{"&Edit...", "Open a window to manage the History list", SK_HISTORY, NULL, 0, 0}}},
	    {"H&elp", {
		{"&Intro...", NULL, SK_HELP, NULL, 0, 0},
		{"on &Control...", NULL, SK_HELP + 1, NULL, 0, 0},
		{"on I&mages...", NULL, SK_HELP + 2, NULL, 0, 0},
		{"on &Favorites...", NULL, SK_HELP + 3, NULL, 0, 0},
		{"on &Telescope...", NULL, SK_HELP + 4, NULL, 0, 0},
		{"on &History...", NULL, SK_HELP + 5, NULL, 0, 0},
		{"on Tool&bars...", NULL, SK_HELP + 6, NULL, 0, 0},
		{"on M&ouse...", NULL, SK_HELP + 7, NULL, 0, 0},
		{"on T&rails...", NULL, SK_HELP + 8, NULL, 0, 0},
		{"on &Scales...", NULL, SK_HELP + 9, NULL, 0, 0}}},
	};
	makeWindow ("xephem Sky View", m, 600, 600);
	vw_help (hwnd, SK_HELP, "SkyView");
	vw_help (hwnd, SK_HELP + 1, "SkyView_control");
	vw_help (hwnd, SK_HELP + 2, "SkyView_images");
	vw_help (hwnd, SK_HELP + 3, "SkyView_favorites");
	vw_help (hwnd, SK_HELP + 4, "SkyView_telescope");
	vw_help (hwnd, SK_HELP + 5, "SkyView_history");
	vw_help (hwnd, SK_HELP + 6, "SkyView_toolbars");
	vw_help (hwnd, SK_HELP + 7, "SkyView_mouse");
	vw_help (hwnd, SK_HELP + 8, "SkyView_trails");
	vw_help (hwnd, SK_HELP + 9, "SkyView_scales");
	enable (SK_TRACK, false);
	enable (SK_TELHIST, false);
	enable (SK_KEEPTEL, false);		/* until there is a marker: tel_start () */
	SetTimer (hwnd, TEL_TIMER, 50, NULL);
	enable (SK_NOFAVS, false);

	/* sv_create_da: the scales and what is under the map */
	auto scale = [this] (SkyScene::Scale k, bool vertical, int lo, int hi, const wchar_t *t) {
	    win32::ScaleArgs a;
	    a.vertical = vertical;
	    a.minimum = lo;
	    a.maximum = hi;
	    a.value = s->scale[k];
	    a.multiple = 60/SkyScene::FOV_STEP;
	    a.tip = t;
	    auto moved = [this, k] (int v, bool done) {
		s->scale[k] = v;
		if (s->want_livedrag || done)
		    busy ([this, k, done] () { (void) s->dragScale (k, done); });
		else {
		    (void) s->dragScale (k, done);
		    showScales();
		}
	    };
	    a.valueChanged = [moved] (int v) { moved (v, true); };
	    a.drag = [moved] (int v) { moved (v, false); };
	    return (a);
	};
	win32::ScaleArgs l = scale (SkyScene::FOV_S, true, 1, SkyScene::FOV_MAX, L"Field of view scale"),
	    r = scale (SkyScene::ALTDEC_S, true, -SkyScene::ALTDEC_MAX, SkyScene::ALTDEC_MAX, L"Altitude or Declination scale"),
	    b = scale (SkyScene::AZRA_S, false, 0, SkyScene::AZRA_MAX, L"Azimuth or RA scale");
	b.maxOnLeft = !s->aa_mode;

	static const struct { const char *label, *tip; DWORD align; } lbl[3] = {
	    {"FOV:", "Field of View, Deg:Min", SS_LEFT},
	    {"Alt:", "Altitude or Declination, Deg:Min", SS_RIGHT},
	    {"Az:", "Azimuth in Deg:Min or RA in Hours:Min", SS_CENTER}};
	for (int i = 0; i < 3; i++)
	    scalel[i] = vw_control (hwnd, L"STATIC", lbl[i].label, lbl[i].align | SS_NOPREFIX | SS_CENTERIMAGE, 0, 0, 0, 0, 0, lbl[i].tip);
	static const struct { int id; const char *label, *tip; } btn[] = {
	    {SK_90H, "90H", "Set FOV scale to 90:00H"},
	    {SK_1TO1, "1:1", "Resize width to create 1:1 window size"},
	    {SK_2TO1, "2:1", "Resize width to create 2:1 window size"},
	    {SK_IMSIZE, "Image", "Resize to match image aspect ratio"},
	    {SK_ALT_N45, "-45:00", "Press to slide Alt/Dec scale to -45:00"},
	    {SK_ALT_0, "0:00", "Press to slide Alt/Dec scale to 0:00"},
	    {SK_ALT_P45, "45:00", "Press to slide Alt/Dec scale to 45:00"}};
	for (const auto &x : btn)
	    under.push_back (vw_control (hwnd, L"BUTTON", x.label, BS_PUSHBUTTON | WS_TABSTOP, 0, 0, 0, 0, x.id, x.tip));

	win32::DrawingAreaCallbacks cb;
	cb.resize = [this] (int w, int h) {
	    s->resized (w, h);
	    if (isUp())
		show();
	};
	cb.input = [this] (const win32::DrawingInput &e) { input (e); };
	makeTools();
	hist.start();
	mapname = "SkyMap";
	makeBody (&l, &r, &s->win, cb, &b);
	canvas = &s->main;
	SetTimer (hwnd, FS_TIMER, 1000, NULL);		/* fs_timer */
}

void
SkyWin::layout (int w, int h)
{
	if (!area)
	    return;		/* makeBody comes back */
	const int LH = 17, BH = 22;		/* the labels' row, the buttons' */
	int ft = win32::scaleThickness (left), at = win32::scaleThickness (right), bt = win32::scaleThickness (bottom);
	int y = h - BH, x = 0;

	/* 90H 1:1 2:1 [Image] ... the stamp ... -45 0 45 */
	const bool im = s->imon;
	static const int bw[] = {38, 32, 32, 48, 48, 42, 46};
	ShowWindow (under[SK_IMSIZE - SK_90H], im ? SW_SHOWNA : SW_HIDE);
	for (int i = 0; i < 4; i++) {
	    if (i == SK_IMSIZE - SK_90H && !im)
		continue;
	    MoveWindow (under[(size_t)i], x, y, bw[i], BH, TRUE);
	    x += bw[i] + 1;
	}
	int xr = w - (bw[4] + bw[5] + bw[6] + 2);
	MoveWindow (stamp_w, x, y, std::max (xr - x, 0), BH, TRUE);
	for (int i = 4; i < 7; i++) {
	    MoveWindow (under[(size_t)i], xr, y, bw[i], BH, TRUE);
	    xr += bw[i] + 1;
	}

	/* the labels at thirds */
	y -= LH;
	MoveWindow (scalel[SkyScene::FOV_S], 2, y, w*37/100 - 2, LH, TRUE);
	MoveWindow (scalel[SkyScene::AZRA_S], w*37/100, y, w*28/100, LH, TRUE);
	MoveWindow (scalel[SkyScene::ALTDEC_S], w*65/100, y, w - w*65/100 - 2, LH, TRUE);

	/* the tool bars around the map and its scales */
	layTools (w, y);
	y -= bt + 1;
	x = lbw + ft + 1;
	xr = w - rbw - at - 1;
	MoveWindow (bottom, x, y, xr - x, bt, TRUE);
	y -= 1 + tbh;
	MoveWindow (left, lbw, tbh, ft, y, TRUE);
	MoveWindow (right, xr + 1, tbh, at, y, TRUE);
	MoveWindow (area, x, tbh, xr - x, y, TRUE);
}

void
SkyWin::background ()
{
	if (const win32::Theme *t = win32::theme())
	    s->bg_p = (uint32_t)GetRValue (t->window) << 16 | (uint32_t)GetGValue (t->window) << 8 | GetBValue (t->window);
	else {
	    COLORREF c = GetSysColor (COLOR_BTNFACE);
	    s->bg_p = (uint32_t)GetRValue (c) << 16 | (uint32_t)GetGValue (c) << 8 | GetBValue (c);
	}
}

void
SkyWin::restyle ()
{
	if (!s)
	    return;
	background();
	if (isUp())
	    s->all();
	filterSymbols();
	ViewWin::restyle();
}

void
SkyWin::busy (const std::function<void ()> &f)
{
	HCURSOR old = SetCursor (LoadCursor (NULL, IDC_WAIT));

	f();
	show();
	SetCursor (old);
}

void
SkyWin::showScales ()
{
	win32::scaleSetValue (left, s->scale[SkyScene::FOV_S]);
	win32::scaleSetValue (right, s->scale[SkyScene::ALTDEC_S]);
	win32::scaleSetValue (bottom, s->scale[SkyScene::AZRA_S]);
	for (int i = 0; i < 3; i++)
	    vw_settext (scalel[i], s->label ((SkyScene::Scale)i));
}

void
SkyWin::show ()
{
	if (hist.list.empty() && s->sv_w)
	    hist.add (*s);		/* sv_da_exp_cb: how it was at first */
	win32::scaleSetMaxOnLeft (bottom, !s->aa_mode);
	showScales();
	tracking = s->track_op != NULL;
	enable (SK_TRACK, tracking != 0);
	checks();
	stamp (s->stamp);
	win32::drawingAreaShow (area);
	fillTools();
	fillOptions();
	fillFilter (false);
	fillHorizon();
	eyepSizes();
	fillImage();
}

/* sv_update */
void
SkyWin::update (Now *, int)
{
	if (!isUp())
	    return;
	if (popping) {
	    missed = true;		/* skyPopup() comes back to it */
	    return;
	}
	busy ([this] () { s->update(); });
}

/* 66: sv_newres */
void
SkyWin::newres ()
{
	if (!s)
	    return;
	s->colors();
	if (isUp())
	    busy ([this] () { s->update(); });
}

/* sv_newdb */
void
SkyWin::newdb (int appended)
{
	if (!s)
	    return;
	dbs++;
	s->newdb (appended);
	if (isUp())
	    busy ([this] () { s->update(); });
}

void
SkyWin::popdown ()
{
	s->up = false;
	dssStop();
	objlist_close();
	scope_close();
	if (ops)
	    ShowWindow (ops, SW_HIDE);
	for (HWND w : dialogs)
	    ShowWindow (w, SW_HIDE);
}

/* sv_resize: the window, so that the map is w x h */
void
SkyWin::resizeTo (int w, int h)
{
	int ow = s->sv_w, oh = s->sv_h;

	fitArea (w, h);
	/* if already that size, still draw */
	if (s->sv_w == ow && s->sv_h == oh)
	    busy ([this] () { s->all(); });
}

LRESULT
SkyWin::message (UINT m, WPARAM w, LPARAM l, bool &done)
{
	switch (m) {
	case WM_SHOWWINDOW:
	    s->up = w != 0;
	    break;
	case WM_TIMER:
	    if (w == TEL_TIMER) {		/* 68: once, when the window is there */
		KillTimer (hwnd, TEL_TIMER);
		done = true;
		tel_start();
	    }
	    if (w == FS_TIMER) {
		done = true;
		/* not in the middle of something */
		if (isUp() && !IsIconic (hwnd) && !GetCapture() && s->loadfs (0))
		    show();
	    }
	    break;
	case WM_INITMENUPOPUP:
	    if ((HMENU)w == GetSubMenu (bar, 2))
		fillFavs ((HMENU)w);
	    else if ((HMENU)w == GetSubMenu (bar, 3))
		fillTel ((HMENU)w);
	    else if ((HMENU)w == GetSubMenu (bar, 4))
		fillHistMenu ((HMENU)w);
	    break;
	case WM_GETMINMAXINFO:
	    if (minh) {			/* the tool bars must fit */
		RECT o, c;
		GetWindowRect (hwnd, &o);
		GetClientRect (hwnd, &c);
		POINT &t = ((MINMAXINFO *)l)->ptMinTrackSize;
		t.x = std::max (t.x, 440 + (o.right - o.left) - c.right);
		t.y = std::max (t.y, tbh + minh + 40 + (o.bottom - o.top) - c.bottom);
	    }
	    break;
	case WM_COMMAND:
	    {
		int id = LOWORD (w);
		if (l && HIWORD (w) == BN_CLICKED && id >= SK_90H && id <= SK_ALT_P45) {
		    done = true;
		    command (id);
		} else if (l && HIWORD (w) == BN_CLICKED && id >= SK_TOOL0 && id < SK_TOOL0 + (int)tools.size()) {
		    done = true;
		    tool (id - SK_TOOL0);
		} else if (l == 0 && id >= SK_FAV0 && id < SK_DYNEND) {
		    done = true;
		    if (id < SK_HIST0)
			favorite (id - SK_FAV0);
		    else
			histGoto ((size_t)(id - SK_HIST0));
		} else if (l == 0 && id >= SK_TEL0 && id < SK_TEL0 + (int)telhist.size()) {	/* sv_telpd_cb */
		    done = true;
		    Obj o = telhist[(size_t)(id - SK_TEL0)];
		    tel_goto (&o);
		}
	    }
	    break;
	case WM_MENUSELECT:
	    {
		int id = LOWORD (w);
		if (!(HIWORD (w) & MF_POPUP) && id >= SK_FAV0 && id < SK_DYNEND) {
		    tip (id < SK_HIST0 ? "Center on a Favorite" : "Apply this History entry");
		    done = true;
		}
	    }
	    break;
	}
	return (0);
}

/* sv_faving_cb */
void
SkyWin::fillFavs (HMENU m)
{
	Obj **favs;
	int n = fav_get_loaded (&favs);

	while (DeleteMenu (m, 0, MF_BYPOSITION))
	    continue;
	for (int i = 0; i < n && SK_FAV0 + i < SK_HIST0; i++)
	    AppendMenuW (m, MF_STRING, (UINT_PTR)(SK_FAV0 + i), vw_latin (favs[i]->o_name).c_str());
	if (n == 0)
	    AppendMenuW (m, MF_STRING | MF_GRAYED, SK_NOFAVS, L"(none)");
}

/* ---- 68: the telescope ---- */

void
SkyWin::fillTel (HMENU m)
{
	while (GetMenuItemCount (m) > 0 && GetMenuItemID (m, GetMenuItemCount (m) - 1) >= SK_TEL0)
	    DeleteMenu (m, (UINT)GetMenuItemCount (m) - 1, MF_BYPOSITION);
	for (size_t i = 0; i < telnames.size() && SK_TEL0 + i < SK_TELEND; i++)
	    AppendMenuW (m, MF_STRING, (UINT_PTR)SK_TEL0 + i, vw_latin (telnames[i]).c_str());
}

void
SkyWin::addTel (const Obj *op)
{
	std::string n = op->o_name;
	if (n == "Anonymous") {
	    char ra[32], dec[32];
	    fs_ra (ra, op->f_RA);
	    fs_prdec (dec, op->f_dec);
	    n = std::string (ra) + " " + dec;
	}
	if (std::find (telnames.begin(), telnames.end(), n) != telnames.end() || telnames.size() >= SK_TELEND - SK_TEL0)
	    return;
	telnames.push_back (n);
	telhist.push_back (*op);
}

void
SkyWin::scopeMark (Obj *op)
{
	if (isUp() && !popping)
	    busy ([this, op] () { (void) s->mark (op, 0, s->want_keeptelvis, 1, 0, 1, 0.0); });
}

bool
SkyWin::hznOk (Obj *op) const
{
	return (!s || !s->want_clipping || !s->want_hznmap || op->s_alt >= hznp_alt (op->s_az));
}

void
SkyWin::keepTel (bool on)
{
	if (hwnd)
	    enable (SK_KEEPTEL, on);
}

void
SkyWin::showImage (FImage *fip, const std::string &name)
{
	if (!isUp())
	    open();
	image ([&] () { s->im_new (fip, name, 1); });
}

/* sv_fav_cb */
void
SkyWin::favorite (int i)
{
	Obj **favs;
	int n = fav_get_loaded (&favs);

	if (i < 0 || i >= n)
	    return;
	/* turn off following remote inputs when told explicitly to point */
	s->want_keeptelvis = 0;
	Obj *op = favs[i];
	busy ([this, op] () {
	    db_update (op);
	    (void) s->mark (op, 0, 1, 1, 0, 0, 0.0);
	});

	/* put up the same popup as if user right-clicked on the favorite */
	int x, y;
	if (s->loc (s->aa_mode ? op->s_alt : op->s_dec, s->aa_mode ? op->s_az : op->s_ra, &x, &y))
	    skyPopup (x, y, op, NULL);
}

void
SkyWin::command (int id)
{
	if (id == SK_PRINT) {		/* 67 */
	    print_ask ("Sky View", [this] (PSOut &out) { s->print (out); },
		[this] () { return (isUp()); }, "Sky View must be open to print.");
	    return;
	}
	switch (id) {
	case SK_LIST:			/* 67 */
	    objlist_open();
	    break;
	case SK_TELCONF:		/* 68 */
	    scope_open();
	    return;
	case SK_INDI:
	    indi_open();
	    return;
	case SK_TELERASE:		/* sv_erasetelpd */
	    telhist.clear();
	    telnames.clear();
	    return;
	case SK_FSTARS:			/* 64 */
	    fs_open();
	    break;
	case SK_FAVS:
	    favs_open();
	    break;
	case SK_OPTIONS:
	    makeOptions();
	    fillOptions();
	    up (ops);
	    return;
	case SK_FILTER:
	    makeFilter();
	    fillFilter (true);
	    up (filt);
	    return;
	case SK_COORDS:			/* 63 */
	    coordswin()->open();
	    break;
	case SK_HORIZON:
	    makeHorizon();
	    fillHorizon();
	    up (hzn);
	    return;
	case SK_EYEP:
	    makeEyep();
	    eyepSizes();
	    up (eyep);
	    return;
	case SK_HISTORY:
	    makeHist();
	    fillHist();
	    up (histw);
	    return;
	case SK_FITS:
	    makeFits();
	    up (fits);
	    return;
	case SK_IPTOOLS:
	    makeImTools();
	    up (imtools);
	    return;
	case SK_IMREG:
	    makeReg();
	    up (imreg);
	    return;
	case SK_WCS:
	    makeWCS();
	    up (wcs);
	    return;
	case SK_CLOSE:
	    close();
	    return;
	case SK_TRACK:			/* it can only be turned off here */
	    s->track_op = NULL;
	    show();
	    return;
	case SK_90H:
	    busy ([this] () { s->fov90(); });
	    return;
	case SK_1TO1:			/* sv_aspect_cb */
	    resizeTo (s->sv_h, s->sv_h);
	    return;
	case SK_2TO1:
	    resizeTo (s->sv_h & ~1, s->sv_h/2);
	    return;
	case SK_IMSIZE:			/* sv_fovsc_cb 3: the image's shape */
	    if (s->imon) {
		int neww = s->sv_h*s->img.fim.sw/s->img.fim.sh, newh = s->sv_w*s->img.fim.sh/s->img.fim.sw;
		if (neww > s->sv_w)
		    resizeTo (neww, s->sv_h);
		else if (newh > s->sv_h)
		    resizeTo (s->sv_w, newh);
	    }
	    return;
	case SK_ALT_N45:
	case SK_ALT_0:
	case SK_ALT_P45:
	    busy ([this, id] () { s->set_altdec (id == SK_ALT_N45 ? -45 : id == SK_ALT_0 ? 0 : 45); });
	    return;
	}
}

/* sv_da_ptr_eh, and sv_keyboard_input's keys */
void
SkyWin::input (const win32::DrawingInput &e)
{
	typedef win32::DrawingInput I;
	const bool bp = e.type == I::ButtonPress, br = e.type == I::ButtonRelease, mo = e.type == I::Motion;
	const bool m1 = mo && (e.state & 0x100), m2 = mo && (e.state & 0x200), lv = e.type == I::Leave;
	const bool b1p = bp && e.button == 1, b1r = br && e.button == 1, b2p = bp && e.button == 2, b2r = br && e.button == 2;

	if (e.type == I::KeyPress) {
	    auto go = [this] (int what, double f) { busy ([this, what, f] () { s->shortcut (what, f); }); };
	    switch (e.key) {
	    case VK_LEFT: go (0, -0.03125); break;
	    case VK_RIGHT: go (0, 0.03125); break;
	    case VK_UP: go (1, 0.03125); break;
	    case VK_DOWN: go (1, -0.03125); break;
	    case VK_PRIOR: case VK_ADD: case VK_OEM_PLUS: go (2, 0.95); break;
	    case VK_NEXT: case VK_SUBTRACT: case VK_OEM_MINUS: go (2, 1.05); break;
	    }
	    return;
	}
	if (bp && e.button >= 4) {
	    busy ([this, &e] () { s->wheel (e.button == 4); });
	    return;
	}

	double altdec = 0, azra = 0;
	const bool inwin = !lv && e.x >= 0 && e.x < s->sv_w && e.y >= 0 && e.y < s->sv_h;
	const bool inside = inwin && s->unloc (e.x, e.y, &altdec, &azra);
	s->ptr.x = e.x;
	s->ptr.y = e.y;
	s->ptr.in = inwin;
	s->ptr.buttons = !lv && !br && (bp || (e.state & 0x700));

	if (e.button == 3) {
	    if (bp)
		pick (e.x, e.y);
	    return;
	}
	if ((b2p || m2 || b2r) && !s->imon) {		/* button 2 drags the sky */
	    if (inside) {
		if (b2p) {
		    lastx = e.x;
		    lasty = e.y;
		}
		SetCursor (LoadCursor (NULL, IDC_SIZEALL));
		/* don't draw on b2r if live dragging -- tends to lurch */
		if ((!s->want_livedrag && b2r) || (s->want_livedrag && m2)) {
		    s->drag (lastx, lasty, e.x, e.y);
		    lastx = e.x;
		    lasty = e.y;
		    show();
		}
	    }
	    if (b2r)
		SetCursor (LoadCursor (NULL, IDC_ARROW));
	    return;
	}

	if (b1p && inwin && s->imon && s->img.step != SkyImage::S_NONE) {	/* 62: registration wants a star */
	    if (s->img.step == SkyImage::S22)
		image ([this, &e] () { s->im_regstar (e.x, e.y); });
	    else
		s->im_regstar (e.x, e.y);
	    regFill();
	    win32::drawingAreaShow (area);
	    return;
	}

	if (horizon().editing && inside && (b1p || (drawing && (m1 || b1r)))) {
	    /* drawing new horizon -- temp suppress other mouse actions */
	    double alt = altdec, az = azra;
	    if (!s->aa_mode)
		svv_other (&mainmodel().now, altdec, azra, 0, &alt, &az);
	    if (b1p) {
		drawing = true;
		horizon().raw (1);
	    }
	    s->draw_hznProfile();
	    horizon().add (b1p, alt, az);
	    s->report (b1p, 0, e.x, e.y, altdec, azra);
	    s->draw_hznProfile();
	    if (b1r) {
		drawing = false;
		horizon().raw (0);
		busy ([this] () { s->all(); });
	    } else
		win32::drawingAreaShow (area);
	    return;
	}

	/* 59: button 1 takes hold of the sky, unless it draws a box (or, with Shift, measures from where it
	 * was pressed, as in the original) */
	if (b1p && inwin && !roi && !s->imon && !(e.state & 1)) {
	    hand.press (e.x, e.y);
	    hand.held = inside;
	    hand.la = altdec;
	    hand.lo = azra;
	    SetCursor (win32::handCursor());
	} else if (b1r)
	    hand.release();
	int hdx, hdy;
	if (m1 && hand.down) {
	    SetCursor (win32::handCursor());
	    if (!hand.move (e.x, e.y, hdx, hdy))
		return;
	    s->grab (hand, hdx, hdy);
	    show();
	    if (!s->want_report || !s->unloc (e.x, e.y, &altdec, &azra))
		return;
	}

	/* 62: to the brightest pixel near by, if snap is on */
	int sx = e.x, sy = e.y;
	if (inwin && tsnap)
	    s->im_snap (e.x, e.y, &sx, &sy);

	/* region of interest: erase before the coordinates */
	if (inwin && roi) {
	    if (b1p) {
		if (s->zoomok)
		    s->zm_draw();	/* erase current, if any */
		/* discard subsequent undos, init new location, show hope */
		s->zm_cutundo();
		s->wzm.x0 = s->wzm.x1 = sx;
		s->wzm.y0 = s->wzm.y1 = sy;
		s->zoomok = true;
	    } else if (m1)
		s->zm_draw();		/* erase old */
	}

	/* show coords if on or dragging */
	if (inside && (s->want_report || b1p || m1))
	    s->report (b1p, (b1p || m1) && roi, e.x, e.y, altdec, azra);

	/* 62: glass, slice and photom; the glass' area between erase and draw of the slice's line */
	if (inwin && s->imon && (b1p || m1)) {
	    if (tslice && m1)
		s->im_slice (0, sx, sy);
	    if (tglass) {
		s->im_glass (b1p, sx, sy, true);
		SetCursor (LoadCursor (NULL, IDC_CROSS));
	    }
	    if (tslice)
		s->im_slice (b1p ? -1 : 1, sx, sy);
	    if (tgauss) {			/* si_doGauss */
		double ix, iy;
		svv_win2im (s->view(), sx, sy, &ix, &iy);
		s->im_photom (ix, iy);
	    }
	}

	/* clean stuff off when finished or leave */
	if (s->imon && (tglass || tslice) && (b1r || lv)) {
	    s->copy_sky();
	    SetCursor (LoadCursor (NULL, IDC_ARROW));
	} else if (lv || (b1r && !s->want_report) || (!inwin && !b1r))
	    s->erase_report();

	if (roi) {
	    if (inwin && m1) {
		s->wzm.x1 = sx;
		s->wzm.y1 = sy;
		s->zm_draw();
		s->im_roi();
	    }
	    if (b1r)			/* no area no box */
		s->zoomok = s->wzm.x0 != s->wzm.x1 && s->wzm.y0 != s->wzm.y1;
	    if (b1p || b1r)
		fillTools();
	}
	fillMeasures (false);
	win32::drawingAreaShow (area);
}

/* ---- the Options window (sv_create_options) ---- */

void
SkyWin::makeOptions ()
{
	static const DWORD CB = BS_AUTOCHECKBOX | WS_TABSTOP, RB = BS_RADIOBUTTON;
	const int RH = 19, C1 = 206, C2 = 180, M = 10;

	if (ops)
	    return;
	ops = vw_window (hwnd, "Sky options", WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_CLIPCHILDREN, C1 + C2, 400,
	    [this] (HWND, UINT m, WPARAM w, LPARAM, bool &done) -> LRESULT {
		if (m == WM_COMMAND && HIWORD (w) == BN_CLICKED) {	/* a menu entry's, and Enter's (IDOK) too */
		    done = true;
		    option (LOWORD (w));
		}
		return (0);
	    });
	auto head = [&] (const char *t, int x, int y, int w) {
	    (void) vw_control (ops, L"STATIC", t, SS_LEFT | SS_NOPREFIX, x, y, w, 16, 0, NULL);
	};
	auto check = [&] (const char *t, DWORD st, int x, int y, int w, int id, int *flag, int bit, bool on, const char *tp) {
	    (void) vw_control (ops, L"BUTTON", t, st, x, y, w, 17, id, tp);
	    opchecks.push_back (OpCheck {id, flag, bit, on});
	};
	int y = M, x = M, w = C1 - 2*M, h2 = w/2;

	/* simulate a radio boxes for alt-az/ra-dec and spherical/cylindrical */
	head ("Display mode:", x, y, w);
	y += 18;
	/* a group each: the arrow keys go round in it */
	check ("Alt-Az", RB | WS_GROUP, x, y, h2, OP_AA, &s->aa_mode, 0, true, "Orient display with Az Left-Right, Alt Up-Down");
	check ("RA-Dec", RB, x, y + RH, h2, OP_RD, &s->aa_mode, 0, false, "Orient display with RA Left-Right, Dec Up-Down");
	check ("Sphere", RB | WS_GROUP, x + h2, y, h2, OP_SPH, &s->cyl_proj, 0, false, "Draw using Spherical projection");
	check ("Cylinder", RB, x + h2, y + RH, h2, OP_CYL, &s->cyl_proj, 0, true, "Draw using Cylindrical projection");
	y += RH;
	y += RH + 8;

	/* sv_create_grid_option */
	head ("Grid Control:", x, y, w);
	y += 18;
	check ("Grid", CB | WS_GROUP, x, y, h2, OP_GRID, &s->want_grid, 0, true, "Overlay map with a coordinate grid");
	check ("Auto", CB, x + h2, y, h2, OP_AUTO, &s->want_autogrid, 0, true, "Whether to automatically set grid spacing");
	y += RH + 1;
	for (int i = 0; i < 2; i++) {		/* 0: V, 1: H */
	    opgridl[i] = vw_control (ops, L"STATIC", "", SS_LEFT | SS_NOPREFIX, x, y + 3, 40, 16, 0, NULL);
	    opgrid[i] = vw_control (ops, L"EDIT", "", WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL, x + 44, y, w - 44, 21,
			i ? OP_HGRID : OP_VGRID, i ? "Horizontal grid step size" : "Vertical grid step size");
	    SendMessageW (opgrid[i], EM_SETLIMITTEXT, GRIDLEN, 0);
	    y += 24;
	}
	check ("Alt-Az", RB | WS_GROUP, x, y, h2, OP_AAGRID, &s->want_aagrid, 0, true, "Draw Alt-Az grid");
	check ("RA-Dec", RB, x, y + RH, h2, OP_RDGRID, &s->want_aagrid, 0, false, "Draw RA-Dec grid");
	check ("Labels", CB | WS_GROUP, x + h2, y, h2, OP_GRIDLBL, &s->want_gridlbl, 0, true, "Add labels to grid lines");
	y += RH;
	y += RH + 8;

	/* the Constellations options */
	head ("Constellation:", x, y, w);
	y += 18;
	opcns = vw_control (ops, L"BUTTON", s->cnsfile.c_str(), BS_PUSHBUTTON | WS_TABSTOP, x, y, w, 23, OP_CNSFILE,
								"Select a constellation figure definition file");
	y += 27;
	for (int i = 0; i < 4; i++) {
	    check (cnsopts[i].label, CB, x, y, w, OP_CNS + i, &((*s).*cnsopts[i].flag), 0, true, cnsopts[i].tip);
	    y += RH;
	}
	y += 8;

	/* sv_create_op_lbl */
	head ("Labeling:", x, y, w);
	y += 18;
	head ("N", x + 2, y, 14);
	head ("M", x + 21, y, 14);
	y += 16;
	for (int i = 0; i < 4; i++) {
	    int k = lblopts[i].k;
	    check ("", CB, x, y, 16, OP_LBLN + i, &s->lblflags[k], OBJF_NLABEL, true, lblopts[i].ntip);
	    check ("", CB, x + 20, y, 16, OP_LBLM + i, &s->lblflags[k], OBJF_MLABEL, true, lblopts[i].mtip);
	    std::wstring t = vw_latin (lblopts[i].stip);
	    win32::ScaleArgs a;
	    a.vertical = false;
	    a.maximum = MAXBRLBLS;
	    a.value = s->brightest[k];
	    a.multiple = 1;
	    a.tip = t.c_str();
	    a.valueChanged = [this, k] (int v) {	/* sv_brs_cb */
		s->brightest[k] = v;
		busy ([this] () { s->all(); });
	    };
	    opscale[k] = win32::createScale (ops, OP_SCALE + i, a);
	    MoveWindow (opscale[k], x + 42, y, w - 42 - 62, 16, FALSE);
	    head (lblopts[i].label, x + w - 58, y, 58);
	    y += RH;
	}
	int bottom_ = y;

	/* the collection of options */
	x = C1;
	y = M;
	head ("View Options:", x, y, C2 - M);
	y += 18;
	for (int i = 0; i < (int)(sizeof(vopts)/sizeof(vopts[0])); i++) {
	    check (vopts[i].label, CB, x, y, C2 - M, OP_VIEW + i, &((*s).*vopts[i].flag), 0, true, vopts[i].tip);
	    y += RH + 3;
	}
	(void) vw_control (ops, L"BUTTON", "Help", WS_TABSTOP, x, bottom_ - 26, 76, 24, OP_HELP, "Additional details");
	(void) vw_control (ops, L"BUTTON", "Close", WS_TABSTOP, x + 84, bottom_ - 26, 76, 24, OP_CLOSE, "Close this dialog");
	vw_fit (ops, C1 + C2, bottom_ + M);

	std::string rx = vr_res ({"SkyOps", "x"}), ry = vr_res ({"SkyOps", "y"});
	if (!rx.empty() && !ry.empty())
	    SetWindowPos (ops, NULL, atoi (rx.c_str()), atoi (ry.c_str()), 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
	vw_keepgeo (ops, "SkyOps");
	vw_help (ops, OP_HELP, "SkyView_ops");
}

void
SkyWin::fillOptions ()
{
	if (!ops)
	    return;
	for (const OpCheck &o : opchecks) {
	    bool set = o.bit ? (*o.flag & o.bit) != 0 : (*o.flag != 0) == o.on;
	    HWND c = GetDlgItem (ops, o.id);
	    if ((SendMessageW (c, BM_GETCHECK, 0, 0) == BST_CHECKED) != set)
		SendMessageW (c, BM_SETCHECK, set ? BST_CHECKED : BST_UNCHECKED, 0);
	    /* Tab goes to the chosen one of a group: a radio button that gets the focus is clicked */
	    DWORD st = (DWORD)GetWindowLongW (c, GWL_STYLE);
	    if ((st & BS_TYPEMASK) == BS_RADIOBUTTON)
		SetWindowLongW (c, GWL_STYLE, (LONG)(set ? st | WS_TABSTOP : st & ~(DWORD)WS_TABSTOP));
	}
	for (int i = 0; i < 2; i++) {
	    vw_settext (opgridl[i], s->gridlabel (i));
	    if (GetFocus() != opgrid[i])	/* else it is being typed */
		vw_settext (opgrid[i], i ? s->hgrid : s->vgrid);
	}
	vw_settext (opcns, s->cnsfile);
	for (const auto &l : lblopts)
	    win32::scaleSetValue (opscale[l.k], s->brightest[l.k]);
}

/* the files a constellation figure can come from: *.csf in auxil, the user's and ours (fsmenu.cpp) */
void
SkyWin::chooseCns ()
{
	std::vector<std::string> names;

	for (const std::string &d : {std::string (xehost().privateDir()), std::string (getShareDir()) + "/auxil"})
	    if (DIR *dp = opendir (d.c_str())) {
		while (struct dirent *e = readdir (dp)) {
		    std::string n = e->d_name;
		    if (n.size() > 4 && !strcasecmp (n.c_str() + n.size() - 4, ".csf"))
			names.push_back (n);
		}
		closedir (dp);
	    }
	std::sort (names.begin(), names.end());
	names.erase (std::unique (names.begin(), names.end()), names.end());
	std::vector<ViewPopLine> l;
	for (size_t i = 0; i < names.size(); i++)
	    l.push_back (ViewPopLine {names[i], (int)i + 1, names[i] == s->cnsfile});
	if (l.empty())
	    return;
	RECT r;
	GetClientRect (opcns, &r);
	int id = popup (opcns, 0, r.bottom, l);
	if (id > 0)
	    busy ([&] () { (void) s->loadcns (names[(size_t)id - 1]); });
}

/* a control of the Options window: the callbacks of skyviewmenu3.cpp */
void
SkyWin::option (int id)
{
	auto set = [this, id] () { return (SendMessageW (GetDlgItem (ops, id), BM_GETCHECK, 0, 0) == BST_CHECKED); };

	switch (id) {
	case IDCANCEL:
	case OP_CLOSE:
	    ShowWindow (ops, SW_HIDE);
	    return;
	case OP_AA:
	case OP_RD:
	    busy ([this, id] () { s->set_aa (id == OP_AA); });
	    return;
	case OP_SPH:
	case OP_CYL:
	    busy ([this, id] () { s->set_cyl (id == OP_CYL); });
	    return;
	case OP_GRID:
	case OP_AUTO:
	case OP_GRIDLBL:
	case OP_AAGRID:
	case OP_RDGRID:
	    {
		int *p = id == OP_GRID ? &s->want_grid : id == OP_AUTO ? &s->want_autogrid :
			id == OP_GRIDLBL ? &s->want_gridlbl : &s->want_aagrid;
		*p = id == OP_AAGRID ? 1 : id == OP_RDGRID ? 0 : set();
		busy ([this, p] () { s->grid (p); });
	    }
	    return;
	case IDOK:			/* Enter: sv_gridtf_cb */
	    if (GetFocus() == opgrid[0] || GetFocus() == opgrid[1]) {
		std::string *g[2] = {&s->vgrid, &s->hgrid};
		for (int i = 0; i < 2; i++) {
		    wchar_t b[GRIDLEN + 1];
		    GetWindowTextW (opgrid[i], b, GRIDLEN + 1);
		    g[i]->clear();
		    for (const wchar_t *p = b; *p; p++)
			*g[i] += (char)*p;
		}
		busy ([this] () { s->gridtext(); });
	    }
	    return;
	case OP_CNSFILE:
	    chooseCns();
	    return;
	}
	if (id >= OP_VIEW && id < OP_VIEW + (int)(sizeof(vopts)/sizeof(vopts[0]))) {
	    int *p = &((*s).*vopts[id - OP_VIEW].flag);
	    *p = set();
	    busy ([this, p] () { s->option (p); });
	} else if (id >= OP_CNS && id < OP_CNS + 4) {
	    int *p = &((*s).*cnsopts[id - OP_CNS].flag);
	    *p = set();
	    busy ([this, p] () { s->option (p); });
	} else if (id >= OP_LBLN && id < OP_LBLN + 4) {
	    s->lblflags[lblopts[id - OP_LBLN].k] ^= OBJF_NLABEL;
	    busy ([this] () { s->all(); });
	} else if (id >= OP_LBLM && id < OP_LBLM + 4) {
	    s->lblflags[lblopts[id - OP_LBLM].k] ^= OBJF_MLABEL;
	    busy ([this] () { s->all(); });
	}
}

ViewWin *
skywin (void)
{
	static SkyWin w;

	return (&w);
}

/* 68: for the telescope's windows */
static SkyWin &
sky ()
{
	return (*static_cast<SkyWin *>(skywin()));
}

void
sky_scopemark (Obj *op)
{
	sky().scopeMark (op);
}

bool
sky_hznok (Obj *op)
{
	return (sky().hznOk (op));
}

void
sky_keeptel (bool on)
{
	sky().keepTel (on);
}

void
sky_image (FImage *fip, const std::string &name)
{
	sky().showImage (fip, name);
}
