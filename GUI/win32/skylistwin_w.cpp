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
/* skylistwin_w.cpp: Sky View > Control > List, 67, requested by Forrest Cowcat: skylist.cpp's window; the list
 * itself is data/objlist's.
 */
#include "w32.h"

#include <stdlib.h>

#include <algorithm>

#include <cowkit_motif/Xm/Theme_win32.h>

#include "host.h"
#include "mainmodel.h"
#include "objlist.h"
#include "xedata.h"
#include "dlg_w.h"
#include "tools_w.h"
#include "toolwin_w.h"
#include "skywin_w.h"

using namespace dlg;

namespace {

enum { SL_EDB = 100, SL_EDBFN, SL_TEXT, SL_TEXTFN, SL_CLEAR, SL_UNDO, SL_SAVE, SL_SORT, SL_CLOSE, SL_HELP, SL_SETUP, SL_COUNT, SL_HDR,
    SL_LIST, SL_KEY = 200, SL_LABEL = 300 };
enum { NCOLS = 4 };		/* of the table of keys (NTCOLS) */

/* data/objlist's view of the Data Table */
const ObjListTable table = {NDMCol, w_riset,
    [] (Obj *op) { return (datatable().sep (op)); },
    [] (Now *np, Obj *op, RiseSet *rp, int c, char *s) {
	std::string t;
	int r = datatable().format (np, op, rp, c, t);
	snprintf (s, 64, "%s", t.c_str());
	return (r);
    },
    [] (int c, char *s) { snprintf (s, 64, "%s", DataTable::cols[c].name); }};

class SkyListWin : public ViewWin
{
    public:
	SkyListWin () : ViewWin ("SkyList", NULL) {}
	void update (Now *, int) override {}
	void newdb (int) override {}
    protected:
	void create (void) override;
	void layout (int w, int h) override;
	LRESULT message (UINT m, WPARAM w, LPARAM l, bool &done) override;
    private:
	std::vector<int> order;		/* of objlist_keys[] */
	int listy = 0;			/* where the list begins */
	HWND ctl (int id) { return (GetDlgItem (hwnd, id)); }
	void sensitive (void);
	void clearlast (void);
	void sort (void);
	void save (void);
	void pick (int x, int y);
	static LRESULT CALLBACK listProc (HWND, UINT, WPARAM, LPARAM, UINT_PTR, DWORD_PTR);
};

/* the list's button 3 (sl_info_eh), and its heading, which moves with it */
LRESULT CALLBACK
SkyListWin::listProc (HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR data)
{
	SkyListWin *s = (SkyListWin *)(intptr_t)data;

	if (m == WM_RBUTTONDOWN)
	    return (0);
	if (m == WM_RBUTTONUP) {
	    s->pick ((short)LOWORD (l), (short)HIWORD (l));
	    return (0);
	}
	if (m == WM_CONTEXTMENU)
	    return (0);
	if (m == WM_NCDESTROY)
	    RemoveWindowSubclass (h, listProc, id);
	int was = GetScrollPos (h, SB_HORZ);
	LRESULT r = DefSubclassProc (h, m, w, l);
	if (m != WM_NCDESTROY && GetScrollPos (h, SB_HORZ) != was)
	    InvalidateRect (s->ctl (SL_HDR), NULL, FALSE);
	return (r);
}

/* sl_create_list_w */
void
SkyListWin::create ()
{
	const int M = 12, RH = 27, W = 680, BW = 90;
	int y = M;

	makeWindow ("Sky list", {}, W, 100);
	vw_help (hwnd, SL_HELP, "SkyView_list");
	vw_control (hwnd, L"STATIC", "List, Sort and Save current Sky View objects", SS_CENTER | SS_NOPREFIX, M, y, W - 2*M, 20, 0, NULL);
	y += 26;
	vw_control (hwnd, L"STATIC", "Choose format and set file name for Save:", LB, M, y, W - 2*M, 20, 0, NULL);
	y += 22;
	auto file = [&] (int id, const char *l, const char *lt, const char *res, const char *def, const char *ft) {
	    vw_control (hwnd, L"BUTTON", l, RB | WS_GROUP | WS_TABSTOP, M + 16, y, 64, 22, id, lt);
	    std::string fn = vr_res ({"SkyList", res, "value"});
	    if (fn.empty())
		fn = std::string (xehost().privateDir()) + "/" + def;
	    vw_control (hwnd, L"EDIT", fn.c_str(), ED | WS_GROUP, M + 84, y, 100, 22, id + 1, ft);
	    keep ({"SkyList", res, "value"}, hwnd, id + 1);
	    y += RH;
	};
	file (SL_EDB, ".edb:", "Save list in edb format", "EdbFilename", "skylist.edb", "Name of .edb file to create");
	file (SL_TEXT, "Text:", "Save list in a format suitable for printing", "TextFilename", "skylist.txt", "Name of text file to create");
	bool txt = vr_flag ({"SkyList", "Text", "set"});
	set (hwnd, SL_TEXT, txt);
	set (hwnd, SL_EDB, !txt);
	keep ({"SkyList", "Text", "set"}, hwnd, SL_TEXT);

	y += 4;
	vw_control (hwnd, L"STATIC", "Pick sort keys in desired order:", LB, M, y, 230, 24, 0, NULL);
	vw_control (hwnd, L"BUTTON", "Clear", PB, M + 240, y, 70, 24, SL_CLEAR, "Start key selection over");
	vw_control (hwnd, L"BUTTON", "Undo", PB, M + 316, y, 70, 24, SL_UNDO, "Undo last key pick");
	y += 30;
	int nrows = (objlist_nkeys - 1)/NCOLS + 1, cw = (W - 2*M)/NCOLS;
	for (int i = 0; i < objlist_nkeys; i++) {
	    int cx = M + i/nrows*cw, cy = y + i%nrows*26;
	    vw_control (hwnd, L"EDIT", "", WS_BORDER | ES_CENTER | ES_READONLY, cx, cy, 28, 22, SL_LABEL + i, "Sort position of this key");
	    vw_control (hwnd, L"BUTTON", objlist_keys[i].title, PB, cx + 32, cy, cw - 40, 23, SL_KEY + i, "Use this as the next sort key");
	}
	y += nrows*26 + 8;
	vw_control (hwnd, L"STATIC", "List: 0 objects. Set columns with", LB, M, y, 300, 24, SL_COUNT, NULL);
	vw_control (hwnd, L"BUTTON", "Data Table setup...", PB, M + 304, y, 150, 24, SL_SETUP,
	    "Bring up Data Table setup window to change list columns");
	y += 30;
	vw_control (hwnd, L"STATIC", "", SS_OWNERDRAW, M, y, 100, cell (fixed()).cy + 2, SL_HDR, NULL);
	y += cell (fixed()).cy + 4;
	listy = y;
	HWND l = vw_control (hwnd, L"EDIT", "", WS_BORDER | WS_TABSTOP | WS_VSCROLL | WS_HSCROLL | ES_MULTILINE | ES_WANTRETURN |
	    ES_AUTOVSCROLL | ES_AUTOHSCROLL, M, y, 100, 100, SL_LIST, "Button 3 on a line: mark it on the Sky View, or delete it");
	SendMessageW (l, WM_SETFONT, (WPARAM)fixed(), FALSE);
	SendMessageW (l, EM_SETLIMITTEXT, 0, 0);
	SetWindowSubclass (l, listProc, 67, (DWORD_PTR)this);
	y += vr_int ({"SkyList", "List", "rows"}, 10)*cell (fixed()).cy + 24 + 10;
	static const struct { int id; const char *l, *t; } b[] = {{SL_SAVE, "Save", "Write the file chosen above"},
	    {SL_SORT, "Sort", "Rebuild the list with new settings"}, {SL_CLOSE, "Close", "Close this window"}, {SL_HELP, "Help", "Get more info"}};
	for (const auto &i : b)
	    vw_control (hwnd, L"BUTTON", i.l, PB, M, y, BW, 26, i.id, i.t);
	y += 26 + M + 20;
	sensitive();
	atLeast (W, y);
}

void
SkyListWin::layout (int w, int h)
{
	const int M = 12, BW = 90, S = 20;

	ViewWin::layout (w, h);
	if (!ctl (SL_HELP))
	    return;
	auto wide = [&] (int id) {
	    RECT r;
	    GetWindowRect (ctl (id), &r);
	    MapWindowPoints (NULL, hwnd, (POINT *)&r, 2);
	    SetWindowPos (ctl (id), NULL, 0, 0, std::max (40, w - M - (int)r.left), r.bottom - r.top, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
	};
	wide (SL_EDBFN);
	wide (SL_TEXTFN);
	wide (SL_HDR);
	int by = h - S - M - 26;
	MoveWindow (ctl (SL_LIST), M, listy, std::max (40, w - 2*M), std::max (40, by - 10 - listy), TRUE);
	for (int i = 0; i < 4; i++)
	    MoveWindow (ctl (SL_SAVE + i), (w - 2*M - BW)*i/3 + M, by, BW, 26, TRUE);
}

void
SkyListWin::sensitive ()
{
	EnableWindow (ctl (SL_CLEAR), !order.empty());
	EnableWindow (ctl (SL_UNDO), !order.empty());
}

/* sl_clearlast */
void
SkyListWin::clearlast ()
{
	if (order.empty())
	    return;
	vw_settext (ctl (SL_LABEL + order.back()), "");
	EnableWindow (ctl (SL_KEY + order.back()), TRUE);
	order.pop_back();
	sensitive();
}

/* sl_sort */
void
SkyListWin::sort ()
{
	if (order.empty()) {
	    host_msg (1, "Please pick at least one sort key");
	    return;
	}
	watch ([&] () {
	    ObjListOut o;
	    const std::vector<ObjF> &fs = static_cast<SkyWin *> (skywin())->fieldStars();
	    objlist_make (&mainmodel().now, const_cast<ObjF *> (fs.data()), (int)fs.size(), order, isset (hwnd, SL_EDB), table, o);
	    lines (ctl (SL_LIST), o.text, true);
	    vw_settext (ctl (SL_HDR), o.header);
	    InvalidateRect (ctl (SL_HDR), NULL, TRUE);
	    vw_settext (ctl (SL_COUNT), "List: " + std::to_string (o.n) + " objects. Choose columns with");
	});
}

/* sl_save_cb: the text as it is now, the user may have changed it */
void
SkyListWin::save ()
{
	bool txt = isset (hwnd, SL_TEXT);
	std::string fn = text (hwnd, txt ? SL_TEXTFN : SL_EDBFN);

	if (fn.empty()) {
	    host_msg (1, txt ? "Please enter a text file name." : "Please enter an .edb file name.");
	    return;
	}
	const char *how = appendTo (hwnd, fn, existd (&fn[0], NULL) == 0);
	FILE *fp = how ? fopend (&fn[0], NULL, how) : NULL;
	if (!fp)
	    return;
	std::string t = text (hwnd, SL_LIST);
	t.erase (std::remove (t.begin(), t.end(), '\r'), t.end());
	fwrite (t.data(), 1, t.size(), fp);
	fclose (fp);
}

/* sl_info_eh: the object on the line at x, y */
void
SkyListWin::pick (int x, int y)
{
	HWND l = ctl (SL_LIST);
	RECT r;

	SendMessageW (l, EM_GETRECT, 0, (LPARAM)&r);
	/* EM_CHARFROMPOS knows only the first 64 K */
	LRESULT line = SendMessageW (l, EM_GETFIRSTVISIBLELINE, 0, 0) + std::max (0, y - (int)r.top)/cell (fixed()).cy;
	if (line >= SendMessageW (l, EM_GETLINECOUNT, 0, 0))
	    return;
	LRESULT at = SendMessageW (l, EM_LINEINDEX, (WPARAM)line, 0), next = SendMessageW (l, EM_LINEINDEX, (WPARAM)line + 1, 0);
	if (next < 0)
	    next = GetWindowTextLengthW (l);
	WORD buf[1024];
	buf[0] = 1023;
	LRESULT n = SendMessageW (l, EM_GETLINE, (WPARAM)line, (LPARAM)buf);
	std::string s, name;
	for (LRESULT i = 0; i < n; i++)
	    s += (char)buf[i];		/* Latin-1, as vw_latin() */
	const std::vector<ObjF> &fs = static_cast<SkyWin *> (skywin())->fieldStars();
	int bol;
	Obj *op = objlist_at (s, 0, isset (hwnd, SL_EDB), const_cast<ObjF *> (fs.data()), (int)fs.size(), &bol, name);
	if (!op)
	    return;
	enum { MARK = 1, DEL };
	int id = popup (l, x, y, std::vector<ViewPopLine> {{name, 0, -1}, {"", 0, -1},
	    {"Sky Mark", MARK, -1, {}, "Mark this object on the Sky View"}, {"Delete", DEL, -1, {}, "Delete this object from the list"}});
	if (id == MARK)
	    static_cast<SkyWin *> (skywin())->pointAt (op);
	else if (id == DEL) {
	    SendMessageW (l, EM_SETSEL, (WPARAM)at, next);
	    SendMessageW (l, EM_REPLACESEL, FALSE, (LPARAM)L"");
	}
}

LRESULT
SkyListWin::message (UINT m, WPARAM w, LPARAM l, bool &done)
{
	if (m == WM_DRAWITEM && w == SL_HDR) {	/* the heading, as far to the left as the list is */
	    const DRAWITEMSTRUCT *d = (const DRAWITEMSTRUCT *)l;
	    wchar_t t[1024];
	    HWND e = ctl (SL_LIST);
	    HGDIOBJ of = SelectObject (d->hDC, fixed());
	    FillRect (d->hDC, &d->rcItem, (HBRUSH)SendMessageW (hwnd, WM_CTLCOLORSTATIC, (WPARAM)d->hDC, (LPARAM)d->hwndItem));
	    int n = GetWindowTextW (d->hwndItem, t, 1024);
	    ExtTextOutW (d->hDC, (int)LOWORD (SendMessageW (e, EM_GETMARGINS, 0, 0)) + 2 - GetScrollPos (e, SB_HORZ), 1, ETO_CLIPPED,
										&d->rcItem, t, (UINT)n, NULL);
	    SelectObject (d->hDC, of);
	    done = true;
	    return (TRUE);
	}
	if (m != WM_COMMAND || HIWORD (w) != BN_CLICKED || !l)
	    return (0);
	int id = LOWORD (w);
	done = true;
	if (id >= SL_KEY && id < SL_KEY + objlist_nkeys) {	/* sl_so_cb: can't be used again */
	    order.push_back (id - SL_KEY);
	    vw_settext (ctl (id - SL_KEY + SL_LABEL), std::to_string (order.size()));
	    EnableWindow ((HWND)l, FALSE);
	    sensitive();
	    return (0);
	}
	switch (id) {
	case SL_EDB: case SL_TEXT:
	    set (hwnd, SL_EDB, id == SL_EDB);
	    set (hwnd, SL_TEXT, id == SL_TEXT);
	    break;
	case SL_CLEAR:
	    while (!order.empty())
		clearlast();
	    break;
	case SL_UNDO: clearlast(); break;
	case SL_SAVE: save(); break;
	case SL_SORT: sort(); break;
	case SL_CLOSE: close(); break;
	case SL_SETUP: datawin_setup(); break;
	default: done = false;
	}
	return (0);
}

SkyListWin win;

} // namespace

void
objlist_open ()
{
	win.open();
}

void
objlist_close ()
{
	if (win.hwnd)
	    win.close();
}
