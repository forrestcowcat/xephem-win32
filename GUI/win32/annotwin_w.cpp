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
/* annotwin_w.cpp: the user annotation's window: annotmenu.cpp for Windows.  68, requested by Forrest
 * Cowcat.  The annotations are data/annot.cpp's and are drawn by the views (annot_w.cpp).  While one is
 * placed, the text and the line are shown over the view (CowKit's drawingAreaOver) where the original draws
 * them with GXxor.
 */
#include "w32.h"	/* first: see there */

#include <string.h>

#include <algorithm>

#include "annot_w.h"
#include "dlg_w.h"
#include "host.h"
#include "mainmodel.h"
#include "movwin_w.h"
#include "toolwin_w.h"

using namespace cowkit::motif;
using namespace dlg;

static const wchar_t aprop[] = L"XEphemAnnotArea";

void
annot_area (HWND area, const char *name)
{
	SetPropW (area, aprop, (HANDLE)(intptr_t)name);
}

namespace {

const int M = 10, RH = 28;
enum { AN_SAVE = 100, AN_FN, AN_LOAD, AN_CLOSE, AN_NEW, AN_HIDEALL, AN_TOGGLE, AN_HELP, AN_ROW = 1000 };
enum { R_PLACE, R_DEL, R_HIDE, R_WIN, R_TEXT, R_ENTER, R_N };	/* in a row: AN_ROW + R_N*i + these */

class AnnotWin : public ViewWin
{
    public:
	AnnotWin () : ViewWin ("Annotation", NULL) {}
	void update (Now *, int) override {}
	void newdb (int) override {}
    protected:
	void create (void) override;
	void layout (int w, int h) override;
	LRESULT message (UINT m, WPARAM w, LPARAM l, bool &done) override;
    private:
	HWND list = NULL;
	bool filling = false;
	void fill (void);			/* a row for each */
	void load (const std::string &fn);
	void save (void);
	void place (int i);
	HWND row (int i, int what) { return (GetDlgItem (list, AN_ROW + R_N*i + what)); }
};

void
redraw ()
{
	mainmodel().redraw (1);
}

/* ano_createshell */
void
AnnotWin::create ()
{
	makeWindow ("xephem Annotation", {}, 430, 250);
	vw_help (hwnd, AN_HELP, "Annotation");
	list = rows (hwnd, M, M, 100, 100);
	vw_control (hwnd, L"BUTTON", "Save to:", PB, M, 0, 80, 26, AN_SAVE, "Save these Annotations to file named at right");
	std::string fn = vr_res ({"Annotation", "File", "value"});
	HWND f = vw_control (hwnd, L"EDIT", fn.empty() ? "annotation.ano" : fn.c_str(), ED, M + 88, 0, 100, 24, AN_FN,
	    "File in which to save above Annotations");
	returnPresses (f, AN_SAVE);
	keep ({"Annotation", "File", "value"}, f);
	vw_control (hwnd, L"STATIC", "Load file:", LB, 0, 0, 60, 26, AN_LOAD + 50, NULL);
	filesBox (hwnd, 0, 0, 120, AN_LOAD, "Select file of annotations to load");
	static const struct { int id; const char *l, *t; } b[] = {{AN_CLOSE, "Close", "Close this window"},
	    {AN_NEW, "New", "Create a new annotation"}, {AN_HIDEALL, "Hide all", "Temporarily hide all existing annotation"},
	    {AN_TOGGLE, "Toggle", "Toggle which annotations are hiding"}, {AN_HELP, "Help", "Get more information about annotation"}};
	for (const auto &e : b)
	    vw_control (hwnd, L"BUTTON", e.l, PB, 0, 0, 74, 26, e.id, e.t);
	RECT r;
	atLeast (470, 200);		/* the Motif window's default is narrower */
	GetClientRect (hwnd, &r);
	layout (r.right, r.bottom);

	/* load default set, if there is one yet */
	if (annots().list.empty())
	    load (Annots::filename (text (f)));
	fill();
}

void
AnnotWin::layout (int w, int h)
{
	ViewWin::layout (w, h);
	if (!GetDlgItem (hwnd, AN_HELP))
	    return;
	int y = h - 20 - 8 - 26, gap = std::max (0, (w - 2*M - 5*74)/4);
	for (int i = 0; i < 5; i++)
	    MoveWindow (GetDlgItem (hwnd, AN_CLOSE + i), M + i*(74 + gap), y, 74, 26, TRUE);
	y -= 36;
	int fw = std::max (60, w - 2*M - 88 - 70 - 140);
	MoveWindow (GetDlgItem (hwnd, AN_SAVE), M, y, 80, 26, TRUE);
	MoveWindow (GetDlgItem (hwnd, AN_FN), M + 88, y + 1, fw, 24, TRUE);
	MoveWindow (GetDlgItem (hwnd, AN_LOAD + 50), M + 88 + fw + 10, y, 60, 26, TRUE);
	MoveWindow (GetDlgItem (hwnd, AN_LOAD), M + 88 + fw + 70, y + 1, 140, 240, TRUE);
	MoveWindow (list, M, M, std::max (40, w - 2*M), std::max (RH, y - 10 - M), TRUE);
	fill();
}

/* ano_newEntry, for all of them */
void
AnnotWin::fill ()
{
	RECT r;
	int y = 0;

	filling = true;
	rowsClear (list);
	GetClientRect (list, &r);
	for (size_t i = 0; i < annots().list.size(); i++) {
	    const Annot &a = annots().list[i];
	    int id = AN_ROW + R_N*(int)i;
	    if (!a.active)
		continue;
	    vw_control (list, L"BUTTON", "Place", PB, 0, y, 52, 24, id + R_PLACE, "(Re)position this annotation");
	    vw_control (list, L"BUTTON", "Delete", PB, 56, y, 56, 24, id + R_DEL, "Delete this annotation");
	    vw_control (list, L"BUTTON", "Hide", CB, 118, y, 48, 24, id + R_HIDE, "Hide this annotation");
	    vw_control (list, L"STATIC", a.win.c_str(), LB, 170, y, 80, 24, id + R_WIN, NULL);
	    HWND t = vw_control (list, L"EDIT", a.text.c_str(), ED, 252, y, std::max (60, (int)r.right - 254), 24, id + R_TEXT,
		"Text to be used in annotation");
	    returnPresses (t, id + R_ENTER);
	    set (list, id + R_HIDE, a.hide);
	    y += RH;
	}
	rowsHeight (list, y);
	filling = false;
}

/* ano_load */
void
AnnotWin::load (const std::string &fn)
{
	std::string msg;

	if (!annots().load (fn.c_str(), msg)) {
	    if (!msg.empty())
		host_msg (1, "%s", msg.c_str());
	    return;
	}
	if (list)
	    fill();
	redraw();
}

/* ano_save_cb */
void
AnnotWin::save ()
{
	std::string fn = Annots::filename (text (hwnd, AN_FN)), msg;

	vw_settext (GetDlgItem (hwnd, AN_FN), fn);
	if (annots().save (fn.c_str(), msg)) {
	    if (confirm())
		host_msg (1, "%s saved", fn.c_str());
	} else if (!msg.empty())
	    host_msg (1, "%s", msg.c_str());
}

/* the drawing area at this place on the screen, or NULL (findDAW) */
HWND
areaAt (POINT p)
{
	for (HWND h = WindowFromPoint (p); h; h = GetParent (h))
	    if (GetPropW (h, aprop))
		return (h);
	return (NULL);
}

/* interact: the first click puts the text, the line's end follows until the button is let go */
void
AnnotWin::place (int i)
{
	Annot a = annots().list[(size_t)i];
	XPen pen = annot_pen();
	XTextExtent e = XCanvas::textExtents (pen.font, a.text.c_str(), (int)a.text.size());
	HWND area = NULL;
	POINT p = {0, 0}, t = {0, 0};		/* pointer and text, in area */
	int x0 = 0, y0 = 0;			/* the line's start */
	bool line = false, ok = false;
	MSG m = {};

	/* if reusing an existing annotation, erase old */
	if (!a.win.empty()) {
	    annots().list[(size_t)i].win.clear();
	    redraw();
	}

	auto over = [&] (XCanvas &cv) {
	    if (!strcmp ((const char *)GetPropW (area, aprop), "SunMap"))
		sun_annotate (cv);
	    cv.drawString (pen, line ? t.x : p.x, line ? t.y : p.y, a.text.c_str(), (int)a.text.size());
	    if (line)
		cv.drawLine (pen, x0, y0, p.x, p.y);
	};
	auto show = [&] (HWND w) {
	    if (area && w != area)
		win32::drawingAreaOver (area, {});
	    area = w;
	    if (area)
		win32::drawingAreaOver (area, over);
	};

	tip ("Click where the text begins, hold, and let go where the line ends; Esc: not now");
	SetCapture (hwnd);
	while (GetCapture() == hwnd && GetMessageW (&m, NULL, 0, 0) > 0) {
	    if ((m.message == WM_KEYDOWN && m.wParam == VK_ESCAPE) || m.message == WM_RBUTTONDOWN)
		break;
	    if (m.message == WM_KEYDOWN || m.message == WM_CHAR)
		continue;
	    if (m.message == WM_MOUSEMOVE || m.message == WM_LBUTTONDOWN || m.message == WM_LBUTTONUP) {
		POINT s = {(short)LOWORD (m.lParam), (short)HIWORD (m.lParam)};
		ClientToScreen (m.hwnd, &s);
		SetCursor (LoadCursorW (NULL, line ? MAKEINTRESOURCEW (32631) : (LPCWSTR)IDC_CROSS));	/* a pen */
		HWND w = line ? area : areaAt (s);
		if (!w) {
		    show (NULL);
		    if (m.message == WM_LBUTTONDOWN)
			break;			/* beside the views: no */
		    continue;
		}
		p = s;
		ScreenToClient (w, &p);
		if (m.message == WM_LBUTTONDOWN && !line) {
		    t = p;
		    line = true;
		}
		if (line)
		    Annots::linestart (t.x, t.y, e.lbearing, e.rbearing, e.cascent, e.cdescent, p.x, p.y, &x0, &y0);
		show (w);
		if (m.message == WM_LBUTTONUP && line) {
		    ok = true;
		    break;
		}
		continue;
	    }
	    TranslateMessage (&m);
	    DispatchMessageW (&m);
	}
	if (GetCapture() == hwnd)
	    ReleaseCapture();
	if (m.message == WM_QUIT)
	    PostQuitMessage ((int)m.wParam);
	tip (NULL);
	if (ok) {
	    Annot &n = annots().list[(size_t)i];
	    Annots::placed (n, (const char *)GetPropW (area, aprop), t.x, t.y, x0, y0, p.x, p.y);
	    vw_settext (row (i, R_WIN), n.win);
	}
	show (NULL);
	redraw();			/* and fix worldok */
}

LRESULT
AnnotWin::message (UINT m, WPARAM w, LPARAM l, bool &done)
{
	int id = LOWORD (w), code = HIWORD (w);
	std::vector<Annot> &v = annots().list;

	if (m != WM_COMMAND || filling)
	    return (0);
	done = true;
	if (id >= AN_ROW) {
	    int i = (id - AN_ROW)/R_N, what = (id - AN_ROW)%R_N;
	    if (i >= (int)v.size() || !v[(size_t)i].active)
		return (0);
	    Annot &a = v[(size_t)i];
	    if (what == R_TEXT) {
		if (code == EN_CHANGE)
		    a.text = text (row (i, R_TEXT));
	    } else if (code != BN_CLICKED)
		return (0);
	    else if (what == R_PLACE || (what == R_ENTER && a.win.empty()))
		place (i);		/* if not defined, same as Place, otherwise just changing text */
	    else if (what == R_ENTER)
		redraw();
	    else if (what == R_HIDE) {
		a.hide = isset (list, id);
		redraw();
	    } else if (what == R_DEL) {
		a.active = false;
		PostMessageW (hwnd, WM_COMMAND, AN_ROW - 1, 0);	/* not while its button is at it */
		redraw();
	    }
	} else if (id == AN_ROW - 1)
	    fill();
	else if (id == AN_LOAD) {
	    std::string fn = filesChosen (GetDlgItem (hwnd, AN_LOAD), code, {".ano"});
	    if (!fn.empty())
		load (fn);
	} else if (code != BN_CLICKED)
	    done = false;
	else if (id == AN_SAVE)
	    save();
	else if (id == AN_CLOSE)
	    close();
	else if (id == AN_NEW) {
	    int i = annots().add();
	    fill();
	    SetFocus (row (i, R_TEXT));
	} else if (id == AN_HIDEALL || id == AN_TOGGLE) {
	    for (size_t i = 0; i < v.size(); i++)
		if (v[i].active) {
		    v[i].hide = id == AN_HIDEALL || !v[i].hide;
		    set (list, AN_ROW + R_N*(int)i + R_HIDE, v[i].hide);
		}
	    redraw();
	} else
	    done = false;
	return (0);
}

} // namespace

void
annot_open ()
{
	static AnnotWin w;

	w.open();
}
