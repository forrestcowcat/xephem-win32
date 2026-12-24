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
/* datawin_w.cpp: the Data Table's windows (63, requested by Forrest Cowcat): datamenu.cpp's widgets; what
 * they show is tools_w.h's DataTable.
 */
#include "w32.h"

#include <stdio.h>

#include <algorithm>

#include "dlg_w.h"
#include "datawins_w.h"
#include "host.h"
#include "mainmodel.h"
#include "toolwin_w.h"
#include "tools_w.h"
#include "xedata.h"

using namespace dlg;

namespace {

enum { DM_SETUP = 100, DM_LIST, DM_XSEL, DM_FAVS, DM_CLOSE, DM_HELP, DM_TABLE };
enum { DU_APPLY = 200, DU_NONE, DU_RESTORE, DU_HELP, DU_HZN, DU_LIMB, DU_CENTER, DU_FAVS, DU_COL = 300 };

class DataWin : public ViewWin
{
    public:
	DataWin () : ViewWin ("DataTable", "DataViewUp") {}
	void update (Now *np, int how_much) override;
	void newdb (int) override { newfavs(); }	/* the Favorites are in the database */
	void newfavs (void) override;
	void restyle (void) override;
	void openSetup (void);
    protected:
	void create (void) override;
	void command (int id) override;
	void layout (int w, int h) override;
	void popdown (void) override;
	LRESULT message (UINT m, WPARAM w, LPARAM l, bool &done) override;
    private:
	HWND limb_w = NULL, centric_w = NULL, table = NULL;
	std::vector<int> shown;			/* the table's columns: DMCol; the names are before them */
	void columns (void);
	void fill (void);
	void widths (void);
	void list (void);

	HWND setup = NULL;
	void makeSetup (void);
	void restore (void);			/* ds_setup_col_selections */
	void partners (void);			/* ds_buildfsl */
	bool apply (void);
};

void
DataWin::create ()
{
	std::vector<ViewMenu> m = {
	    {"&Control", {
		{"&Setup...", "Select desired columns for the table", DM_SETUP, NULL, 0, 0},
		{"&List...", "Save current table to a file", DM_LIST, NULL, 0, 0},
		{"Copy table (&X Select)", "Copy current table to the clipboard", DM_XSEL, NULL, 0, 0},
		{"&Favorites...", "Choose rows in table", DM_FAVS, NULL, 0, 0},
		{NULL, NULL, 0, NULL, 0, 0},
		{"&Close", "Close this and all supporting dialogs", DM_CLOSE, NULL, 0, 0}}},
	    {"&Help", {
		{"&Overview...", "More information about this table", DM_HELP, NULL, 0, 0}}},
	};
	(void) datatable();
	makeWindow ("xephem Data Table", m, 560, 330);
	vw_help (hwnd, DM_HELP, "Data_Table");
	limb_w = vw_control (hwnd, L"STATIC", "", SS_CENTER | SS_NOPREFIX, 0, 0, 0, 0, 0,
	    "Indicates whether Rise/Set data are for Limb or Center");
	centric_w = vw_control (hwnd, L"STATIC", "", SS_CENTER | SS_NOPREFIX, 0, 0, 0, 0, 0,
	    "Indicates Geocentric or Topocentric vantage, and equinox");
	table = vw_control (hwnd, WC_LISTVIEWW, "", LVS_REPORT | LVS_NOSORTHEADER | LVS_SINGLESEL | WS_BORDER | WS_TABSTOP, 0, 0,
	    0, 0, DM_TABLE, NULL);
	SendMessageW (table, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES | LVS_EX_DOUBLEBUFFER |
									LVS_EX_INFOTIP);
	RECT c;
	GetClientRect (hwnd, &c);
	layout (c.right, c.bottom);
	columns();
}

void
DataWin::layout (int w, int h)
{
	ViewWin::layout (w, h);
	if (!table)
	    return;
	MoveWindow (limb_w, 0, 4, w/2, 18, TRUE);
	MoveWindow (centric_w, w/2, 4, w - w/2, 18, TRUE);
	MoveWindow (table, 0, 24, w, std::max (0, h - 20 - 24), TRUE);
}

void
DataWin::restyle ()
{
	ViewWin::restyle();
	if (table)
	    columns();
}

/* a column for each that is on, a row for each favorite */
void
DataWin::columns ()
{
	DataTable &t = datatable();
	HWND hd = (HWND)SendMessageW (table, LVM_GETHEADER, 0, 0);

	SendMessageW (table, WM_SETREDRAW, FALSE, 0);
	SendMessageW (table, LVM_DELETEALLITEMS, 0, 0);
	for (int n = (int)SendMessageW (hd, HDM_GETITEMCOUNT, 0, 0); --n >= 0; )
	    SendMessageW (table, LVM_DELETECOLUMN, (WPARAM)n, 0);
	shown.clear();
	auto col = [&] (int n, const std::string &l, bool right) {
	    std::wstring s = vw_latin (l);
	    LVCOLUMNW c;
	    ZeroMemory (&c, sizeof(c));
	    c.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_FMT;
	    c.fmt = right ? LVCFMT_RIGHT : LVCFMT_LEFT;
	    c.cx = 60;
	    c.pszText = &s[0];
	    SendMessageW (table, LVM_INSERTCOLUMNW, (WPARAM)n, (LPARAM)&c);
	};
	col (0, "Object", false);
	for (int i = 0; i < NDMCol; i++)
	    if (t.on[i]) {
		shown.push_back (i);
		col ((int)shown.size(), DataTable::cols[i].name, true);
	    }
	for (size_t r = 0; r < t.favs.size(); r++) {
	    std::wstring s = vw_latin (t.favs[r]->o_name);
	    LVITEMW it;
	    ZeroMemory (&it, sizeof(it));
	    it.mask = LVIF_TEXT;
	    it.iItem = (int)r;
	    it.pszText = &s[0];
	    SendMessageW (table, LVM_INSERTITEMW, 0, (LPARAM)&it);
	}
	fill();
	widths();
	SendMessageW (table, WM_SETREDRAW, TRUE, 0);
	InvalidateRect (table, NULL, TRUE);
}

/* as wide as what is in them (LVSCW_AUTOSIZE cuts the last figure on some systems) */
void
DataWin::widths ()
{
	DataTable &t = datatable();
	HDC dc = GetDC (table);
	HGDIOBJ of = SelectObject (dc, vw_font());

	for (size_t c = 0; c <= shown.size(); c++) {
	    SIZE z;
	    LONG w = 0;
	    auto wide = [&] (const std::string &s) {
		std::wstring u = vw_latin (s);
		GetTextExtentPoint32W (dc, u.c_str(), (int)u.size(), &z);
		w = std::max (w, z.cx);
	    };
	    wide (c ? DataTable::cols[shown[c - 1]].name : "Object");
	    for (size_t r = 0; r < t.favs.size(); r++)
		wide (c ? t.cell[r][(size_t)shown[c - 1]] + " " : std::string (t.favs[r]->o_name));
	    SendMessageW (table, LVM_SETCOLUMNWIDTH, (WPARAM)c, MAKELPARAM (w + 16, 0));
	}
	SelectObject (dc, of);
	ReleaseDC (table, dc);
}

/* the numbers that are not the same any more */
void
DataWin::fill ()
{
	DataTable &t = datatable();
	bool wider = false;

	for (size_t r = 0; r < t.cell.size(); r++)
	    for (size_t c = 0; c < shown.size(); c++) {
		std::wstring s = vw_latin (t.cell[r][(size_t)shown[c]] + " ");	/* the last figure is up to the edge */
		wchar_t old[128];
		LVITEMW it;
		ZeroMemory (&it, sizeof(it));
		it.iSubItem = (int)c + 1;
		it.pszText = old;
		it.cchTextMax = 128;
		SendMessageW (table, LVM_GETITEMTEXTW, (WPARAM)r, (LPARAM)&it);
		if (s == old)
		    continue;
		wider = wider || s.size() > wcslen (old);
		it.pszText = &s[0];
		SendMessageW (table, LVM_SETITEMTEXTW, (WPARAM)r, (LPARAM)&it);
	    }
	if (wider)
	    widths();
	vw_settext (limb_w, t.limb);
	vw_settext (centric_w, t.centric);
	stamp (t.stamp);
}

/* dm_update: also when closed, for the tools */
void
DataWin::update (Now *np, int how_much)
{
	if (!hwnd || (!isUp() && !fieldhub().ison() && !how_much))
	    return;
	HCURSOR old = SetCursor (LoadCursor (NULL, IDC_WAIT));
	datatable().update (np);
	fill();
	SetCursor (old);
}

void
DataWin::newfavs ()
{
	if (!hwnd)
	    return;
	datatable().newfavs();
	if (setup)
	    partners();
	datatable().update (&mainmodel().now);
	columns();
}

void
DataWin::popdown ()
{
	if (setup)
	    ShowWindow (setup, SW_HIDE);
}

LRESULT
DataWin::message (UINT m, WPARAM, LPARAM l, bool &done)
{
	if (m == WM_NOTIFY && table && ((NMHDR *)l)->hwndFrom == table) {
	    NMHDR *h = (NMHDR *)l;
	    if (h->code == NM_CLICK) {		/* dm_activate_cb */
		LVHITTESTINFO ht;
		ZeroMemory (&ht, sizeof(ht));
		ht.pt = ((NMITEMACTIVATE *)l)->ptAction;
		SendMessageW (table, LVM_SUBITEMHITTEST, 0, (LPARAM)&ht);
		DataTable &t = datatable();
		if (fieldhub().selecting() && ht.iItem >= 0 && ht.iItem < (int)t.favs.size() && ht.iSubItem >= 1 &&
								    ht.iSubItem <= (int)shown.size())
		    fieldhub().selected (std::string (t.favs[(size_t)ht.iItem]->o_name) + "." +
					DataTable::cols[shown[(size_t)ht.iSubItem - 1]].name);
		done = true;
	    }
	}
	return (0);
}

/* dm_flist_cb */
void
DataWin::list ()
{
	std::string fn = askText (hwnd, "xephem Data list", "File name:", "datatbl.txt");

	if (fn.empty())
	    return;
	const char *how = appendTo (hwnd, fn, existd (&fn[0], NULL) == 0);
	FILE *fp = how ? fopend (&fn[0], NULL, how) : NULL;
	if (fp) {
	    std::string s = datatable().list (&mainmodel().now);
	    fwrite (s.data(), 1, s.size(), fp);
	    fclose (fp);
	}
}

void
DataWin::command (int id)
{
	switch (id) {
	case DM_SETUP:
	    openSetup();
	    break;
	case DM_LIST:
	    list();
	    break;
	case DM_XSEL:			/* the clipboard for X's PRIMARY selection */
	    if (OpenClipboard (hwnd)) {
		std::string crlf;
		for (char c : datatable().list (&mainmodel().now))
		    crlf += c == '\n' ? std::string ("\r\n") : std::string (1, c);
		std::wstring s = vw_latin (crlf);
		size_t n = (s.size() + 1)*sizeof(wchar_t);
		HGLOBAL g = GlobalAlloc (GMEM_MOVEABLE, n);
		if (void *p = g ? GlobalLock (g) : NULL) {
		    memcpy (p, s.c_str(), n);
		    GlobalUnlock (g);
		    EmptyClipboard();
		    if (!SetClipboardData (CF_UNICODETEXT, g))
			GlobalFree (g);
		}
		CloseClipboard();
	    }
	    break;
	case DM_FAVS:			/* 64 */
	    favs_open();
	    break;
	case DM_CLOSE:
	    close();
	    break;
	}
}

/* dm_setup_cb, also from the Sky List */
void
DataWin::openSetup ()
{
	if (!hwnd)
	    create();
	if (!setup)
	    makeSetup();
	restore();
	ShowWindow (setup, SW_SHOW);
	SetForegroundWindow (setup);
}

/* ds_create_selection */
void
DataWin::makeSetup ()
{
	const int M = 10, CW = 78, NC = 5, W = 2*M + NC*CW, RH = 22;
	int y = M;

	setup = vw_window (hwnd, "xephem Data Table setup", WS_POPUP | WS_CAPTION | WS_SYSMENU, W, 100,
	    [this] (HWND, UINT m, WPARAM w, LPARAM, bool &done) -> LRESULT {
		if (m != WM_COMMAND || HIWORD (w) != BN_CLICKED)
		    return (0);
		done = true;
		int id = LOWORD (w);
		if (id == DU_APPLY)
		    (void) apply();
		else if (id == IDCANCEL)
		    ShowWindow (setup, SW_HIDE);
		else if (id == DU_NONE)
		    for (int i = 0; i < NDMCol; i++)
			set (setup, DU_COL + i, false);
		else if (id == DU_RESTORE)
		    restore();
		else if (id == DU_LIMB || id == DU_CENTER) {
		    set (setup, DU_LIMB, id == DU_LIMB);
		    set (setup, DU_CENTER, id == DU_CENTER);
		}
		return (0);
	    });
	auto kind = [&] (DataTable::Kind k) {
	    int n = 0;
	    for (int i = 0; i < NDMCol; i++)
		if (DataTable::cols[i].kind == k) {
		    vw_control (setup, L"BUTTON", DataTable::cols[i].name, CB, M + n%NC*CW, y + n/NC*RH, CW - 2, 20, DU_COL + i,
			DataTable::cols[i].tip);
		    n++;
		}
	    y += (n + NC - 1)/NC*RH;
	};
	auto line = [&] () {
	    vw_control (setup, L"STATIC", "", SS_ETCHEDHORZ, M, y + 3, W - 2*M, 2, 0, NULL);
	    y += 10;
	};
	vw_control (setup, L"STATIC", "General columns:", LB, M, y, W - 2*M, 18, 0, NULL);
	y += 20;
	kind (DataTable::MISC);
	line();
	vw_control (setup, L"STATIC", "Rise/Set columns:", LB, M, y, 130, 20, 0, NULL);
	vw_control (setup, L"STATIC", "Horizon:", LB, M + 2*CW, y, 60, 20, 0, NULL);
	vw_control (setup, L"EDIT", "0", ED, M + 2*CW + 62, y, 50, 21, DU_HZN, "Degrees the local horizon is above horizontal");
	vw_control (setup, L"BUTTON", "Limb", RB | WS_GROUP, M + 4*CW - 40, y, 54, 20, DU_LIMB,
	    "Compute Rise/Set events with respect to upper limb");
	vw_control (setup, L"BUTTON", "Center", RB, M + 4*CW + 16, y, 62, 20, DU_CENTER,
	    "Compute Rise/Set events with respect to body center");
	y += 26;
	kind (DataTable::RISET);
	line();
	int y0 = y;
	kind (DataTable::SEP);
	vw_control (setup, L"STATIC", "Partner:", LB, M + CW, y0, 56, 20, 0, NULL);
	vw_control (setup, L"LISTBOX", "", WS_BORDER | WS_VSCROLL | WS_TABSTOP | LBS_NOINTEGRALHEIGHT, M + CW + 60, y0, W - 2*M - CW - 60,
	    90, DU_FAVS, "Separation is from this favorite object");
	y = y0 + 98;
	static const struct { int id; const char *name, *tip; } b[] = {
	    {DU_APPLY, "Apply", "Apply new settings and stay up"},
	    {IDCANCEL, "Close", "Make no changes; just close"},
	    {DU_NONE, "None", "Turn off all selections"},
	    {DU_RESTORE, "Restore", "Return to active settings"},
	};
	for (int i = 0; i < 4; i++)
	    vw_control (setup, L"BUTTON", b[i].name, PB, (W - 5*76 + 6)/2 + i*76, y, 70, 26, b[i].id, b[i].tip);
	helpButton (setup, (W - 5*76 + 6)/2 + 4*76, y, 70, 26, "DataSelection_Table");
	vw_fit (setup, W, y + 26 + M);
	partners();
}

void
DataWin::partners ()
{
	HWND l = GetDlgItem (setup, DU_FAVS);
	DataTable &t = datatable();

	SendMessageW (l, LB_RESETCONTENT, 0, 0);
	for (size_t i = 0; i < t.favs.size(); i++) {
	    SendMessageW (l, LB_ADDSTRING, 0, (LPARAM)vw_latin (t.favs[i]->o_name).c_str());
	    if (t.partner == t.favs[i]->o_name)
		SendMessageW (l, LB_SETCURSEL, (WPARAM)i, 0);
	}
}

void
DataWin::restore ()
{
	char buf[32];

	for (int i = 0; i < NDMCol; i++)
	    set (setup, DU_COL + i, datatable().on[i]);
	set (setup, DU_LIMB, mainmodel().limb != 0);
	set (setup, DU_CENTER, mainmodel().limb == 0);
	snprintf (buf, sizeof(buf), "%g", mainmodel().hzndeg);
	vw_settext (GetDlgItem (setup, DU_HZN), buf);
}

bool
DataWin::apply ()
{
	bool want[NDMCol];

	for (int i = 0; i < NDMCol; i++)
	    want[i] = isset (setup, DU_COL + i);
	if (!datatable().apply (want, (int)SendMessageW (GetDlgItem (setup, DU_FAVS), LB_GETCURSEL, 0, 0),
				    text (setup, DU_HZN), isset (setup, DU_LIMB)))
	    return (false);
	datatable().update (&mainmodel().now);
	columns();
	nightwin()->update (&mainmodel().now, 1);	/* cares about hzn offset */
	return (true);
}

} // namespace

ViewWin *
datawin ()
{
	static DataWin w;

	return (&w);
}

void
datawin_setup ()
{
	static_cast<DataWin *> (datawin())->openSetup();
}
