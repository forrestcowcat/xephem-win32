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
/* syswins_w.cpp: windows about the network and the program itself (64, requested by Forrest Cowcat): files
 * from the web (webdbmenu.cpp), the field stars' catalogs (fsmenu.cpp), the System log (msgmenu.cpp), the
 * Stop button of long network work (progress of net.cpp's stopd_*) and the external file (mainmenu.cpp's
 * ext_*).
 */
#include "w32.h"

#include <stdio.h>
#include <time.h>

#include <algorithm>

#include "net.h"
#include "asteroids.h"
#include "datawins_w.h"
#include "dlg_w.h"
#include "fldstars_w.h"
#include "host.h"
#include "mainmodel.h"
#include "preferences.h"
#include "skywin_w.h"
#include "webdb.h"

using namespace dlg;

namespace {

/* ---- download (webdbmenu.cpp) ---- */

const int NURL = 11;		/* number of URLs we offer (WDBNFILES) */
enum { WD_GET = 100, WD_URL = 120, WD_AST = 140, WD_CLOSE = 150, WD_HELP };
const UINT_PTR AST_TIMER = 1;

class WebWin : public ViewWin
{
    public:
	WebWin () : ViewWin ("WebDB", NULL) {}
	void update (Now *, int) override {}
	void newdb (int) override {}
    protected:
	void create (void) override;
	void layout (int w, int h) override;
	LRESULT message (UINT m, WPARAM w, LPARAM l, bool &done) override;
    private:
	AstFetch ast[2] = {AstFetch (AST_MPC), AstFetch (AST_LOWELL)};
	void getast (int i);
	void work (void);
	HWND ctl (int id) { return (GetDlgItem (hwnd, id)); }
};

void
WebWin::create ()
{
	const int M = 12, RH = 27, W = 640, BW = 46;
	int y = M;

	makeWindow ("xephem Web update", {}, W, 100);
	vw_help (hwnd, WD_HELP, "WebDB");
	vw_control (hwnd, L"STATIC", "Download a file containing .edb or TLE formats:", LB, M, y, W - 2*M, 20, 0, NULL);
	y += 24;
	for (int i = 0; i < NURL; i++, y += RH) {
	    std::string u = vr_res ({"WebDB", ("URL" + std::to_string (i)).c_str(), "value"});
	    vw_control (hwnd, L"BUTTON", "Get", PB, M + 16, y, BW, 24, WD_GET + i, "Download this file");
	    vw_control (hwnd, L"EDIT", u.c_str(), ED, M + 16 + BW + 6, y + 1, 100, 22, WD_URL + i,
		"URL of file to download (must use HTTP or HTTPS)");
	    keep ({"WebDB", "URL" + std::to_string (i), "value"}, hwnd, WD_URL + i);
	}
	y += 8;
	vw_control (hwnd, L"STATIC", "Download large daily epoch asteroid data set:", LB, M, y, W - 2*M, 20, 0, NULL);
	y += 24;
	for (int i = 0; i < 2; i++, y += RH) {
	    AstSource a = i == 0 ? AST_MPC : AST_LOWELL;
	    std::string p = AstFetch::prefix (a);
	    vw_control (hwnd, L"BUTTON", "Get", PB, M + 16, y, BW, 24, WD_AST + i, "Download and reformat very large asteroid data set");
	    vw_control (hwnd, L"STATIC", (std::string ("from ") + AstFetch::name (a) + ", saved in " + p + ".edb and " + p + "_dim.edb").c_str(),
		LB, M + 16 + BW + 6, y, W - 2*M - 16 - BW - 6, 24, 0, NULL);
	}
	y += 10;
	vw_control (hwnd, L"BUTTON", "Close", PB, W/2 - 110, y, 90, 26, WD_CLOSE, "Close this window");
	vw_control (hwnd, L"BUTTON", "Help", PB, W/2 + 20, y, 90, 26, WD_HELP, "Get more information about this window");
	y += 26 + 8 + 20;
	atLeast (W, y);
}

void
WebWin::layout (int w, int h)
{
	ViewWin::layout (w, h);
	for (int i = 0; i < NURL; i++) {
	    HWND u = ctl (WD_URL + i);
	    if (!u)
		return;
	    SetWindowPos (u, NULL, 0, 0, std::max (40, w - 12 - 80), 22, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
	}
}

/* getast_cb */
void
WebWin::getast (int i)
{
	char msg[1024];
	int s = -1;

	if (ast[i].active()) {
	    host_msg (1, "%s:\nDownload is already in progress", AstFetch::name (i == 0 ? AST_MPC : AST_LOWELL));
	    return;
	}
	watch ([&] () { s = ast[i].open (xehost().privateDir(), msg); });
	if (s < 0) {
	    host_msg (1, "%s", msg);
	    return;
	}
	xehost().progressBegin();
	SetTimer (hwnd, AST_TIMER, 20, NULL);
}

/* ast_work: a part of what has come, for each that is under way */
void
WebWin::work ()
{
	int active = 0, pc = 0;

	KillTimer (hwnd, AST_TIMER);
	for (AstFetch &a : ast) {
	    char msg[1024];
	    int s = 1;

	    if (!a.active())
		continue;
	    for (int i = 0; i < 16 && s > 0 && a.readable(); i++)
		s = a.step (msg);
	    if (s > 0) {
		pc += a.percent();
		active++;
	    } else if (s < 0)
		host_msg (1, "%s", msg);
	    else
		host_msg (1, "Done: %ld and %ld asteroids", a.count (0), a.count (1));
	}
	if (active) {
	    xehost().progress (pc/active);
	    stamp ("Asteroids: " + std::to_string (pc/active) + "%");
	    SetTimer (hwnd, AST_TIMER, 20, NULL);
	} else {
	    xehost().progressEnd();
	    stamp ("");
	}
}

LRESULT
WebWin::message (UINT m, WPARAM w, LPARAM, bool &done)
{
	int id = LOWORD (w);

	if (m == WM_TIMER && w == AST_TIMER) {
	    work();
	    done = true;
	} else if (m == WM_COMMAND && id >= WD_URL && id < WD_URL + NURL) {
	    if (HIWORD (w) == EN_KILLFOCUS)		/* for Preferences > Save */
		vr_setres ({"WebDB", ("URL" + std::to_string (id - WD_URL)).c_str(), "value"}, text (hwnd, id));
	    done = true;
	} else if (m == WM_COMMAND && HIWORD (w) == BN_CLICKED) {
	    if (id >= WD_GET && id < WD_GET + NURL)
		watch ([&] () { (void) webdb_get (text (hwnd, WD_URL + id - WD_GET), xehost().privateDir()); });
	    else if (id == WD_AST || id == WD_AST + 1)
		getast (id - WD_AST);
	    else if (id == WD_CLOSE)
		close();
	    else
		return (0);
	    done = true;
	}
	return (0);
}

/* ---- field stars (fsmenu.cpp) ---- */

enum { FS_ON = 100, FS_WHERE = 120, FS_NODUP = 140, FS_SEP, FS_MAG, FS_OK, FS_APPLY, FS_CLOSE, FS_HELP };

const struct { const char *title, *label, *tip, *wtip; } fscats[FSSetup::NCAT] = {
    {"Hubble Guide Star Catalog, GSC:", "ASP CDROM Directory:", "Whether to use the ASP CDROM for GSC stars",
	"Pathname to the root of the CDROM when mounted"},
    {NULL, "Local Cache Directory:", "Whether to use a local disk for GSC stars", "Pathname to the GSC subdirectory"},
    {NULL, "Internet to GSC 2.3:", "Whether to use Internet to fetch GSC 2.3 stars", "URL from which to fetch GSC 2.3 stars"},
    {NULL, "GSC 2.2 Directory:", "Whether to use local GSC 2.2 and one PM catalog", "Directory to GSC 2.2 catalog"},
    {"USNO A or SA catalogs:", "Root directory: ", "Whether to access a USNO catalog",
	"Directory containing USNO .cat and .acc files"},
    {"Proper Motion catalogs:", "PPM catalog: ", "Whether to access the PPM catalog, ppm.xe2", "Full pathname of ppm.xe2 file"},
    {NULL, "Hipparcos + Tycho2: ", "Whether to access the combined Hipparcos and Tycho2 catalog", "Full pathname of hiptyc2.xe2 file"},
    {NULL, "UCAC: ", "Whether to access the USNO CCD Astrograph Catalog", "Full path to directory of UCAC files"},
};

class FSWin : public ViewWin
{
    public:
	FSWin () : ViewWin ("FieldStars", NULL) {}
	void update (Now *, int) override {}
	void newdb (int) override {}
	void show (void) { bool was = isUp(); open(); if (!was) fill (fs_setup_w()); }
    protected:
	void create (void) override;
	void layout (int w, int h) override;
	LRESULT message (UINT m, WPARAM w, LPARAM l, bool &done) override;
    private:
	void fill (const FSSetup &s);
	FSSetup read (void);
};

void
FSWin::create ()
{
	const int M = 12, RH = 26, W = 600, LW = 190;
	int y = M;

	makeWindow ("xephem Field Stars setup", {}, W, 100);
	vw_help (hwnd, FS_HELP, "FieldStars");
	for (int i = 0; i < FSSetup::NCAT; i++, y += RH) {
	    if (fscats[i].title) {
		y += i ? 8 : 0;
		vw_control (hwnd, L"STATIC", fscats[i].title, LB, M, y, W - 2*M, 20, 0, NULL);
		y += 22;
	    }
	    vw_control (hwnd, L"BUTTON", fscats[i].label, CB, M + 12, y, LW, 22, FS_ON + i, fscats[i].tip);
	    vw_control (hwnd, L"EDIT", "", ED, M + 12 + LW + 4, y, 100, 22, FS_WHERE + i, fscats[i].wtip);
	}
	y += 10;
	vw_control (hwnd, L"BUTTON", "Skip likely duplicates", CB, M + 12, y, 150, 22, FS_NODUP,
	    "Whether to skip field stars too near PM or db star");
	vw_control (hwnd, L"STATIC", "within", LB, M + 172, y, 42, 22, 0, NULL);
	vw_control (hwnd, L"EDIT", "", ED, M + 216, y, 50, 22, FS_SEP, "skip if closer than this");
	vw_control (hwnd, L"STATIC", "arc secs and", LB, M + 272, y, 80, 22, 0, NULL);
	vw_control (hwnd, L"EDIT", "", ED, M + 354, y, 50, 22, FS_MAG, "skip if brightness differs less than this");
	vw_control (hwnd, L"STATIC", "magnitudes", LB, M + 410, y, 90, 22, 0, NULL);
	y += RH + 10;
	static const struct { const char *l, *tip; } b[] = {
	    {"Ok", "Engage the settings and close if ok"},
	    {"Apply", "Engage the settings and remain up"},
	    {"Close", "Close this window without doing anything"},
	    {"Help", "More detailed descriptions"},
	};
	for (int i = 0; i < 4; i++)
	    vw_control (hwnd, L"BUTTON", b[i].l, PB, (W - 4*90 - 3*20)/2 + i*110, y, 90, 26, FS_OK + i, b[i].tip);
	y += 26 + 8 + 20;
	atLeast (W, y);
}

void
FSWin::layout (int w, int h)
{
	ViewWin::layout (w, h);
	for (int i = 0; i < FSSetup::NCAT; i++)
	    if (HWND u = GetDlgItem (hwnd, FS_WHERE + i))
		SetWindowPos (u, NULL, 0, 0, std::max (40, w - 12 - 218), 22, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
}

/* fs_setup */
void
FSWin::fill (const FSSetup &s)
{
	for (int i = 0; i < FSSetup::NCAT; i++) {
	    set (hwnd, FS_ON + i, s.on[i]);
	    vw_settext (GetDlgItem (hwnd, FS_WHERE + i), s.where[i]);
	}
	set (hwnd, FS_NODUP, s.nodup);
	vw_settext (GetDlgItem (hwnd, FS_SEP), s.sep);
	vw_settext (GetDlgItem (hwnd, FS_MAG), s.mag);
}

FSSetup
FSWin::read ()
{
	FSSetup s;

	for (int i = 0; i < FSSetup::NCAT; i++) {
	    s.on[i] = isset (hwnd, FS_ON + i);
	    s.where[i] = text (hwnd, FS_WHERE + i);
	}
	s.nodup = isset (hwnd, FS_NODUP);
	s.sep = text (hwnd, FS_SEP);
	s.mag = text (hwnd, FS_MAG);
	return (s);
}

LRESULT
FSWin::message (UINT m, WPARAM w, LPARAM, bool &done)
{
	int id = LOWORD (w);

	if (m != WM_COMMAND || HIWORD (w) != BN_CLICKED || id < FS_ON)
	    return (0);
	done = true;
	if (id < FS_ON + FSSetup::NCAT) {
	    if (isset (hwnd, id)) {
		FSSetup s = read();
		fs_exclude_w (s, id - FS_ON);
		fill (s);
	    }
	} else if (id == FS_OK || id == FS_APPLY) {
	    FSSetup s = read();
	    bool ok = false;
	    watch ([&] () { ok = fs_apply_w (s); });
	    if (ok) {
		watch ([] () { ((SkyWin *)skywin())->loadFieldStars(); });
		if (id == FS_OK) {
		    close();
		    return (0);
		}
	    }
	    fill (fs_setup_w());
	} else if (id == FS_CLOSE)
	    close();
	return (0);
}

/* ---- System log (msgmenu.cpp) ---- */

enum { SL_TEXT = 100, SL_ERASE, SL_CLOSE, SL_HELP };

class LogWin : public ViewWin
{
    public:
	LogWin () : ViewWin ("SysLog", NULL) {}
	void update (Now *, int) override {}
	void newdb (int) override {}
	void restyle (void) override { ViewWin::restyle(); if (t) SendMessageW (t, WM_SETFONT, (WPARAM)fixed(), TRUE); }
	void show (void) { open(); end(); }
	void add (const char *s);
    protected:
	void create (void) override;
	void layout (int w, int h) override;
	LRESULT message (UINT m, WPARAM w, LPARAM l, bool &done) override;
    private:
	std::wstring log;		/* until there is a window */
	HWND t = NULL;
	void end (void);
};

void
LogWin::create ()
{
	std::string c = vr_res ({"SysLog", "Log", "columns"}), r = vr_res ({"SysLog", "Log", "rows"});
	int nc = c.empty() ? 80 : atoi (c.c_str()), nr = r.empty() ? 12 : atoi (r.c_str());
	SIZE cs = cell (fixed());

	makeWindow ("xephem System log", {}, std::max (300, nc*(int)cs.cx + 60), std::max (200, nr*(int)cs.cy + 110));
	vw_help (hwnd, SL_HELP, "SysLog");
	t = vw_control (hwnd, L"EDIT", "", WS_BORDER | WS_VSCROLL | WS_HSCROLL | WS_TABSTOP | ES_MULTILINE | ES_READONLY | ES_AUTOHSCROLL |
	    ES_AUTOVSCROLL, 0, 0, 0, 0, SL_TEXT, NULL);
	SendMessageW (t, EM_SETLIMITTEXT, 0, 0);
	SendMessageW (t, WM_SETFONT, (WPARAM)fixed(), FALSE);
	SetWindowTextW (t, log.c_str());
	log.clear();
	vw_control (hwnd, L"BUTTON", "Erase", PB, 0, 0, 0, 0, SL_ERASE, "Erase messages");
	vw_control (hwnd, L"BUTTON", "Close", PB, 0, 0, 0, 0, SL_CLOSE, "Close this dialog");
	vw_control (hwnd, L"BUTTON", "Help", PB, 0, 0, 0, 0, SL_HELP, "Get more information");
	RECT rc;
	GetClientRect (hwnd, &rc);
	layout (rc.right, rc.bottom);
}

void
LogWin::layout (int w, int h)
{
	ViewWin::layout (w, h);
	if (!t)
	    return;
	const int M = 8, BW = 90;
	int b = h - 20 - 30, x = (w - 3*BW - 2*20)/2;

	MoveWindow (t, M, M, w - 2*M, std::max (0, b - 6 - M), TRUE);
	for (int i = 0; i < 3; i++)
	    MoveWindow (GetDlgItem (hwnd, SL_ERASE + i), x + i*(BW + 20), b, BW, 26, TRUE);
}

void
LogWin::end ()
{
	SendMessageW (t, EM_SETSEL, (WPARAM)-2, -1);
	int n = GetWindowTextLengthW (t);
	SendMessageW (t, EM_SETSEL, (WPARAM)n, n);
	SendMessageW (t, EM_SCROLLCARET, 0, 0);
}

/* msg_add */
void
LogWin::add (const char *s)
{
	std::string l;

	if (!*s)
	    return;
	for (const char *p = s; *p; p++) {
	    if (*p == '\n' && (p == s || p[-1] != '\r'))
		l += '\r';
	    l += *p;
	}
	if (l.back() != '\n')
	    l += "\r\n";
	std::wstring u = w32_wide (l.c_str());
	if (!t) {
	    log += u;
	    return;
	}
	int n = GetWindowTextLengthW (t);
	SendMessageW (t, EM_SETSEL, (WPARAM)n, n);
	SendMessageW (t, EM_REPLACESEL, FALSE, (LPARAM)u.c_str());
	end();
}

LRESULT
LogWin::message (UINT m, WPARAM w, LPARAM, bool &done)
{
	if (m == WM_COMMAND && HIWORD (w) == BN_CLICKED && LOWORD (w) >= SL_ERASE && LOWORD (w) <= SL_HELP) {
	    if (LOWORD (w) == SL_ERASE)
		SetWindowTextW (t, L"");
	    else if (LOWORD (w) == SL_CLOSE)
		close();
	    done = true;
	}
	return (0);
}

WebWin &webwin (void) { static WebWin w; return (w); }
FSWin &fswin (void) { static FSWin w; return (w); }
LogWin &logwin (void) { static LogWin w; return (w); }

/* ---- Stop (stopd_up, stopd_check, stopd_down) ---- */

HWND stopw;
bool stopit;
int stopdepth;

} // namespace

void webdb_open () { webwin().open(); }
void fs_open () { fswin().show(); }
void log_open () { logwin().show(); }

void
log_add (const char *s)
{
	static time_t last;
	time_t t = time (NULL);

	logwin().add (s);
	if (pref_get (PREF_MSG_BELL) == PREF_MSGBELL && t - last >= 3) {	/* msg_bell; MINBELLSECS */
	    MessageBeep (MB_OK);
	    last = t;
	}
}

void
stop_open ()
{
	stopit = false;
	stopdepth++;
	if (!w32_main || !IsWindowVisible (w32_main))
	    return;
	if (!stopw) {
	    stopw = vw_window (w32_main, "xephem Net Stop", WS_POPUP | WS_CAPTION, 220, 74, [] (HWND, UINT m, WPARAM w, LPARAM, bool &) -> LRESULT {
		if (m == WM_COMMAND && LOWORD (w) == IDCANCEL)
		    stopit = true;
		return (0);
	    });
	    vw_control (stopw, L"STATIC", "Using the network ...", LB | SS_CENTER, 8, 8, 204, 20, 0, NULL);
	    vw_control (stopw, L"BUTTON", "Stop", PB, 65, 36, 90, 28, IDCANCEL, NULL);
	}
	RECT o, r;
	GetWindowRect (GetActiveWindow() ? GetActiveWindow() : w32_main, &o);
	GetWindowRect (stopw, &r);
	SetWindowPos (stopw, HWND_TOP, (o.left + o.right - (r.right - r.left))/2, (o.top + o.bottom - (r.bottom - r.top))/2, 0, 0,
	    SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
	(void) stop_pressed();
}

/* only the button's messages are handled here: the rest of the program waits */
bool
stop_pressed ()
{
	MSG msg;

	if (stopw && IsWindowVisible (stopw)) {
	    while (PeekMessageW (&msg, stopw, 0, 0, PM_REMOVE)) {
		TranslateMessage (&msg);
		DispatchMessageW (&msg);
	    }
	    UpdateWindow (stopw);
	}
	return (stopit);
}

void
stop_close ()
{
	if (stopdepth > 0 && --stopdepth > 0)
	    return;
	if (stopw)
	    ShowWindow (stopw, SW_HIDE);
}

void
stop_hide ()
{
	if (stopw)
	    ShowWindow (stopw, SW_HIDE);
}

/* mm_external: ask for a file to read date/time/lat/long lines from, or stop doing that */
void
external_open ()
{
	if (mainmodel().externalOn()) {
	    mainmodel().externalStop();
	    return;
	}
	std::string def = vr_res ({"ExtFile", "Text", "value"});
	if (def.empty())
	    def = std::string (xehost().privateDir()) + "/external.txt";
	std::string fn = askText (w32_main, "xephem External File Setup", "File name:", def);
	if (fn.empty())
	    return;
	vr_setres ({"ExtFile", "Text", "value"}, fn);
	mainmodel().external (fn.c_str());
}
