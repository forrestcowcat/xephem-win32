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
/* pairswin_w.cpp: Close pairs and the coordinates converter (63, requested by Forrest Cowcat):
 * closemenu.cpp's and coordsmenu.cpp's widgets, on data/closepairs and tools_w.h's CoordConv.
 */
#include "w32.h"

#include <stdio.h>
#include <stdlib.h>

#include <algorithm>

#include "closepairs.h"
#include "dlg_w.h"
#include "host.h"
#include "mainmodel.h"
#include "skywin_w.h"
#include "toolwin_w.h"
#include "tools_w.h"
#include "xedata.h"

using namespace dlg;

namespace {

/* ---- Close pairs ---- */

enum { CP_RUN = 100, CP_SKY, CP_FILE, CP_CLOSE, CP_AUTOUP, CP_AUTOLS, CP_WANDER, CP_OWN, CP_HELP, CP_SEP, CP_MAG, CP_LIST };

class PairsWin : public ViewWin
{
    public:
	PairsWin () : ViewWin ("CloseObjs", NULL) {}
	void update (Now *, int) override { if (isUp() && autoup) search(); }
	void newdb (int) override {}
	void restyle (void) override;
    protected:
	void create (void) override;
	void command (int id) override;
	void layout (int w, int h) override;
	LRESULT message (UINT m, WPARAM w, LPARAM l, bool &done) override;
    private:
	int autoup = 0, autols = 0, wander = 0, own = 0;
	HWND seplbl = NULL, sep_w = NULL, maglbl = NULL, mag_w = NULL, count_w = NULL, list_w = NULL;
	std::vector<std::string> lines;
	std::string count = "0 Pairs", when = " -- ", listfn = "closelist.txt";
	void search (void);			/* do_search */
	bool skyPoint (void);
	void file (void);
	void write (const char *how);		/* make_flist */
};

void
PairsWin::create ()
{
	vr_bflag ({res, "AutoUp", "set"}, autoup);
	vr_bflag ({res, "AutoList", "set"}, autols);
	vr_bflag ({res, "OmitFixedPairs", "set"}, wander);
	vr_bflag ({res, "OmitOwnMoons", "set"}, own);
	std::vector<ViewMenu> m = {
	    {"&Control", {
		{"&Run", "Perform the search now", CP_RUN, NULL, 0, 0},
		{"&Sky point", "Center Sky View at the selected pair", CP_SKY, NULL, 0, 0},
		{"&List to file...", "Write list to a file", CP_FILE, NULL, 0, 0},
		{NULL, NULL, 0, NULL, 0, 0},
		{"&Close", "Close this and all supporting dialogs", CP_CLOSE, NULL, 0, 0}}},
	    {"&Options", {
		{"&Auto run", "Whether to automatically perform a new scan after each Main menu Update.", CP_AUTOUP, &autoup, 0, 0},
		{"Auto &list", "Whether to automatically append each new scan to the list file.", CP_AUTOLS, &autols, 0, 0},
		{"Omit &fixed pairs", "Whether pairs of Fixed objects are not shown.", CP_WANDER, &wander, 0, 0},
		{"Omit planet's own &moons", "Whether to skip pairs that are a planet and it's own moons.", CP_OWN, &own, 0, 0}}},
	    {"&Help", {
		{"&Intro...", NULL, CP_HELP, NULL, 0, 0},
		{"on &Control...", NULL, CP_HELP + 100, NULL, 0, 0},
		{"on &Options...", NULL, CP_HELP + 101, NULL, 0, 0},
		{"&Misc...", NULL, CP_HELP + 102, NULL, 0, 0}}},
	};
	makeWindow ("xephem Close Pairs", m, 500, 400);
	vw_help (hwnd, CP_HELP, "CloseObjects");
	vw_help (hwnd, CP_HELP + 100, "CloseObjects_control");
	vw_help (hwnd, CP_HELP + 101, "CloseObjects_options");
	vw_help (hwnd, CP_HELP + 102, "CloseObjects_misc");
	seplbl = vw_control (hwnd, L"STATIC", "Max Sep (degs): ", LB | SS_RIGHT, 0, 0, 0, 0, 0, NULL);
	sep_w = vw_control (hwnd, L"EDIT", vr_res ({res, "Sep", "value"}, "2.0").c_str(), ED, 0, 0, 0, 0, CP_SEP,
	    "Enter desired max separation to list");
	maglbl = vw_control (hwnd, L"STATIC", "Mag limit: ", LB | SS_RIGHT, 0, 0, 0, 0, 0, NULL);
	dlg::keep ({res, "Sep", "value"}, sep_w);
	mag_w = vw_control (hwnd, L"EDIT", vr_res ({res, "Mag", "value"}, "20.0").c_str(), ED, 0, 0, 0, 0, CP_MAG,
	    "Enter desired limiting magnitude");
	dlg::keep ({res, "Mag", "value"}, mag_w);
	count_w = vw_control (hwnd, L"STATIC", count.c_str(), SS_CENTER | SS_NOPREFIX, 0, 0, 0, 0, 0, NULL);
	list_w = vw_control (hwnd, L"LISTBOX", "", WS_BORDER | WS_VSCROLL | WS_HSCROLL | WS_TABSTOP | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT,
	    0, 0, 0, 0, CP_LIST, "The list of close pairs");
	SendMessageW (list_w, WM_SETFONT, (WPARAM)fixed(), FALSE);
	stamp (when);
	RECT c;
	GetClientRect (hwnd, &c);
	layout (c.right, c.bottom);
}

void
PairsWin::layout (int w, int h)
{
	ViewWin::layout (w, h);
	if (!list_w)
	    return;
	MoveWindow (seplbl, 4, 6, w/4 - 4, 22, TRUE);
	MoveWindow (sep_w, w/4 + 4, 6, w/4 - 12, 22, TRUE);
	MoveWindow (maglbl, w/2, 6, w/4, 22, TRUE);
	MoveWindow (mag_w, 3*w/4 + 4, 6, w/4 - 12, 22, TRUE);
	MoveWindow (count_w, 0, 34, w, 18, TRUE);
	MoveWindow (list_w, 0, 54, w, std::max (0, h - 20 - 54), TRUE);
}

void
PairsWin::restyle ()
{
	ViewWin::restyle();
	if (list_w)
	    SendMessageW (list_w, WM_SETFONT, (WPARAM)fixed(), TRUE);
}

void
progress (int percent)
{
	w32_progress (percent < 100 ? percent : -1);
}

void
PairsWin::search ()
{
	double sep = degrad(atod(text (sep_w).c_str())), mag = atod(text (mag_w).c_str());
	CPBand *bp = NULL;
	CPPair *pp = NULL;

	if (sep < CP_MINSEP) {
	    host_msg (1, "Please specify a max separation >= %g degrees.", raddeg(CP_MINSEP));
	    return;
	}

	HCURSOR old = SetCursor (LoadCursor (NULL, IDC_WAIT));
	int nb = cp_init_bands (sep, mag, &bp, progress);
	if (nb < 0) {
	    SetCursor (old);
	    return;
	}
	int np = cp_find_close (bp, nb, sep, wander, own, &pp, progress);
	cp_free_band (bp, nb);

	/* report what we found */
	if (np > 0) {
	    char buf[128];
	    lines.clear();
	    cp_lines (pp, np, lines, progress);
	    SendMessageW (list_w, WM_SETREDRAW, FALSE, 0);
	    SendMessageW (list_w, LB_RESETCONTENT, 0, 0);
	    size_t most = 0;
	    for (const std::string &s : lines) {
		SendMessageW (list_w, LB_ADDSTRING, 0, (LPARAM)vw_latin (s).c_str());
		most = std::max (most, s.size());
	    }
	    SendMessageW (list_w, LB_SETHORIZONTALEXTENT, (WPARAM)((int)(most + 2)*cell (fixed()).cx), 0);
	    SendMessageW (list_w, WM_SETREDRAW, TRUE, 0);
	    InvalidateRect (list_w, NULL, TRUE);
	    cp_count_msg (buf, (int)lines.size(), sep);
	    count = buf;
	    vw_settext (count_w, count);
	    when = vr_timestamp (&mainmodel().now);
	    stamp (when);
	} else if (!autols)
	    host_msg (1, "No such pairs found.");
	progress (100);
	free (pp);

	/* add to file if on */
	if (autols)
	    write ("a");
	SetCursor (old);
}

/* sky_point: to the first object of the line; false: no line */
bool
PairsWin::skyPoint ()
{
	LRESULT i = SendMessageW (list_w, LB_GETCURSEL, 0, 0);
	if (i < 0 || i >= (LRESULT)lines.size())
	    return (false);

	/* extract the name of the first object -- see cp_lines */
	std::string name = lines[(size_t)i].size() > 7 ? lines[(size_t)i].substr (7, MAXNM - 1) : "";
	name.erase (name.find_last_not_of (' ') + 1);

	/* scan the db for the object */
	DBScan dbs;
	Obj *op;
	for (db_scaninit (&dbs, ALLM, NULL, 0); (op = db_scan(&dbs)) != NULL; )
	    if (name == op->o_name)
		break;
	if (op)
	    static_cast<SkyWin *>(skywin())->pointAt (op);
	else
	    host_msg (1, "Can not find `%s' in memory!", name.c_str());
	return (true);
}

void
PairsWin::file ()
{
	std::string fn = askText (hwnd, "xephem Close list", "File name:", listfn);

	if (fn.empty())
	    return;
	listfn = fn;
	if (lines.empty())
	    host_msg (1, "No items in list -- no file action.");
	else if (const char *how = appendTo (hwnd, fn, existd (&fn[0], NULL) == 0))
	    write (how);
}

void
PairsWin::write (const char *how)
{
	FILE *fp = fopend (&listfn[0], NULL, how);

	if (!fp) {
	    autols = autoup = 0;
	    checks();
	    return;
	}
	if (!lines.empty()) {
	    fprintf (fp, "%s at %s\n", count.c_str(), when.c_str());
	    for (const std::string &s : lines)
		fprintf (fp, "%s\n", s.c_str());
	}
	fclose (fp);
}

LRESULT
PairsWin::message (UINT m, WPARAM w, LPARAM, bool &done)
{
	if (m == WM_COMMAND && LOWORD (w) == CP_LIST && HIWORD (w) == LBN_DBLCLK) {
	    (void) skyPoint();
	    done = true;
	}
	return (0);
}

void
PairsWin::command (int id)
{
	switch (id) {
	case CP_RUN:
	    search();
	    break;
	case CP_SKY:
	    if (!skyPoint())
		host_msg (1, "First select a line from the list.");
	    break;
	case CP_FILE:
	    file();
	    break;
	case CP_CLOSE:
	    close();
	    break;
	}
}

/* ---- the coordinates converter ---- */

enum { CC_FIELD = 100, CC_SKY = 200, CC_EYEP, CC_GET, CC_CANON };

class CoordsWin : public ViewWin
{
    public:
	CoordsWin () : ViewWin ("CoordsConv", NULL) {}
	void update (Now *np, int) override;
	void newdb (int) override {}
    protected:
	void create (void) override;
	LRESULT message (UINT m, WPARAM w, LPARAM l, bool &done) override;
    private:
	CoordConv c;
	HWND f[CoordConv::N] = {}, radec = NULL;
	bool filling = false;
	void show (int except);			/* all but the one being typed in */
	void press (int id);
};

void
CoordsWin::create ()
{
	const int M = 10, LW = 116, FW = 150, RH = 26, W = 2*M + 2*(LW + FW) + 10;
	int y = M;

	vr_bres ({res, "Equinox", "value"}, "2000.0", c.text[CoordConv::LEQ]);
	makeWindow ("xephem Coordinates Converter", {}, W, 8*RH);
	SetMenu (hwnd, NULL);
	SetWindowLongW (hwnd, GWL_STYLE, GetWindowLongW (hwnd, GWL_STYLE) & ~(LONG)(WS_THICKFRAME | WS_MAXIMIZEBOX));
	auto edit = [&] (int i, int x, int w, const char *tip) {
	    f[i] = vw_control (hwnd, L"EDIT", c.text[i].c_str(), ED, x, y, w, 22, CC_FIELD + i, tip);
	};
	for (int i = 0; i < CoordConv::LEQ; i++) {
	    int x = M + (i & 1)*(LW + FW + 10);
	    if (i == CoordConv::LRA) {
		vw_control (hwnd, L"STATIC", CoordConv::fields[i].label, LB, x, y, 38, 22, 0, NULL);
		edit (CoordConv::LEQ, x + 38, LW - 38 - 10, "Precession year or EOD for apparent");
		vw_control (hwnd, L"STATIC", ":", LB, x + LW - 8, y, 8, 22, 0, NULL);
	    } else {
		HWND l = vw_control (hwnd, L"STATIC", CoordConv::fields[i].label, LB, x, y, LW, 22, 0, NULL);
		if (i == CoordConv::RA)
		    radec = l;
	    }
	    edit (i, x + LW, FW, CoordConv::fields[i].tip);
	    if (i & 1)
		y += RH;
	}
	y += 6;
	static const struct { int id; const char *label, *tip; } b[] = {
	    {IDCANCEL, "Close", "Close this window"},
	    {CC_SKY, "Sky Point", "Center the Sky View at these coordinates"},
	    {CC_EYEP, "Eyepiece", "Place an eyepiece at these coordinates on the Sky View"},
	    {CC_GET, "Get Sky", "Load coordinates of Sky View center"},
	    {CC_CANON, "Canonize", "Reformat all fields in a consistent manner"},
	};
	for (int i = 0; i < 5; i++)
	    vw_control (hwnd, L"BUTTON", b[i].label, i == 4 ? BS_DEFPUSHBUTTON | WS_TABSTOP : PB, (W - 6*82 + 6)/2 + i*82, y, 76, 26,
		b[i].id, b[i].tip);
	dlg::helpButton (hwnd, (W - 6*82 + 6)/2 + 5*82, y, 76, 26, "Coord_conv");
	y += 26 + 8 + 20;
	RECT r = {0, 0, W, y};
	AdjustWindowRectEx (&r, (DWORD)GetWindowLongW (hwnd, GWL_STYLE), FALSE, 0);
	SetWindowPos (hwnd, NULL, 0, 0, r.right - r.left, r.bottom - r.top, SWP_NOMOVE | SWP_NOZORDER | SWP_FRAMECHANGED | SWP_NOACTIVATE);
	GetClientRect (hwnd, &r);
	layout (r.right, r.bottom);
}

void
CoordsWin::show (int except)
{
	filling = true;
	for (int i = 0; i < CoordConv::N; i++)
	    if (i != except)
		vw_settext (f[i], c.text[i]);
	filling = false;
	vw_settext (radec, c.radec);
	stamp (c.stamp);
}

/* cc_update */
void
CoordsWin::update (Now *np, int)
{
	if (!isUp())
	    return;
	c.changed (np, c.last);
	show (c.last);
}

void
CoordsWin::press (int id)
{
	Now *np = &mainmodel().now;
	SkyWin *sky = static_cast<SkyWin *>(skywin());
	int aa;
	double alt, az, ra, dec;
	Obj o;

	switch (id) {
	case IDCANCEL:
	    close();
	    break;
	case CC_SKY:
	    (void) c.skyObj (np, &o);
	    sky->pointAt (&o);
	    break;
	case CC_EYEP:
	    /* only if skyview up */
	    if (!sky->center (&aa, &alt, &az, &ra, &dec))
		host_msg (1, "Can not place eyepiece until Sky View window is up");
	    else if (aa)
		sky->placeEyep (c.value (CoordConv::AZ), c.value (CoordConv::ALT));
	    else {
		ra = c.value (CoordConv::RA);
		dec = c.value (CoordConv::DEC);
		if (np->n_epoch == EOD)
		    ap_as (np, np->n_mjd, &ra, &dec);
		sky->placeEyep (ra, dec);
	    }
	    break;
	case CC_GET:			/* cc_get_cb */
	    if (!sky->center (&aa, &alt, &az, &ra, &dec)) {
		host_msg (1, "Can not get coordinates until Sky View window is up");
		break;
	    }
	    if (aa) {
		c.set (CoordConv::ALT, raddeg(alt));
		c.set (CoordConv::AZ, raddeg(az));
		c.changed (np, CoordConv::ALT);
	    } else {
		if (np->n_epoch == EOD)
		    as_ap (np, np->n_mjd, &ra, &dec);
		c.set (CoordConv::RA, radhr(ra));
		c.set (CoordConv::DEC, raddeg(dec));
		c.changed (np, CoordConv::RA);
	    }
	    show (-1);
	    break;
	case CC_CANON:
	case IDOK:
	    c.canon();
	    show (-1);
	    break;
	}
}

LRESULT
CoordsWin::message (UINT m, WPARAM w, LPARAM l, bool &done)
{
	if (m == DM_GETDEFID) {
	    done = true;
	    return (MAKELRESULT (CC_CANON, DC_HASDEFID));	/* Enter from any TF */
	}
	if (m != WM_COMMAND || !(l || LOWORD (w) == IDCANCEL || LOWORD (w) == IDOK))
	    return (0);
	int id = LOWORD (w), i = id - CC_FIELD;
	if (i >= 0 && i < CoordConv::N && HIWORD (w) == EN_CHANGE && !filling && f[i]) {	/* cc_vchg_cb */
	    c.text[i] = text (f[i]);
	    c.changed (&mainmodel().now, i);
	    show (i);
	} else if (HIWORD (w) == BN_CLICKED)
	    press (id);
	done = true;
	return (0);
}

} // namespace

ViewWin *
pairswin ()
{
	static PairsWin w;

	return (&w);
}

ViewWin *
coordswin ()
{
	static CoordsWin w;

	return (&w);
}
