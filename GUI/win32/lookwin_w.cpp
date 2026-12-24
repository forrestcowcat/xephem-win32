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
/* lookwin_w.cpp: Preferences > Fonts and Preferences > Colors (saveres.cpp's srf_* and src_*), 66, requested
 * by Forrest Cowcat.  Choose what to do first, then a target from the menus: its font or colour is shown,
 * set, or set back to what was last saved.  look_newres() then does what the many *_newres() did.
 */
#include "w32.h"

#include <stdio.h>
#include <string.h>
#include <algorithm>
#include <vector>

#include <cowkit_motif/Xm/DrawingA_win32.h>
#include <cowkit_motif/Xm/Palette_win32.h>
#include <cowkit_motif/Xm/Scale_win32.h>
#include "drawlist_w.h"
#include "host.h"
#include "dlg_w.h"
#include "look_w.h"
#include "setwins_w.h"

using namespace cowkit::motif;
using namespace dlg;

namespace {

struct Choice {
    const char *title;
    const char *res, *res2;		/* NULL: a menu's title */
    const char *tip;
};

/* N.B. a line without a resource starts a menu */
const Choice fchoices[] = {
    {"Buttons", NULL, NULL, "Target fonts in Buttons and labels"},
    {"Push buttons", "XEphem*XmPushButton.fontList", "XEphem*XmPushButtonGadget.fontList", "Font for all push buttons"},
    {"Toggle buttons", "XEphem*XmToggleButton.fontList", "XEphem*XmToggleButtonGadget.fontList", "Font for all toggle buttons"},
    {"Cascade buttons", "XEphem*XmCascadeButton.fontList", "XEphem*XmCascadeButtonGadget.fontList", "Font for all buttons that spring pulldown menus"},
    {"Text", NULL, NULL, "Target fonts for text in various contexts"},
    {"Text fields", "XEphem*XmTextField.fontList", NULL, "Font for all 1-line text fields"},
    {"Text boxes", "XEphem*XmText.fontList", NULL, "Font for all multiline text fields"},
    {"Lists", "XEphem*XmList.fontList", NULL, "Font for text presented in lists"},
    {"Labels", "XEphem*XmLabel.fontList", "XEphem*XmLabelGadget.fontList", "Font for all passive labels"},
    {"Scales", "XEphem*XmScale.fontList", NULL, "Font for scales using standard Motif labeling"},
    {"Annotation", "XEphem.AnnoFont", NULL, "Font for user annotation entries"},
    {"Tips", "XEphem.tipFont", NULL, "Font for the help tip balloons"},
    {"Other", NULL, NULL, "Target fonts in various contexts"},
    {"Sky constel", "XEphem.CnsFont", NULL, "Font to draw constellation names in Sky View"},
    {"Sky grid", "XEphem.SkyGridFont", NULL, "Font to draw the grid labels in Sky View"},
    {"Greek", "XEphem.viewsGreekFont", NULL, "Font for Greek portion of Bayer names in map views"},
    {"Cursor data", "XEphem.cursorTrackingFont", NULL, "Font to show the cursor tracking coordinates in maps"},
    {"Map trails", "XEphem.trailsFont", NULL, "Font for time trails in maps"},
    {"Map labels", "XEphem.viewsFont", NULL, "Font to label objects in map views"},
    {"Moons labels", "XEphem.moonsFont", NULL, "Font to label moons in map views"},
};

const Choice cchoices[] = {
    {"Text", NULL, NULL, "Target colors used for text in various contexts"},
    {"Labels", "XEphem*XmLabel.foreground", "XEphem*XmLabelGadget.foreground", "Color of passive labels"},
    {"Arrow buttons", "XEphem*XmArrowButton.foreground", "XEphem*XmArrowButtonGadget.foreground", "Color of arrow buttons"},
    {"Push buttons", "XEphem*XmPushButton.foreground", "XEphem*XmPushButtonGadget.foreground", "Color of push buttons"},
    {"Toggle buttons", "XEphem*XmToggleButton.foreground", "XEphem*XmToggleButtonGadget.foreground", "Color of toggle buttons"},
    {"Cascade buttons", "XEphem*XmCascadeButton.foreground", "XEphem*XmCascadeButtonGadget.foreground", "Color of buttons that pull down menus"},
    {"Text fields", "XEphem*XmTextField.foreground", NULL, "Color of 1-line text fields"},
    {"Text boxes", "XEphem*XmText.foreground", NULL, "Color of multiline text fields"},
    {"Lists", "XEphem*XmList.foreground", NULL, "Color of text presented in lists"},
    {"Scales", "XEphem*XmScale.foreground", NULL, "Color of text used in slider controls"},
    {"Annotation", "XEphem.AnnoColor", NULL, "Color of user annotation entries"},
    {"Night vision", "XEphem.NightColor", NULL, "Color of text in Night vision mode"},
    {"Moon overlay", "XEphem.MoonAnnotColor", NULL, "Color of text overlay on Moon view"},
    {"Mars overlay", "XEphem.MarsAnnotColor", NULL, "Color of text overlay on Mars view"},
    {"Tips", "XEphem.tipForeground", NULL, "Color of text in bubble tips"},
    {"NaaG", "XEphem.NaaGOneColor", NULL, "Single color to use in Night at a Glance"},
    {"Backgrounds", NULL, NULL, "Target colors in various background contexts"},
    {"- All -", "XEphem*background", NULL, "Color of all backgrounds -- do first, then details"},
    {"Text fields", "XEphem*XmTextField.background", NULL, "Color of 1-line text field backgrounds"},
    {"Text boxes", "XEphem*XmText.background", NULL, "Color of multiline text field backgrounds"},
    {"Lists", "XEphem*XmList.background", NULL, "Color of lists background"},
    {"Tips", "XEphem.tipBackground", NULL, "Color of background in bubble tips"},
    {"Moon", "XEphem.MoonBackground", NULL, "Color of background in Moon window"},
    {"Mars", "XEphem.MarsBackground", NULL, "Color of background in Mars windows"},
    {"Jupiter", "XEphem.JupiterBackground", NULL, "Color of background in Jupiter window"},
    {"Saturn", "XEphem.SaturnBackground", NULL, "Color of background in Saturn window"},
    {"Uranus", "XEphem.UranusBackground", NULL, "Color of background in Uranus window"},
    {"Solar system", "XEphem.SolSysBackground", NULL, "Color of background in Solar system windows"},
    {"Sky", NULL, NULL, "Target colors used in Sky View"},
    {"Background sky", "XEphem.SkyColor", NULL, "Color of Sky View sky background"},
    {"Cns bounds", "XEphem.SkyCnsBndColor", NULL, "Color of Sky View constellation boundaries"},
    {"Cns figures", "XEphem.SkyCnsFigColor", NULL, "Color of Sky View constellation figures"},
    {"Cns names", "XEphem.SkyCnsNamColor", NULL, "Color of Sky View constellation names"},
    {"Annotation", "XEphem.SkyAnnotColor", NULL, "Sky View annotation color"},
    {"Eyepieces", "XEphem.SkyEyePColor", NULL, "Color of Sky View eyepieces"},
    {"Grid", "XEphem.SkyGridColor", NULL, "Color of Sky View grid and labels"},
    {"Milky Way", "XEphem.SkyMWColor", NULL, "Color of Milky Way outline in Sky View"},
    {"Coord planes", "XEphem.SkyEqColor", NULL, "Color of Sky View equatorial, ecliptic and galactic planes"},
    {"Horizon", "XEphem.HorizonColor", NULL, "Color of Sky View horizon profile"},
    {"Dim star", "XEphem.DimStarColor", NULL, "Color of Sky View stars near mag cutoff"},
    {"Earth", NULL, NULL, "Target colors used in Earth view"},
    {"Sun light", "XEphem.EarthSunColor", NULL, "Color of sunlit portion of Earth surface"},
    {"Grid", "XEphem.EarthGridColor", NULL, "Color of coordinate grid"},
    {"Sites", "XEphem.EarthSiteColor", NULL, "Color of dots which denote each pickable Site"},
    {"Totality", "XEphem.EarthEclipseColor", NULL, "Color of mark denoting location of totality during solar eclipse"},
    {"Continents", "XEphem.EarthBorderColor", NULL, "Color used to draw continent outlines"},
    {"Here cross", "XEphem.EarthHereColor", NULL, "Color of cross marking focus position"},
    {"Great Circle", "XEphem.EarthGreatCircleColor", NULL, "Color of Great Circle"},
    {"Background", "XEphem.EarthBackground", NULL, "Color of background in Earth window"},
    {"Objects", NULL, NULL, "Target colors used to identify specific objects or code a major characteristic"},
    {"Mercury", "XEphem.mercuryColor", NULL, "Color used to draw Mercury on maps"},
    {"Venus", "XEphem.venusColor", NULL, "Color used to draw Venus on maps"},
    {"Mars", "XEphem.marsColor", NULL, "Color used to draw Mars on maps"},
    {"Jupiter", "XEphem.jupiterColor", NULL, "Color used to draw Jupiter on maps"},
    {"Saturn", "XEphem.saturnColor", NULL, "Color used to draw Saturn on maps"},
    {"Uranus", "XEphem.uranusColor", NULL, "Color used to draw Uranus on maps"},
    {"Neptune", "XEphem.neptuneColor", NULL, "Color used to draw Neptune on maps"},
    {"Pluto", "XEphem.plutoColor", NULL, "Color used to draw Pluto on maps"},
    {"Sun", "XEphem.sunColor", NULL, "Color used to draw the Sun on maps"},
    {"Moon", "XEphem.moonColor", NULL, "Color used to draw the Moon on maps"},
    {"Asteroids", "XEphem.solSysColor", NULL, "Color used to draw asteroids and comets on maps"},
    {"Satellites", "XEphem.satellitesColor", NULL, "Color used to draw earth satellites on maps"},
    {"Other objs", "XEphem.otherObjColor", NULL, "Color used to draw objects of unknown type on maps"},
};

const int NFC = (int)(sizeof(fchoices)/sizeof(fchoices[0])), NCC = (int)(sizeof(cchoices)/sizeof(cchoices[0]));

enum {
    LK_CLOSE = 100, LK_HELP, LK_GRAB, LK_CLEARH, LK_NIGHT, LK_GETC, LK_GETD, LK_SET, LK_SETD, LK_HIST, LK_NAME, LK_ALL, LK_CLEARP,
    LK_SEARCH, LK_RGB, LK_HSV, LK_S1, LK_S2, LK_S3, LK_TARGET = 200
};

/* what the two windows have in common */
class LookWin : public ViewWin
{
    public:
	LookWin (const char *res, const Choice *c, int nc, const char *what) : ViewWin (res, NULL), ch (c), nch (nc), what (what) {}
	void show (void) { open(); }
    protected:
	const Choice *ch;
	int nch;
	const char *what;
	void update (Now *, int) override {}
	HWND hist = NULL;
	std::string t1, t2, t3, t4;

	std::vector<ViewMenu> menus (std::vector<ViewItem> control);
	int actions (int y);			/* create the first rows; returns where they end */
	void command (int id) override;
	void target (const Choice &c);
	void addHistory (const std::string &s);
	std::string picked (HWND list);
	virtual void stage (const std::string &s) = 0;	/* show it, as what would be set */
	virtual std::string staged (void) = 0;
	virtual bool valid (const std::string &s) = 0;	/* else it says so */
	LRESULT message (UINT m, WPARAM w, LPARAM l, bool &done) override;
};

std::vector<ViewMenu>
LookWin::menus (std::vector<ViewItem> control)
{
	std::vector<ViewMenu> m = {{"&Control", control}};

	for (int i = 0; i < nch; i++) {
	    if (!ch[i].res)
		m.push_back (ViewMenu {ch[i].title, {}});
	    else
		m.back().items.push_back (ViewItem {ch[i].title, ch[i].tip, LK_TARGET + i, NULL, 0, 0});
	}
	m.push_back (ViewMenu {"&Help", {{"&Help", "More info about this window", LK_HELP, NULL, 0, 0}}});
	return (m);
}

int
LookWin::actions (int y)
{
	const int M = 12;

	t1 = std::string ("Choosing a menu target retrieves its current ") + what;
	t2 = std::string ("Choosing a menu target retrieves its default ") + what;
	t3 = std::string ("Choosing a menu target sets its ") + what;
	t4 = std::string ("Choosing a menu target restores its default ") + what;
	vw_control (hwnd, L"STATIC", "Choose action here first:", LB, M, y, 300, 20, 0, NULL);
	y += 22;
	const struct { int id; const char *l, *tip; } r[] = {{LK_GETC, "Get current", t1.c_str()}, {LK_GETD, "Get default", t2.c_str()},
	    {LK_SET, "Set", t3.c_str()}, {LK_SETD, "Restore default", t4.c_str()}};
	for (int i = 0; i < 4; i++)
	    vw_control (hwnd, L"BUTTON", r[i].l, RB | (i ? 0 : WS_GROUP | WS_TABSTOP), M + 12 + (i & 1)*140, y + (i/2)*22, 130, 22, r[i].id, r[i].tip);
	set (hwnd, LK_GETC, true);
	y += 48;
	vw_control (hwnd, L"STATIC", "Then set target from menus above.", LB | WS_GROUP, M, y, 300, 20, 0, NULL);
	return (y + 26);
}

/* add s to the history if it is not there */
void
LookWin::addHistory (const std::string &s)
{
	std::wstring w = vw_latin (s);
	LRESULT i = SendMessageW (hist, LB_FINDSTRINGEXACT, (WPARAM)-1, (LPARAM)w.c_str());

	if (s.empty())
	    return;
	if (i == LB_ERR)
	    i = SendMessageW (hist, LB_ADDSTRING, 0, (LPARAM)w.c_str());
	SendMessageW (hist, LB_SETCURSEL, (WPARAM)i, 0);
}

std::string
LookWin::picked (HWND l)
{
	LRESULT i = SendMessageW (l, LB_GETCURSEL, 0, 0);

	if (i == LB_ERR)
	    return ("");
	std::wstring w ((size_t)SendMessageW (l, LB_GETTEXTLEN, (WPARAM)i, 0) + 1, L'\0');
	SendMessageW (l, LB_GETTEXT, (WPARAM)i, (LPARAM)&w[0]);
	w.resize (wcslen (w.c_str()));
	std::string s;
	for (wchar_t c : w)
	    s += c < 256 ? (char)c : '?';
	return (s);
}

/* "XEphem*XmLabel.foreground" by its parts */
std::vector<std::string>
parts (const char *name)
{
	std::vector<std::string> v;

	for (const char *p = name + strlen (W32_APPCLASS) + 1; *p; ) {
	    size_t n = strcspn (p, ".*");
	    v.emplace_back (p, n);
	    p += n + (p[n] != '\0');
	}
	return (v);
}

/* srf_go_cb, srf_*_cb, src_fg_cb, src_bg_cb, src_obj_cb, src_appres_cb: a target was chosen */
void
LookWin::target (const Choice &c)
{
	bool setdef = isset (hwnd, LK_SETD);

	if (setdef)
	    stage (save_was (c.res));
	if (!setdef && !isset (hwnd, LK_SET)) {		/* srf_getshow, src_getshow */
	    std::string v = isset (hwnd, LK_GETC) ? vr_res (parts (c.res)) : save_was (c.res);
	    stage (v);
	    addHistory (v);
	    return;
	}
	/* srf_install, src_install */
	std::string v = staged();
	if (!valid (v))
	    return;
	for (const char *r : {c.res, c.res2})
	    if (r) {
		w32_res().putLine ((std::string (r) + ": " + v).c_str());
		addHistory (save_was (r));
	    }
	addHistory (v);
	stage (v);			/* make sure showing on scales */
	watch ([] () { look_newres(); });
}

void
LookWin::command (int id)
{
	switch (id) {
	case LK_CLOSE:
	    SendMessageW (hwnd, WM_CLOSE, 0, 0);
	    break;
	case LK_CLEARH:
	    SendMessageW (hist, LB_RESETCONTENT, 0, 0);
	    break;
	case LK_GETC: case LK_GETD: case LK_SET: case LK_SETD:
	    for (int i : {LK_GETC, LK_GETD, LK_SET, LK_SETD})
		set (hwnd, i, i == id);
	    break;
	default:
	    if (id >= LK_TARGET && id < LK_TARGET + nch)
		target (ch[id - LK_TARGET]);
	}
}

LRESULT
LookWin::message (UINT m, WPARAM w, LPARAM l, bool &done)
{
	if (m == WM_COMMAND && l && HIWORD (w) == BN_CLICKED && LOWORD (w) != IDHELP) {	/* the buttons */
	    command (LOWORD (w));
	    done = true;
	    return (0);
	}
	return (ViewWin::message (m, w, l, done));
}

/* ---- fonts ---- */

class FontWin : public LookWin
{
    public:
	FontWin () : LookWin ("Fonts", fchoices, NFC, "font") {}
	void restyle (void) override { ViewWin::restyle(); if (sample) paint(); }
    protected:
	void create (void) override;
	void command (int id) override;
	void layout (int w, int h) override;
	LRESULT message (UINT m, WPARAM w, LPARAM l, bool &done) override;
	void stage (const std::string &s) override;
	std::string staged (void) override { return (name); }
	bool valid (const std::string &s) override;
    private:
	HWND pattern = NULL, all = NULL, sname = NULL, sample = NULL;
	XCanvas cv;
	std::string name;
	void search (void);
	void paint (void);
	int y1 = 0, y2 = 0;
};

bool
FontWin::valid (const std::string &s)
{
	if (!s.empty() && !XCanvas::fontNames (s).empty())
	    return (true);
	host_msg (1, "%s\nFont not found", s.c_str());
	return (false);
}

/* srf_showsample */
void
FontWin::stage (const std::string &s)
{
	if (!valid (s))
	    return;
	name = s;
	vw_settext (sname, name);
	paint();
}

void
FontWin::paint ()
{
	static const char *const lines[] = {"ABCDEFGHIJKLMNOPQRSTUVWXYZ", "abcdefghijklmnopqrstuvwxyz",
	    "01234567890 \261\262\263\264\265\266\267\270\271\260"};
	const win32::Palette p = win32::palette();
	auto rgb = [] (COLORREF c) { return ((uint32_t)GetRValue (c) << 16 | (uint32_t)GetGValue (c) << 8 | GetBValue (c)); };
	XPen bg, fg;

	bg.fg = rgb (p.background);
	fg.fg = rgb (p.foreground);
	fg.font = name.empty() ? "fixed" : name;
	cv.fillRectangle (bg, 0, 0, cv.width(), cv.height());
	int asc = 10, h = 14;
	{
	    XFontInfo f = XCanvas::font (fg.font);
	    if (f.ok) {
		asc = f.ascent;
		h = f.ascent + f.descent;
	    }
	}
	int y = std::max (0, (cv.height() - 3*h)/2) + asc;
	for (const char *l : lines) {
	    int n = (int)strlen (l), w = XCanvas::textExtents (fg.font, l, n).width;
	    cv.drawString (fg, std::max (0, (cv.width() - w)/2), y, l, n);
	    y += h;
	}
	win32::drawingAreaShow (sample);
}

/* srf_search: the fonts that match the pattern */
void
FontWin::search ()
{
	std::string p = text (pattern);
	std::vector<std::string> n;

	watch ([&] () { n = XCanvas::fontNames (p); });
	if (n.empty()) {
	    host_msg (1, "No fonts match pattern\n%s", p.c_str());
	    return;
	}
	SendMessageW (all, WM_SETREDRAW, FALSE, 0);
	SendMessageW (all, LB_RESETCONTENT, 0, 0);
	for (const std::string &s : n)
	    SendMessageW (all, LB_ADDSTRING, 0, (LPARAM)vw_latin (s).c_str());
	SendMessageW (all, LB_SETHORIZONTALEXTENT, 700, 0);
	SendMessageW (all, WM_SETREDRAW, TRUE, 0);
	InvalidateRect (all, NULL, TRUE);
}

/* create_srfshell */
void
FontWin::create ()
{
	const int M = 12;
	const DWORD LBX = LBS_NOTIFY | LBS_NOINTEGRALHEIGHT | WS_BORDER | WS_VSCROLL | WS_HSCROLL | WS_TABSTOP | WS_GROUP;

	makeWindow ("xephem Fonts", menus ({{"&Close", "Close this window", LK_CLOSE, NULL, 0, 0}}), 450, 600);
	vw_help (hwnd, LK_HELP, "Save_fonts");
	int y = y1 = actions (8);
	vw_control (hwnd, L"STATIC", "Font history:", LB, M, y, 120, 24, 0, NULL);
	vw_control (hwnd, L"BUTTON", "Clear", PB, M + 130, y, 70, 24, LK_CLEARH, "Erase the font history");
	y += 28;
	hist = vw_control (hwnd, L"LISTBOX", "", LBX, M, y, 100, 80, LK_HIST, "Click on an entry to copy to font text field below");
	SendMessageW (hist, LB_SETHORIZONTALEXTENT, 700, 0);
	y += 86;
	vw_control (hwnd, L"STATIC", "Font pattern:", LB, M, y, 120, 24, 0, NULL);
	vw_control (hwnd, L"BUTTON", "Clear", PB | WS_GROUP, M + 130, y, 70, 24, LK_CLEARP, "Erase font pattern");
	vw_control (hwnd, L"BUTTON", "Search", PB, M + 206, y, 70, 24, LK_SEARCH, "Search all fonts for those matching pattern");
	y += 28;
	pattern = vw_control (hwnd, L"EDIT", vr_res ({"Fonts", "Pattern", "value"}, "*").c_str(), ED | WS_GROUP, M, y, 100, 22, LK_NAME,
	    "Limit font list to those matching this pattern");
	returnPresses (pattern, LK_SEARCH);
	y2 = y + 28;
	all = vw_control (hwnd, L"LISTBOX", "", LBX, M, y2, 100, 80, LK_ALL, "Click on an entry to stage and see sample");
	sname = vw_control (hwnd, L"STATIC", " ", SS_CENTER | SS_NOPREFIX | SS_CENTERIMAGE | SS_ENDELLIPSIS, 0, 0, 10, 10, 0, NULL);
	win32::DrawingAreaCallbacks cb;
	cb.resize = [this] (int, int) { paint(); };
	cb.input = [] (const win32::DrawingInput &) {};
	sample = win32::createDrawingArea (hwnd, 90, &cv, cb);
	search();
}

void
FontWin::layout (int w, int h)
{
	const int M = 12, SH = 90;

	ViewWin::layout (w, h);
	if (!sample)
	    return;
	int b = h - 22, cw = std::max (40, w - 2*M);		/* the menus' tips are at the bottom */
	MoveWindow (hist, M, y1 + 28, cw, 80, TRUE);
	MoveWindow (pattern, M, y2 - 28, cw, 22, TRUE);
	MoveWindow (all, M, y2, cw, std::max (40, b - SH - 26 - y2), TRUE);
	MoveWindow (sname, M, b - SH - 22, cw, 20, TRUE);
	MoveWindow (sample, M, b - SH, cw, SH, TRUE);
}

void
FontWin::command (int id)
{
	if (id == LK_CLEARP)
	    SetWindowTextW (pattern, L"");
	else if (id == LK_SEARCH)
	    search();
	else
	    LookWin::command (id);
}

LRESULT
FontWin::message (UINT m, WPARAM w, LPARAM l, bool &done)
{
	if (m == WM_COMMAND && HIWORD (w) == LBN_SELCHANGE && (LOWORD (w) == LK_HIST || LOWORD (w) == LK_ALL)) {
	    stage (picked (LOWORD (w) == LK_HIST ? hist : all));	/* srf_hist_cb, srf_sel_cb */
	    done = true;
	    return (0);
	}
	return (LookWin::message (m, w, l, done));
}

/* ---- colours ---- */

class ColorWin : public LookWin
{
    public:
	ColorWin () : LookWin ("Colors", cchoices, NCC, "color") { vr_bflag ({"Colors", "NightMode", "set"}, night); }
	void restyle (void) override { ViewWin::restyle(); }
	int night = 0;
    protected:
	void create (void) override;
	void command (int id) override;
	LRESULT message (UINT m, WPARAM w, LPARAM l, bool &done) override;
	void stage (const std::string &s) override;
	std::string staged (void) override { return (text (hwnd, LK_NAME)); }
	bool valid (const std::string &s) override;
    private:
	HWND patch = NULL, sc[3] = {};
	XCanvas cv;
	uint32_t rgb = 0;
	bool grabbing = false;
	void color (uint32_t c, bool scalestoo);
	void fromScales (void);
	void nightLock (void);
};

bool
ColorWin::valid (const std::string &s)
{
	uint32_t c;

	if (XCanvas::parseColor (s.c_str(), c))
	    return (true);
	host_msg (1, "Can not find color\n%s", s.c_str());
	return (false);
}

/* src_showcolor */
void
ColorWin::color (uint32_t c, bool scalestoo)
{
	XPen p;

	rgb = c;
	p.fg = c;
	cv.fillRectangle (p, 0, 0, cv.width(), cv.height());
	win32::drawingAreaShow (patch);
	if (!scalestoo)
	    return;
	int v[3] = {(int)(c >> 16 & 255), (int)(c >> 8 & 255), (int)(c & 255)};
	if (isset (hwnd, LK_HSV)) {
	    double h, s, b;
	    dlw_toHSV (v[0]/255.0, v[1]/255.0, v[2]/255.0, &h, &s, &b);
	    v[0] = (int)(h*255 + .5);
	    v[1] = (int)(s*255 + .5);
	    v[2] = (int)(b*255 + .5);
	}
	for (int i = 0; i < 3; i++)
	    win32::scaleSetValue (sc[i], v[i]);
}

void
ColorWin::stage (const std::string &s)
{
	uint32_t c;

	vw_settext (GetDlgItem (hwnd, LK_NAME), s);
	if (valid (s) && XCanvas::parseColor (s.c_str(), c))
	    color (c, true);
}

/* src_scale_cb */
void
ColorWin::fromScales ()
{
	int v[3];
	char buf[32];

	for (int i = 0; i < 3; i++)
	    v[i] = win32::scaleGetValue (sc[i]);
	if (isset (hwnd, LK_HSV)) {
	    double r, g, b;
	    dlw_toRGB (v[0]/255.0, v[1]/255.0, v[2]/255.0, &r, &g, &b);
	    v[0] = (int)(255*r + .5);
	    v[1] = (int)(255*g + .5);
	    v[2] = (int)(255*b + .5);
	}
	snprintf (buf, sizeof(buf), "#%02x%02x%02x", v[0], v[1], v[2]);
	vw_settext (GetDlgItem (hwnd, LK_NAME), buf);
	color ((uint32_t)v[0] << 16 | (uint32_t)v[1] << 8 | (uint32_t)v[2], false);
}

/* with night vision on the colours of the controls can not be changed */
void
ColorWin::nightLock ()
{
	for (int i = 0; i < nch; i++)
	    if (ch[i].res && (strstr (ch[i].res, ".foreground") || strstr (ch[i].res, "background")))
		enable (LK_TARGET + i, !night);
}

/* create_srcshell */
void
ColorWin::create ()
{
	const int M = 12, W = 400;
	const DWORD LBX = LBS_NOTIFY | LBS_NOINTEGRALHEIGHT | WS_BORDER | WS_VSCROLL | WS_TABSTOP | WS_GROUP;

	makeWindow ("xephem Colors", menus ({
	    {"&Night mode", "Toggle night-vision black-background mode", LK_NIGHT, &night, 0, 0},
	    {"&Grab color", "Grab color under cursor when click Button 1", LK_GRAB, NULL, 0, 0},
	    {"C&lear history", "Erase the color history", LK_CLEARH, NULL, 0, 0},
	    {NULL, NULL, 0, NULL, 0, 0},
	    {"&Close", "Close this window", LK_CLOSE, NULL, 0, 0}}), W, 340);
	vw_help (hwnd, LK_HELP, "Save_colors");
	SetWindowLongW (hwnd, GWL_STYLE, GetWindowLongW (hwnd, GWL_STYLE) & ~(LONG)(WS_THICKFRAME | WS_MAXIMIZEBOX));
	int y = actions (8);
	const int XR = 180, RW = W - XR - M;
	vw_control (hwnd, L"STATIC", "Color history:", LB, M, y, 150, 20, 0, NULL);
	vw_control (hwnd, L"STATIC", "Method:", LB, XR, y, 60, 20, 0, NULL);
	vw_control (hwnd, L"BUTTON", "RGB", RB | WS_GROUP | WS_TABSTOP, XR + 64, y, 60, 20, LK_RGB, "Scales are in RGB");
	vw_control (hwnd, L"BUTTON", "HSV", RB, XR + 128, y, 60, 20, LK_HSV, "Scales are in HSV");
	set (hwnd, LK_RGB, true);
	y += 24;
	hist = vw_control (hwnd, L"LISTBOX", "", LBX, M, y, 150, 160, LK_HIST, "Click on an entry to see again");
	static const wchar_t *const tips[3] = {L"Slide to adjust Red or Hue", L"Slide to adjust Green or Saturation", L"Slide to adjust the Blue or Brightness"};
	for (int i = 0; i < 3; i++) {
	    sc[i] = scale (hwnd, LK_S1 + i, 0, 255, 0, true, false, tips[i], [this] (int) { fromScales(); });
	    MoveWindow (sc[i], XR, y + i*54, RW, 50, TRUE);
	}
	y += 168;
	vw_control (hwnd, L"STATIC", "Name or spec:", LB, M, y, 150, 20, 0, NULL);
	win32::DrawingAreaCallbacks cb;
	cb.resize = [this] (int, int) { color (rgb, false); };
	cb.input = [] (const win32::DrawingInput &) {};
	patch = win32::createDrawingArea (hwnd, 90, &cv, cb);
	vw_tooltip (patch, "Color patch showing above settings");
	MoveWindow (patch, XR, y, RW, 46, TRUE);
	y += 24;
	HWND n = vw_control (hwnd, L"EDIT", "#000000", ED | WS_GROUP, M, y, 150, 22, LK_NAME, "Entered or retrieved color name or value");
	returnPresses (n, LK_SEARCH);
	atLeast (W, y + 32 + 22);
	nightLock();
}

void
ColorWin::command (int id)
{
	switch (id) {
	case LK_NIGHT:			/* src_nightv_cb */
	    nightLock();
	    watch ([this] () { look_setnight (night != 0); });
	    break;
	case LK_GRAB:			/* cpk_grab_cb: until button 1 */
	    grabbing = true;
	    SetCapture (hwnd);
	    SetCursor (LoadCursor (NULL, IDC_CROSS));
	    break;
	case LK_RGB: case LK_HSV:	/* src_rgb_cb */
	    set (hwnd, LK_RGB, id == LK_RGB);
	    set (hwnd, LK_HSV, id == LK_HSV);
	    stage (staged());
	    break;
	case LK_SEARCH:			/* src_enter_cb */
	    stage (staged());
	    break;
	default:
	    LookWin::command (id);
	}
}

LRESULT
ColorWin::message (UINT m, WPARAM w, LPARAM l, bool &done)
{
	if (m == WM_COMMAND && HIWORD (w) == LBN_SELCHANGE && LOWORD (w) == LK_HIST) {
	    stage (picked (hist));			/* src_hist_cb */
	    done = true;
	    return (0);
	}
	if (grabbing && (m == WM_MOUSEMOVE || m == WM_LBUTTONDOWN)) {
	    POINT p;
	    GetCursorPos (&p);
	    HDC dc = GetDC (NULL);
	    COLORREF c = GetPixel (dc, p.x, p.y);
	    ReleaseDC (NULL, dc);
	    if (c != CLR_INVALID) {
		char buf[16];
		snprintf (buf, sizeof(buf), "#%02x%02x%02x", GetRValue (c), GetGValue (c), GetBValue (c));
		vw_settext (GetDlgItem (hwnd, LK_NAME), buf);
		color ((uint32_t)GetRValue (c) << 16 | (uint32_t)GetGValue (c) << 8 | GetBValue (c), true);
	    }
	    if (m == WM_LBUTTONDOWN) {
		grabbing = false;
		ReleaseCapture();
	    }
	    done = true;
	    return (0);
	}
	if (grabbing && m == WM_CAPTURECHANGED)
	    grabbing = false;
	return (LookWin::message (m, w, l, done));
}

FontWin &fontwin (void) { static FontWin *w = new FontWin; return (*w); }
ColorWin &colorwin (void) { static ColorWin *w = new ColorWin; return (*w); }

} // namespace

void fonts_open () { fontwin().show(); }
void colors_open () { colorwin().show(); }

/* the two windows' settings for the Save window; night vision itself starts in look_start() */
void
colors_start ()
{
	(void) colorwin();
}
