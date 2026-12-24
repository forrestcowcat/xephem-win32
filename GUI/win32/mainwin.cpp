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
/* mainwin.cpp: the main window and its menu bar, translated from GUI/xephem/xephem.cpp
 * (make_main_window, m_activate_cb) and preferences.cpp (pref_create_pulldown).
 * 48, requested by Forrest Cowcat.  The menus carry the Motif program's labels, mnemonics,
 * accelerators and tips (shown in the status bar as the menu is browsed); the windows behind
 * them come one round at a time, until then a menu item says which round brings it.  The
 * main window's own contents (mainmenu.cpp) are in mainview_w.cpp (50).
 */

#include "w32.h"	/* first: see there */

#include <stdio.h>
#include <string.h>
#include <string>
#include <vector>

#include <cowkit_motif/Xm/GraphicsMenu_win32.h>
#include "astro.h"
#include "datawins_w.h"
#include "dlg_w.h"
#include "host.h"
#include "look_w.h"
#include "patchlevel.h"
#include "mainmodel.h"
#include "mainview_w.h"
#include "moonview.h"
#include "prefs_w.h"
#include "setwins_w.h"
#include "viewwin_w.h"
#include "toolwin_w.h"
#include "movwin_w.h"

using namespace cowkit::motif;

HWND w32_main;

namespace {

HWND status_w;
HACCEL accels;

/* one menu item: as xephem.cpp's ButtonInfo, plus the round that brings its window */
struct Item {
    const char *tip;	/* NULL: separator */
    const char *label;	/* & before the mnemonic */
    const char *acc;	/* accelerator text, or NULL */
    int id;
    int round;		/* 0: works now */
};

enum {
    ID_SYSLOG = 100, ID_GALLERY, ID_NET, ID_EXTIN, ID_PROGRESS, ID_FWD1, ID_BACK1, ID_UPDATE, ID_QUIT,
    ID_DATA, ID_SUN, ID_MOON, ID_EARTH, ID_MARS, ID_JUP, ID_SAT, ID_URANUS, ID_SKY, ID_SOLSYS,
    ID_PLOT, ID_LIST, ID_SOLVE, ID_CLOSE, ID_GLANCE, ID_CCONV, ID_OBSLOG, ID_MOVIE,
    ID_FILES, ID_INDEX, ID_FAVS, ID_WEBDB, ID_FIELD,
    ID_HCONFIG, ID_HCONTEXT, ID_HINTRO, ID_HOPER, ID_HTRIAD, ID_HMAIN, ID_HFILE, ID_HVIEW,
    ID_HTOOLS, ID_HDATA, ID_HPREFS, ID_HCREDITS, ID_HNOTES, ID_ABOUT,
    ID_FONTS, ID_COLORS, ID_SAVE, ID_GLASS, ID_MODERN,
    ID_PREF0 = 1000,		/* + 10*set + option */
    ID_GRAPHICS = 2000		/* 58: + GRAPHICS_MENU_IDS */
};

const Item file_items[] = {
    {"Display a dialog containing supporting informational messages", "System &log...", NULL, ID_SYSLOG, 0},
    {"Display pictures from the Gallery collection", "&Gallery...", NULL, ID_GALLERY, 0},
    {"Setup networking options", "&Network setup...", NULL, ID_NET, 0},
    {"Set up to run xephem Time and Location from an external file", "&External file...", NULL, ID_EXTIN, 0},
    {"Display a simple Progress meter", "&Progress Meter...", NULL, ID_PROGRESS, 0},
    {NULL},
    {"Run 1 Step forward", "&Forward 1 Step", "Ctrl+F", ID_FWD1, 0},
    {"Run 1 Step backward", "&Backward 1 Step", "Ctrl+B", ID_BACK1, 0},
    {"Run or stop the main execution loop", "&Update", "Ctrl+U", ID_UPDATE, 0},
    {NULL},
    {"Exit xephem", "&Quit...", "Ctrl+D", ID_QUIT, 0},
};
const Item view_items[] = {
    {"Display many statistics for any objects", "&Data Table...", NULL, ID_DATA, 0},
    {NULL},
    {"Display an image of the Sun and supporting information", "&Sun...", NULL, ID_SUN, 0},
    {"Display an image of the Moon and supporting information", "&Moon...", NULL, ID_MOON, 0},
    {"Display a map of Earth and supporting information", "&Earth...", NULL, ID_EARTH, 0},
    {"Display an image of Mars and supporting information", "Ma&rs...", NULL, ID_MARS, 0},
    {"Display a schematic of Jupiter, GRS, its moons, and other info", "&Jupiter...", NULL, ID_JUP, 0},
    {"Display schematic of Saturn, its rings and moons, and other info", "S&aturn...", NULL, ID_SAT, 0},
    {"Display schematic of Uranus, its moons, and other info", "&Uranus...", NULL, ID_URANUS, 0},
    {NULL},
    {"Display a full-featured map of the night sky", "Sky &View...", NULL, ID_SKY, 0},
    {"Display a map of the solar system", "&Solar System...", NULL, ID_SOLSYS, 0},
};
const Item tools_items[] = {
    {"Capture any XEphem values for making and displaying plots", "&Plot values...", NULL, ID_PLOT, 0},
    {"Capture any XEphem values in a tabular text file", "&List values...", NULL, ID_LIST, 0},
    {"Define an equation of XEphem fields and solve for min, max or 0", "&Solve equation...", NULL, ID_SOLVE, 0},
    {"Find all pairs of close objects in memory", "&Find close pairs...", NULL, ID_CLOSE, 0},
    {"Show twilight and all basic objects on a 24 hour timeline map", "&Night at a glance...", NULL, ID_GLANCE, 0},
    {"Sky coordinates converter", "&Coordinates converter...", NULL, ID_CCONV, 0},
    {"Manage Observers log", "&Observers log book...", NULL, ID_OBSLOG, 0},
    {"Movie loop control", "&Movie loop...", NULL, ID_MOVIE, 0},
};
const Item data_items[] = {
    {"Load and delete .edb files to and from memory", "&Files...", NULL, ID_FILES, 0},
    {"Search and inspect loaded objects", "&Index...", NULL, ID_INDEX, 0},
    {"Manage list of favorites", "&Favorites...", NULL, ID_FAVS, 0},
    {"Download .edb or .tle files from web", "Download...", NULL, ID_WEBDB, 0},
    {"Setup field star options and catalog locations", "Field stars...", NULL, ID_FIELD, 0},
};
const Item help_items[] = {
    {"Configure Help system find a browser", "&Configure help...", NULL, ID_HCONFIG, 0},
    {"Click here then roam over controls to see help tips", "on Conte&xt", NULL, ID_HCONTEXT, 0},
    {"Overall features of xephem", "&Introduction...", NULL, ID_HINTRO, 0},
    {"How to control xephem's running behavior, including looping", "on Op&eration...", NULL, ID_HOPER, 0},
    {"Shortcuts to setting date and time formats", "on Triad &formats...", NULL, ID_HTRIAD, 0},
    {NULL},
    {"Description of the overall Main xephem menu", "on &Main Window...", NULL, ID_HMAIN, 0},
    {"Description of the options available under File", "on &File...", NULL, ID_HFILE, 0},
    {"Description of the options available under View", "on &View...", NULL, ID_HVIEW, 0},
    {"Description of the options available under Tools", "on &Tools...", NULL, ID_HTOOLS, 0},
    {"Description of the options available under Data", "on &Data...", NULL, ID_HDATA, 0},
    {"Description of the options available under Preferences", "on &Preferences...", NULL, ID_HPREFS, 0},
    {NULL},
    {"Credits, references and other kudos.", "&Credits...", NULL, ID_HCREDITS, 0},
    {"A few supporting issues", "&Notes...", NULL, ID_HNOTES, 0},
    {"Version, copyright, fun graphic", "&About...", NULL, ID_ABOUT, 0},
};


struct Tip { int id; const char *tip; const Item *item; };
std::vector<Tip> tips;

const char *
find_tip (UINT id)
{
	for (const Tip &t : tips)
	    if (t.id == (int)id)
		return (t.tip);
	return (NULL);
}

const Item *
find_item (UINT id)
{
	for (const Tip &t : tips)
	    if (t.id == (int)id)
		return (t.item);
	return (NULL);
}

HMENU
make_pulldown (const Item *items, int n)
{
	HMENU pd = CreatePopupMenu();

	for (int i = 0; i < n; i++) {
	    const Item &it = items[i];
	    if (!it.tip) {
		AppendMenuW (pd, MF_SEPARATOR, 0, NULL);
		continue;
	    }
	    std::string l = it.label;
	    if (it.acc)
		l += std::string ("\t") + it.acc;
	    AppendMenuW (pd, MF_STRING, it.id, w32_wide (l.c_str()).c_str());
	    tips.push_back (Tip {it.id, it.tip, &it});
	}
	return (pd);
}

HMENU
make_prefs (void)
{
	HMENU pd = CreatePopupMenu();

	for (int i = 0; i < NPREFSETS; i++) {
	    const PrefSet &p = prefsets[i];
	    HMENU sub = CreatePopupMenu();
	    int nop = p.op[2].name ? 3 : 2;

	    for (int o = 0; o < nop; o++) {
		int id = ID_PREF0 + 10*i + o;
		AppendMenuW (sub, MF_STRING, id, w32_wide (p.op[o].label).c_str());
		tips.push_back (Tip {id, p.op[o].tip, NULL});
	    }
	    CheckMenuRadioItem (sub, ID_PREF0 + 10*i, ID_PREF0 + 10*i + nop - 1,
				ID_PREF0 + 10*i + prefval[i], MF_BYCOMMAND);
	    AppendMenuW (pd, MF_POPUP, (UINT_PTR)sub, w32_wide (p.label).c_str());
	}
	AppendMenuW (pd, MF_SEPARATOR, 0, NULL);
	static const Item more[] = {
	    {"Try different fonts", "&Fonts...", NULL, ID_FONTS, 0},
	    {"Try different colors", "&Colors...", NULL, ID_COLORS, 0},
	    {"Save settings to disk", "&Save...", NULL, ID_SAVE, 0},
	    {"Dark blue windows and controls; kept for the next start", "&Glass theme (Cowcat Blue)", NULL, ID_GLASS, 0},
	    {"Windows' own fonts, also in the views, instead of X's; kept for the next start", "Use &modern fonts", NULL, ID_MODERN, 0},
	};
	for (const Item &it : more) {
	    AppendMenuW (pd, MF_STRING, it.id, w32_wide (it.label).c_str());
	    tips.push_back (Tip {it.id, it.tip, &it});
	}
	AppendMenuW (pd, MF_POPUP, (UINT_PTR)win32::graphicsMenu (ID_GRAPHICS), L"G&raphics Settings");
	CheckMenuItem (pd, ID_GLASS, MF_BYCOMMAND | (look_glass() ? MF_CHECKED : MF_UNCHECKED));
	CheckMenuItem (pd, ID_MODERN, MF_BYCOMMAND | (look_modern() ? MF_CHECKED : MF_UNCHECKED));
	return (pd);
}

HMENU
make_menubar (void)
{
	HMENU mb = CreateMenu();

#define	PD(items, label)	AppendMenuW (mb, MF_POPUP, \
	    (UINT_PTR)make_pulldown (items, (int)(sizeof(items)/sizeof(items[0]))), label)
	PD (file_items, L"&File");
	PD (view_items, L"&View");
	PD (tools_items, L"&Tools");
	PD (data_items, L"&Data");
	AppendMenuW (mb, MF_POPUP, (UINT_PTR)make_prefs(), L"&Preferences");
	PD (help_items, L"&Help");
#undef PD
	return (mb);
}

void
about (void)
{
	std::string s = std::string ("XEphem ") + PATCHLEVEL + "\n" + PATCHDATE + "\n" + COPYRIGHT +
	    "\n\nC++17 port and the Windows interface: Forrest Cowcat (MIT License).";

	dlg::tell (w32_main, L"About XEphem", w32_wide (s.c_str()), IDI_INFORMATION);	/* 72: in the theme */
}

void
command (UINT id)
{
	if (id >= ID_PREF0 && id < (UINT)(ID_PREF0 + 10*NPREFSETS)) {
	    int set = (id - ID_PREF0) / 10, opt = (id - ID_PREF0) % 10;
	    int nop = prefsets[set].op[2].name ? 3 : 2;
	    HMENU pm = GetSubMenu (GetMenu (w32_main), 4);
	    HMENU sub = GetSubMenu (pm, set);
	    CheckMenuRadioItem (sub, ID_PREF0 + 10*set, ID_PREF0 + 10*set + nop - 1, id, MF_BYCOMMAND);
	    int redo = prefs_choose (set, opt);
	    mainview_prefs();
	    if (redo)
		mainmodel().redraw (1);	/* preferences.cpp: pref_*_cb */
	    return;
	}
	if (win32::graphicsMenuCommand ((int)id))
	    return;
	switch (id) {
	case ID_QUIT:
	    if (save_quit (w32_main))		/* 66: x_quit */
		DestroyWindow (w32_main);
	    return;
	case ID_NET:			/* 66 */
	    net_open();
	    return;
	case ID_FONTS:
	    fonts_open();
	    return;
	case ID_COLORS:
	    colors_open();
	    return;
	case ID_SAVE:
	    save_open();
	    return;
	case ID_HCONFIG:
	    help_config();
	    return;
	case ID_HCONTEXT:
	    help_context();
	    return;
	case ID_ABOUT:
	    about();
	    return;
	case ID_JUP:
	    moonswin (MV_JUPITER)->open();
	    return;
	case ID_MARS:
	    marswin()->open();
	    return;
	case ID_GLASS:
	    look_setglass (!look_glass());
	    CheckMenuItem (GetMenu (w32_main), ID_GLASS, MF_BYCOMMAND | (look_glass() ? MF_CHECKED : MF_UNCHECKED));
	    return;
	case ID_MODERN:
	    look_setmodern (!look_modern());
	    CheckMenuItem (GetMenu (w32_main), ID_MODERN, MF_BYCOMMAND | (look_modern() ? MF_CHECKED : MF_UNCHECKED));
	    mainview_restyle();
	    return;
	case ID_EARTH:
	    earthwin()->open();
	    return;
	case ID_SKY:
	    skywin()->open();
	    return;
	case ID_SOLSYS:
	    solsyswin()->open();
	    return;
	case ID_MOON:
	    moonwin()->open();
	    return;
	case ID_SAT:
	    moonswin (MV_SATURN)->open();
	    return;
	case ID_URANUS:
	    moonswin (MV_URANUS)->open();
	    return;
	case ID_DATA:			/* 63 */
	    datawin()->open();
	    return;
	case ID_SUN:
	    sunwin()->open();
	    return;
	case ID_GLANCE:
	    nightwin()->open();
	    return;
	case ID_CLOSE:
	    pairswin()->open();
	    return;
	case ID_CCONV:
	    coordswin()->open();
	    return;
	case ID_OBSLOG:			/* 67 */
	    obslog_open();
	    return;
	case ID_MOVIE:			/* 68 */
	    movie_open();
	    return;
	case ID_PLOT:
	    plot_open();
	    return;
	case ID_LIST:
	    list_open();
	    return;
	case ID_SOLVE:
	    solve_open();
	    return;
	case ID_PROGRESS:
	    progress_open();
	    return;
	case ID_SYSLOG:			/* 64 */
	    log_open();
	    return;
	case ID_GALLERY:
	    gallery_open();
	    return;
	case ID_EXTIN:
	    external_open();
	    return;
	case ID_FILES:
	    files_open();
	    return;
	case ID_INDEX:
	    index_open();
	    return;
	case ID_FAVS:
	    favs_open();
	    return;
	case ID_WEBDB:
	    webdb_open();
	    return;
	case ID_FIELD:
	    fs_open();
	    return;
	case ID_UPDATE:
	    mainview_go (0);
	    return;
	case ID_FWD1:
	    mainview_go (1);
	    return;
	case ID_BACK1:
	    mainview_go (-1);
	    return;
	}
	static const struct { UINT id; const char *tag; } help[] = {{ID_HINTRO, "Intro"}, {ID_HOPER, "Operation"}, {ID_HTRIAD, "Date_time"},
	    {ID_HMAIN, "MainMenu"}, {ID_HFILE, "MainMenu_file"}, {ID_HVIEW, "MainMenu_view"}, {ID_HTOOLS, "MainMenu_tools"},
	    {ID_HDATA, "MainMenu_objects"}, {ID_HPREFS, "MainMenu_preferences"}, {ID_HCREDITS, "Credits"}, {ID_HNOTES, "Notes"}};
	for (const auto &h : help)
	    if (h.id == id) {
		help_open (h.tag);
		return;
	    }
	const Item *it = find_item (id);
	if (it && it->round) {
	    std::string l;
	    for (const char *p = it->label; *p; p++)
		if (*p != '&')
		    l += *p;
	    char buf[256];
	    snprintf (buf, sizeof(buf), "%s: not in the Windows interface yet (planned for release %d).",
							    l.c_str(), it->round);
	    xehost().message (0, buf);
	}
}

LRESULT CALLBACK
main_proc (HWND w, UINT m, WPARAM wp, LPARAM lp)
{
	LRESULT res;

	if (mainview_message (m, wp, lp, &res))
	    return (res);
	switch (m) {
	case WM_CREATE:
	    status_w = CreateWindowExW (0, STATUSCLASSNAMEW, L"", WS_CHILD | WS_VISIBLE,
					0, 0, 0, 0, w, NULL, w32_inst, NULL);
	    return (0);
	case WM_SIZE:
	    SendMessageW (status_w, WM_SIZE, 0, 0);
	    return (0);
	case WM_INITMENUPOPUP:
	    if (win32::graphicsMenuOpening ((HMENU)wp))
		return (0);
	    break;
	case WM_MENUSELECT:
	    {
		/* the Motif tips, for the item under the mouse */
		const char *t = (HIWORD (wp) & MF_POPUP) ? NULL : find_tip (LOWORD (wp));
		if (!t && !(HIWORD (wp) & MF_POPUP))
		    t = win32::graphicsMenuTip (LOWORD (wp));
		w32_status (t ? t : "");
	    }
	    return (0);
	case WM_COMMAND:
	    command (LOWORD (wp));
	    return (0);
	case WM_XE_SOCKET:
	    host_win32_socket (wp, lp);
	    return (0);
	case WM_CLOSE:
	    command (ID_QUIT);
	    return (0);
	case WM_DESTROY:
	    PostQuitMessage (0);
	    return (0);
	}
	return (DefWindowProcW (w, m, wp, lp));
}

} // namespace

HWND
w32_create_main (void)
{
	INITCOMMONCONTROLSEX icc = {sizeof(icc), ICC_BAR_CLASSES | ICC_STANDARD_CLASSES};
	InitCommonControlsEx (&icc);

	WNDCLASSEXW wc = {};
	wc.cbSize = sizeof(wc);
	wc.lpfnWndProc = main_proc;
	wc.hInstance = w32_inst;
	wc.hCursor = LoadCursor (NULL, IDC_ARROW);
	wc.hbrBackground = GetSysColorBrush (COLOR_BTNFACE);
	wc.lpszClassName = L"XEphemMain";
	wc.hIcon = LoadIcon (w32_inst, MAKEINTRESOURCE (1));	/* 72: xephem.rc */
	if (!RegisterClassExW (&wc))
	    return (NULL);

	ACCEL acc[] = {
	    {FCONTROL | FVIRTKEY, 'F', ID_FWD1}, {FCONTROL | FVIRTKEY, 'B', ID_BACK1},
	    {FCONTROL | FVIRTKEY, 'U', ID_UPDATE}, {FCONTROL | FVIRTKEY, 'D', ID_QUIT},
	};
	accels = CreateAcceleratorTableW (acc, (int)(sizeof(acc)/sizeof(acc[0])));

	std::string title = std::string ("xephem ") + PATCHLEVEL;
	prefs_init (w32_res());		/* before the menu shows them */
	DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX;
	w32_main = CreateWindowExW (0, L"XEphemMain", w32_wide (title.c_str()).c_str(), style,
				CW_USEDEFAULT, CW_USEDEFAULT, 520, 520, NULL, make_menubar(), w32_inst, NULL);
	if (!w32_main)
	    return (NULL);

	/* as large as its contents (Motif's shell does the same) */
	SIZE sz = mainview_create (w32_main);
	RECT sr;
	GetWindowRect (status_w, &sr);
	RECT r = {0, 0, sz.cx, sz.cy + (sr.bottom - sr.top)};
	AdjustWindowRectEx (&r, style, TRUE, 0);
	SetWindowPos (w32_main, NULL, 0, 0, r.right - r.left, r.bottom - r.top, SWP_NOMOVE | SWP_NOZORDER);
	SendMessageW (status_w, WM_SETFONT, (WPARAM)look_font(), FALSE);
	mainview_start();
	return (w32_main);
}

void
w32_status (const char *text)
{
	if (status_w)
	    SendMessageW (status_w, SB_SETTEXTW, 0, (LPARAM)w32_wide (text).c_str());
}

/* 72: no more "Working..." there; another message stays */
void
w32_status_done (void)
{
	wchar_t t[1024] = L"";

	if (status_w && LOWORD (SendMessageW (status_w, SB_GETTEXTLENGTHW, 0, 0)) < 1024) {
	    SendMessageW (status_w, SB_GETTEXTW, 0, (LPARAM)t);
	    if (!wcsncmp (t, L"Working...", 10))
		w32_status ("");
	}
}

int
w32_translate (MSG *msg)
{
	if (ViewWin::accel (msg))
	    return (true);
	return (w32_main && accels && GetAncestor (msg->hwnd, GA_ROOT) == w32_main && TranslateAcceleratorW (w32_main, accels, msg));
}
