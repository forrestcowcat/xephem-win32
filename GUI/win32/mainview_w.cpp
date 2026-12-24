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
/* mainview_w.cpp: the main window's contents on Windows controls (50, requested by Forrest Cowcat).
 * GUI/xephem/mainmenu.cpp's create_main_form / make_prompts / prompt and calmenu.cpp's calm_create,
 * the same four frames in the same places: Local, the calendar, Time, Night, then Update.  What
 * they do is in mainmodel.cpp.  A value that can be changed is a button, as in Motif.
 */

#include "w32.h"	/* first: see there */
#include <windowsx.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>

#include "astro.h"
#include "host.h"
#include "look_w.h"
#include "mainmodel.h"
#include "prefs_w.h"
#include "mainview_w.h"
#include <cowkit_motif/Xm/Theme_win32.h>
#include "dlg_w.h"
#include "tools_w.h"
#include "viewwin_w.h"

using cowkit::motif::win32::fillColor;
using cowkit::motif::win32::themeColor;

namespace {

/* mm_field_map[]: label, tip, and whether it asks for a new value when pressed */
struct FieldText { const char *label, *tip; int asks; };
const FieldText ftext[MAG_FID + 1] = {
    {"Julian:", "Julian date", 1},
    {"UTC Date:", "UTC Date", 1},
    {"UTC Time:", "UTC Time", 1},
    {"Sidereal:", "Local sidereal time", 1},
    {"TZ Name:", "Local timezone name", 1},
    {"TZ Offset:", "Local hours behind (west of) UTC", 1},
    {"Local Date:", "Local date", 1},
    {"Local Time:", "Local time", 1},
    {"Delta T:", "TT - UT1, seconds", 1},
    {"Sun Dip:", "Sun angle below horizon at edge of twilight", 1},
    {"Dawn:", "Time of dawn today", 0},
    {"Dusk:", "Time of dusk today", 0},
    {"Length:", "Hours between dusk and dawn tonight", 0},
    {"LST@0:", "Local Sidereal Time at next local Midnight", 0},
    {NULL, NULL, 0},	/* GAP_FID */
    {"Step:", "Period or event to advance time on next Update", 1},
    {"N Steps:", "Number of steps to run on next Update", 1},
    {"Pause:", "Seconds to pause after each Update", 1},
    {NULL, "Name of current site.", 1},
    {"Latitude:", "Local geographic (geodetic) latitude, degrees, + north", 1},
    {"Longitude:", "Local longitude, degrees, + west", 1},
    {"Elevation:", "Local height above sea level", 1},
    {"Temp:", "Local outdoor air temperature", 1},
    {"Atm Pres:", "Local atmospheric pressure", 1},
    {"Equinox:", "Precession epoch: EOD for full apparent, fixed year for astrometric", 1},
    {"Mag decl:", "True az = magnetic az + magnetic declination.", 0},
};

/* the 13x13 marks (XBM: least significant bit left).  The moons are as drawn for dark text on
 * light; with light text on dark (54: Glass) half a phase on, as mainmenu.cpp does. */
#define	MARK	13
static const unsigned char dst_bits[26] = {
   0xf0, 0x01, 0xcc, 0x07, 0xd2, 0x09, 0xc2, 0x08, 0xc5, 0x14, 0x41, 0x10,
   0x43, 0x18, 0x01, 0x10, 0x05, 0x14, 0x02, 0x08, 0x12, 0x09, 0x4c, 0x06,
   0xf0, 0x01};
static const unsigned char sun_bits[26] = {
   0x48, 0x02, 0xf2, 0x09, 0x0c, 0x06, 0x05, 0x14, 0x02, 0x08, 0x02, 0x08,
   0x03, 0x18, 0x02, 0x08, 0x02, 0x08, 0x05, 0x14, 0x0c, 0x06, 0xf2, 0x09,
   0x48, 0x02};
static const unsigned char moon_bits[8][26] = {	/* full -> full, as moon_pm[] */
    /* moonfull */ {
   0xf8, 0x03, 0x06, 0x0c, 0x02, 0x08, 0x01, 0x10, 0x01, 0x10, 0x01, 0x10,
   0x01, 0x10, 0x01, 0x10, 0x01, 0x10, 0x01, 0x10, 0x02, 0x08, 0x06, 0x0c,
   0xf8, 0x03},
    /* moonwang */ {
   0xf8, 0x03, 0x86, 0x0f, 0x02, 0x0f, 0x01, 0x1e, 0x01, 0x1e, 0x01, 0x1e,
   0x01, 0x1e, 0x01, 0x1e, 0x01, 0x1e, 0x01, 0x1e, 0x02, 0x0f, 0x86, 0x0f,
   0xf8, 0x03},
    /* moon3q */ {
   0xf8, 0x03, 0xc6, 0x0f, 0xc2, 0x0f, 0xc1, 0x1f, 0xc1, 0x1f, 0xc1, 0x1f,
   0xc1, 0x1f, 0xc1, 0x1f, 0xc1, 0x1f, 0xc1, 0x1f, 0xc2, 0x0f, 0xc6, 0x0f,
   0xf8, 0x03},
    /* moonwanc */ {
   0xf8, 0x03, 0xc6, 0x0f, 0xe2, 0x0f, 0xe1, 0x1f, 0xf1, 0x1f, 0xf1, 0x1f,
   0xf1, 0x1f, 0xf1, 0x1f, 0xf1, 0x1f, 0xe1, 0x1f, 0xe2, 0x0f, 0xc6, 0x0f,
   0xf8, 0x03},
    /* moonnew */ {
   0xf8, 0x03, 0xfe, 0x0f, 0xfe, 0x0f, 0xff, 0x1f, 0xff, 0x1f, 0xff, 0x1f,
   0xff, 0x1f, 0xff, 0x1f, 0xff, 0x1f, 0xff, 0x1f, 0xfe, 0x0f, 0xfe, 0x0f,
   0xf8, 0x03},
    /* moonwaxc */ {
   0xf8, 0x03, 0x7e, 0x0c, 0xfe, 0x08, 0xff, 0x10, 0xff, 0x11, 0xff, 0x11,
   0xff, 0x11, 0xff, 0x11, 0xff, 0x11, 0xff, 0x10, 0xfe, 0x08, 0x7e, 0x0c,
   0xf8, 0x03},
    /* moon1q */ {
   0xf8, 0x03, 0x7e, 0x0c, 0x7e, 0x08, 0x7f, 0x10, 0x7f, 0x10, 0x7f, 0x10,
   0x7f, 0x10, 0x7f, 0x10, 0x7f, 0x10, 0x7f, 0x10, 0x7e, 0x08, 0x7e, 0x0c,
   0xf8, 0x03},
    /* moonwaxg */ {
   0xf8, 0x03, 0x3e, 0x0c, 0x1e, 0x08, 0x0f, 0x10, 0x0f, 0x10, 0x0f, 0x10,
   0x0f, 0x10, 0x0f, 0x10, 0x0f, 0x10, 0x0f, 0x10, 0x1e, 0x08, 0x3e, 0x0c,
   0xf8, 0x03}
};

enum {
    ID_FIELD0 = 2000,		/* + MVFid */
    ID_DAY0 = 2100,		/* + cell of the calendar */
    ID_CUT0 = 2150,		/* << < Now > >> */
    ID_MONTH = 2160, ID_YEAR, ID_GO, ID_STEPB, ID_STEPF, ID_RT, ID_MARKDST, ID_MARKSUN, ID_MARKMOON,
    ID_PICKMONTH = 2200, ID_PICKYEAR = 2220,
    ID_STEP0 = 2300, ID_APPLY = 2400, ID_TEXT, ID_LIST, ID_SEARCHTEXT, ID_SEARCH
};
enum { TIMER_STEP = 1, TIMER_BLINK = 2 };
#define	NC_BLINK_DELAY	200	/* ms between NEW CIRCUMSTANCES state changes */

HFONT font;
HWND main_w, tip_w, msg_w, nc_w, go_w, month_w, year_w, caltitle_w;
HWND field_w[MAG_FID + 1], dow_w[CAL_COLS], day_w[CAL_ROWS*CAL_COLS], mark_w[3];
int today[CAL_ROWS*CAL_COLS];
const unsigned char *mark[3];	/* what DST, sun, moon show; NULL: nothing */
int moon_now = -1;
int fw_, fh_;			/* average character width and height */

/* the data layer's text is Latin-1 (the degree sign), as Motif's; not UTF-8 */
std::wstring
latin (const char *s)
{
	std::wstring w;
	for (; *s; s++)
	    w += (wchar_t)(unsigned char)*s;
	return (w);
}

void
label (HWND w, const std::wstring &s)
{
	/* testing is faster than setting, and does not flicker */
	wchar_t old[256];
	GetWindowTextW (w, old, 256);
	if (s != old)
	    SetWindowTextW (w, s.c_str());
}

std::string
get_text (HWND w)
{
	std::vector<wchar_t> b ((size_t)GetWindowTextLengthW (w) + 1);
	std::string s;
	GetWindowTextW (w, b.data(), (int)b.size());
	for (const wchar_t *p = b.data(); *p; p++)
	    s += *p < 256 ? (char)(unsigned char)*p : '?';
	return (s);
}

HWND
make (HWND parent, const wchar_t *cls, const wchar_t *text, DWORD style, int x, int y, int w, int h, int id)
{
	HWND c = CreateWindowExW (0, cls, text, WS_CHILD | WS_VISIBLE | style, x, y, w, h, parent,
						(HMENU)(INT_PTR)id, w32_inst, NULL);
	SendMessageW (c, WM_SETFONT, (WPARAM)font, FALSE);
	return (c);
}

/* wtip */
void
tip (HWND w, const char *text)
{
	if (!tip_w || !w || !text)
	    return;
	std::wstring t = w32_wide (text);
	TOOLINFOW ti = {};
	ti.cbSize = TTTOOLINFOW_V2_SIZE;
	ti.uFlags = TTF_IDISHWND | TTF_SUBCLASS;
	ti.hwnd = GetParent (w);
	ti.uId = (UINT_PTR)w;
	ti.lpszText = &t[0];	/* the control copies it */
	SendMessageW (tip_w, TTM_ADDTOOLW, 0, (LPARAM)&ti);
}

class WinMainView : public MainView
{
    public:
	/* (a space at the end: a button's text goes right up to its edge) */
	void show (MVFid fid, const char *s) override { label (field_w[fid], latin (s) + (fid == SITE_FID ? L"" : L" ")); }
	void allUpdate (Now *np, int how_much) override { ViewWin::allUpdate (np, how_much); }	/* 52 */
	/* 63: the tools */
	int anyIson (void) override { return (fieldhub().ison()); }
	void fieldLog (const char *name, const DtCell &c) override { if (name) fieldhub().log (name, c); }
	int solve (double m, double *tminc) override { return (solvetool().eval (m, tminc)); }
	void
	record (void) override
	{
	    plottool().record();
	    listtool().record();
	}

	void status (const char *s) override { label (msg_w, latin (s)); UpdateWindow (msg_w); }
	void goLabel (const char *s) override { label (go_w, latin (s)); }

	void
	newcir (int on) override
	{
	    if (on) {
		ShowWindow (nc_w, SW_SHOWNA);
		SetTimer (main_w, TIMER_BLINK, NC_BLINK_DELAY, NULL);
	    } else {
		KillTimer (main_w, TIMER_BLINK);
		ShowWindow (nc_w, SW_HIDE);
	    }
	}

	void
	markers (int dst, int sunup, int moon) override
	{
	    moon_now = moon;
	    const unsigned char *now[3] = {dst ? dst_bits : NULL, sunup ? sun_bits : NULL,
						moon >= 0 ? moon_bits[moon] : NULL};
	    for (int i = 0; i < 3; i++)
		if (now[i] != mark[i]) {
		    mark[i] = now[i];
		    InvalidateRect (mark_w[i], NULL, TRUE);
		}
	}

	void
	timer (long ms) override
	{
	    if (ms < 0)
		KillTimer (main_w, TIMER_STEP);
	    else
		SetTimer (main_w, TIMER_STEP, (UINT)ms, NULL);
	}

	void
	calendar (const CalState &c) override
	{
	    label (caltitle_w, latin (c.title.c_str()));
	    label (month_w, latin (c.month.c_str()));
	    label (year_w, latin (c.year.c_str()));
	    for (int i = 0; i < CAL_COLS; i++)
		label (dow_w[i], latin (c.dow[i].c_str()));
	    for (int i = 0; i < CAL_ROWS*CAL_COLS; i++) {
		label (day_w[i], latin (c.day[i].c_str()));
		if (today[i] != c.today[i]) {
		    today[i] = c.today[i];
		    InvalidateRect (day_w[i], NULL, FALSE);
		}
	    }
	}

	void
	progress (int percent) override
	{
	    char buf[32] = "";
	    if (percent >= 0)
		snprintf (buf, sizeof(buf), "%d%%", percent);
	    w32_status (buf);
	}
} view;

/* ---- a small modal dialog: our controls, the main window waits ---- */
struct Dialog {
    HWND w = NULL;
    int id = 0;			/* the button that ended it; IDCANCEL when closed */
    int (*press) (Dialog &d, int id, int code) = NULL;	/* 1: ends the dialog */
};

LRESULT CALLBACK
dialog_proc (HWND w, UINT m, WPARAM wp, LPARAM lp)
{
	Dialog *d = (Dialog *)GetWindowLongPtrW (w, GWLP_USERDATA);

	switch (m) {
	case WM_NCCREATE:
	    SetWindowLongPtrW (w, GWLP_USERDATA, (LONG_PTR)((CREATESTRUCTW *)lp)->lpCreateParams);
	    break;
	case WM_COMMAND:
	    if (d && d->press && d->press (*d, LOWORD (wp), HIWORD (wp)))
		d->id = LOWORD (wp);
	    return (0);
	case WM_CLOSE:
	    if (d)
		d->id = IDCANCEL;
	    return (0);
	case DM_GETDEFID:
	    return (MAKELRESULT (IDOK, DC_HASDEFID));	/* Return presses OK */
	}
	return (DefWindowProcW (w, m, wp, lp));
}

/* a window of the given client size, near the pointer and wholly on its screen */
void
dialog_open (Dialog &d, const wchar_t *title, int cw, int ch)
{
	static bool made;
	if (!made) {
	    WNDCLASSEXW wc = {};
	    wc.cbSize = sizeof(wc);
	    wc.lpfnWndProc = dialog_proc;
	    wc.hInstance = w32_inst;
	    wc.hCursor = LoadCursor (NULL, IDC_ARROW);
	    wc.hbrBackground = GetSysColorBrush (COLOR_BTNFACE);
	    wc.lpszClassName = L"XEphemDialog";
	    RegisterClassExW (&wc);
	    made = true;
	}
	DWORD style = WS_POPUP | WS_CAPTION | WS_SYSMENU;
	RECT r = {0, 0, cw, ch};
	AdjustWindowRectEx (&r, style, FALSE, WS_EX_DLGMODALFRAME);
	int w = r.right - r.left, h = r.bottom - r.top;
	POINT p;
	GetCursorPos (&p);
	MONITORINFO mi = {};
	mi.cbSize = sizeof(mi);
	GetMonitorInfoW (MonitorFromPoint (p, MONITOR_DEFAULTTONEAREST), &mi);
	int x = p.x - w/2, y = p.y - h/2;
	if (x + w > mi.rcWork.right)
	    x = mi.rcWork.right - w;
	if (y + h > mi.rcWork.bottom)
	    y = mi.rcWork.bottom - h;
	if (x < mi.rcWork.left)
	    x = mi.rcWork.left;
	if (y < mi.rcWork.top)
	    y = mi.rcWork.top;
	d.w = CreateWindowExW (WS_EX_DLGMODALFRAME, L"XEphemDialog", title, style, x, y, w, h, main_w, NULL,
								w32_inst, &d);
}

/* until a button ends it.  The dialog stays open for the caller to read, then dialog_close */
int
dialog_run (Dialog &d, HWND focus)
{
	MSG msg;

	EnableWindow (main_w, FALSE);
	ShowWindow (d.w, SW_SHOW);
	SetFocus (focus);
	RedrawWindow (d.w, NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_FRAME | RDW_ALLCHILDREN);	/* 54: a list's first colours */
	while (!d.id) {
	    if (GetMessageW (&msg, NULL, 0, 0) <= 0) {
		PostQuitMessage ((int)msg.wParam);	/* the program is ending: tell the main loop too */
		d.id = IDCANCEL;
		break;
	    }
	    if (!IsDialogMessageW (d.w, &msg)) {
		TranslateMessage (&msg);
		DispatchMessageW (&msg);
	    }
	}
	return (d.id);
}

void
dialog_close (Dialog &d)
{
	EnableWindow (main_w, TRUE);	/* before the dialog goes, or another program comes forward */
	DestroyWindow (d.w);
	SetForegroundWindow (main_w);
}

/* mainmenu.cpp prompt() and create_prompt_w(): ask for a new value of field fid */
void
ask_field (MVFid fid)
{
	MainModel::Prompt p = mainmodel().prompt (fid);
	int bh = fh_ + 10, m = 10, lines = 1, w = 52*fw_, y = m;
	Dialog d;

	if (p.label.empty())
	    return;
	for (char ch : p.label)
	    lines += ch == '\n';
	int steprows = p.steps ? (mv_nstep_options + 2)/3 : 0;
	bool twoline = p.apply.find ('\n') != std::string::npos;
	int okh = twoline ? bh + fh_ : bh;

	d.press = [] (Dialog &, int id, int code) -> int {
	    return ((id == IDOK || id == IDCANCEL || id == ID_APPLY || (id >= ID_STEP0 && id < ID_APPLY))
							&& code == BN_CLICKED); };
	dialog_open (d, L"xephem Main menu Prompt", w, m + steprows*(bh + 3) + (steprows ? m : 0) + lines*fh_
							+ 4 + bh + m + okh + m);
	/* the step shortcuts, down the columns as XmPACK_COLUMN */
	for (int i = 0; p.steps && i < mv_nstep_options; i++) {
	    int cw = (w - 2*m)/3;
	    HWND b = make (d.w, L"BUTTON", latin (mv_step_options[i].title).c_str(), WS_TABSTOP | BS_LEFT,
			m + (i/steprows)*cw, y + (i%steprows)*(bh + 3), cw - 3, bh, ID_STEP0 + i);
	    tip (b, mv_step_options[i].tip);
	}
	if (steprows)
	    y += steprows*(bh + 3) + m;
	make (d.w, L"STATIC", latin (p.label.c_str()).c_str(), SS_LEFT | SS_NOPREFIX, m, y, w - 2*m, lines*fh_, 0);
	y += lines*fh_ + 4;
	HWND text = make (d.w, L"EDIT", latin (p.text.c_str()).c_str(), WS_TABSTOP | WS_BORDER | ES_AUTOHSCROLL,
			m, y, w - 2*m, bh, ID_TEXT);
	y += bh + m;
	int cw = (w - 4*m)/3;
	make (d.w, L"BUTTON", L"OK", WS_TABSTOP | BS_DEFPUSHBUTTON, m, y, cw, okh, IDOK);
	if (!p.apply.empty())
	    make (d.w, L"BUTTON", latin (p.apply.c_str()).c_str(), WS_TABSTOP | BS_MULTILINE, 2*m + cw, y, cw, okh,
										ID_APPLY);
	make (d.w, L"BUTTON", L"Cancel", WS_TABSTOP, 3*m + 2*cw, y, cw, okh, IDCANCEL);
	SendMessageW (text, EM_SETSEL, 0, -1);

	int id = dialog_run (d, text);
	std::string val = get_text (text);
	dialog_close (d);
	if (id == IDOK)
	    mainmodel().promptOk (fid, val.c_str());
	else if (id == ID_APPLY)
	    mainmodel().promptOk (fid, p.apply.c_str());
	else if (id >= ID_STEP0 && id < ID_APPLY)
	    mainmodel().stepOption (&mv_step_options[id - ID_STEP0]);
}

/* sites.cpp sites_manage(): choose a site from the list, by glob search, or just type a name.
 * (Defining new sites comes with the tools.) */
void
ask_site (void)
{
	MainModel &mm = mainmodel();
	int bh = fh_ + 10, m = 10, w = 56*fw_, lh = 16*fh_, n = mm.nsites();
	Dialog d;

	d.press = [] (Dialog &dl, int id, int code) -> int {
	    HWND list = GetDlgItem (dl.w, ID_LIST), text = GetDlgItem (dl.w, ID_TEXT);
	    if (id == ID_LIST && (code == LBN_SELCHANGE || code == LBN_DBLCLK)) {
		const Site *sp = mainmodel().site (ListBox_GetCurSel (list));
		if (sp)
		    SetWindowTextW (text, latin (sp->si_name).c_str());
		if (code == LBN_DBLCLK)
		    PostMessageW (dl.w, WM_COMMAND, MAKEWPARAM (IDOK, BN_CLICKED), 0);
		return (0);
	    }
	    if (id == ID_SEARCH && code == BN_CLICKED) {
		std::string glob = get_text (GetDlgItem (dl.w, ID_SEARCHTEXT));
		int i = mainmodel().sitesSearch (glob.c_str(), ListBox_GetCurSel (list) + 1);
		const Site *sp = i >= 0 ? mainmodel().site (i) : NULL;
		if (sp) {
		    ListBox_SetCurSel (list, i);
		    ListBox_SetTopIndex (list, i);
		    SetWindowTextW (text, latin (sp->si_name).c_str());
		} else
		    MessageBeep (MB_ICONWARNING);
		return (0);
	    }
	    return ((id == IDOK || id == IDCANCEL) && code == BN_CLICKED);
	};
	dialog_open (d, L"xephem Site Selection", w, m + lh + m + 2*(bh + 4) + m + bh + m);
	HWND list = make (d.w, L"LISTBOX", L"", WS_TABSTOP | WS_BORDER | WS_VSCROLL | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT,
						m, m, w - 2*m, lh, ID_LIST);
	for (int i = 0; i < n; i++)
	    SendMessageW (list, LB_ADDSTRING, 0, (LPARAM)latin (mm.site (i)->si_name).c_str());
	int y = m + lh + m, lw = 11*fw_;
	HWND s = make (d.w, L"BUTTON", L"Search:", WS_TABSTOP, m, y, lw, bh, ID_SEARCH);
	tip (s, "Search for the next site matching this pattern, such as *Sydney*");
	make (d.w, L"EDIT", L"*", WS_TABSTOP | WS_BORDER | ES_AUTOHSCROLL, m + lw + 6, y, w - 2*m - lw - 6, bh, ID_SEARCHTEXT);
	y += bh + 4;
	make (d.w, L"STATIC", L"Site:", SS_LEFT | SS_CENTERIMAGE, m, y, lw, bh, 0);
	HWND text = make (d.w, L"EDIT", L"", WS_TABSTOP | WS_BORDER | ES_AUTOHSCROLL, m + lw + 6, y,
						w - 2*m - lw - 6, bh, ID_TEXT);
	y += bh + 4 + m;
	int cw = (w - 4*m)/3;
	make (d.w, L"BUTTON", L"Set main", WS_TABSTOP | BS_DEFPUSHBUTTON, m, y, cw, bh, IDOK);
	make (d.w, L"BUTTON", L"Cancel", WS_TABSTOP, 2*m + cw, y, cw, bh, IDCANCEL);
	make (d.w, L"BUTTON", L"Help", WS_TABSTOP, 3*m + 2*cw, y, cw, bh, IDHELP);
	vw_help (d.w, IDHELP, "MainMenu_sites_dialog");

	int id = dialog_run (d, list), i = ListBox_GetCurSel (list);
	std::string val = get_text (text);
	dialog_close (d);
	if (id == IDOK) {
	    const Site *sp = mm.site (i);
	    if (sp && val == sp->si_name)
		mm.setsite (sp, 0);
	    else if (!val.empty())
		mm.promptOk (SITE_FID, val.c_str());
	}
}

/* ---- the controls ---- */

/* make_prompts: label and value side by side, one below the other; returns the next y */
int
make_fields (HWND p, int x, int y, int w, int pc, int f0, int f1)
{
	int rh = fh_ + 8;

	for (int f = f0; f <= f1; f++) {
	    const FieldText &t = ftext[f];
	    int lw = t.label ? w*pc/100 : 0;
	    if (t.label)
		make (p, L"STATIC", w32_wide (t.label).c_str(), SS_LEFT | SS_CENTERIMAGE, x, y, lw, rh, 0);
	    if (t.asks)
		field_w[f] = make (p, L"BUTTON", L"", WS_TABSTOP | (t.label ? BS_RIGHT : BS_CENTER), x + lw, y, w - lw,
							rh, ID_FIELD0 + f);
	    else
		field_w[f] = make (p, L"STATIC", L"", SS_RIGHT | SS_CENTERIMAGE | SS_NOTIFY | SS_NOPREFIX, x + lw, y,
							w - lw, rh, ID_FIELD0 + f);
	    tip (field_w[f], t.tip);
	    if (const char *n = t.asks ? NULL : MainModel::fieldName ((MVFid)f))	/* 63 */
		dlg::field (field_w[f], [n] () { return (std::string (n)); });
	    y += rh + 2;
	}
	return (y);
}

void
draw_mark (const DRAWITEMSTRUCT *di, const unsigned char *bits)
{
	RECT r = di->rcItem;
	int x0 = (r.right - MARK)/2, y0 = (r.bottom - MARK)/2;
	COLORREF fg = themeColor (COLOR_BTNTEXT);

	fillColor (di->hDC, r, themeColor (COLOR_BTNFACE));
	for (int y = 0; bits && y < MARK; y++)
	    for (int x = 0; x < MARK; x++)
		if (bits[2*y + x/8] >> (x%8) & 1)
		    SetPixelV (di->hDC, x0 + x, y0 + y, fg);
}

/* one day of the calendar: today reversed, the other months' days grey */
void
draw_day (const DRAWITEMSTRUCT *di, int how)
{
	RECT r = di->rcItem;
	wchar_t s[8];

	GetWindowTextW (di->hwndItem, s, 8);
	bool glass = look_glass();
	fillColor (di->hDC, r, themeColor (how == 1 || (glass && (di->itemState & ODS_SELECTED)) ? COLOR_HIGHLIGHT : COLOR_BTNFACE));
	if (!glass)
	    DrawEdge (di->hDC, &r, di->itemState & ODS_SELECTED ? BDR_SUNKENOUTER : BDR_RAISEDINNER, BF_RECT);
	SetBkMode (di->hDC, TRANSPARENT);
	SetTextColor (di->hDC, themeColor (how == 1 ? COLOR_HIGHLIGHTTEXT : how == 2 ? COLOR_GRAYTEXT : COLOR_BTNTEXT));
	DrawTextW (di->hDC, s, -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
	if (di->itemState & ODS_FOCUS) {
	    InflateRect (&r, -2, -2);
	    DrawFocusRect (di->hDC, &r);
	}
}

/* a menu of choices below a calendar button; returns its command or 0 */
int
pick (HWND under, const std::vector<std::wstring> &names, int id0, int cur)
{
	HMENU pm = CreatePopupMenu();
	RECT r;

	for (size_t i = 0; i < names.size(); i++)
	    AppendMenuW (pm, MF_STRING | ((int)i == cur ? MF_CHECKED : 0), (UINT_PTR)(id0 + (int)i), names[i].c_str());
	GetWindowRect (under, &r);
	int id = TrackPopupMenu (pm, TPM_RETURNCMD, r.left, r.bottom, 0, main_w, NULL);
	DestroyMenu (pm);
	return (id);
}

} // namespace

SIZE
mainview_create (HWND parent)
{
	int m = 8, gap = 8;

	main_w = parent;
	font = look_font();
	HDC dc = GetDC (parent);
	HGDIOBJ of = SelectObject (dc, font);
	TEXTMETRICW tm;
	SIZE sz;
	GetTextMetricsW (dc, &tm);
	GetTextExtentPoint32W (dc, L"0123456789", 10, &sz);
	SelectObject (dc, of);
	ReleaseDC (parent, dc);
	fw_ = (sz.cx + 9)/10;
	fh_ = tm.tmHeight;

	tip_w = CreateWindowExW (WS_EX_TOPMOST, TOOLTIPS_CLASSW, NULL, WS_POPUP | TTS_ALWAYSTIP | TTS_NOPREFIX,
		CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, CW_USEDEFAULT, parent, NULL, w32_inst, NULL);
	SendMessageW (tip_w, TTM_SETMAXTIPWIDTH, 0, 60*fw_);
	mainview_prefs ();

	int rh = fh_ + 8, row = rh + 2;
	int dw = 3*fw_ + 8;			/* a day of the calendar */
	int rw = CAL_COLS*dw;			/* the right column */
	int lw = 32*fw_;			/* the left column */
	int in = 8, top = fh_ + 6;		/* inside a frame */
	int w = m + lw + 2*in + gap + rw + 2*in + m;
	int y = 6;

	msg_w = make (parent, L"STATIC", L"", SS_CENTER | SS_NOTIFY, m, y, w - 2*m, fh_, 0);
	tip (msg_w, "Current overall XEphem run-status and what you may do now.");
	y += fh_ + 4;
	nc_w = make (parent, L"STATIC", L"NEW CIRCUMSTANCES", SS_CENTER, m, y, w - 2*m, fh_, 0);
	ShowWindow (nc_w, SW_HIDE);
	y += fh_ + 4;

	/* the calendar (calm_create), upper right */
	int x2 = m + lw + 2*in + gap, xr = x2 + in, y1 = y, yy = y + top;
	month_w = make (parent, L"BUTTON", L"", WS_TABSTOP, xr, yy, rw*3/5, rh, ID_MONTH);
	year_w = make (parent, L"BUTTON", L"", WS_TABSTOP, xr + rw*3/5, yy, rw - rw*3/5, rh, ID_YEAR);
	tip (month_w, "Month: press to choose another");
	tip (year_w, "Year: press to choose another");
	yy += row;
	for (int i = 0; i < CAL_COLS; i++)
	    dow_w[i] = make (parent, L"STATIC", L"", SS_CENTER, xr + i*dw, yy, dw, fh_, 0);
	yy += fh_ + 2;
	for (int i = 0; i < CAL_ROWS*CAL_COLS; i++) {
	    day_w[i] = make (parent, L"BUTTON", L"", BS_OWNERDRAW, xr + (i%CAL_COLS)*dw, yy + (i/CAL_COLS)*(fh_ + 5),
						dw, fh_ + 5, ID_DAY0 + i);
	    tip (day_w[i], "Set the date, NM and FM: new and full moon");
	}
	yy += CAL_ROWS*(fh_ + 5) + 4;
	static const struct { const wchar_t *l; const char *tip; } cuts[] = {
	    {L"<<", "Move back one week"}, {L"<", "Move back one day"},
	    {L"Now", "Set time and date from computer clock"},
	    {L">", "Move forward one day"}, {L">>", "Move forward one week"}};
	int cx = xr;
	for (int i = 0; i < 5; i++) {
	    int cw = i == 2 ? rw - 4*dw : dw;
	    HWND b = make (parent, L"BUTTON", cuts[i].l, WS_TABSTOP, cx, yy, cw, rh, ID_CUT0 + i);
	    tip (b, cuts[i].tip);
	    cx += cw;
	}
	yy += rh + in;

	/* (titles before their frames: the first made is on top) */
	caltitle_w = make (parent, L"STATIC", L"", SS_CENTER, xr + (rw - 18*fw_)/2, y1, 18*fw_, fh_, 0);

	/* Local, upper left */
	int yl = make_fields (parent, m + in, y1 + top, lw, 44, SITE_FID, MAG_FID) + in - 2;
	int h1 = (yl > yy ? yl : yy) - y1;
	HWND g = make (parent, L"BUTTON", L"Local", BS_GROUPBOX | WS_CLIPSIBLINGS, m, y1, lw + 2*in, h1, 0);
	tip (g, "Controls to set up location and observing conditions");
	make (parent, L"BUTTON", L"", BS_GROUPBOX | WS_CLIPSIBLINGS, x2, y1, rw + 2*in, h1, 0);

	/* Time, lower left; the clock mark: daylight saving looked after automatically */
	int y2 = y1 + h1 + 6;
	mark_w[0] = make (parent, L"STATIC", L"", SS_OWNERDRAW | SS_NOTIFY, m + in + lw - MARK - 2, y2 + 1, MARK + 2, MARK + 2, ID_MARKDST);
	tip (mark_w[0], "Shows Clock when auto Savings Time is in effect");
	yl = make_fields (parent, m + in, y2 + top, lw, 44, JD_FID, DT_FID) + in - 2;

	/* Night, lower right, and the Looping controls */
	mark_w[1] = make (parent, L"STATIC", L"", SS_OWNERDRAW | SS_NOTIFY, xr, y2 + 1, MARK + 2, MARK + 2, ID_MARKSUN);
	tip (mark_w[1], "Shows a Sun when it is above local horizontal");
	mark_w[2] = make (parent, L"STATIC", L"", SS_OWNERDRAW | SS_NOTIFY, xr + rw - MARK - 2, y2 + 1, MARK + 2, MARK + 2, ID_MARKMOON);
	tip (mark_w[2], "Shows a Moon when it is above local horizontal");
	yy = make_fields (parent, xr, y2 + top, rw, 44, DIP_FID, LSTM_FID) + 1;
	make (parent, L"STATIC", L"", SS_ETCHEDHORZ, xr, yy, rw, 2, 0);
	yy += 5;
	HWND b = make (parent, L"BUTTON", L"-1", WS_TABSTOP, xr, yy, dw, rh, ID_STEPB);
	tip (b, "Back one Step");
	b = make (parent, L"BUTTON", L"+1", WS_TABSTOP, xr + dw, yy, dw, rh, ID_STEPF);
	tip (b, "Forward one Step");
	b = make (parent, L"STATIC", L"Looping", SS_CENTER | SS_CENTERIMAGE | SS_NOTIFY, xr + 2*dw, yy, rw - 3*dw, rh, 0);
	tip (b, "Controls to set up automatic time stepping behavior");
	b = make (parent, L"BUTTON", L"RT", WS_TABSTOP, xr + rw - dw, yy, dw, rh, ID_RT);
	tip (b, "Set looping to stay in sync with computer clock @ Pause intervals");
	yy = make_fields (parent, xr, yy + row, rw, 44, STPSZ_FID, PAUSE_FID) + in - 2;
	int h2 = (yl > yy ? yl : yy) - y2;
	g = make (parent, L"BUTTON", L"Time", BS_GROUPBOX | WS_CLIPSIBLINGS, m, y2, lw + 2*in, h2, 0);
	tip (g, "Controls to set the time used for all computations");
	b = make (parent, L"STATIC", L"Night", SS_CENTER | SS_NOTIFY, xr + rw/2 - 4*fw_, y2, 8*fw_, fh_, 0);
	tip (b, "Information about dusk, dawn and other night time issues");
	make (parent, L"BUTTON", L"", BS_GROUPBOX | WS_CLIPSIBLINGS, x2, y2, rw + 2*in, h2, 0);
	y = y2 + h2 + 8;

	/* a wide and thick "go" button below all */
	go_w = make (parent, L"BUTTON", L"Update", WS_TABSTOP, m, y, w - 2*m, rh + 6, ID_GO);
	tip (go_w, "Run or stop the main execution loop");
	y += rh + 6 + m;

	mainmodel().attach (&view);

	SIZE r = {w, y};
	return (r);
}

void
mainview_start (void)
{
	mainmodel().initres ();
	/* 66: the fields that are resources (initres's imap[], mm_saveres), as the Save window sees them */
	static const struct { MVFid fid; const char *res; } fr[] = {{EPOCH_FID, "Equinox"}, {LAT_FID, "Lat"}, {LONG_FID, "Long"},
	    {ELEV_FID, "Elevation"}, {NSTEP_FID, "NSteps"}, {PAUSE_FID, "Pause"}, {PRES_FID, "Pressure"}, {DIP_FID, "TwilightDip"},
	    {DT_FID, "DeltaT"}, {STPSZ_FID, "StepSize"}, {TEMP_FID, "Temp"}, {TZONE_FID, "TZone"}, {TZN_FID, "TZName"}};
	for (const auto &f : fr)
	    vr_bind ({f.res}, [&f] () {
		std::string t = dlg::text (field_w[f.fid]);
		size_t a = t.find_first_not_of (' '), b = t.find_last_not_of (' ');
		return (a == std::string::npos ? std::string() : t.substr (a, b - a + 1));
	    });
	/* xephem.cpp: running in real time when last saved */
	if (atoi (xehost().getRes ("AutoRT", "0")))
	    mainmodel().startrt ();
}

void
mainview_go (int dir)
{
	mainmodel().gostop (dir);
}

void
mainview_prefs (void)
{
	/* Preferences > Show help tips */
	SendMessageW (tip_w, TTM_ACTIVATE, pref_get (PREF_TIPS) == PREF_TIPSON, 0);
}

void
mainview_restyle (void)
{
	font = look_font();	/* for the dialogs; the controls have it already */
}

int
mainview_message (UINT m, WPARAM wp, LPARAM lp, LRESULT *res)
{
	*res = 0;
	switch (m) {
	case WM_TIMER:
	    if (wp == TIMER_STEP) {
		KillTimer (main_w, TIMER_STEP);		/* Xt's timers ring once */
		mainmodel().tick ();
		return (1);
	    }
	    if (wp == TIMER_BLINK) {
		ShowWindow (nc_w, IsWindowVisible (nc_w) ? SW_HIDE : SW_SHOWNA);
		return (1);
	    }
	    return (0);
	case WM_DRAWITEM:
	    {
		const DRAWITEMSTRUCT *di = (const DRAWITEMSTRUCT *)lp;
		int id = (int)di->CtlID;
		if (id >= ID_DAY0 && id < ID_DAY0 + CAL_ROWS*CAL_COLS)
		    draw_day (di, today[id - ID_DAY0]);
		else if (id >= ID_MARKDST && id <= ID_MARKMOON)
		    draw_mark (di, id == ID_MARKMOON && moon_now >= 0 && look_glass() ? moon_bits[(moon_now + 4)%8] :
									mark[id - ID_MARKDST]);
		else
		    return (0);
		*res = TRUE;
		return (1);
	    }
	case WM_COMMAND:
	    break;
	default:
	    return (0);
	}

	/* WM_COMMAND: one of our buttons */
	int id = LOWORD (wp);
	MainModel &mm = mainmodel();
	if (id < ID_FIELD0 || !lp)
	    return (0);
	if (HIWORD (wp) != BN_CLICKED)		/* STN_CLICKED too */
	    return (1);
	if (id >= ID_FIELD0 && id <= ID_FIELD0 + MAG_FID && fieldhub().selecting()) {	/* 63: mm_activate_cb */
	    const char *n = MainModel::fieldName ((MVFid)(id - ID_FIELD0));
	    if (n && ftext[id - ID_FIELD0].asks)
		fieldhub().selected (n);
	} else if (id == ID_FIELD0 + SITE_FID)
	    ask_site ();
	else if (id >= ID_FIELD0 && id <= ID_FIELD0 + MAG_FID) {
	    if (ftext[id - ID_FIELD0].asks)
		ask_field ((MVFid)(id - ID_FIELD0));
	} else if (id >= ID_DAY0 && id < ID_DAY0 + CAL_ROWS*CAL_COLS)
	    mm.calendarPick (0, mm.cal.date[id - ID_DAY0]);
	else if (id >= ID_CUT0 && id < ID_CUT0 + 5)
	    mm.calendarCut (id - ID_CUT0);
	else if (id == ID_MONTH) {
	    static const wchar_t *mon[] = {L"January", L"February", L"March", L"April", L"May", L"June", L"July",
				L"August", L"September", L"October", L"November", L"December"};
	    std::vector<std::wstring> names (mon, mon + 12);
	    int c = pick (month_w, names, ID_PICKMONTH, -1);
	    if (c)
		mm.calendarPick (1, c - ID_PICKMONTH + 1);
	} else if (id == ID_YEAR) {
	    std::vector<std::wstring> names;
	    for (int y : mm.cal.years)
		names.push_back (std::to_wstring (y));
	    int c = pick (year_w, names, ID_PICKYEAR, CAL_NYEARS/3);
	    if (c)
		mm.calendarPick (2, mm.cal.years[c - ID_PICKYEAR]);
	} else if (id == ID_GO)
	    mm.gostop (0);
	else if (id == ID_STEPB)
	    mm.gostop (-1);
	else if (id == ID_STEPF)
	    mm.gostop (1);
	else if (id == ID_RT)
	    mm.startrt ();
	return (1);
}
