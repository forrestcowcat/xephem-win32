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
/* toolwin_w.cpp: Plot, List and Solve: the windows (63, requested by Forrest Cowcat) of tools_w.h, and
 * the plots themselves (plot_aux.cpp; the graph is data/plotview's).
 */
#include "w32.h"

#include <stdio.h>
#include <stdlib.h>

#include <algorithm>

#include "dlg_w.h"
#include "host.h"
#include "mainmodel.h"
#include "toolscene_w.h"
#include "printwin_w.h"
#include "toolwin_w.h"
#include "tools_w.h"
#include "xedata.h"

using namespace cowkit::motif;
using namespace dlg;

namespace {

const DWORD WSTYLE = WS_POPUP | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN;
enum { ID_SHOW = 100, ID_LOAD, ID_SAVE, ID_CONFIG, ID_SELECT, ID_CREATE, ID_FILE, ID_TITLE, ID_HEAD, ID_LATEX, ID_UNDO,
    ID_ACTIVE, ID_CLEAR, ID_FUNC, ID_FIELDS, ID_COMPILE, ID_ACC, ID_VALUE, ID_GOAL = 200, ID_TAG = 300 };
const int M = 10, RH = 24;		/* margin, height of a row */

void
saved (const std::string &fn)
{
	if (pref_get (PREF_CONFIRM) == PREF_CONFIRMON)
	    host_msg (1, "%s saved", fn.c_str());
}

/* a text field's text with the suffix it needs, there too */
std::string
withSuffix (HWND w, int id, const char *suf)
{
	std::string s = PlotTool::fileName (text (w, id), suf);
	vw_settext (GetDlgItem (w, id), s);
	return (s);
}

bool
exists (const std::string &fn)
{
	return (existd (const_cast<char *>(fn.c_str()), NULL) == 0);
}

/* ---- a plot (plt_da_manage): as many windows as wanted ---- */

enum { PV_CLOSE = 100, PV_FLIPX, PV_FLIPY, PV_GRID, PV_XYR, PV_XJD, PV_PRINT, PV_ANNOT, PV_MOVIE };

class PlotWin : public ViewWin
{
    public:
	PlotWin () : ViewWin ("PlotDisplay", NULL) {}
	void show (const std::string &fn);
	void update (Now *, int) override {}	/* the file is what it is */
	void restyle () override { ViewWin::restyle(); draw(); }
    protected:
	void create (void) override;
	void command (int id) override;
	void popdown (void) override { s->close(); }
    private:
	std::unique_ptr<PlotScene> s;
	void draw (void);
};

void
PlotWin::create ()
{
	s = std::make_unique<PlotScene>();
	std::vector<ViewMenu> m = {
	    {"&Control", {
		{"&Print...", "Print this plot", PV_PRINT, NULL, 0, 0},
		{"&User annotation...", "Open window to create and manage your own annotation", VW_ANNOT, NULL, 0, 0},
		{"Add to &movie...\tCtrl+M", "Add this plot to the movie loop", VW_MOVIE, NULL, 0, 0},
		{NULL, NULL, 0, NULL, 0, 0},
		{"&Close", "Close this plot display", PV_CLOSE, NULL, 0, 0}}},
	    {"&View", {
		{"Flip &X", "Flip left-to-right", PV_FLIPX, &s->flipx, 0, 0},
		{"Flip &Y", "Flip top-to-bottom", PV_FLIPY, &s->flipy, 0, 0},
		{"&Grid", "Overlay plot with calibrated grid", PV_GRID, &s->grid, 0, 0},
		{"Show X-Axis Years as &Dates", "Assume ordinate values are decimal years and display as dates", PV_XYR, &s->xyr, 0, 0},
		{"Show X-Axis &JDs as Dates", "Assume ordinate values are Julian dates and display as dates", PV_XJD, &s->xjd, 0, 0}}},
	};
	makeWindow ("xephem Plot", m, 420, 440);

	win32::DrawingAreaCallbacks cb;
	cb.resize = [this] (int, int) { draw(); };
	cb.input = [this] (const win32::DrawingInput &e) {
	    if (e.type == win32::DrawingInput::Motion && s->coords (e.x, e.y))
		win32::drawingAreaShow (area);
	};
	mapname = "PlotMap";
	moviestamp = false;
	makeBody (NULL, NULL, &s->main, cb);
	fitArea (vr_int ({"PlotMap", "width"}, 350), vr_int ({"PlotMap", "height"}, 350));
}

void
PlotWin::show (const std::string &fn)
{
	if (!hwnd)
	    create();
	if (!s->open (fn))
	    return;			/* fopend has told the user */
	open();
	SetWindowTextW (hwnd, vw_latin ("xephem Plot of `" + fn + "'").c_str());
	stamp (fn);
	draw();
}

/* plt_drawall */
void
PlotWin::draw ()
{
	std::string err;

	if (!isUp())
	    return;
	if (!s->draw (err)) {
	    close();			/* had trouble, so done with this one */
	    host_msg (1, "%s", err.c_str());
	    host_msg (0, "Error plotting `%s'", s->file.c_str());
	    return;
	}
	win32::drawingAreaShow (area);
}

void
PlotWin::command (int id)
{
	if (id == PV_PRINT) {		/* 67 */
	    print_ask ("Plot", [this] (PSOut &out) { s->print (out); });
	    return;
	}
	if (id == PV_CLOSE) {
	    close();
	    return;
	}
	/* honor this, and toggle off the other if on */
	if (id == PV_XYR && s->xyr)
	    s->xjd = 0;
	if (id == PV_XJD && s->xjd)
	    s->xyr = 0;
	checks();
	draw();
}

/* ---- Plot ---- */

HWND plot, plotrows, plotprompt;
std::vector<PlotWin *> plotwins;	/* kept for the next ones when closed */

/* the pairs, and what to do next */
void
plotShow (void)
{
	PlotTool &t = plottool();

	if (!plot)
	    return;
	set (plot, ID_SELECT, t.select);
	set (plot, ID_CREATE, t.ison());
	EnableWindow (GetDlgItem (plot, ID_UNDO), t.select);
	vw_settext (plotprompt, !t.select ? "" : t.onY ? "Choose field for Y .." : "Choose field for X ..");
	vw_settext (GetDlgItem (plot, ID_TITLE), t.title);

	std::vector<PlotTool::Line> l = t.lines;
	if (t.select)
	    l.push_back (t.next);
	SendMessageW (plotrows, WM_SETREDRAW, FALSE, 0);
	SendMessageW (plotrows, WM_VSCROLL, SB_THUMBPOSITION, 0);
	rowsClear (plotrows);
	RECT r;
	GetClientRect (plotrows, &r);
	int c = (r.right - 80)/2, y = 0;
	for (size_t i = 0; i < l.size(); i++, y += RH) {
	    vw_control (plotrows, L"EDIT", l[i].tag.c_str(), ED, 0, y + 1, 68, 21, ID_TAG + (int)i, NULL);
	    vw_control (plotrows, L"STATIC", l[i].xn.c_str(), LB, 76, y, c, RH, 0, NULL);
	    vw_control (plotrows, L"STATIC", l[i].yn.c_str(), LB, 80 + c, y, c, RH, 0, NULL);
	}
	rowsHeight (plotrows, y);
	SendMessageW (plotrows, WM_SETREDRAW, TRUE, 0);
	RedrawWindow (plotrows, NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
}

/* the texts typed in the window, for the tool */
void
plotTexts (void)
{
	PlotTool &t = plottool();

	t.title = text (plot, ID_TITLE);
	for (size_t i = 0; i <= t.lines.size(); i++)
	    if (HWND e = GetDlgItem (plotrows, ID_TAG + (int)i))
		(i < t.lines.size() ? t.lines[i] : t.next).tag = text (e);
}

/* plt_show_cb */
void
plotDisplay (const std::string &fn)
{
	/* turn off plotting, if on, to make sure file is complete */
	plottool().turnOff();
	set (plot, ID_CREATE, false);
	for (PlotWin *p : plotwins)
	    if (!p->isUp()) {
		p->show (fn);
		return;
	    }
	plotwins.push_back (new PlotWin);
	plotwins.back()->show (fn);
}

void
plotCmd (int id, int code)
{
	PlotTool &t = plottool();
	std::string fn;

	if (code == EN_CHANGE && (id == ID_TITLE || id >= ID_TAG)) {
	    if (GetFocus() == GetDlgItem (id == ID_TITLE ? plot : plotrows, id))
		plotTexts();
	    return;
	}
	if (id == ID_SHOW || id == ID_LOAD) {
	    fn = filesChosen (GetDlgItem (plot, id), code, {id == ID_SHOW ? ".plt" : ".ptc"});
	    if (!fn.empty() && id == ID_SHOW)
		plotDisplay (fn);
	    else if (!fn.empty())
		(void) t.load (fn);
	    return;
	}
	if (code != BN_CLICKED)
	    return;
	switch (id) {
	case ID_SAVE:			/* plt_savecfg_cb */
	    fn = withSuffix (plot, ID_CONFIG, ".ptc");
	    if (t.save (fn))
		saved (fn);
	    break;
	case ID_SELECT:
	    t.setSelect (isset (plot, ID_SELECT));
	    break;
	case ID_CREATE:			/* plt_active_cb */
	    if (!isset (plot, ID_CREATE)) {
		t.turnOff();
		break;
	    }
	    t.setSelect (false);
	    if (t.lines.empty())
		host_msg (1, "Please select at least one pair of values to plot");
	    else {
		fn = withSuffix (plot, ID_FILE, ".plt");
		if (const char *how = appendTo (plot, fn, exists (fn)))
		    (void) t.turnOn (fn, how);
	    }
	    set (plot, ID_CREATE, t.ison());
	    break;
	case ID_UNDO:
	    t.undo();
	    break;
	case IDCANCEL:
	    SendMessageW (plot, WM_CLOSE, 0, 0);
	    break;
	}
}

/* what the three windows' procedures have in common */
VWProc
toolProc (void (*cmd) (int, int), bool *up)
{
	return ([cmd, up] (HWND, UINT m, WPARAM w, LPARAM, bool &done) -> LRESULT {
	    if (m == WM_COMMAND) {
		cmd (LOWORD (w), HIWORD (w));
		done = true;
	    } else if (m == WM_SHOWWINDOW)
		*up = w != 0;
	    return (0);
	});
}

/* a row: a button or label left, a field right; returns the field */
HWND
pair (HWND w, int y, int W, const wchar_t *cls, const char *label, DWORD style, int id, const char *tip, int fid,
    const std::string &val, const char *ftip)
{
	vw_control (w, cls, label, style, M, y, 140, 22, id, tip);
	return (vw_control (w, L"EDIT", val.c_str(), ED, M + 146, y, W - 2*M - 146, 22, fid, ftip));
}

void
makePlot (void)
{
	const int W = 420;
	int y = M;

	plot = vw_window (w32_main, "xephem Plot tool", WSTYLE, W, 100, toolProc (plotCmd, &plottool().up));
	auto files = [&] (const char *label, int id, const char *tip) {
	    vw_control (plot, L"STATIC", label, LB, M, y, 140, 22, 0, NULL);
	    filesBox (plot, M + 146, y, W - 2*M - 146, id, tip);
	    y += RH + 4;
	};
	files ("Show plot file:", ID_SHOW, "Select a plot file to show");
	files ("Load config file:", ID_LOAD, "Select a plot configuration file to load");
	pair (plot, y, W, L"BUTTON", "Save config file:", PB, ID_SAVE, "Save current plot definition to file", ID_CONFIG,
	    vr_res ({"Plot", "ConfigFile", "value"}, "myconfig.ptc"), "Enter name of file in which to save current plot definition");
	keep ({"Plot", "ConfigFile", "value"}, plot, ID_CONFIG);
	y += RH + 4;
	vw_control (plot, L"BUTTON", "Select fields to plot", CB, M, y, W - 2*M, 22, ID_SELECT, "Build plot functions from selectable buttons");
	y += RH;
	std::string f = vr_res ({"Plot", "PlotFile", "value"});
	pair (plot, y, W, L"BUTTON", "Create plot file:", CB, ID_CREATE, "Selected fields are written to the named file at each Update",
	    ID_FILE, f.empty() ? "myplot.plt" : f, "Enter name of plot file to create");
	y += RH + 4;
	keep ({"Plot", "PlotFile", "value"}, plot, ID_FILE);
	pair (plot, y, W, L"STATIC", "Title:", LB, 0, NULL, ID_TITLE, "", "Enter a title to be written to the file");
	y += RH + 2;
	plotprompt = vw_control (plot, L"STATIC", "", SS_CENTER, M, y, W - 2*M, 18, 0, NULL);
	y += 20;
	int c = (W - 2*M - 80 - 18)/2;
	vw_control (plot, L"STATIC", "Tag", LB, M, y, 60, 18, 0, "Column of tags for each X/Y pair to plot");
	vw_control (plot, L"STATIC", "X", LB, M + 76, y, c, 18, 0, "Column of X fields for each X/Y pair to plot");
	vw_control (plot, L"STATIC", "Y", LB, M + 80 + c, y, c, 18, 0, "Column of Y fields for each X/Y pair to plot");
	y += 20;
	plotrows = rows (plot, M, y, W - 2*M, 6*RH);
	y += 6*RH + 8;
	vw_control (plot, L"BUTTON", "Close", PB, W/2 - 149, y, 90, 26, IDCANCEL, "Close this dialog (but continue plotting if active)");
	vw_control (plot, L"BUTTON", "Undo", PB, W/2 - 45, y, 90, 26, ID_UNDO, "Undo last choice");
	helpButton (plot, W/2 + 59, y, 90, 26, "Plot");
	vw_fit (plot, W, y + 26 + M);
	place (plot, "Plot");
	plottool().changed = plotShow;
	plotShow();
}

/* ---- List ---- */

HWND list, listrows, listprompt;

void
listShow (void)
{
	ListTool &t = listtool();

	if (!list)
	    return;
	set (list, ID_SELECT, t.select);
	set (list, ID_CREATE, t.ison());
	set (list, ID_HEAD, t.headings);
	set (list, ID_LATEX, t.latex);
	EnableWindow (GetDlgItem (list, ID_UNDO), t.select);
	vw_settext (listprompt, t.select ? "Choose field for next column..." : "");
	vw_settext (GetDlgItem (list, ID_TITLE), t.title);
	std::wstring all;
	SendMessageW (listrows, LB_RESETCONTENT, 0, 0);
	for (const ListTool::Field &f : t.fields)
	    SendMessageW (listrows, LB_ADDSTRING, 0, (LPARAM)vw_latin (f.name).c_str());
	SendMessageW (listrows, LB_SETTOPINDEX, t.fields.empty() ? 0 : (WPARAM)(t.fields.size() - 1), 0);
}

void
listCmd (int id, int code)
{
	ListTool &t = listtool();
	std::string fn;

	if (id == ID_TITLE) {
	    if (code == EN_CHANGE && GetFocus() == GetDlgItem (list, id))
		t.title = text (list, id);
	    return;
	}
	if (id == ID_LOAD) {
	    fn = filesChosen (GetDlgItem (list, id), code, {".lsc"});
	    if (!fn.empty())
		(void) t.load (fn);
	    return;
	}
	if (code != BN_CLICKED)
	    return;
	switch (id) {
	case ID_SAVE:
	    fn = withSuffix (list, ID_CONFIG, ".lsc");
	    if (t.save (fn))
		saved (fn);
	    break;
	case ID_SELECT:
	    t.setSelect (isset (list, ID_SELECT));
	    break;
	case ID_CREATE:			/* lst_activate_cb */
	    if (!isset (list, ID_CREATE)) {
		t.turnOff();
		break;
	    }
	    t.setSelect (false);
	    if (t.fields.empty())
		host_msg (1, "Please select at least one field to list");
	    else {
		fn = text (list, ID_FILE);
		std::string p = std::string (xehost().privateDir()) + "/" + fn;
		if (const char *how = appendTo (list, fn, existsh (&p[0]) == 0))
		    (void) t.turnOn (fn, how);
	    }
	    set (list, ID_CREATE, t.ison());
	    break;
	case ID_HEAD:
	    t.headings = isset (list, id);
	    break;
	case ID_LATEX:
	    t.latex = isset (list, id);
	    break;
	case ID_UNDO:
	    t.undo();
	    break;
	case IDCANCEL:
	    SendMessageW (list, WM_CLOSE, 0, 0);
	    break;
	}
}

void
makeList (void)
{
	const int W = 380;
	int y = M;

	list = vw_window (w32_main, "xephem List tool", WSTYLE, W, 100, toolProc (listCmd, &listtool().up));
	vw_control (list, L"STATIC", "Load config file:", LB, M, y, 140, 22, 0, NULL);
	filesBox (list, M + 146, y, W - 2*M - 146, ID_LOAD, "Select a list configuration file to load");
	y += RH + 4;
	pair (list, y, W, L"BUTTON", "Save config file:", PB, ID_SAVE, "Save current list definition to file", ID_CONFIG,
	    vr_res ({"List", "ConfigFile", "value"}, "myconfig.lsc"), "Enter name of file in which to save current list definition");
	y += RH + 4;
	keep ({"List", "ConfigFile", "value"}, list, ID_CONFIG);
	auto check = [&] (const char *l, int in, int id, const char *tip) {
	    vw_control (list, L"BUTTON", l, CB, M + in, y, W - 2*M - in, 22, id, tip);
	    y += RH;
	};
	check ("Select fields to list", 0, ID_SELECT, "When on, data fields eligible for listing are selectable buttons");
	check ("Create list file", 0, ID_CREATE, "When on, selected fields are written to the named file at each main Update");
	check ("Include column headings", 18, ID_HEAD, "Whether file format will include a heading over each column");
	check ("List in LaTeX format", 18, ID_LATEX, "Whether to separate columns with `&' and end lines with `\\\\'");
	std::string f = vr_res ({"List", "Filename", "value"});
	pair (list, y, W, L"STATIC", "Name:", LB, 0, NULL, ID_FILE, f.empty() ? "mylist.txt" : f, "Enter name of file to create with list");
	y += RH + 4;
	keep ({"List", "Filename", "value"}, list, ID_FILE);
	pair (list, y, W, L"STATIC", "Title:", LB, 0, NULL, ID_TITLE, "", "Enter a title to be written to the file");
	y += RH + 2;
	listprompt = vw_control (list, L"STATIC", "", SS_CENTER, M, y, W - 2*M, 18, 0, NULL);
	y += 20;
	listrows = vw_control (list, L"LISTBOX", "", WS_BORDER | WS_VSCROLL | LBS_NOSEL | LBS_NOINTEGRALHEIGHT, M, y, W - 2*M, 110, 0,
	    "The columns, in this order");
	y += 118;
	vw_control (list, L"BUTTON", "Close", PB, W/2 - 149, y, 90, 26, IDCANCEL, "Close this dialog (but continue listing if active)");
	vw_control (list, L"BUTTON", "Undo", PB, W/2 - 45, y, 90, 26, ID_UNDO, "Undo last column choice");
	helpButton (list, W/2 + 59, y, 90, 26, "Listing");
	vw_fit (list, W, y + 26 + M);
	place (list, "List");
	listtool().changed = listShow;
	listShow();
}

/* ---- Solve ---- */

HWND solve, errs_w, value_w;

void
solveShow (void)
{
	SolveTool &t = solvetool();

	if (!solve)
	    return;
	set (solve, ID_ACTIVE, t.active);
	set (solve, ID_FIELDS, t.fields);
	for (int i = 0; i < SolveTool::NGOALS; i++)
	    set (solve, ID_GOAL + i, i == t.goal);
	vw_settext (errs_w, t.errs);
	vw_settext (value_w, t.value);
	EnableWindow (value_w, fieldhub().selectingSolve());
	if (text (solve, ID_ACC) != t.acc)
	    vw_settext (GetDlgItem (solve, ID_ACC), t.acc);
	HWND f = GetDlgItem (solve, ID_FUNC);
	if (text (f) != t.func)
	    lines (f, t.func, true);
}

/* Return in the function compiles it (as Motif's); Tab goes on */
LRESULT CALLBACK
funcProc (HWND h, UINT m, WPARAM w, LPARAM l, UINT_PTR, DWORD_PTR)
{
	if (m == WM_KEYDOWN && w == VK_RETURN && !(GetKeyState (VK_SHIFT) < 0)) {
	    PostMessageW (GetParent (h), WM_COMMAND, MAKEWPARAM (ID_COMPILE, BN_CLICKED), 0);
	    return (0);
	}
	if (m == WM_CHAR && w == '\r' && !(GetKeyState (VK_SHIFT) < 0))
	    return (0);
	return (DefSubclassProc (h, m, w, l));
}

void
solveCmd (int id, int code)
{
	SolveTool &t = solvetool();
	std::string fn;

	if (id == ID_LOAD) {
	    fn = filesChosen (GetDlgItem (solve, id), code, {".svc"});
	    if (!fn.empty())
		(void) t.load (fn);
	    return;
	}
	if (id == ID_FUNC || id == ID_ACC) {
	    if (code == EN_CHANGE) {
		std::string s = text (solve, id);
		std::string &v = id == ID_FUNC ? t.func : t.acc;
		if (s != v) {
		    v = s;
		    if (id == ID_FUNC) {
			t.errs = "New function not compiled";
			vw_settext (errs_w, t.errs);
		    }
		}
	    }
	    return;
	}
	if (code != BN_CLICKED)
	    return;
	if (id >= ID_GOAL && id < ID_GOAL + SolveTool::NGOALS) {
	    if (!isset (solve, id))
		t.setGoal (id - ID_GOAL);
	    return;
	}
	switch (id) {
	case ID_ACTIVE:
	    t.setActive (isset (solve, id));
	    break;
	case ID_CLEAR:
	    vw_settext (GetDlgItem (solve, ID_FUNC), "");
	    break;
	case ID_FIELDS:
	    t.setFields (isset (solve, id));
	    break;
	case ID_COMPILE:
	    t.compile();
	    break;
	case ID_SAVE:
	    fn = withSuffix (solve, ID_CONFIG, ".svc");
	    if (t.save (fn))
		saved (fn);
	    break;
	case ID_VALUE:
	    fieldhub().solveSelected();
	    break;
	case IDCANCEL:
	    SendMessageW (solve, WM_CLOSE, 0, 0);
	    break;
	}
}

void
makeSolve (void)
{
	const int W = 400;
	int y = M;
	SolveTool &t = solvetool();

	solve = vw_window (w32_main, "xephem Solver", WSTYLE, W, 100, toolProc (solveCmd, &t.up));
	auto line = [&] () {
	    vw_control (solve, L"STATIC", "", SS_ETCHEDHORZ, M, y + 3, W - 2*M, 2, 0, NULL);
	    y += 10;
	};
	vw_control (solve, L"BUTTON", "Solver is Active", CB, M, y, W - 2*M, 22, ID_ACTIVE,
	    "When on, solver controls Main's step size and searches for goal");
	y += RH;
	line();
	vw_control (solve, L"STATIC", "Function:", LB, M, y, 140, 24, 0, NULL);
	vw_control (solve, L"BUTTON", "Clear", PB, W - M - 80, y, 80, 24, ID_CLEAR, "Empty the function");
	y += 28;
	HWND f = vw_control (solve, L"EDIT", "", WS_BORDER | WS_TABSTOP | WS_VSCROLL | ES_MULTILINE | ES_WANTRETURN, M, y, W - 2*M, 86, ID_FUNC,
	    "Function to solve: enter fields manually, or via buttons");
	SetWindowSubclass (f, funcProc, 1, 0);
	y += 90;
	errs_w = vw_control (solve, L"STATIC", " ", SS_CENTER | SS_NOPREFIX, M, y, W - 2*M, 18, 0, "Result from compiling the search Function");
	y += 20;
	vw_control (solve, L"BUTTON", "Enable field buttons", CB, M, y, 200, 24, ID_FIELDS,
	    "When on, data fields eligible for use in Function are selectable buttons");
	vw_control (solve, L"BUTTON", "Compile", BS_DEFPUSHBUTTON | WS_TABSTOP, W - M - 80, y, 80, 24, ID_COMPILE, "Press to compile the Function");
	y += 28;
	line();
	vw_control (solve, L"STATIC", "Load file:", LB, M, y, 140, 22, 0, NULL);
	filesBox (solve, M + 146, y, W - 2*M - 146, ID_LOAD, "Select existing solver file to load");
	y += RH + 4;
	pair (solve, y, W, L"BUTTON", "Save to:", PB, ID_SAVE, "Save search function and settings to file named at right", ID_CONFIG,
	    vr_res ({"Solve", "ConfigFile", "value"}, "mysolver.svc"), "File name in which to save search function");
	keep ({"Solve", "ConfigFile", "value"}, solve, ID_CONFIG);
	y += RH + 4;
	line();
	vw_control (solve, L"STATIC", "Goal:", LB, M, y, W - 2*M, 18, 0, NULL);
	y += 20;
	for (int i = 0; i < SolveTool::NGOALS; i++)
	    vw_control (solve, L"BUTTON", SolveTool::goals[i].title, RB | (i == 0 ? WS_GROUP : 0), M + 18 + (i%2)*170, y + i/2*RH, 160, 22,
		ID_GOAL + i, SolveTool::goals[i].tip);
	y += 2*RH;
	line();
	pair (solve, y, W, L"STATIC", "Desired accuracy:", LB | WS_GROUP, 0, NULL, ID_ACC, t.acc, "Set desired time accuracy of solution, hours");
	y += RH + 4;
	vw_control (solve, L"STATIC", "Current value:", LB, M, y, 140, 24, 0, NULL);
	value_w = vw_control (solve, L"BUTTON", "0.0", PB | WS_DISABLED, M + 146, y, W - 2*M - 146, 24, ID_VALUE,
	    "Value of Function evaluated at current time");
	y += 30;
	vw_control (solve, L"BUTTON", "Close", PB, W/2 - 98, y, 90, 26, IDCANCEL, "Close this dialog (but continue solving if active)");
	helpButton (solve, W/2 + 8, y, 90, 26, "Search");
	vw_fit (solve, W, y + 26 + M);
	place (solve, "Solve");

	t.insert = [] (const std::string &s) {
	    HWND e = GetDlgItem (solve, ID_FUNC);
	    SendMessageW (e, EM_REPLACESEL, TRUE, (LPARAM)vw_latin (s).c_str());
	    /* move the focus right back so the insertion point remains visible */
	    SetForegroundWindow (solve);
	    SetFocus (e);
	};
	t.again = [] () {
	    mainmodel().redraw (1);
	    (void) solvetool().eval (mainmodel().now.n_mjd, NULL);
	};
	t.changed = solveShow;
	fieldhub().modeChanged.push_back (solveShow);
	solveShow();
}

} // namespace

void
plot_open ()
{
	if (!plot)
	    makePlot();
	raise (plot);
}

void
list_open ()
{
	if (!list)
	    makeList();
	raise (list);
}

void
solve_open ()
{
	if (!solve)
	    makeSolve();
	raise (solve);
}

/* ---- progress.cpp ---- */

static HWND meter, meterbar, metertext;

void
progress_open ()
{
	if (!meter) {
	    meter = vw_window (w32_main, "xephem Progress", WS_POPUP | WS_CAPTION | WS_SYSMENU, 260, 90,
		[] (HWND, UINT m, WPARAM w, LPARAM, bool &) -> LRESULT {
		    if (m == WM_COMMAND && LOWORD (w) == IDCANCEL)
			ShowWindow (meter, SW_HIDE);
		    return (0);
		});
	    meterbar = vw_control (meter, PROGRESS_CLASSW, "", 0, 10, 10, 240, 20, 0,
		"Progress bar moves left to right to show 0 .. 100% complete");
	    metertext = vw_control (meter, L"STATIC", "0%", SS_CENTER, 10, 34, 240, 18, 0, "Percentage complete and time remaining");
	    vw_control (meter, L"BUTTON", "Close", PB, 90, 56, 80, 24, IDCANCEL, "Close this dialog");
	    place (meter, "Progress");
	}
	raise (meter);
}

/* show_progress; also in the main window's status line */
void
w32_progress (int p)
{
	static int last = 100, p0;
	static ULONGLONG t0;
	char buf[64] = "";
	bool on = p >= 0;

	p = on ? std::min (p, 100) : 0;
	/* new run when new percentage is less than prev (or first time) */
	if (p < last) {
	    t0 = GetTickCount64();
	    p0 = p;
	} else if (p == last) {
	    if (!on)
		w32_status_done();	/* 72: progressBegin's, when the last was 0 */
	    return;
	}
	last = p;
	int s = (int)((GetTickCount64() - t0)/1000);
	if (p - p0 >= 5 && s >= 5) {		/* minimum before estimating */
	    int dt = (100 - p)*s/(p - p0);
	    snprintf (buf, sizeof(buf), "%3d%%  %3d:%02d", p, dt/60, dt%60);
	} else
	    snprintf (buf, sizeof(buf), "%d%%", p);
	if (meter && IsWindowVisible (meter)) {
	    SendMessageW (meterbar, PBM_SETPOS, (WPARAM)p, 0);
	    vw_settext (metertext, buf);
	    UpdateWindow (meterbar);
	    UpdateWindow (metertext);
	}
	if (on && p > 0 && p < 100)
	    w32_status ((std::string ("Working... ") + buf).c_str());
	else
	    w32_status_done();
}
