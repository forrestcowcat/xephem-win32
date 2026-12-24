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
/* obswin_w.cpp: Tools > Observers log book, 67, requested by Forrest Cowcat: obslog.cpp's two windows; the
 * fields, the file and the listing are data/obslog's.  The user's fields and the notes are right of the
 * others, not below them: the window then fits on a laptop's screen.
 */
#include "w32.h"

#include <algorithm>

#include "host.h"
#include "mainmodel.h"
#include "obslog.h"
#include "xedata.h"
#include "dlg_w.h"
#include "toolwin_w.h"
#include "skywin_w.h"

using namespace dlg;

namespace {

enum { OL_CLOSE = 100, OL_LIST, OL_ADD, OL_HELP, OL_NOTES, OL_NL, OL_NS, OL_SEP, OL_K = 200, OL_L = 240, OL_S = 280, OL_V = 320 };
enum { LL_SAVE = 100, LL_FN, LL_CLOSE, LL_LIST };
const int M = 12;

ObsLog olog;

/* the list of entries */
class LogListWin : public ViewWin
{
    public:
	LogListWin () : ViewWin ("LogList", NULL) {}
	void update (Now *, int) override {}
	void newdb (int) override {}
	void show (const std::string &txt)
	{
	    open();
	    lines (GetDlgItem (hwnd, LL_LIST), txt, true);
	}
    protected:
	void create (void) override;
	void layout (int w, int h) override;
	LRESULT message (UINT m, WPARAM w, LPARAM l, bool &done) override;
    private:
	void save (void);
	void pick (int y);
	static LRESULT CALLBACK listProc (HWND, UINT, WPARAM, LPARAM, UINT_PTR, DWORD_PTR);
};

LRESULT CALLBACK
LogListWin::listProc (HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR data)
{
	if (m == WM_RBUTTONDOWN || m == WM_CONTEXTMENU)
	    return (0);
	if (m == WM_RBUTTONUP) {
	    ((LogListWin *)(intptr_t)data)->pick ((short)HIWORD (l));
	    return (0);
	}
	if (m == WM_NCDESTROY)
	    RemoveWindowSubclass (h, listProc, id);
	return (DefSubclassProc (h, m, w, l));
}

/* oll_create */
void
LogListWin::create ()
{
	makeWindow ("xephem Observer's log list", {}, 500, 500);
	HWND l = vw_control (hwnd, L"EDIT", "", WS_BORDER | WS_TABSTOP | WS_VSCROLL | WS_HSCROLL | ES_MULTILINE | ES_WANTRETURN |
	    ES_AUTOVSCROLL | ES_AUTOHSCROLL, M, M, 100, 100, LL_LIST, "Button 3 on an entry marks it on the Sky View");
	SendMessageW (l, WM_SETFONT, (WPARAM)fixed(), FALSE);
	SendMessageW (l, EM_SETLIMITTEXT, 0, 0);
	SetWindowSubclass (l, listProc, 67, (DWORD_PTR)this);
	vw_control (hwnd, L"BUTTON", "Save:", PB, M, 0, 70, 26, LL_SAVE, "Write this list to the file named at right");
	HWND f = vw_control (hwnd, L"EDIT", vr_res ({"LogList", "filename", "value"}).c_str(), ED, M + 78, 0, 100, 24, LL_FN, "Name of file to create");
	returnPresses (f, LL_SAVE);
	keep ({"LogList", "filename", "value"}, f);
	vw_control (hwnd, L"BUTTON", "Close", PB, 0, 0, 80, 26, LL_CLOSE, "Close this window");
	RECT r;
	GetClientRect (hwnd, &r);
	layout (r.right, r.bottom);
}

void
LogListWin::layout (int w, int h)
{
	ViewWin::layout (w, h);
	if (!GetDlgItem (hwnd, LL_CLOSE))
	    return;
	int y = h - 20 - 8 - 26;
	MoveWindow (GetDlgItem (hwnd, LL_LIST), M, M, std::max (40, w - 2*M), std::max (40, y - 10 - M), TRUE);
	MoveWindow (GetDlgItem (hwnd, LL_SAVE), M, y, 70, 26, TRUE);
	MoveWindow (GetDlgItem (hwnd, LL_FN), M + 78, y + 1, std::max (40, w - 2*M - 78 - 92), 24, TRUE);
	MoveWindow (GetDlgItem (hwnd, LL_CLOSE), w - M - 80, y, 80, 26, TRUE);
}

/* oll_save_cb */
void
LogListWin::save ()
{
	std::string fn = text (hwnd, LL_FN);

	if (fn.empty()) {
	    host_msg (1, "Please enter a file name");
	    return;
	}
	if (existd (&fn[0], NULL) == 0 && confirm() && ask (hwnd, fn + " exists:\nOverwrite?", {"Yes - overwrite", "No - cancel"}) != 0)
	    return;
	FILE *fp = fopend (&fn[0], NULL, "w");
	if (!fp)
	    return;
	std::string t = text (hwnd, LL_LIST);
	t.erase (std::remove (t.begin(), t.end(), '\r'), t.end());
	fwrite (t.data(), 1, t.size(), fp);
	bool bad = ferror (fp) != 0;
	bad = fclose (fp) != 0 || bad;
	if (bad)
	    host_msg (1, "%s:\n%s", fn.c_str(), syserrstr());
	else
	    host_msg (1, "Wrote %s", fn.c_str());
}

/* oll_info_eh: the entry at y */
void
LogListWin::pick (int y)
{
	HWND l = GetDlgItem (hwnd, LL_LIST);
	RECT r;
	Obj o;

	SendMessageW (l, EM_GETRECT, 0, (LPARAM)&r);
	int line = (int)SendMessageW (l, EM_GETFIRSTVISIBLELINE, 0, 0) + std::max (0, y - (int)r.top)/(int)cell (fixed()).cy;
	if (olog.at (line, &mainmodel().now, o))
	    static_cast<SkyWin *> (skywin())->pointAt (&o);
}

LRESULT
LogListWin::message (UINT m, WPARAM w, LPARAM l, bool &done)
{
	if (m != WM_COMMAND || HIWORD (w) != BN_CLICKED || !l)
	    return (0);
	done = true;
	if (LOWORD (w) == LL_SAVE)
	    save();
	else if (LOWORD (w) == LL_CLOSE)
	    close();
	else
	    done = false;
	return (0);
}

LogListWin listwin;

class LogWin : public ViewWin
{
    public:
	LogWin () : ViewWin ("Logbook", NULL) {}
	void update (Now *, int) override {}
	void newdb (int) override {}
	void setObj (Obj *op);
    protected:
	void create (void) override;
	void layout (int w, int h) override;
	LRESULT message (UINT m, WPARAM w, LPARAM l, bool &done) override;
    private:
	void fetch (void);
};

const int LW = 60 + 100, TW = 170, COL = LW + TW, GAP = 24, RH = 23;	/* K, L, S and the label; text field; both */

/* ol_create, ol1row */
void
LogWin::create ()
{
	const int W = 2*M + 2*COL + GAP;
	int x = M, y = M, maxy = 0;

	makeWindow ("xephem Observer's log", {}, W, 100);
	vw_help (hwnd, OL_HELP, "ObsLog");
	for (int i = 0; i < LOG_NFLDS; i++) {
	    const LogField &f = logfields[i];
	    if (f.justlabel) {
		if (i) {			/* the user's: the second column */
		    maxy = y;
		    x += COL + GAP;
		    y = M;
		}
		static const struct { const char *l, *t; } h[] = {{"K", "Select one field as the sort key for listings"},
		    {"L", "Select the fields to be listed in a search result."},
		    {"S", "Select the fields to match for searching. Prefix numerical fields with < or >, other fields can use glob patterns"}};
		for (int k = 0; k < 3; k++)
		    vw_control (hwnd, L"STATIC", h[k].l, SS_CENTER | SS_NOPREFIX | SS_NOTIFY, x + k*20, y, 16, 20, 0, h[k].t);
		vw_control (hwnd, L"STATIC", f.label, LB, x + 60, y, COL - 60, 20, 0, NULL);
		y += RH;
		continue;
	    }
	    vw_control (hwnd, L"BUTTON", "", CB, x, y + 2, 16, 16, OL_K + i, "Sort by this field");
	    vw_control (hwnd, L"BUTTON", "", CB, x + 20, y + 2, 16, 16, OL_L + i, "List this field");
	    vw_control (hwnd, L"BUTTON", "", CB, x + 40, y + 2, 16, 16, OL_S + i, "Match this field");
	    vw_control (hwnd, L"STATIC", f.label, LB, x + 62, y, LW - 62, 21, 0, NULL);
	    vw_control (hwnd, L"EDIT", "", ED, x + LW, y, TW, 21, OL_V + i, NULL);
	    set (hwnd, OL_L + i, vr_flag ({"Logbook", f.tag(), "set"}));
	    keep ({"Logbook", f.tag(), "set"}, hwnd, OL_L + i);
	    y += RH;
	}
	y += 10;
	vw_control (hwnd, L"STATIC", "", SS_ETCHEDHORZ, x, y, COL, 2, 0, NULL);
	y += 10;
	vw_control (hwnd, L"BUTTON", "", CB, x + 20, y + 2, 16, 16, OL_NL, "Include Notes in list");
	vw_control (hwnd, L"BUTTON", "", CB, x + 40, y + 2, 16, 16, OL_NS, "Match notes against given glob pattern");
	vw_control (hwnd, L"STATIC", "Notes:", LB, x + 62, y, 80, 21, 0, NULL);
	y += RH;
	vw_control (hwnd, L"EDIT", "", WS_BORDER | WS_TABSTOP | WS_VSCROLL | ES_MULTILINE | ES_WANTRETURN | ES_AUTOVSCROLL, x, y, COL, maxy - y - 2,
	    OL_NOTES, NULL);
	vw_control (hwnd, L"STATIC", "", SS_ETCHEDHORZ, M, maxy + 8, W - 2*M, 2, OL_SEP, NULL);
	static const struct { int id; const char *l, *t; } b[] = {{OL_ADD, "Add", "Add above fields as a new entry in the log book"},
	    {OL_LIST, "List", "List fields L of all logbook entries matching requirements selected with < > *, sorted by K"},
	    {OL_CLOSE, "Close", "Close this window"}, {OL_HELP, "Help", "Get more info about this window."}};
	int bx = M;
	for (const auto &i : b) {
	    vw_control (hwnd, L"BUTTON", i.l, PB, bx, maxy + 20, 90, 26, i.id, i.t);
	    bx += (W - 2*M - 90)/3;
	}
	atLeast (W, maxy + 20 + 26 + 10 + 20);
}

/* what grows: the notes; the buttons stay at the bottom */
void
LogWin::layout (int w, int h)
{
	ViewWin::layout (w, h);
	HWND n = GetDlgItem (hwnd, OL_NOTES);
	if (!n || !GetDlgItem (hwnd, OL_HELP))
	    return;
	int by = h - 20 - 10 - 26;
	RECT r;
	GetWindowRect (n, &r);
	MapWindowPoints (NULL, hwnd, (POINT *)&r, 2);
	MoveWindow (n, r.left, r.top, std::max (40, w - M - (int)r.left), std::max (30, by - 14 - (int)r.top), TRUE);
	MoveWindow (GetDlgItem (hwnd, OL_SEP), M, by - 8, w - 2*M, 2, TRUE);
	int k = 0;
	for (int id : {OL_ADD, OL_LIST, OL_CLOSE, OL_HELP})
	    MoveWindow (GetDlgItem (hwnd, id), M + k++*(w - 2*M - 90)/3, by, 90, 26, TRUE);
}

/* what the window says, for data/obslog */
void
LogWin::fetch ()
{
	for (int i = 0; i < LOG_NFLDS; i++)
	    if (!logfields[i].justlabel) {
		olog.value[i] = text (hwnd, OL_V + i);
		olog.key[i] = isset (hwnd, OL_K + i);
		olog.listed[i] = isset (hwnd, OL_L + i);
		olog.search[i] = isset (hwnd, OL_S + i);
	    }
	olog.notes = text (hwnd, OL_NOTES);
	olog.notes.erase (std::remove (olog.notes.begin(), olog.notes.end(), '\r'), olog.notes.end());
	olog.listnotes = isset (hwnd, OL_NL);
	olog.searchnotes = isset (hwnd, OL_NS);
}

void
LogWin::setObj (Obj *op)
{
	if (!hwnd)
	    return;
	fetch();
	olog.setObj (&mainmodel().now, op, mainmodel().siteName());
	for (int i = 0; i < LOG_NFLDS; i++)
	    if (!logfields[i].justlabel)
		vw_settext (GetDlgItem (hwnd, OL_V + i), olog.value[i]);
}

LRESULT
LogWin::message (UINT m, WPARAM w, LPARAM l, bool &done)
{
	if (m != WM_COMMAND || HIWORD (w) != BN_CLICKED || !l)
	    return (0);
	int id = LOWORD (w);
	std::string t, msg;
	done = true;
	if (id >= OL_K && id < OL_K + LOG_NFLDS) {
	    /* ol_key_cb: turn all others off, and turn on list for this entry as a convenience */
	    if (isset (hwnd, id)) {
		for (int i = 0; i < LOG_NFLDS; i++)
		    if (!logfields[i].justlabel && OL_K + i != id)
			set (hwnd, OL_K + i, false);
		set (hwnd, id - OL_K + OL_L, true);
	    }
	    return (0);
	}
	switch (id) {
	case OL_CLOSE:
	    close();
	    break;
	case OL_ADD:
	    fetch();
	    (void) olog.add (msg);
	    host_msg (1, "%s", msg.c_str());
	    break;
	case OL_LIST:
	    fetch();
	    if (olog.list (t, msg))
		listwin.show (t);
	    else
		host_msg (1, "%s", msg.c_str());
	    break;
	default:
	    done = false;
	}
	return (0);
}

LogWin logwin;

} // namespace

void
obslog_open ()
{
	logwin.open();
}

bool
obslog_up ()
{
	return (logwin.isUp());
}

void
obslog_set (Obj *op)
{
	logwin.setObj (op);
}
