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
/* filewins_w.cpp: what is in memory (64, requested by Forrest Cowcat): the catalog files (dbmenu.cpp), the
 * index of all objects (objmenu.cpp) and the Favorites (favmenu.cpp).  Their contents are data/objinfo.cpp's
 * and favs_w.cpp's.
 */
#include "w32.h"
#include "net.h"
#include "telwin_w.h"	/* 68 */

#include <stdio.h>

#include <algorithm>

#include "datawins_w.h"
#include "db.h"
#include "dlg_w.h"
#include "favs_w.h"
#include "host.h"
#include "mainmodel.h"
#include "objinfo.h"
#include "skywin_w.h"
#include "toolwin_w.h"
#include "xedata.h"

using namespace dlg;

namespace {

void
addColumn (HWND list, int n, const wchar_t *name, bool right, int w)
{
	LVCOLUMNW c;
	std::wstring s = name;

	ZeroMemory (&c, sizeof(c));
	c.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_FMT;
	c.fmt = right ? LVCFMT_RIGHT : LVCFMT_LEFT;
	c.cx = w;
	c.pszText = &s[0];
	SendMessageW (list, LVM_INSERTCOLUMNW, (WPARAM)n, (LPARAM)&c);
}

void
setCell (HWND list, int row, int col, const std::string &t)
{
	std::wstring s = vw_latin (t);
	LVITEMW it;

	ZeroMemory (&it, sizeof(it));
	it.mask = LVIF_TEXT;
	it.iItem = row;
	it.iSubItem = col;
	it.pszText = &s[0];
	SendMessageW (list, col == 0 ? LVM_INSERTITEMW : LVM_SETITEMTEXTW, col == 0 ? 0 : (WPARAM)row, (LPARAM)&it);
}

int
selected (HWND list)
{
	return ((int)SendMessageW (list, LVM_GETNEXTITEM, (WPARAM)-1, MAKELPARAM (LVNI_SELECTED, 0)));
}

void
select (HWND list, int row)
{
	LVITEMW it;

	ZeroMemory (&it, sizeof(it));
	it.stateMask = LVIS_SELECTED | LVIS_FOCUSED;
	it.state = LVIS_SELECTED | LVIS_FOCUSED;
	SendMessageW (list, LVM_SETITEMSTATE, (WPARAM)row, (LPARAM)&it);
}

const std::vector<const char *> CATALOGS = {".edb", ".tle"};

/* ---- Files (dbmenu.cpp) ---- */

enum { DB_INDEX = 100, DB_DELALL, DB_RELALL, DB_FIFO, DB_LOAD1, DB_ALT, DB_CLOSE, DB_HELP, DB_LIST = 200, DB_DEL, DB_HDR, DB_FILE };

class DbWin : public ViewWin
{
    public:
	DbWin ();
	void update (Now *, int) override {}
	void newdb (int) override { if (isUp()) report(); }	/* db_newdb */
	void restyle (void) override { ViewWin::restyle(); if (rep) SendMessageW (rep, WM_SETFONT, (WPARAM)fixed(), TRUE); }
	void show (void) { open(); report(); catalogs(); }
	void catalogs (void);
	int load1, alts;
    protected:
	void create (void) override;
	void command (int id) override;
	void layout (int w, int h) override;
	void popdown (void) override { if (hdr) ShowWindow (hdr, SW_HIDE); }
	LRESULT message (UINT m, WPARAM w, LPARAM l, bool &done) override;
    private:
	HWND nobjs = NULL, rep = NULL, ncats = NULL, list = NULL, hdr = NULL, hdrtext = NULL;
	std::vector<HWND> row;
	void report (void);
	void header (const char *fn);
};

DbWin &
dbwin (void)
{
	static DbWin w;

	return (w);
}

DbWin::DbWin () : ViewWin ("DB", NULL)
{
	vr_bflag ({"DBManage", "Load1", "set"}, load1);
	vr_bflag ({"DBManage", "CheckAltNames", "set"}, alts);
}

void
DbWin::create ()
{
	std::vector<ViewMenu> m = {
	    {"&Control", {
		{"&Index...", "Search and inspect loaded objects", DB_INDEX, NULL, 0, 0},
		{"&Delete all", "Remove all files from memory", DB_DELALL, NULL, 0, 0},
		{"&Reload all", "Reload all catalogs already in memory", DB_RELALL, NULL, 0, 0},
		{"&Make Favorite when read 1", "Reading a file containing 1 entry also adds it to Favorites", DB_LOAD1, &load1, 0, 0},
		{"Check &alternate names", "Check and record alternate names when loading; nice but slow", DB_ALT, &alts, 0, 0},
		{NULL, NULL, 0, NULL, 0, 0},
		{"&Close", "Close this window", DB_CLOSE, NULL, 0, 0}}},
	    {"&Help", {
		{"&Intro...", "How to load and delete .edb catalogs files", DB_HELP, NULL, 0, 0},
		{"on &Control...", "Information about the Control pulldown menu", DB_HELP + 1, NULL, 0, 0},
		{"&File format...", "Definition of the XEphem .edb file format", DB_HELP + 2, NULL, 0, 0},
		{"&Notes...", "Additional info about the XEphem data base", DB_HELP + 3, NULL, 0, 0}}},
	};
	makeWindow ("xephem Database Files", m, 330, 580);
	vw_help (hwnd, DB_HELP, "Database");
	vw_help (hwnd, DB_HELP + 1, "Database_control");
	vw_help (hwnd, DB_HELP + 2, "Database_files");
	vw_help (hwnd, DB_HELP + 3, "Database_notes");
	atLeast (330, 540);			/* the resources' is for Motif's small font */
	nobjs = vw_control (hwnd, L"STATIC", "", SS_CENTER | SS_NOPREFIX, 0, 0, 0, 0, 0, NULL);
	rep = vw_control (hwnd, L"EDIT", "", WS_BORDER | ES_MULTILINE | ES_READONLY, 0, 0, 0, 0, 0,
	    "Breakdown of number and types of objects in memory");
	SendMessageW (rep, WM_SETFONT, (WPARAM)fixed(), FALSE);
	ncats = vw_control (hwnd, L"STATIC", "0 Loaded Catalogs", SS_CENTER | SS_NOPREFIX, 0, 0, 0, 0, 0, NULL);
	list = vw_control (hwnd, WC_LISTVIEWW, "", LVS_REPORT | LVS_NOSORTHEADER | LVS_SINGLESEL | LVS_SHOWSELALWAYS | WS_BORDER | WS_TABSTOP,
	    0, 0, 0, 0, DB_LIST, "List of all catalogs now in memory");
	SendMessageW (list, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);
	addColumn (list, 0, L"Catalog", false, 200);
	addColumn (list, 1, L"Objects", true, 80);
	row = {
	    vw_control (hwnd, L"BUTTON", "Delete", PB, 0, 0, 0, 0, DB_DEL, "Delete all objects from the selected catalog"),
	    vw_control (hwnd, L"BUTTON", "Header", PB, 0, 0, 0, 0, DB_HDR, "Display header info from the selected catalog"),
	    vw_control (hwnd, L"STATIC", "Load:", LB | SS_RIGHT, 0, 0, 0, 0, 0, NULL),
	    filesBox (hwnd, 0, 0, 10, DB_FILE, "Select catalog file to load"),
	};
	RECT c;
	GetClientRect (hwnd, &c);
	layout (c.right, c.bottom);
}

void
DbWin::layout (int w, int h)
{
	ViewWin::layout (w, h);
	if (row.empty())
	    return;
	const int M = 8, RH = 26, rh = 17*(int)cell (fixed()).cy + 8;
	int y = 4, b = h - 20 - M - RH;

	MoveWindow (nobjs, M, y, w - 2*M, 18, TRUE);
	MoveWindow (rep, M, y += 20, w - 2*M, rh, TRUE);
	MoveWindow (ncats, M, y += rh + 6, w - 2*M, 18, TRUE);
	y += 20;
	MoveWindow (list, M, y, w - 2*M, std::max (0, b - 6 - y), TRUE);
	SendMessageW (list, LVM_SETCOLUMNWIDTH, 0, MAKELPARAM (std::max (60, w - 2*M - 80 - 24), 0));
	MoveWindow (row[0], M, b, 62, RH, TRUE);
	MoveWindow (row[1], M + 66, b, 62, RH, TRUE);
	MoveWindow (row[2], M + 130, b + 2, 44, 20, TRUE);
	MoveWindow (row[3], M + 178, b + 1, std::max (20, w - 2*M - 178), 240, TRUE);
}

/* db_set_report */
void
DbWin::report ()
{
	int n;

	watch ([&] () { lines (rep, oi_report (&n)); });
	vw_settext (nobjs, std::to_string (n) + " Loaded Objects");
}

/* db_newcatmenu */
void
DbWin::catalogs ()
{
	if (!hwnd)
	    return;
	int n = 0;
	DBCat *c = db_getcats (&n);

	vw_settext (ncats, std::to_string (n) + " Loaded Catalog" + (n == 1 ? "" : "s"));
	SendMessageW (list, WM_SETREDRAW, FALSE, 0);
	SendMessageW (list, LVM_DELETEALLITEMS, 0, 0);
	for (int i = 0; i < n; i++) {
	    int nobj = 0;
	    for (int t = 0; t < NOBJTYPES; t++)
		nobj += c[i].tmem[t].nuse;
	    setCell (list, i, 0, c[i].name);
	    setCell (list, i, 1, std::to_string (nobj) + " ");
	}
	SendMessageW (list, WM_SETREDRAW, TRUE, 0);
	InvalidateRect (list, NULL, TRUE);
	EnableWindow (row[0], FALSE);
	EnableWindow (row[1], FALSE);
}

/* db_showhdr */
void
DbWin::header (const char *fn)
{
	const int W = 660, H = 420, M = 8;
	std::string t;

	if (!oi_cathdr (fn, t))
	    return;
	if (!hdr) {
	    hdr = vw_window (hwnd, "xephem Catalog header", WS_POPUP | WS_CAPTION | WS_SYSMENU, W, H,
		[this] (HWND, UINT m, WPARAM w, LPARAM, bool &) -> LRESULT {
		    if (m == WM_COMMAND && LOWORD (w) == IDCANCEL)
			ShowWindow (hdr, SW_HIDE);
		    return (0);
		});
	    hdrtext = vw_control (hdr, L"EDIT", "", WS_BORDER | WS_VSCROLL | WS_HSCROLL | WS_TABSTOP | ES_MULTILINE | ES_READONLY |
		ES_AUTOHSCROLL, M, M, W - 2*M, H - 26 - 3*M, 0, NULL);
	    SendMessageW (hdrtext, EM_SETLIMITTEXT, 0, 0);
	    SendMessageW (hdrtext, WM_SETFONT, (WPARAM)fixed(), FALSE);
	    vw_control (hdr, L"BUTTON", "Close", PB, (W - 90)/2, H - 26 - M, 90, 26, IDCANCEL, "Close this window");
	}
	lines (hdrtext, t.empty() ? std::string (fn) + " has no header." : t, true);
	raise (hdr);
}

LRESULT
DbWin::message (UINT m, WPARAM w, LPARAM l, bool &done)
{
	if (m == WM_NOTIFY && list && ((NMHDR *)l)->hwndFrom == list && ((NMHDR *)l)->code == LVN_ITEMCHANGED) {
	    EnableWindow (row[0], selected (list) >= 0);
	    EnableWindow (row[1], selected (list) >= 0);
	    done = true;
	} else if (m == WM_COMMAND && LOWORD (w) == DB_FILE) {		/* db_loadpb_cb */
	    std::string fn = filesChosen ((HWND)l, HIWORD (w), CATALOGS, "catalogs");
	    if (!fn.empty())
		watch ([&] () {
		    db_read (&fn[0]);
		    xehost().objectsChanged (1);
		});
	    done = true;
	} else if (m == WM_COMMAND && (LOWORD (w) == DB_DEL || LOWORD (w) == DB_HDR)) {
	    int n = 0, i = selected (list);
	    DBCat *c = db_getcats (&n);
	    if (i >= 0 && i < n) {
		if (LOWORD (w) == DB_HDR)
		    header (std::string (c[i].name).c_str());
		else
		    watch ([&] () {
			db_catdel (&c[i]);
			xehost().objectsChanged (0);
		    });
	    }
	    done = true;
	}
	return (0);
}

void
DbWin::command (int id)
{
	switch (id) {
	case DB_INDEX:
	    index_open();
	    break;
	case DB_DELALL:
	    if (!confirm() || ask (hwnd, "Delete all files from memory?", {"Delete all", "No"}) == 0)
		watch ([] () {
		    db_del_all();
		    xehost().objectsChanged (0);
		});
	    break;
	case DB_RELALL:
	    if (!confirm() || ask (hwnd, "Reload all files in memory?", {"Reload all", "No"}) == 0)
		watch ([] () {
		    db_rel_all();
		    xehost().objectsChanged (0);
		});
	    break;
	case DB_LOAD1:
	    vr_setres ({"DBManage", "Load1", "set"}, load1 ? "True" : "False");
	    break;
	case DB_ALT:
	    vr_setres ({"DBManage", "CheckAltNames", "set"}, alts ? "True" : "False");
	    break;
	case DB_CLOSE:
	    close();
	    break;
	}
}

/* ---- Index (objmenu.cpp) ---- */

enum { OB_TYPE = 100, OB_LIST = 110, OB_SRCH, OB_GLOB, OB_CLOSE, OB_SKY, OB_GAL, OB_FAV, OB_TEL, OB_HELP };

class ObjWin : public ViewWin
{
    public:
	ObjWin () : ViewWin ("Objects", NULL) {}
	void update (Now *, int) override {}
	void newdb (int appended) override;		/* obj_newdb */
	void restyle (void) override;			/* obj_newres */
	void show (void);
    protected:
	void create (void) override;
	void layout (int w, int h) override;
	LRESULT message (UINT m, WPARAM w, LPARAM l, bool &done) override;
    private:
	static const int NC = 48;		/* the information's columns */
	ObjIndex names;
	OIType type = OI_ALL;
	Obj *cop = NULL;			/* current obj being displayed */
	bool stale = true, myfav = false;
	HWND list = NULL, info = NULL, edb = NULL, edbl = NULL, glob = NULL, srch = NULL;
	std::vector<HWND> types, btns;
	void newlist (void);
	void setinfo (Obj *op);
	void search (void);
	void press (int id);
};

ObjWin &
objwin (void)
{
	static ObjWin w;

	return (w);
}

const struct { OIType t; const char *name, *label, *tip; } objtypes[] = {
    {OI_ALL, "All", "All", "List objects of all types"},
    {OI_DEEPSKY, "DeepSky", "Deep sky", "List deep sky objects"},
    {OI_STELLAR, "Stellar", "Stellar", "List stellar objects"},
    {OI_BINARIES, "Binaries", "Binaries", "List binary systems"},
    {OI_SOLSYS, "SolSys", "Sol sys", "List objects in solar system"},
    {OI_EARTHSAT, "EarthSat", "Earth sat", "List earth satellites"},
};

void
ObjWin::create ()
{
	makeWindow ("xephem Object index", {}, 640, 480);
	vw_help (hwnd, OB_HELP, "Object");
	atLeast (8 + 200 + 8 + NC*(int)cell (fixed()).cx + GetSystemMetrics (SM_CXVSCROLL) + 16 + 8, 480);
	for (size_t i = 0; i < sizeof(objtypes)/sizeof(objtypes[0]); i++) {
	    types.push_back (vw_control (hwnd, L"BUTTON", objtypes[i].label, RB | (i == 0 ? WS_GROUP : 0), 0, 0, 0, 0, OB_TYPE + (int)i,
		objtypes[i].tip));
	    if (vr_flag ({"Objects", objtypes[i].name, "set"}))
		type = objtypes[i].t;
	}
	for (const auto &o : objtypes)
	    vr_bpick ({"Objects", o.name, "set"}, type, o.t);
	for (size_t i = 0; i < types.size(); i++)
	    set (hwnd, OB_TYPE + (int)i, objtypes[i].t == type);
	list = vw_control (hwnd, WC_LISTVIEWW, "", LVS_REPORT | LVS_OWNERDATA | LVS_NOCOLUMNHEADER | LVS_SINGLESEL | LVS_SHOWSELALWAYS |
	    WS_GROUP | WS_BORDER | WS_TABSTOP, 0, 0, 0, 0, OB_LIST, "Click to view any Object's definition");
	SendMessageW (list, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER);
	addColumn (list, 0, L"Object", false, 170);
	info = vw_control (hwnd, L"EDIT", "", WS_BORDER | WS_VSCROLL | WS_TABSTOP | ES_MULTILINE | ES_READONLY, 0, 0, 0, 0, 0,
	    "Database fields for selected object");
	SendMessageW (info, WM_SETFONT, (WPARAM)fixed(), FALSE);
	srch = vw_control (hwnd, L"BUTTON", "Search:", PB, 0, 0, 0, 0, OB_SRCH, "Scan for next Object in memory whose name matches glob at right");
	glob = vw_control (hwnd, L"EDIT", "", ED, 0, 0, 0, 0, OB_GLOB, "Enter glob, click Search or type RETURN to search");
	returnPresses (glob, OB_SRCH);
	edbl = vw_control (hwnd, L"STATIC", ".edb:", LB, 0, 0, 0, 0, 0, NULL);
	edb = vw_control (hwnd, L"EDIT", "", ED | ES_READONLY, 0, 0, 0, 0, 0, "XEphem's .edb file format for this object");
	static const struct { int id; const char *label, *tip; } b[] = {
	    {OB_CLOSE, "Close", "Close this window"},
	    {OB_SKY, "Sky Point", "Mark this object on Sky View, recentering if out of field"},
	    {OB_GAL, "Show in Gallery", "Show the Gallery image of this target"},
	    {OB_FAV, "Save as Favorite", "Add this object to list of Favorites"},
	    {OB_TEL, "Telescope Goto", "Send coordinates of this Object to an external application"},
	    {OB_HELP, "Help", "Display detailed help information"},
	};
	for (const auto &x : b)
	    btns.push_back (vw_control (hwnd, L"BUTTON", x.label, PB, 0, 0, 0, 0, x.id, x.tip));
	EnableWindow (btns[2], FALSE);
	RECT c;
	GetClientRect (hwnd, &c);
	layout (c.right, c.bottom);
	SetFocus (glob);
}

void
ObjWin::layout (int w, int h)
{
	ViewWin::layout (w, h);
	if (btns.empty())
	    return;
	const int M = 8, RH = 26, TW = 84;
	int LW = 200, n = (int)btns.size(), b = h - 20 - RH - 4, bw = (w - 2*M - (n - 1)*4)/n, x = M;

	for (size_t i = 0; i < types.size(); i++)
	    MoveWindow (types[i], x + (int)i*(TW + 4), 6, TW, 22, TRUE);
	MoveWindow (srch, M, 34, 70, 24, TRUE);
	MoveWindow (glob, M + 74, 35, LW - 74, 22, TRUE);
	int y = 64, e = b - 8 - 24;
	MoveWindow (list, M, y, LW, std::max (0, e - 6 - y), TRUE);
	SendMessageW (list, LVM_SETCOLUMNWIDTH, 0, MAKELPARAM (LW - 24, 0));
	MoveWindow (info, M + LW + 8, 34, std::max (0, w - 2*M - LW - 8), std::max (0, e - 6 - 34), TRUE);
	MoveWindow (edbl, M, e, 40, 22, TRUE);
	MoveWindow (edb, M + 42, e, std::max (0, w - 2*M - 42), 22, TRUE);
	for (int i = 0; i < n; i++)
	    MoveWindow (btns[(size_t)i], x + i*(bw + 4), b, bw, RH, TRUE);
}

void
ObjWin::restyle ()
{
	ViewWin::restyle();
	if (!hwnd)
	    return;
	SendMessageW (info, WM_SETFONT, (WPARAM)fixed(), TRUE);
	if (cop)
	    setinfo (cop);
}

void
ObjWin::show ()
{
	open();
	if (stale)
	    newlist();
}

void
ObjWin::newdb (int appended)
{
	if (myfav)
	    return;
	if (!appended)
	    cop = NULL;			/* BUGFIXES 45 */
	if (!isUp())
	    stale = true;		/* the list is read again when it comes up */
	else
	    newlist();
	if (stale && list) {		/* what it points to may be gone */
	    names.list.clear();
	    SendMessageW (list, LVM_SETITEMCOUNT, 0, 0);
	    lines (info, "");
	    vw_settext (edb, "");
	}
}

/* obj_newlist */
void
ObjWin::newlist ()
{
	stale = false;
	watch ([this] () { names.newlist (type); });
	SendMessageW (list, LVM_SETITEMSTATE, (WPARAM)-1, [] () -> LPARAM {
	    static LVITEMW none;
	    none.stateMask = LVIS_SELECTED | LVIS_FOCUSED;
	    return ((LPARAM)&none);
	} ());
	SendMessageW (list, LVM_SETITEMCOUNT, (WPARAM)names.list.size(), 0);
	InvalidateRect (list, NULL, TRUE);
	lines (info, "");
	vw_settext (edb, "");
	stamp (std::to_string (names.list.size()) + " names");
}

/* obj_setinfo */
void
ObjWin::setinfo (Obj *op)
{
	char line[1024];

	cop = op;
	lines (info, oi_info (&mainmodel().now, op, NC, pref_get (PREF_DATE_FORMAT)), true);
	db_write_line (op, line);
	vw_settext (edb, line);
	EnableWindow (btns[2], gallery_has (op));
}

/* obj_srch_cb */
void
ObjWin::search ()
{
	std::string s = text (glob);
	int i = -1;

	watch ([&] () { i = names.search (s); });
	if (i < 0) {
	    host_msg (1, "%s: not found", s.c_str());
	    return;
	}
	/* show it with those after it, as the original's twenty buttons */
	SendMessageW (list, LVM_ENSUREVISIBLE, (WPARAM)std::min (i + (int)SendMessageW (list, LVM_GETCOUNTPERPAGE, 0, 0) - 1,
	    (int)names.list.size() - 1), FALSE);
	SendMessageW (list, LVM_ENSUREVISIBLE, (WPARAM)i, FALSE);
	select (list, i);		/* and its callback shows the object */
	if (cop != names.list[(size_t)i].op)
	    setinfo (names.list[(size_t)i].op);
}

/* obj_ctl_cb */
void
ObjWin::press (int id)
{
	if (id == OB_CLOSE) {
	    close();
	    return;
	}
	if (!cop) {
	    host_msg (1, "No current object");
	    return;
	}
	switch (id) {
	case OB_SKY:
	    db_update (cop);
	    ((SkyWin *)skywin())->pointAt (cop);
	    break;
	case OB_FAV:
	    myfav = true;
	    fav_add (cop);
	    myfav = false;
	    break;
	case OB_TEL:			/* 68 */
	    db_update (cop);
	    tel_goto (cop);
	    break;
	case OB_GAL:
	    gallery_show (cop);
	    break;
	}
}

LRESULT
ObjWin::message (UINT m, WPARAM w, LPARAM l, bool &done)
{
	if (m == WM_SHOWWINDOW && w && btns.size() > 4)
	    EnableWindow (btns[4], tel_on());	/* 68 */
	if (m == WM_NOTIFY && list && ((NMHDR *)l)->hwndFrom == list) {
	    NMHDR *n = (NMHDR *)l;
	    if (n->code == LVN_GETDISPINFOW) {
		static std::wstring t;
		NMLVDISPINFOW *d = (NMLVDISPINFOW *)l;
		if ((d->item.mask & LVIF_TEXT) && d->item.iItem >= 0 && d->item.iItem < (int)names.list.size()) {
		    t = vw_latin (names.list[(size_t)d->item.iItem].nm);
		    d->item.pszText = &t[0];
		}
	    } else if (n->code == LVN_ITEMCHANGED) {
		NMLISTVIEW *v = (NMLISTVIEW *)l;
		if ((v->uNewState & LVIS_SELECTED) && v->iItem >= 0 && v->iItem < (int)names.list.size())
		    setinfo (names.list[(size_t)v->iItem].op);
	    }
	    done = true;
	} else if (m == WM_COMMAND && HIWORD (w) == BN_CLICKED && LOWORD (w) >= OB_TYPE && LOWORD (w) <= OB_HELP) {
	    int id = LOWORD (w);
	    done = true;
	    if (id < OB_TYPE + (int)types.size()) {
		if (objtypes[id - OB_TYPE].t != type) {
		    type = objtypes[id - OB_TYPE].t;
		    for (size_t i = 0; i < types.size(); i++) {
			set (hwnd, OB_TYPE + (int)i, objtypes[i].t == type);
			vr_setres ({"Objects", objtypes[i].name, "set"}, objtypes[i].t == type ? "True" : "False");
		    }
		    newlist();
		}
	    } else if (id == OB_SRCH)
		search();
	    else if (id >= OB_CLOSE)
		press (id);
	}
	return (0);
}

/* ---- Favorites (favmenu.cpp) ---- */

enum { FA_LIST = 100, FA_DEL, FA_UP, FA_DOWN, FA_ADD, FA_EDB, FA_SAVE, FA_NAME, FA_LOAD, FA_CLOSE };

class FavWin : public ViewWin
{
    public:
	FavWin () : ViewWin ("Favorites", NULL) {}
	void update (Now *, int) override {}
	void newdb (int) override { fill(); }
	void show (void) { open(); fill(); }
    protected:
	void create (void) override;
	void layout (int w, int h) override;
	LRESULT message (UINT m, WPARAM w, LPARAM l, bool &done) override;
    private:
	HWND list = NULL;
	bool filling = false;
	std::vector<HWND> c;			/* the controls under the list, by FA_DEL ... */
	void fill (void);
	void press (int id, int code);
	void enable (void);
	HWND ctl (int id) { return (GetDlgItem (hwnd, id)); }
};

FavWin &
favwin (void)
{
	static FavWin w;

	return (w);
}

void
FavWin::create ()
{
	makeWindow ("xephem Favorites", {}, 420, 440);
	atLeast (400, 420);
	list = vw_control (hwnd, WC_LISTVIEWW, "", LVS_REPORT | LVS_NOCOLUMNHEADER | LVS_SINGLESEL | LVS_SHOWSELALWAYS | WS_BORDER | WS_TABSTOP,
	    0, 0, 0, 0, FA_LIST, "The Favorites; the marked ones are used");
	SendMessageW (list, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER | LVS_EX_CHECKBOXES);
	addColumn (list, 0, L"Favorite", false, 380);
	vw_control (hwnd, L"BUTTON", "Delete", PB, 0, 0, 0, 0, FA_DEL, "Delete this Favorite");
	vw_control (hwnd, L"BUTTON", "Up", PB, 0, 0, 0, 0, FA_UP, "Move this Favorite up one row");
	vw_control (hwnd, L"BUTTON", "Down", PB, 0, 0, 0, 0, FA_DOWN, "Move this Favorite down one row");
	vw_control (hwnd, L"BUTTON", "Add edb:", PB, 0, 0, 0, 0, FA_ADD, "Add or change a Favorite defined by the edb format entry at right");
	returnPresses (vw_control (hwnd, L"EDIT", "", ED, 0, 0, 0, 0, FA_EDB, "edb format definition of new or changed Favorite"),
	    FA_ADD);
	vw_control (hwnd, L"BUTTON", "Save to:", PB, 0, 0, 0, 0, FA_SAVE, "Save above Favorites in file named at right");
	returnPresses (vw_control (hwnd, L"EDIT", fav_file().c_str(), ED, 0, 0, 0, 0, FA_NAME, "File in which to save current Favorites"),
	    FA_SAVE);
	keep ({"Favorites", "File", "value"}, hwnd, FA_NAME);
	c.push_back (vw_control (hwnd, L"STATIC", "Load file:", LB, 0, 0, 0, 0, 0, NULL));
	(void) filesBox (hwnd, 0, 0, 10, FA_LOAD, "Select existing Favorites file to load");
	vw_control (hwnd, L"BUTTON", "Close", PB, 0, 0, 0, 0, FA_CLOSE, "Close this window");
	helpButton (hwnd, 0, 0, 0, 0, "Favorites");
	RECT r;
	GetClientRect (hwnd, &r);
	layout (r.right, r.bottom);
}

void
FavWin::layout (int w, int h)
{
	ViewWin::layout (w, h);
	if (!ctl (FA_CLOSE))
	    return;
	const int M = 8, RH = 28, LW = 78;
	int y = h - 20 - 5*RH - 2;

	MoveWindow (list, M, M, w - 2*M, std::max (0, y - 6 - M), TRUE);
	SendMessageW (list, LVM_SETCOLUMNWIDTH, 0, MAKELPARAM (std::max (100, w - 2*M - 24), 0));
	for (int i = 0; i < 3; i++)
	    MoveWindow (ctl (FA_DEL + i), M + i*(LW + 4), y, LW, 24, TRUE);
	for (int i = 0; i < 2; i++) {
	    MoveWindow (ctl (FA_ADD + 2*i), M, y + (i + 1)*RH, LW, 24, TRUE);
	    MoveWindow (ctl (FA_EDB + 2*i), M + LW + 6, y + (i + 1)*RH + 1, w - 2*M - LW - 6, 22, TRUE);
	}
	MoveWindow (c[0], M, y + 3*RH, LW, 22, TRUE);
	MoveWindow (ctl (FA_LOAD), M + LW + 6, y + 3*RH, w - 2*M - LW - 6, 240, TRUE);
	MoveWindow (ctl (FA_CLOSE), w/2 - 98, y + 4*RH, 90, 26, TRUE);
	MoveWindow (ctl (IDHELP), w/2 + 8, y + 4*RH, 90, 26, TRUE);
}

void
FavWin::enable ()
{
	int i = selected (list), n = fav_count();

	EnableWindow (ctl (FA_DEL), i >= 0);
	EnableWindow (ctl (FA_UP), i > 0);
	EnableWindow (ctl (FA_DOWN), i >= 0 && i < n - 1);
}

/* showFavorites */
void
FavWin::fill ()
{
	if (!hwnd)
	    return;
	int sel = selected (list), top = (int)SendMessageW (list, LVM_GETTOPINDEX, 0, 0), n = fav_count();

	filling = true;
	SendMessageW (list, WM_SETREDRAW, FALSE, 0);
	SendMessageW (list, LVM_DELETEALLITEMS, 0, 0);
	for (int i = 0; i < n; i++) {
	    setCell (list, i, 0, fav_line (i));
	    LVITEMW it;
	    ZeroMemory (&it, sizeof(it));
	    it.stateMask = LVIS_STATEIMAGEMASK;
	    it.state = INDEXTOSTATEIMAGEMASK (fav_ison (i) ? 2 : 1);
	    SendMessageW (list, LVM_SETITEMSTATE, (WPARAM)i, (LPARAM)&it);
	}
	if (n > 0) {
	    SendMessageW (list, LVM_ENSUREVISIBLE, (WPARAM)(n - 1), FALSE);
	    SendMessageW (list, LVM_ENSUREVISIBLE, (WPARAM)std::min (top, n - 1), FALSE);
	    if (sel >= 0)
		select (list, std::min (sel, n - 1));
	}
	SendMessageW (list, WM_SETREDRAW, TRUE, 0);
	InvalidateRect (list, NULL, TRUE);
	filling = false;
	enable();
	stamp (std::to_string (n) + " Favorites, " + std::to_string (fav_get_loaded (NULL)) + " in use");
}

void
FavWin::press (int id, int code)
{
	int i = selected (list);

	if (id == FA_LOAD) {
	    std::string fn = filesChosen (ctl (id), code, {".fav"});
	    if (!fn.empty())
		watch ([&] () { (void) fav_load (fn); });
	    return;
	}
	if (code != BN_CLICKED)
	    return;
	switch (id) {
	case FA_CLOSE:
	    close();
	    break;
	case FA_DEL:
	    if (i >= 0 && (!confirm() || ask (hwnd, std::string ("Delete \"") + fav_name (i) + "\"?", {"Delete", "Keep it"}) == 0))
		watch ([&] () { fav_del (i); });
	    break;
	case FA_UP: case FA_DOWN:
	    if (i >= 0) {
		int by = id == FA_UP ? -1 : 1;
		if (i + by >= 0 && i + by < fav_count())
		    select (list, i + by);	/* fill() keeps it */
		watch ([&] () { fav_move (i, by); });
	    }
	    break;
	case FA_ADD:
	    watch ([&] () {
		(void) fav_addline (text (hwnd, FA_EDB), [this] (const char *n) {
		    return (!confirm() || ask (hwnd, std::string ("Change \"") + n + "\"?", {"Change", "Ignore"}) == 0);
		});
	    });
	    break;
	case FA_SAVE:
	    {
		std::string fn = fav_save (text (hwnd, FA_NAME));
		if (fn.empty())
		    break;
		vw_settext (ctl (FA_NAME), fn);
		if (confirm())
		    host_msg (1, "%s saved", fn.c_str());
	    }
	    break;
	}
}

LRESULT
FavWin::message (UINT m, WPARAM w, LPARAM l, bool &done)
{
	if (m == WM_NOTIFY && list && ((NMHDR *)l)->hwndFrom == list) {
	    NMLISTVIEW *v = (NMLISTVIEW *)l;
	    if (v->hdr.code == LVN_ITEMCHANGED && !filling) {
		UINT was = (v->uOldState & LVIS_STATEIMAGEMASK) >> 12, is = (v->uNewState & LVIS_STATEIMAGEMASK) >> 12;
		if (is && was && is != was && (is == 2) != fav_ison (v->iItem))
		    watch ([&] () { fav_seton (v->iItem, is == 2); });	/* fav_on_cb */
		enable();
		done = true;
	    }
	} else if (m == WM_COMMAND && LOWORD (w) >= FA_DEL && LOWORD (w) <= FA_CLOSE) {
	    press (LOWORD (w), HIWORD (w));
	    done = true;
	}
	return (0);
}

} // namespace

void files_open () { dbwin().show(); }
void index_open () { objwin().show(); }
void favs_open () { favwin().show(); }
void files_catalogs () { dbwin().catalogs(); }
int files_altnames () { return (dbwin().alts); }
int files_load1 () { return (dbwin().load1); }
