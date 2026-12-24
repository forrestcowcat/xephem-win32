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
/* skyimg_w.cpp: the windows of the image under the Sky View in the Windows interface: Load and save
 * (skyfits.cpp), Analysis tools and WCS solver (skyip.cpp), Registration (imregmenu.cpp), and fetching an
 * image from the Digitized Sky Survey.  What they work on is skyimage_w.h's.  62, requested by Forrest
 * Cowcat.
 */

#include "w32.h"	/* first: see there */

#include <commdlg.h>
#include <dirent.h>
#include <fcntl.h>
#include <math.h>
#include <string.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>

#include <algorithm>

#include "dlg_w.h"
#include "host.h"
#include "mainmodel.h"
#include "preferences.h"
#include "xedata.h"
#include "skywin_w.h"

using namespace cowkit::motif;
using namespace dlg;

namespace {

const UINT_PTR DSS_TIMER = 1, WATCH_TIMER = 2;
const UINT DSS_POLL = 20;		/* FRPOLL, ms */
const UINT WATCH_POLL = 1234;		/* FWDT, ms */
const double GAM_MAX = 3.0;		/* data/imtools.cpp's */
const double MAXDSSFOV = 30, MINDSSFOV = 5;	/* arcmin: as skyfits.cpp's */
const DWORD TX = WS_BORDER | WS_VSCROLL | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | ES_AUTOHSCROLL;

enum { FT_GET = 10, FT_STSCI, FT_ESO, FT_DSS1, FT_DSS2R, FT_DSS2B, FT_SETTIME, FT_DATE, FT_HDR, FT_WATCH, FT_WATCHFN, FT_SAVE, FT_AUTO, FT_SAVEFN,
    FT_PRIVATE, FT_SHARED, FT_BROWSE, FT_DIR, FT_LIST, FT_OPEN, FT_CLOSE, FT_HELP };
enum { IT_SECT = 10, IT_SHELP = 20, IT_STATS = 30, IT_REV, IT_STEP = 40, IT_LO = 60, IT_HI, IT_GAMMA, IT_FULL, IT_SIZE = 70, IT_MAG = 80,
    IT_GTXT = 90, IT_ROW, IT_COL, IT_ROITXT, IT_MARK, IT_NEW, IT_REFMAG, IT_PHTXT, IT_CLOSE, IT_HELP, IT_DA = 110 };
enum { WC_V = 10, WC_USE = 20, WC_KW = 30, WC_BURNT = 40, WC_SNR, WC_BSEP, WC_WSEP, WC_GO, WC_MARK, WC_CLOSE, WC_HELP };
enum { IR_REF = 10, IR_REG, IR_CLOSE, IR_HELP, IR_TXT = 20 };

const struct { const char *label; void (*f) (SIContrast &); const char *tip; } steps[] = {
    {"Nominal", sic_mcontrast, "Set nominal contrast"},
    {"Sharper", sic_sharper, "Increase contrast"},
    {"Brighter", sic_brighter, "Increase brightness"},
    {"Narrow", sic_narrow, "Set contrast range to -StDev/3 .. +StDev/3"},
    {"Duller", sic_duller, "Decrease contrast"},
    {"Darker", sic_darker, "Decrease brightness"},
    {"Full", sic_full, "Set contrast range to show all pixels"},
    {"Wide", sic_wide, "Set contrast range to -StDev .. +2*StDev"}};
const int gsizes[] = {16, 32, 64, 128}, gmags[] = {1, 2, 4, 8};

bool
confirming (void)
{
	return (pref_get (PREF_CONFIRM) == PREF_CONFIRMON);
}

} // namespace

/* ---- the image itself ---- */

/* the drawing on the map is finished: with it, all windows of the image */
void
SkyWin::image (const std::function<void ()> &f)
{
	busy (f);
	/* the Image button comes and goes */
	RECT r;
	GetClientRect (hwnd, &r);
	layout (r.right, r.bottom);
}

/* show the image and what is known of it: after every change of the picture */
void
SkyWin::fillImage ()
{
	const SkyImage &m = s->img;

	if (m.serial != imserial) {		/* another image (sf_newFITS) */
	    imserial = m.serial;
	    if (fits) {
		if (m.ok && isset (fits, FT_AUTO)) {	/* sf_setSaveName: preserve any existing directory */
		    std::string o = text (fits, FT_SAVEFN);
		    vw_settext (GetDlgItem (fits, FT_SAVEFN), o.substr (0, o.size() - im_base (o).size()) + m.name);
		}
		lines (GetDlgItem (fits, FT_HDR), m.header(), true);
	    }
	    wcsFill();
	} else if (fits)
	    lines (GetDlgItem (fits, FT_HDR), m.header());
	if (fits) {				/* sf_setObsDate */
	    std::string d = " ";
	    if (m.ok && m.hasobs) {
		int mm, yy;
		double dd;
		char b[64];
		mjd_cal (m.obsmjd, &mm, &dd, &yy);
		int day = (int)dd, sec = (int)floor ((dd - day)*86400. + .5);
		sec = std::min (sec, 86399);
		snprintf (b, sizeof(b), "%d-%d-%d %02d:%02d:%02d", yy, mm, day, sec/3600, sec/60 % 60, sec % 60);
		d = b;
	    }
	    vw_settext (GetDlgItem (fits, FT_DATE), d);
	    EnableWindow (GetDlgItem (fits, FT_SETTIME), m.ok && m.hasobs);
	}
	fillTools2();
	regFill();
}

/* sf_go_cb: Get, and the tool bar's DSS */
void
SkyWin::dssGet ()
{
	makeFits();
	if (dssw && IsWindowVisible (dssw)) {
	    host_msg (1, "DSS download is already in progress.");
	    return;
	}
	const DssServer server = isset (fits, FT_STSCI) ? DSS_STSCI : DSS_ESO;
	const DssSurvey survey = isset (fits, FT_DSS2R) ? DSS_SURVEY_2R : isset (fits, FT_DSS2B) ? DSS_SURVEY_2B : DSS_SURVEY_1;
	char buf[2048], msg[1024];
	double alt, az, ra, dec, fov = 60*raddeg(std::max (s->sv_vfov, s->sv_hfov));
	HCURSOR old = SetCursor (LoadCursor (NULL, IDC_WAIT));

	svv_fullwhere (&mainmodel().now, s->sv_altdec, s->sv_azra, s->aa_mode, &alt, &az, &ra, &dec);
	fov = std::max (std::min (fov, MAXDSSFOV), MINDSSFOV);

	/* format and send the request (dss_fits) */
	const char *host = dss_command (server, survey, ra, dec, fov, 1, buf, sizeof(buf));
	host_msg (0, "Command to %s:\n%s", host, buf);
	if (fetch.open (host, buf, msg) < 0) {
	    SetCursor (old);
	    host_msg (1, "https get: %s", msg);
	    return;
	}

	/* read back the header -- ends with a blank line */
	bool sawfits = false;
	while (fetch.line (buf, sizeof(buf)) > 1) {
	    host_msg (0, "Rcv: %s", buf);
	    if (dss_saw_fits (server, buf))
		sawfits = true;
	}

	/* if do not see a fits file, show what we do find */
	if (!sawfits) {
	    host_msg (0, " ");
	    host_msg (0, "------------------");
	    std::string t;
	    for (int n = 0; fetch.line (buf, sizeof(buf)) > 0; n++) {
		host_msg (0, "Rcv: %s", buf);
		if (n < 12)
		    t += buf;
	    }
	    host_msg (0, "------------------");
	    host_msg (0, "End of Message from server");
	    fetch.close();
	    SetCursor (old);
	    host_msg (1, "Message from server:\n%s", t.c_str());
	    return;
	}
	fetch.body (1);
	SetCursor (old);

	/* the pixels: a chunk at a time, and give user a way to abort (stopd_up, pm_up) */
	if (!dssw) {
	    dssw = vw_window (hwnd, "Digitized Sky Survey", WS_POPUP | WS_CAPTION | WS_CLIPCHILDREN, 300, 92,
		[this] (HWND, UINT m, WPARAM w, LPARAM, bool &done) -> LRESULT {
		    if (m == WM_TIMER && w == DSS_TIMER) {
			done = true;
			dssPoll();
		    } else if ((m == WM_COMMAND && HIWORD (w) == BN_CLICKED) || m == WM_CLOSE) {
			done = true;
			dssStop();
		    }
		    return (0);
		});
	    vw_control (dssw, L"STATIC", "", SS_CENTER | SS_NOPREFIX, 10, 14, 280, 36, 5, NULL);
	    vw_control (dssw, L"BUTTON", "Stop", PB, 110, 56, 80, 25, IDCANCEL, "Give the image up");
	}
	vw_settext (GetDlgItem (dssw, 5), std::string ("Reading the image from\n") + host);
	RECT a, b;
	GetWindowRect (hwnd, &a);
	GetWindowRect (dssw, &b);
	SetWindowPos (dssw, NULL, (a.left + a.right - b.right + b.left)/2, (a.top + a.bottom - b.bottom + b.top)/2, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
	ShowWindow (dssw, SW_SHOW);
	SetTimer (dssw, DSS_TIMER, DSS_POLL, NULL);
}

void
SkyWin::dssStop ()
{
	if (!dssw || !IsWindowVisible (dssw))
	    return;
	KillTimer (dssw, DSS_TIMER);
	fetch.close();
	ShowWindow (dssw, SW_HIDE);
}

/* fits_read_poll */
void
SkyWin::dssPoll ()
{
	char buf[1024];

	/* read what has come, a chunk at a time */
	for (int n = 0; !fetch.complete() && n < 64 && fetch.readable(); n++) {
	    int r = fetch.step (buf);
	    if (r < 0) {
		dssStop();
		host_msg (1, "%s", buf);
		return;
	    }
	    if (r == 0)
		break;
	}
	if (!fetch.complete()) {
	    if (fetch.header_done())
		vw_settext (GetDlgItem (dssw, 5), "Reading the image\n" + std::to_string (fetch.percent()) + "%");
	    return;
	}

	/* finished reading */
	FImage f;
	initFImage (&f);
	KillTimer (dssw, DSS_TIMER);
	ShowWindow (dssw, SW_HIDE);
	int r = fetch.finish (&f, buf);
	fetch.close();
	if (r < 0) {
	    host_msg (1, "%s", buf);
	    resetFImage (&f);
	    return;
	}
	std::string name = im_dssname (&f);
	image ([&] () { s->im_new (&f, name, 1); });
}

/* ---- Load and save (skyfits.cpp) ---- */

void
SkyWin::makeFits ()
{
	if (fits)
	    return;
	const int W = 400, M = 10, w = W - 2*M;
	const std::string priv = xehost().privateDir();
	int y = M;

	fits = dialog ("xephem Sky FITS", "SkyFITS", W, 600,
	    [this] (HWND, UINT m, WPARAM w, LPARAM, bool &done) -> LRESULT {
		if (m == WM_COMMAND) {
		    done = true;
		    fitsCmd (LOWORD (w), HIWORD (w));
		} else if (m == WM_TIMER && w == WATCH_TIMER) {
		    done = true;
		    fitsWatch();
		}
		return (0);
	    });
	vw_control (fits, L"BUTTON", "Get", PB, M, y, 50, 23, FT_GET, "Retrieve image of Sky View center over Internet");
	vw_control (fits, L"STATIC", "Digitized Sky Survey image:", LB, M + 58, y, w - 58, 23, 0, NULL);
	y += 28;
	vw_control (fits, L"STATIC", "From:", LB, M + 10, y, 60, 18, 0, NULL);
	vw_control (fits, L"BUTTON", "STScI", RB | WS_GROUP, M + 80, y, 70, 18, FT_STSCI, "Get image from Maryland USA");
	vw_control (fits, L"BUTTON", "ESO", RB, M + 160, y, 70, 18, FT_ESO, "Get image from Germany");
	y += 20;
	vw_control (fits, L"STATIC", "Survey:", LB, M + 10, y, 60, 18, 0, NULL);
	vw_control (fits, L"BUTTON", "DSS 1", RB | WS_GROUP, M + 80, y, 70, 18, FT_DSS1, "Original DSS");
	vw_control (fits, L"BUTTON", "DSS 2R", RB, M + 160, y, 76, 18, FT_DSS2R, "DSS 2, Red band (90% complete)");
	vw_control (fits, L"BUTTON", "DSS 2B", RB, M + 244, y, 76, 18, FT_DSS2B, "DSS 2, Blue band (50% complete)");
	const bool stsci = vr_flag ({"SkyFITS", "GRB", "STScI", "set"}), r2 = vr_flag ({"SkyFITS", "GRB", "DSS2R", "set"}),
	    b2 = vr_flag ({"SkyFITS", "GRB", "DSS2B", "set"});
	set (fits, FT_STSCI, stsci);
	set (fits, FT_ESO, !stsci);
	set (fits, FT_DSS2R, r2);
	set (fits, FT_DSS2B, b2 && !r2);
	set (fits, FT_DSS1, !r2 && !b2);
	static const struct { const char *n; int id; } grb[] = {{"STScI", FT_STSCI}, {"ESO", FT_ESO}, {"DSS1", FT_DSS1}, {"DSS2R", FT_DSS2R}, {"DSS2B", FT_DSS2B}};
	for (const auto &g : grb)
	    keep ({"SkyFITS", "GRB", g.n, "set"}, fits, g.id);
	y += 28;

	/* header, with possible date */
	vw_control (fits, L"STATIC", "FITS Header:", LB, M, y, 90, 23, 0, NULL);
	vw_control (fits, L"STATIC", "", SS_CENTER | SS_NOPREFIX | SS_CENTERIMAGE, M + 92, y, w - 92 - 80, 23, FT_DATE, "Best-guess of time of Observation");
	vw_control (fits, L"BUTTON", "Set time", PB | WS_GROUP, W - M - 74, y, 74, 23, FT_SETTIME, "Set main XEphem time to this Observation time");
	y += 26;
	HWND h = vw_control (fits, L"EDIT", "", TX | WS_HSCROLL, M, y, w, 150, FT_HDR, "Scrolled text area containing FITS File header");
	SendMessageW (h, WM_SETFONT, (WPARAM)fixed(), FALSE);
	SendMessageW (h, EM_SETLIMITTEXT, 0, 0);
	y += 160;

	/* auto listen */
	vw_control (fits, L"BUTTON", "File watch:", CB, M, y, 100, 21, FT_WATCH, "Whether to watch this file for name of FITS file to load");
	vw_control (fits, L"EDIT", (priv + "/" + vr_res ({"SkyFITS", "WatchFile", "value"}, "watch.txt")).c_str(), ED, M + 104, y, w - 104, 21,
	    FT_WATCHFN, "Name of file to watch for name of FITS file to load");
	y += 30;

	/* saving a file */
	vw_control (fits, L"STATIC", "Save as:", LB, M, y, 60, 23, 0, NULL);
	vw_control (fits, L"BUTTON", "Save now", PB, M + 64, y, 84, 23, FT_SAVE, "Save the current image to the file named below");
	vw_control (fits, L"BUTTON", "Auto name", CB, M + 160, y, 110, 23, FT_AUTO, "When on, automatically chooses a filename based on RA and Dec");
	set (fits, FT_AUTO, vr_flag ({"SkyFITS", "AutoName", "set"}));
	keep ({"SkyFITS", "AutoName", "set"}, fits, FT_AUTO);
	y += 26;
	vw_control (fits, L"EDIT", (priv + "/xxx.fts").c_str(), ED, M, y, w, 21, FT_SAVEFN, "Enter name of file to write, then press Enter");
	y += 32;

	/* the Open FSB */
	vw_control (fits, L"STATIC", "Open:", LB, M, y, 50, 23, 0, NULL);
	vw_control (fits, L"STATIC", "Look in:", LB, M + 60, y, 54, 23, 0, NULL);
	vw_control (fits, L"BUTTON", "Private", PB, M + 116, y, 66, 23, FT_PRIVATE, ("Set directory to " + priv).c_str());
	vw_control (fits, L"BUTTON", "Shared", PB, M + 188, y, 66, 23, FT_SHARED, (std::string ("Set directory to ") + getShareDir() + "/fits").c_str());
	vw_control (fits, L"BUTTON", "Browse...", PB, M + 260, y, 80, 23, FT_BROWSE, "Choose any file");
	y += 26;
	vw_control (fits, L"EDIT", "", ED, M, y, w, 21, FT_DIR, "Current directory and pattern; press Enter to rescan");
	y += 24;
	vw_control (fits, L"LISTBOX", "", WS_BORDER | WS_VSCROLL | WS_TABSTOP | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT, M, y, w, 120, FT_LIST,
	    "Double-click a file to open it");
	y += 128;
	vw_control (fits, L"BUTTON", "Open", PB, W/2 - 140, y, 80, 24, FT_OPEN, "Open the selected file");
	vw_control (fits, L"BUTTON", "Close", PB, W/2 - 40, y, 80, 24, FT_CLOSE, "Close this window");
	vw_control (fits, L"BUTTON", "Help", PB, W/2 + 60, y, 80, 24, FT_HELP, "More info about this window");
	vw_help (fits, FT_HELP, "Sky_FITS");
	vw_fit (fits, W, y + 24 + M);
	fitsDir (priv + "/" + vr_res ({"FITSpattern"}, "*.f*t*"));
	imserial = -1;
	fillImage();
}

/* list what fits "directory/pattern" */
void
SkyWin::fitsDir (const std::string &dp)
{
	HWND l = GetDlgItem (fits, FT_LIST);
	std::string pat = im_base (dp), dir = dp.substr (0, dp.size() - pat.size());
	std::vector<std::string> d, f;

	while (dir.size() > 1 && (dir.back() == '/' || dir.back() == '\\') && !(dir.size() == 3 && dir[1] == ':'))
	    dir.pop_back();
	if (dir.empty())
	    dir = ".";
	if (pat.empty())
	    pat = "*";
	if (DIR *p = opendir (dir.c_str())) {
	    while (struct dirent *e = readdir (p)) {
		std::string n = e->d_name;
		struct stat st;
		if (n == "." || stat ((dir + "/" + n).c_str(), &st) < 0)
		    continue;
		if (st.st_mode & S_IFDIR)
		    d.push_back ("[" + n + "]");
		else if (match (pat.c_str(), n.c_str()))
		    f.push_back (n);
	    }
	    closedir (p);
	}
	std::sort (d.begin(), d.end());
	std::sort (f.begin(), f.end());
	SendMessageW (l, WM_SETREDRAW, FALSE, 0);
	SendMessageW (l, LB_RESETCONTENT, 0, 0);
	for (const auto *v : {&f, &d})
	    for (const std::string &n : *v)
		SendMessageW (l, LB_ADDSTRING, 0, (LPARAM)vw_latin (n).c_str());
	SendMessageW (l, WM_SETREDRAW, TRUE, 0);
	InvalidateRect (l, NULL, TRUE);
	fitsdir = dir;
	fitspat = pat;
	vw_settext (GetDlgItem (fits, FT_DIR), dir + "/" + pat);
}

void
SkyWin::fitsCmd (int id, int code)
{
	auto pick = [this] () {			/* the list's */
	    HWND l = GetDlgItem (fits, FT_LIST);
	    LRESULT i = SendMessageW (l, LB_GETCURSEL, 0, 0);
	    wchar_t b[1024];
	    std::string n;
	    if (i == LB_ERR || SendMessageW (l, LB_GETTEXTLEN, (WPARAM)i, 0) >= 1024)
		return;
	    SendMessageW (l, LB_GETTEXT, (WPARAM)i, (LPARAM)b);
	    for (const wchar_t *p = b; *p; p++)
		n += *p < 256 ? (char)*p : '?';
	    if (n.size() > 2 && n[0] == '[' && n.back() == ']') {
		n = n.substr (1, n.size() - 2);
		std::string d = fitsdir;
		if (n == ".." && im_base (d) != ".." && im_base (d) != "." && !im_base (d).empty()) {
		    size_t k = d.find_last_of ("/\\");
		    d = k == std::string::npos ? "." : d.substr (0, k);
		    fitsDir (d + "/" + fitspat);
		} else
		    fitsDir (d + "/" + n + "/" + fitspat);
		return;
	    }
	    std::string fn = fitsdir + "/" + n;
	    image ([&] () { (void) s->im_read (fn); });
	};

	if (id == FT_LIST) {
	    if (code == LBN_DBLCLK)
		pick();
	    return;
	}
	if (code != BN_CLICKED)
	    return;
	switch (id) {
	case FT_GET: dssGet(); break;
	case FT_STSCI: case FT_ESO:
	    set (fits, FT_STSCI, id == FT_STSCI);
	    set (fits, FT_ESO, id == FT_ESO);
	    break;
	case FT_DSS1: case FT_DSS2R: case FT_DSS2B:
	    for (int i = FT_DSS1; i <= FT_DSS2B; i++)
		set (fits, i, i == id);
	    break;
	case FT_SETTIME:			/* sf_setdate_cb */
	    if (s->img.ok && s->img.hasobs)
		mainmodel().newcaldate (s->img.obsmjd);
	    break;
	case FT_WATCH:				/* fw_on */
	    if (isset (fits, FT_WATCH))
		SetTimer (fits, WATCH_TIMER, WATCH_POLL, NULL);
	    else
		KillTimer (fits, WATCH_TIMER);
	    break;
	case FT_SAVE: fitsSave(); break;
	case FT_PRIVATE: fitsDir (std::string (xehost().privateDir()) + "/" + fitspat); break;
	case FT_SHARED: fitsDir (std::string (getShareDir()) + "/fits/" + fitspat); break;
	case FT_BROWSE:
	    {
		wchar_t b[1024] = L"", dir[1024];
		OPENFILENAMEW o;
		ZeroMemory (&o, sizeof(o));
		o.lStructSize = sizeof(o);
		o.hwndOwner = fits;
		o.lpstrFilter = L"FITS files\0*.fits;*.fit;*.fts;*.fth\0All files\0*.*\0";
		o.lpstrFile = b;
		o.nMaxFile = 1024;
		if (GetFullPathNameW (vw_latin (fitsdir).c_str(), 1024, dir, NULL))
		    o.lpstrInitialDir = dir;
		o.Flags = OFN_FILEMUSTEXIST | OFN_HIDEREADONLY | OFN_NOCHANGEDIR;
		if (GetOpenFileNameW (&o)) {
		    char a[2048];			/* as fopen() takes it */
		    if (WideCharToMultiByte (CP_ACP, 0, b, -1, a, sizeof(a), NULL, NULL) > 0)
			image ([&] () { (void) s->im_read (a); });
		}
	    }
	    break;
	case IDOK:				/* Enter */
	    if (GetFocus() == GetDlgItem (fits, FT_SAVEFN))
		fitsSave();
	    else if (GetFocus() == GetDlgItem (fits, FT_DIR))
		fitsDir (text (fits, FT_DIR));
	    else if (GetFocus() == GetDlgItem (fits, FT_LIST))
		pick();
	    break;
	case FT_OPEN: pick(); break;
	case FT_CLOSE: case IDCANCEL: ShowWindow (fits, SW_HIDE); break;
	}
}

/* sf_save_cb */
void
SkyWin::fitsSave ()
{
	std::string fn = text (fits, FT_SAVEFN);

	if (!s->img.ok) {
	    host_msg (1, "No current FITS file to save");
	    return;
	}
	if (fn.empty()) {
	    host_msg (1, "Please specify a filename");
	    return;
	}
	if (existsh (&fn[0]) == 0 && !ask (im_base (fn) + " exists:\nOk to overwrite?"))
	    return;
	if (s->im_write (fn)) {
	    fillImage();			/* the header says the contrast now */
	    host_msg (confirming(), "%s:\nwritten successfully", fn.c_str());
	}
}

/* fw_to: whether the watch file names a FITS file to load.  when it does, load that and delete the watch
 * file as a simple form of ACK. */
void
SkyWin::fitsWatch ()
{
	std::string wfn = expand_home (text (fits, FT_WATCHFN).c_str());
	char b[512];
	int fd = ::open (wfn.c_str(), O_RDONLY);

	if (fd < 0)
	    return;
	int nr = (int)read (fd, b, sizeof(b) - 1);
	::close (fd);
	if (nr <= 0)
	    return;
	b[nr] = '\0';
	b[strcspn (b, "\r\n")] = '\0';
	std::string ffn = expand_home (b);
	remove (wfn.c_str());		/* first: a message about the image holds this up */
	open();
	image ([&] () { (void) s->im_read (ffn); });
}

/* ---- Analysis tools (skyip.cpp) ---- */

/* si_createdialog: the sections' controls; layTools2() places them */
void
SkyWin::makeImTools ()
{
	if (imtools)
	    return;
	static const struct { const char *label, *tip, *res; } sect[NSECT] = {
	    {"Brightness and Contrast", "Whether to show the Contrast section", "ContrastSection"},
	    {"Cross section Slice", "Whether to show the Cross-section Slice section", "SliceSection"},
	    {"Magnifying Glass", "Whether to show the glass statistics section", "GlassSection"},
	    {"Region of Interest", "Whether to draw region of interest", "ROISection"},
	    {"2D Gaussian Measurements", "Whether to show the Gaussian Photometry/Astrometry section", "GaussianSection"}};
	static const char *const shelp[NSECT] = {"SkyIP_Contrast", "SkyIP_Slice", "SkyIP_Glass", "SkyIP_ROI", "SkyIP_2D_Gaussian"};
	const DWORD ro = ES_MULTILINE | ES_READONLY | WS_BORDER;
	auto put = [this] (int sec, int x, int y, int w, HWND c, int h) {
	    imctl.push_back (ImCtl {c, sec, x, y, w, h});
	    return (c);
	};
	auto ctl = [&] (int sec, const wchar_t *cls, const char *t, DWORD st, int x, int y, int w, int h, int id, const char *tp) {
	    return (put (sec, x, y, w, vw_control (imtools, cls, t, st, 0, 0, w, h, id, tp), h));
	};
	const SIZE c = cell (fixed());
	const int M = 10, iw = std::max (42*(int)c.cx + 10, 300), W = iw + 2*M, fw = iw - 12;
	auto txt = [&] (int sec, int y, int nl, int id, const char *tp) {	/* nl lines in the fixed font */
	    HWND t = ctl (sec, L"EDIT", "", ro, sec < 0 ? 0 : 12, y, sec < 0 ? iw : fw, nl*(int)c.cy + 8, id, tp);
	    SendMessageW (t, WM_SETFONT, (WPARAM)fixed(), FALSE);
	    return (nl*(int)c.cy + 8);
	};

	imtools = dialog ("xephem Sky Image Tools", "SkyIP", W, 300,
	    [this] (HWND, UINT m, WPARAM w, LPARAM, bool &done) -> LRESULT {
		if (m == WM_COMMAND && (HIWORD (w) == BN_CLICKED)) {
		    done = true;
		    imCmd (LOWORD (w));
		}
		return (0);
	    });
	for (int i = 0; i < NSECT; i++)
	    vr_bflag ({"SkyIP", "SIMRC", "SF", sect[i].res, "set"}, sec[i]);

	/* overall stats */
	txt (-1, 0, 4, IT_STATS, "Overall image statistics");
	for (int i = 0; i < NSECT; i++) {
	    vw_control (imtools, L"BUTTON", sect[i].label, CB, 0, 0, iw - 60, 21, IT_SECT + i, sect[i].tip);
	    vw_control (imtools, L"BUTTON", "Help", PB, 0, 0, 50, 21, IT_SHELP + i, "Get detailed help on this section");
	    vw_help (imtools, IT_SHELP + i, shelp[i]);
	}

	/* contrast: the buttons three across, with Reverse first */
	const int bw = (fw - 8)/3;
	ctl (S_CONTRAST, L"BUTTON", "Reverse", CB, 12, 0, bw, 23, IT_REV, "Whether image is displayed black-on-white");
	set (imtools, IT_REV, s->img.C.want_inv != 0);
	static const int at[8][2] = {{0, 1}, {1, 0}, {2, 0}, {0, 2}, {1, 1}, {2, 1}, {2, 2}, {1, 2}};	/* column, row */
	for (int i = 0; i < 8; i++)
	    ctl (S_CONTRAST, L"BUTTON", steps[i].label, PB, 12 + at[i][0]*(bw + 4), at[i][1]*25, bw, 23, IT_STEP + i, steps[i].tip);
	int y = 80;
	ctl (S_CONTRAST, L"STATIC", "Low", LB, 12, y, 34, 21, 0, NULL);
	ctl (S_CONTRAST, L"EDIT", "", ED, 48, y, 64, 21, IT_LO, "Lowest pixel value of the range; press Enter to use it");
	ctl (S_CONTRAST, L"STATIC", "...", SS_CENTER | SS_NOPREFIX | SS_CENTERIMAGE, 116, y, fw - 208, 21, 0, NULL);
	ctl (S_CONTRAST, L"EDIT", "", ED, 12 + fw - 98, y, 64, 21, IT_HI, "Highest pixel value of the range; press Enter to use it");
	ctl (S_CONTRAST, L"STATIC", "Hi", LB, 12 + fw - 28, y, 28, 21, 0, NULL);
	y += 26;
	{
	    win32::ScaleArgs a;		/* 0.01 a step; its value is in the label at its left */
	    a.vertical = false;
	    a.minimum = (int)(1./GAM_MAX*100);
	    a.maximum = (int)(GAM_MAX*100);
	    a.value = s->img.C.gamma;
	    a.multiple = 20;
	    a.tip = L"Select new Gamma factor: brightness = pixel^Gamma";
	    a.valueChanged = [this] (int v) { imGamma (v, true); };
	    a.drag = [this] (int v) { imGamma (v, false); };
	    HWND g = win32::createScale (imtools, IT_GAMMA, a);
	    ctl (S_CONTRAST, L"STATIC", "", LB, 12, y, 76, 18, IT_GAMMA + 100, NULL);
	    put (S_CONTRAST, 90, y, fw - 78, g, 18);
	}
	y += 23;
	win32::DrawingAreaCallbacks cb;
	auto area_ = [&] (int k, int secn, int yy, XCanvas *cv, int hei, const char *tp) {
	    HWND a = win32::createDrawingArea (imtools, IT_DA + k, cv, cb);
	    vw_tooltip (a, tp);
	    imda[k] = put (secn, 12, yy, fw, a, hei);
	};
	cb.resize = [this] (int, int) { s->img.drawHistogram (histcv); };
	cb.input = [this] (const win32::DrawingInput &e) { imHist (e); };
	area_ (0, S_CONTRAST, y, &histcv, vr_int ({"SkyIP", "Histogram", "height"}, 50),
	    "Histogram and colormap.. slide points to change limits");
	cb.input = nullptr;

	/* slice */
	cb.resize = nullptr;
	ctl (S_SLICE, L"BUTTON", "Full pixel range", CB, 12, 0, 160, 20, IT_FULL, "Whether scale is Full or from Bright/Contrast");
	set (imtools, IT_FULL, s->img.slmax != 0);
	area_ (1, S_SLICE, 23, &s->img.slicecv, vr_int ({"SkyIP", "SlicePlot", "height"}, 120), "Cross-sectional slice");

	/* glass */
	for (int k = 0; k < 2; k++) {
	    ctl (S_GLASS, L"STATIC", k ? "Mag:" : "Size:", LB, 12, k*20, 40, 18, 0, NULL);
	    for (int i = 0; i < 4; i++) {
		std::string l = std::to_string ((k ? gmags : gsizes)[i]) + (k ? "x" : "");
		ctl (S_GLASS, L"BUTTON", l.c_str(), RB | (i ? 0 : WS_GROUP), 54 + i*58, k*20, 56, 18, (k ? IT_MAG : IT_SIZE) + i,
		    k ? "Glass' magnification factor" : "Glass' final size on screen");
	    }
	}
	y = 43;
	y += txt (S_GLASS, y, 5, IT_GTXT, "Glass' statistics") + 3;
	ctl (S_GLASS, L"STATIC", "Plot center:", LB | WS_GROUP, 12, y, 80, 20, 0, NULL);
	ctl (S_GLASS, L"BUTTON", "Row", CB, 96, y, 60, 20, IT_ROW, "Plot cross-sectional of central row under glass");
	ctl (S_GLASS, L"BUTTON", "Column", CB, 162, y, 80, 20, IT_COL, "Plot cross-sectional of central column under glass");
	set (imtools, IT_ROW, s->img.glrow != 0);
	set (imtools, IT_COL, s->img.glcol != 0);
	y += 23;
	int ph = vr_int ({"SkyIP", "Glass", "RowPlot", "height"}, 120);
	area_ (2, S_GLASS, y, &s->img.glrowcv, ph, "Plot of central row under glass");
	area_ (3, S_GLASS, y + ph + 4, &s->img.glcolcv, vr_int ({"SkyIP", "Glass", "ColPlot", "height"}, 120), "Plot of central column under glass");

	/* region of interest */
	txt (S_ROI, 0, 5, IT_ROITXT, "ROI statistics");

	/* gaussian */
	ctl (S_GAUSS, L"STATIC", "Reference Mag:", LB, 12, 0, 96, 23, 0, NULL);
	ctl (S_GAUSS, L"EDIT", s->img.refmag.c_str(), ED, 110, 1, 60, 21, IT_REFMAG, "Magnitude to use as reference to other stars");
	ctl (S_GAUSS, L"BUTTON", "New", PB, 176, 0, 46, 23, IT_NEW, "Assign the last star as the new reference star");
	ctl (S_GAUSS, L"BUTTON", "Mark", PB, 226, 0, 46, 23, IT_MARK, "Mark the current reference star on the image");
	txt (S_GAUSS, 27, 5, IT_PHTXT, "Gaussian solution details");

	vw_control (imtools, L"BUTTON", "Close", PB, 0, 0, 80, 24, IT_CLOSE, "Close this window");
	vw_control (imtools, L"BUTTON", "Help", PB, 0, 0, 80, 24, IT_HELP, "More info about this window");
	vw_help (imtools, IT_HELP, "SkyIP");
	layImTools();
	fillTools2();
}

/* place what is on: the window is as high as that takes */
void
SkyWin::layImTools ()
{
	const int M = 10;
	RECT r;
	int y = M;

	if (!imtools)
	    return;
	GetClientRect (imtools, &r);
	auto body = [&] (int k, bool on) {		/* k: a section, -1 the top */
	    int h = 0;
	    for (const ImCtl &c : imctl) {
		if (c.sec != k)
		    continue;
		bool v = on && !(c.w == imda[2] && !s->img.glrow) && !(c.w == imda[3] && !s->img.glcol);
		int cy = c.w == imda[3] && !s->img.glrow ? c.y - plotrowh() : c.y;	/* it moves up */
		if (v) {
		    MoveWindow (c.w, M + c.x, y + cy, c.cx, c.h, TRUE);
		    h = std::max (h, cy + c.h);
		}
		ShowWindow (c.w, v ? SW_SHOWNA : SW_HIDE);
	    }
	    y += h ? h + 8 : 0;
	};
	body (-1, true);
	for (int i = 0; i < NSECT; i++) {
	    MoveWindow (GetDlgItem (imtools, IT_SECT + i), M, y, r.right - 2*M - 58, 21, TRUE);
	    MoveWindow (GetDlgItem (imtools, IT_SHELP + i), r.right - M - 50, y, 50, 21, TRUE);
	    set (imtools, IT_SECT + i, sec[i]);
	    y += 24;
	    body (i, sec[i]);
	}
	y += 4;
	MoveWindow (GetDlgItem (imtools, IT_CLOSE), r.right/2 - 90, y, 80, 24, TRUE);
	MoveWindow (GetDlgItem (imtools, IT_HELP), r.right/2 + 10, y, 80, 24, TRUE);
	vw_fit (imtools, r.right, y + 24 + M);
	InvalidateRect (imtools, NULL, TRUE);
}

/* the height of the glass' row plot, with the gap below it */
int
SkyWin::plotrowh () const
{
	for (const ImCtl &c : imctl)
	    if (c.w == imda[2])
		return (c.h + 4);
	return (0);
}

/* the section's toggle, and the tool bar's with it (si_managetb_cb) */
void
SkyWin::imSection (int i, bool on)
{
	sec[i] = on;
	(i == S_CONTRAST ? tcontrast : i == S_SLICE ? tslice : i == S_GLASS ? tglass : i == S_ROI ? roi : tgauss) = on;
	layImTools();
	fillTools();
}

/* a tool bar's toggle for one of them: si_updateContrast, si_updateSlice, si_updateGauss: open the window when
 * there is an image; si_updateGlass, si_updateROI: always close, open only if the window is up already */
void
SkyWin::imToolbar (int i, bool on)
{
	const bool wup = imtools && IsWindowVisible (imtools);

	(i == S_CONTRAST ? tcontrast : i == S_SLICE ? tslice : i == S_GLASS ? tglass : i == S_ROI ? roi : tgauss) = on;
	if (i == S_GLASS || i == S_ROI) {
	    if (imtools && (!on || (wup && (i == S_GLASS || s->img.ok))))
		imSection (i, on);
	    return;
	}
	makeImTools();
	imSection (i, on);
	if (s->img.ok && on && !wup)
	    up (imtools);
}

/* what the tools window shows of the image */
void
SkyWin::fillTools2 ()
{
	if (!imtools)
	    return;
	const SkyImage &m = s->img;
	auto num = [this] (int id, int v) {
	    if (GetFocus() != GetDlgItem (imtools, id))	/* else it is being typed */
		vw_settext (GetDlgItem (imtools, id), std::to_string (v));
	};
	char b[32];

	lines (GetDlgItem (imtools, IT_STATS), m.stats (40));
	num (IT_LO, m.C.lopix);
	num (IT_HI, m.C.hipix);
	set (imtools, IT_REV, m.C.want_inv != 0);
	win32::scaleSetValue (GetDlgItem (imtools, IT_GAMMA), m.C.gamma);
	snprintf (b, sizeof(b), "Gamma %.2f", m.C.gamma/100.);
	vw_settext (GetDlgItem (imtools, IT_GAMMA + 100), b);
	for (int i = 0; i < 4; i++) {
	    set (imtools, IT_SIZE + i, gsizes[i] == m.glasssz);
	    set (imtools, IT_MAG + i, gmags[i] == m.glassmag);
	}
	if (GetFocus() != GetDlgItem (imtools, IT_REFMAG))
	    vw_settext (GetDlgItem (imtools, IT_REFMAG), m.refmag);
	m.drawHistogram (histcv);
	win32::drawingAreaShow (imda[0]);
	fillMeasures (true);
}

/* what the glass, the slice, the box and the star tell */
void
SkyWin::fillMeasures (bool always)
{
	if (!imtools || (!always && imntxt == s->img.ntxt))
	    return;
	imntxt = s->img.ntxt;
	lines (GetDlgItem (imtools, IT_GTXT), s->img.glasstxt);
	lines (GetDlgItem (imtools, IT_ROITXT), s->img.roitxt);
	lines (GetDlgItem (imtools, IT_PHTXT), s->img.phtxt);
	for (int k = 1; k < 4; k++)
	    win32::drawingAreaShow (imda[k]);
}

/* the contrast has changed: rebuild the colours, show the image again */
void
SkyWin::imShow ()
{
	s->img.recolor();
	if (s->img.ok)
	    busy ([this] () { s->im_show(); });
	else
	    fillTools2();
}

/* si_gamma_cb */
void
SkyWin::imGamma (int v, bool done)
{
	if (!done && !s->want_livedrag) {
	    char b[32];
	    snprintf (b, sizeof(b), "Gamma %.2f", v/100.);
	    vw_settext (GetDlgItem (imtools, IT_GAMMA + 100), b);
	    return;
	}
	s->img.C.gamma = v;
	imShow();
}

/* si_motion_eh: button 1 in the histogram moves the nearer end */
void
SkyWin::imHist (const win32::DrawingInput &e)
{
	typedef win32::DrawingInput I;
	SIContrast &C = s->img.C;
	const bool b1p = e.type == I::ButtonPress && e.button == 1, m1 = e.type == I::Motion && (e.state & 0x100);

	if (!s->img.ok || (!b1p && !m1))
	    return;
	int wid = histcv.width(), x = std::max (std::min (e.x, wid - 1), 0), p = s->img.histPixel (x, wid);
	if (b1p)
	    movinglo = p < (C.lopix + C.hipix)/2;	/* choose which end to track */
	/* track the current end -- but never cross over */
	if (movinglo && p < C.hipix)
	    C.lopix = p;
	else if (!movinglo && p > C.lopix)
	    C.hipix = p;
	imShow();
}

void
SkyWin::imCmd (int id)
{
	SkyImage &m = s->img;
	auto need = [&] () {
	    if (!m.ok)
		host_msg (1, "First open an image");
	    return (m.ok);
	};

	if (id >= IT_SECT && id < IT_SECT + NSECT) {
	    imSection (id - IT_SECT, isset (imtools, id));
	    return;
	}
	if (id >= IT_STEP && id < IT_STEP + 8) {	/* si_contrast_cb */
	    if (m.ok) {
		m.contrast (steps[id - IT_STEP].f);
		imShow();
	    }
	    return;
	}
	if (id >= IT_SIZE && id < IT_SIZE + 4)
	    m.glasssz = gsizes[id - IT_SIZE];
	else if (id >= IT_MAG && id < IT_MAG + 4)
	    m.glassmag = gmags[id - IT_MAG];
	switch (id) {
	case IT_REV:				/* si_inv_cb */
	    m.C.want_inv = isset (imtools, IT_REV);
	    imShow();
	    return;
	case IT_FULL:
	    m.slmax = isset (imtools, IT_FULL);
	    if (m.ok && tslice)
		s->im_drawSlice();
	    fillMeasures (true);
	    return;
	case IT_ROW: m.glrow = isset (imtools, id); layImTools(); return;
	case IT_COL: m.glcol = isset (imtools, id); layImTools(); return;
	case IT_MARK:				/* si_markrefstar_cb */
	    if (!need())
		return;
	    if (!m.refstarok)
		host_msg (1, "Reference star not defined");
	    else {
		s->im_dot (m.refstar.x, m.refstar.y, 5, 0);
		win32::drawingAreaShow (area);
	    }
	    return;
	case IT_NEW: imNewRef(); return;	/* si_newrefstar_cb */
	case IDOK:				/* Enter */
	    if (GetFocus() == GetDlgItem (imtools, IT_LO) || GetFocus() == GetDlgItem (imtools, IT_HI)) {	/* si_lohi_cb */
		int lo = atoi (text (imtools, IT_LO).c_str()), hi = atoi (text (imtools, IT_HI).c_str());
		if (lo < 0 || lo > MAXCAMPIX || hi < 0 || hi > MAXCAMPIX || hi < lo)
		    host_msg (1, "Range must satisfy:\n0 <= Low <= Hi <= 65535");
		else {
		    m.C.lopix = lo;
		    m.C.hipix = hi;
		    imShow();
		}
	    } else if (GetFocus() == GetDlgItem (imtools, IT_REFMAG)) {	/* si_newref_cb */
		m.refmag = text (imtools, IT_REFMAG);
		if (!need())
		    return;
		if (m.newstarok) {
		    s->im_photom (m.newstar.x, m.newstar.y);	/* reshow stats */
		    fillMeasures (true);
		    win32::drawingAreaShow (area);
		} else
		    host_msg (1, "No star is defined as a photometric reference.\nPlease click on a star to set one.");
	    }
	    return;
	case IT_CLOSE: case IDCANCEL: ShowWindow (imtools, SW_HIDE); return;
	}
	fillTools2();
}

/* make newstar the new reference */
void
SkyWin::imNewRef ()
{
	SkyImage &m = s->img;

	if (!m.ok)
	    host_msg (1, "First open an image");
	else if (m.newstarok) {
	    m.refstar = m.newstar;
	    m.refstarok = true;
	    s->im_photom (m.refstar.x, m.refstar.y);		/* show stats */
	    s->all();						/* erase */
	    s->im_dot (m.refstar.x, m.refstar.y, 5, 0);	/* mark */
	    show();
	} else
	    host_msg (1, "No star is defined as a photometric reference.\nPlease click on a star to set one.");
}

/* ---- WCS solver (skyip.cpp) ---- */

void
SkyWin::makeWCS ()
{
	if (wcs)
	    return;
	const int M = 10, LW = 92, VW = 110, PW = 76, KW = 90, W = 2*M + LW + VW + PW + KW + 18;
	SkyImage &m = s->img;
	int y = M;

	wcs = dialog ("xephem WCS solver", "WCS", W, 300,
	    [this] (HWND, UINT m, WPARAM w, LPARAM, bool &done) -> LRESULT {
		if (m == WM_COMMAND && HIWORD (w) == BN_CLICKED) {
		    done = true;
		    wcsCmd (LOWORD (w));
		}
		return (0);
	    });
	for (int i = 0; i < SkyImage::WCS_N; i++) {
	    int x = M;
	    vw_control (wcs, L"STATIC", m.seed[i].label, LB, x, y, LW, 21, 0, NULL);
	    vw_control (wcs, L"EDIT", "", ED, x += LW + 6, y, VW, 21, WC_V + i, m.seed[i].vtip);
	    vw_control (wcs, L"BUTTON", "Use field:", PB, x += VW + 6, y - 1, PW, 23, WC_USE + i, "Click to search FITS header for field named at right");
	    vw_control (wcs, L"EDIT", "", ED, x += PW + 6, y, KW, 21, WC_KW + i, m.seed[i].kwtip);
	    y += 27;
	}
	const struct { const char *label; const std::string *v; const char *tip; } f[4] = {
	    {"Burned out:", &m.burnt, "Maximum pixel value to trust"},
	    {"S/N ratio:", &m.snr, "Minimum standard deviation above mean for stars"},
	    {"Max pix acc:", &m.bsep, "Best accuracy this image can possibly produce, pixels"},
	    {"Min pix acc:", &m.wsep, "Worst accuracy we will accept, pixels"}};
	for (int i = 0; i < 4; i++) {
	    int x = M + (i % 2)*(LW + VW + 12);
	    int lw = i % 2 ? PW : LW, vw = i % 2 ? KW : VW;
	    vw_control (wcs, L"STATIC", f[i].label, LB, x, y, lw, 21, 0, NULL);
	    vw_control (wcs, L"EDIT", f[i].v->c_str(), ED, x + lw + 6, y, vw, 21, WC_BURNT + i, f[i].tip);
	    y += i % 2 ? 27 : 0;
	}
	y += 8;
	const struct { const char *label; int id; const char *tip; } b[4] = {
	    {"Go", WC_GO, "Begin solving for WCS headers"},
	    {"Mark stars", WC_MARK, "Mark the image stars that will be used in the solution"},
	    {"Close", WC_CLOSE, "Close this window"},
	    {"Help", WC_HELP, "More info about this window"}};
	for (int i = 0; i < 4; i++)
	    vw_control (wcs, L"BUTTON", b[i].label, PB, M + i*(W - 2*M)/4 + 4, y, (W - 2*M)/4 - 8, 24, b[i].id, b[i].tip);
	vw_help (wcs, WC_HELP, "SkyIP_WCS");
	vw_fit (wcs, W, y + 24 + M);
	wcsFill();
}

/* the fields as they are in the image's: from the header, or the solution */
void
SkyWin::wcsFill ()
{
	if (!wcs)
	    return;
	for (int i = 0; i < SkyImage::WCS_N; i++) {
	    vw_settext (GetDlgItem (wcs, WC_V + i), s->img.seed[i].v);
	    vw_settext (GetDlgItem (wcs, WC_KW + i), s->img.seed[i].kw);
	}
}

/* and back */
void
SkyWin::wcsRead ()
{
	SkyImage &m = s->img;

	if (!wcs)
	    return;
	for (int i = 0; i < SkyImage::WCS_N; i++) {
	    m.seed[i].v = text (wcs, WC_V + i);
	    m.seed[i].kw = text (wcs, WC_KW + i);
	}
	m.burnt = text (wcs, WC_BURNT);
	m.snr = text (wcs, WC_SNR);
	m.bsep = text (wcs, WC_BSEP);
	m.wsep = text (wcs, WC_WSEP);
}

void
SkyWin::wcsCmd (int id)
{
	auto use = [this] (int i) {			/* si_wcsuse_cb */
	    std::string msg;
	    if (!s->img.ok)
		host_msg (1, "First open an image");
	    else if (s->img.setWCSField (i, msg) < 0)
		host_msg (1, "%s", msg.c_str());
	    wcsFill();
	};
	auto mark = [this] () {
	    s->im_markstars();
	    win32::drawingAreaShow (area);
	};

	wcsRead();
	if (id >= WC_USE && id < WC_USE + SkyImage::WCS_N) {
	    use (id - WC_USE);
	    return;
	}
	switch (id) {
	case WC_GO:
	    image ([this] () { s->im_wcsMatch(); });
	    wcsFill();
	    break;
	case WC_MARK: mark(); break;
	case IDOK:				/* Enter */
	    for (int i = 0; i < SkyImage::WCS_N; i++)
		if (GetFocus() == GetDlgItem (wcs, WC_KW + i)) {
		    use (i);
		    return;
		}
	    if (GetFocus() == GetDlgItem (wcs, WC_BURNT) || GetFocus() == GetDlgItem (wcs, WC_SNR))
		mark();
	    break;
	case WC_CLOSE: case IDCANCEL: ShowWindow (wcs, SW_HIDE); break;
	}
}

/* ---- Registration (imregmenu.cpp) ---- */

void
SkyWin::makeReg ()
{
	if (imreg)
	    return;
	const int M = 10, W = 380;
	int y = M;

	imreg = dialog ("Image registration", "ImReg", W, 200,
	    [this] (HWND, UINT m, WPARAM w, LPARAM, bool &done) -> LRESULT {
		if (m == WM_COMMAND && HIWORD (w) == BN_CLICKED) {
		    done = true;
		    switch (LOWORD (w)) {
		    case IR_REF: case IR_REG:	/* ref_cb, reg_cb */
			if (isset (imreg, LOWORD (w)))
			    (void) s->im_register (LOWORD (w) == IR_REG);
			else
			    s->img.step = SkyImage::S_NONE;
			show();
			break;
		    case IR_CLOSE: case IDCANCEL:
			s->img.step = SkyImage::S_NONE;
			ShowWindow (imreg, SW_HIDE);
			break;
		    }
		} else if (m == WM_SHOWWINDOW && !w)
		    s->img.step = SkyImage::S_NONE;
		return (0);
	    });
	for (int i = 0; i < 2; i++) {
	    vw_control (imreg, L"BUTTON", i ? "Image to be registered is loaded, now click same 2 stars" : "Reference image is loaded, now click 2 stars",
		CB, M, y, W - 2*M, 21, IR_REF + i, NULL);
	    y += 24;
	    for (int k = 0; k < 2; k++, y += 20)
		vw_control (imreg, L"STATIC", "", LB, M + 30, y, W - 2*M - 30, 18, IR_TXT + 2*i + k, NULL);
	    y += 6;
	}
	vw_control (imreg, L"BUTTON", "Close", PB, W/2 - 90, y, 80, 24, IR_CLOSE, "Close this window");
	vw_control (imreg, L"BUTTON", "Help", PB, W/2 + 10, y, 80, 24, IR_HELP, "Get more information about this window");
	vw_help (imreg, IR_HELP, "imreg");
	vw_fit (imreg, W, y + 24 + M);
	regFill();
}

void
SkyWin::regFill ()
{
	const SkyImage &m = s->img;

	if (!imreg)
	    return;
	set (imreg, IR_REF, m.step == SkyImage::S11 || m.step == SkyImage::S12);
	set (imreg, IR_REG, m.step == SkyImage::S21 || m.step == SkyImage::S22);
	for (int i = 0; i < 4; i++)
	    vw_settext (GetDlgItem (imreg, IR_TXT + i), m.regtxt[i]);
}
