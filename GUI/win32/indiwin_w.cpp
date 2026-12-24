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
/* indiwin_w.cpp: the INDI control panel: indimenu.cpp for Windows.  68, requested by Forrest Cowcat.  What
 * is known of the devices and what is said to the server is data/indiprops.cpp's.  The controls hang from
 * its aux pointers as in the Motif program:
 *   IndiDevice: aux0 a Section; IndiGroup: aux a Section
 *   each property: aux its light; INumber, IText: aux0 the value shown, aux1 the text field
 *   ISwitch: aux the button; ILight: aux the light; IBLOB: aux0 Display, aux1 Save, aux2 the file name
 */
#include "w32.h"	/* first: see there */
#include "net.h"

#include <string.h>

#include <algorithm>
#include <functional>
#include <map>

#include <cowkit_motif/Xm/PanedW_win32.h>

#include "dlg_w.h"
#include "host.h"
#include "telwin_w.h"
#include "xedata.h"

using namespace cowkit::motif;
using namespace dlg;

namespace {

enum { IN_MSG = 100, IN_ERASE, IN_TRACE, IN_FILE, IN_CLOSE, IN_CONNECT, IN_FIRST = 1000 };
const int M = 10, BH = 26, RH = 26;
const int LIGHT = 11, IND = 14;		/* a status light; indent */

/* a status light: createLt, drawLt */
const wchar_t lcls[] = L"XEphemINDILight";
COLORREF lcolors[4];

LRESULT CALLBACK
lightProc (HWND w, UINT m, WPARAM wp, LPARAM l)
{
	if (m == WM_ERASEBKGND)
	    return (1);
	if (m == WM_PAINT) {
	    PAINTSTRUCT ps;
	    RECT r;
	    HDC dc = BeginPaint (w, &ps);
	    GetClientRect (w, &r);
	    HBRUSH b = (HBRUSH)SendMessageW (GetParent (w), WM_CTLCOLORSTATIC, (WPARAM)dc, (LPARAM)w);
	    FillRect (dc, &r, b ? b : GetSysColorBrush (COLOR_BTNFACE));
	    int x = (r.right - LIGHT)/2, y = (r.bottom - LIGHT)/2;
	    r = {x, y, x + LIGHT, y + LIGHT};
	    FillRect (dc, &r, (HBRUSH)GetStockObject (BLACK_BRUSH));
	    InflateRect (&r, -1, -1);
	    HBRUSH c = CreateSolidBrush (lcolors[GetWindowLongPtrW (w, GWLP_USERDATA) & 3]);
	    FillRect (dc, &r, c);
	    DeleteObject (c);
	    EndPaint (w, &ps);
	    return (0);
	}
	return (DefWindowProcW (w, m, wp, l));
}

void
setLight (void *aux, IPState s)
{
	HWND w = (HWND)aux;
	if (w && GetWindowLongPtrW (w, GWLP_USERDATA) != (LONG_PTR)s) {
	    SetWindowLongPtrW (w, GWLP_USERDATA, (LONG_PTR)s);
	    InvalidateRect (w, NULL, FALSE);
	}
}

/* numbers come with blanks in front, and Windows moves what is flush right by them; one behind, as the last
 * digit's edge was cut off */
std::string
trim (const std::string &s)
{
	size_t b = s.find_first_not_of (' ');
	return (b == std::string::npos ? "" : s.substr (b) + " ");
}

struct Cell {			/* a control in a row: from l*width + x0 to r*width + x1 */
    HWND w;
    double l;
    int x0;
    double r;
    int x1, h;
};
typedef std::vector<Cell> Line;

struct Section {		/* a device or a group: a row to open it, and what is in it */
    HWND button = NULL, light = NULL;
    bool open = false;
    Line head;			/* none: always open */
    std::vector<Line> lines;
};

class IndiWin : public ViewWin, public IndiView
{
    public:
	IndiWin () : ViewWin ("INDI", NULL), panel (*this) {}
	void update (Now *, int) override {}
	void newdb (int) override {}
	void start (void) { if (!hwnd) create(); }
	IndiProps panel;

	void newDevice (IndiDevice *) override;
	void newGroup (IndiDevice *, IndiGroup *) override;
	void newVector (IndiDevice *, IndiGroup *, const IndiVec &) override;
	void clear (void) override;
	void lights (IndiDevice *) override;
	void showNumber (INumber *p, const std::string &s, bool input) override { value (p->aux0, p->aux1, s, input); }
	void showText (IText *p, const std::string &s, bool input) override { value (p->aux0, p->aux1, s, input); }
	void showSwitch (ISwitch *p) override { check (p->aux, p->s == ISS_ON); }
	std::string typed (INumber *p) override { return (text ((HWND)p->aux1)); }
	std::string typed (IText *p) override { return (text ((HWND)p->aux1)); }
	std::string file (IBLOB *p) override { return (text ((HWND)p->aux2)); }
	void setFile (IBLOB *p, const std::string &fn) override { vw_settext ((HWND)p->aux2, fn); }
	bool wantShow (IBLOB *p) override { return (checked (p->aux0)); }
	bool wantSave (IBLOB *p) override { return (checked (p->aux1)); }
	void saveOff (IBLOB *p) override { check (p->aux1, false); panel.enableBLOBs (p->bvp); }
	void image (FImage *fip, const std::string &name) override { sky_image (fip, name); }
	void log (const std::string &line) override;

    protected:
	void create (void) override;
	void layout (int w, int h) override;
	void newres (void) override;
	LRESULT message (UINT m, WPARAM w, LPARAM l, bool &done) override;

    private:
	HWND msg = NULL, sash = NULL, list = NULL;
	int msgh = 170;				/* height of the messages */
	long watching = 0;			/* the socket */
	std::map<int, std::function<void ()>> acts;	/* what the controls in the list do */
	int nextid = IN_FIRST;
	bool laying = false;

	void connect (void);
	void disconnect (void);
	void erase (void);
	static void ready (void *me);
	void trace (const std::string &s);
	void colors (void);
	void place (void);			/* the rows, where they belong now */

	int act (const std::function<void ()> &f) { acts[nextid] = f; return (nextid++); }
	HWND ctl (const wchar_t *cls, const std::string &label, DWORD style, int id, const char *tip = NULL);
	HWND light (void);
	Section *section (int indent, const std::string &name);
	int width (HWND w, const std::string &s, int more);
	static void check (void *w, bool on) { SendMessageW ((HWND)w, BM_SETCHECK, on ? BST_CHECKED : BST_UNCHECKED, 0); }
	static bool checked (void *w) { return (w && SendMessageW ((HWND)w, BM_GETCHECK, 0, 0) == BST_CHECKED); }
	static void
	value (void *aux0, void *aux1, const std::string &s, bool input)
	{
	    if (input && aux1)
		vw_settext ((HWND)aux1, s);
	    else if (aux0)
		vw_settext ((HWND)aux0, trim (s));
	}
};

/* indi_createShell */
void
IndiWin::create ()
{
	std::string h = vr_res ({"INDI", "Message", "height"});

	if (!h.empty())
	    msgh = std::max (60, atoi (h.c_str()));
	WNDCLASSW wc;
	ZeroMemory (&wc, sizeof(wc));
	wc.lpfnWndProc = lightProc;
	wc.hInstance = w32_inst;
	wc.hCursor = LoadCursor (NULL, IDC_ARROW);
	wc.lpszClassName = lcls;
	RegisterClassW (&wc);
	colors();

	makeWindow ("xephem INDI Control Panel", {}, 550, 650);
	msg = vw_control (hwnd, L"EDIT", "", WS_BORDER | WS_VSCROLL | WS_TABSTOP | ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL, 0, 0, 0, 0,
	    IN_MSG, NULL);
	SendMessageW (msg, EM_SETLIMITTEXT, 0, 0);
	vw_control (hwnd, L"BUTTON", "Erase", PB, 0, 0, 0, 0, IN_ERASE, "Clear message area");
	vw_control (hwnd, L"BUTTON", "Trace to", CB, 0, 0, 0, 0, IN_TRACE, "Whether to save messages to the file at right");
	std::string fn = vr_res ({"INDI", "traceFile", "value"});
	vw_control (hwnd, L"EDIT", fn.empty() ? "inditrace.txt" : fn.c_str(), ED, 0, 0, 0, 0, IN_FILE, "File in which to append messages, if on");
	sash = win32::createSash (hwnd, 0, [this] (int dy, bool done) {
	    RECT c;
	    GetClientRect (hwnd, &c);
	    msgh = std::min (std::max (60, msgh + dy), std::max (60, (int)c.bottom - 200));
	    layout (c.right, c.bottom);
	    if (done)
		vr_setres ({"INDI", "Message", "height"}, std::to_string (msgh));
	});
	list = rows (hwnd, 0, 0, 100, 100);
	vw_control (hwnd, L"BUTTON", "Close", PB, 0, 0, 0, 0, IN_CLOSE, "Close this window");
	vw_control (hwnd, L"BUTTON", "Connect", CB, 0, 0, 0, 0, IN_CONNECT, "Connect and disconnect from the configured INDI server");
	set (hwnd, IN_TRACE, vr_flag ({"INDI", "traceOn", "set"}));
	set (hwnd, IN_CONNECT, vr_flag ({"INDI", "Connect", "set"}));
	keep ({"INDI", "traceFile", "value"}, hwnd, IN_FILE);
	keep ({"INDI", "traceOn", "set"}, hwnd, IN_TRACE);
	keep ({"INDI", "Connect", "set"}, hwnd, IN_CONNECT);
	atLeast (460, 400);
	RECT r;
	GetClientRect (hwnd, &r);
	layout (r.right, r.bottom);

	/* start now if default Connect is On */
	if (isset (hwnd, IN_CONNECT))
	    connect();
}

void
IndiWin::layout (int w, int h)
{
	ViewWin::layout (w, h);
	if (!list || !GetDlgItem (hwnd, IN_CONNECT))
	    return;
	int b = h - 20 - 8 - BH, bw = std::max (74, w*15/100), x2 = w*30/100;
	int mh = std::min (msgh, std::max (40, b - 160)), y = M + mh + 6;

	MoveWindow (msg, M, M, w - 2*M, mh, TRUE);
	MoveWindow (GetDlgItem (hwnd, IN_ERASE), w*5/100, y, bw, BH, TRUE);
	MoveWindow (GetDlgItem (hwnd, IN_TRACE), x2, y, 80, BH, TRUE);
	MoveWindow (GetDlgItem (hwnd, IN_FILE), x2 + 84, y + 1, std::max (40, w*95/100 - x2 - 84), 24, TRUE);
	y += BH + 5;
	MoveWindow (sash, M, y, w - 2*M, 8, TRUE);
	y += 8 + 5;
	MoveWindow (list, M, y, w - 2*M, std::max (40, b - 8 - y), TRUE);
	MoveWindow (GetDlgItem (hwnd, IN_CLOSE), w*5/100, b, bw, BH, TRUE);
	MoveWindow (GetDlgItem (hwnd, IN_CONNECT), x2, b, 120, BH, TRUE);
	place();
}

/* getLtColors */
void
IndiWin::colors ()
{
	static const char *const n[4] = {"INDIIdleColor", "INDIOkColor", "INDIBusyColor", "INDIAlertColor"};
	for (int i = 0; i < 4; i++) {
	    uint32_t c = vr_color (n[i]);
	    lcolors[i] = RGB ((c >> 16) & 0xff, (c >> 8) & 0xff, c & 0xff);
	}
}

void
IndiWin::newres ()
{
	colors();
	if (list)
	    RedrawWindow (list, NULL, NULL, RDW_INVALIDATE | RDW_ALLCHILDREN);
}

/* ---- the connection ---- */

/* indi_connect; the toggle says how it went */
void
IndiWin::connect ()
{
	std::string host, port;

	scope_gethost (host, port);
	int ok = -1;
	watch ([&] () { ok = panel.connect (host, port); });
	if (ok == 0)
	    watching = xehost().watchFd (panel.link.socket(), ready, this);
	set (hwnd, IN_CONNECT, ok == 0);
}

/* indi_disconnect */
void
IndiWin::disconnect ()
{
	if (watching) {
	    xehost().unwatchFd (watching);
	    watching = 0;
	}
	panel.disconnect();
	set (hwnd, IN_CONNECT, false);
}

/* inputCB */
void
IndiWin::ready (void *arg)
{
	IndiWin *me = static_cast<IndiWin *>(arg);
	if (me->watching && !me->panel.input())
	    me->disconnect();
}

/* ---- the messages ---- */

/* logMessage's end */
void
IndiWin::log (const std::string &line)
{
	std::string s;
	for (char c : line)
	    s += c == '\n' ? std::string ("\r\n") : std::string (1, c);
	int n = GetWindowTextLengthW (msg);
	SendMessageW (msg, EM_SETSEL, (WPARAM)n, (LPARAM)n);
	SendMessageW (msg, EM_REPLACESEL, FALSE, (LPARAM)vw_latin (s).c_str());
	if (isset (hwnd, IN_TRACE))
	    trace (line);
}

/* traceMessage */
void
IndiWin::trace (const std::string &s)
{
	std::string fn = text (hwnd, IN_FILE);
	FILE *fp = fopend (&fn[0], NULL, "a");
	if (fp) {
	    fputs (s.c_str(), fp);
	    fclose (fp);
	} else
	    set (hwnd, IN_TRACE, false);	/* fopend has said why */
}

/* ---- the devices ---- */

HWND
IndiWin::ctl (const wchar_t *cls, const std::string &label, DWORD style, int id, const char *tip)
{
	/* WS_GROUP: the arrow keys must not reach a radio button, which is pressed when it gets the focus */
	HWND w = vw_control (list, cls, label.c_str(), style | WS_GROUP, 0, 0, 0, 0, id, tip);
	ShowWindow (w, SW_HIDE);
	return (w);
}

HWND
IndiWin::light ()
{
	return (CreateWindowExW (0, lcls, L"", WS_CHILD, 0, 0, 0, 0, list, NULL, w32_inst, NULL));
}

/* of s in w's font */
int
IndiWin::width (HWND w, const std::string &s, int more)
{
	SIZE z = {0, 0};
	std::wstring t = vw_latin (s);
	HDC dc = GetDC (w);
	HGDIOBJ old = SelectObject (dc, (HGDIOBJ)SendMessageW (w, WM_GETFONT, 0, 0));
	GetTextExtentPoint32W (dc, t.c_str(), (int)t.size(), &z);
	SelectObject (dc, old);
	ReleaseDC (w, dc);
	return (z.cx + more);
}

/* the row that opens and closes what is below it */
Section *
IndiWin::section (int indent, const std::string &name)
{
	Section *s = new Section;

	s->button = ctl (L"BUTTON", "+", PB, 0, "Show or hide what is below");
	int id = act ([this, s] () {
	    s->open = !s->open;
	    SetWindowTextW (s->button, s->open ? L"\x2212" : L"+");
	    place();
	});
	SetWindowLongPtrW (s->button, GWLP_ID, id);
	HWND l = ctl (L"STATIC", name, LB, 0);
	int x = indent;
	if (indent == 0) {
	    s->light = light();
	    s->head.push_back ({s->light, 0, 2, 0, 2 + LIGHT + 2, 22});
	    x = IND + 4;
	}
	s->head.push_back ({s->button, 0, x, 0, x + 22, 22});
	s->head.push_back ({l, 0, x + 28, 1, -2, 22});
	return (s);
}

void
IndiWin::newDevice (IndiDevice *d)
{
	d->aux0 = section (0, d->name);
}

/* if the group has a name, give it a control to show/hide and set it initially hidden, otherwise it is always
 * visible */
void
IndiWin::newGroup (IndiDevice *, IndiGroup *g)
{
	Section *s = g->name.empty() ? new Section : section (IND + 14, g->name);
	s->open = g->name.empty();
	g->aux = s;
}

void
IndiWin::newVector (IndiDevice *, IndiGroup *g, const IndiVec &x)
{
	std::vector<Line> &out = static_cast<Section *>(g->aux)->lines;
	const double VR = .67, FL = .70;		/* values end, text fields begin */
	const int I1 = IND + 14, I2 = I1 + IND + 4;	/* the property's row, its elements' */

	/* the property's: its light, Set unless it is read only, its label */
	auto top = [&] (void *&aux, const char *label, int set) {
	    HWND lt = light();
	    aux = lt;
	    Line l = {{lt, 0, I1, 0, I1 + LIGHT + 2, 24}};
	    int at = I1 + LIGHT + 6;
	    if (set) {
		l.push_back ({ctl (L"BUTTON", "Set", PB, set), 0, at, 0, at + 40, 24});
		at += 46;
	    }
	    l.push_back ({ctl (L"STATIC", label, LB, 0), 0, at, 1, -2, 24});
	    out.push_back (l);
	};
	/* an element with a value: the value shown and the field, as the permission says */
	auto one = [&] (const char *label, const std::string &v, IPerm p, void *&aux0, void *&aux1, int set, INumber *np) {
	    Line l = {{ctl (L"STATIC", label, LB, 0), 0, I2, .4, 0, 22}};
	    if (p != IP_WO) {
		HWND w = ctl (L"STATIC", trim (v), SS_RIGHT | SS_NOPREFIX | SS_CENTERIMAGE, 0);
		aux0 = w;
		l.push_back ({w, .4, 4, p == IP_RO ? 1. : VR, p == IP_RO ? -4 : 0, 22});
	    }
	    if (p != IP_RO) {
		HWND w = ctl (L"EDIT", np ? v : "", ED, 0);	/* a text's is empty, as the original's */
		int arrows = np && np->step != 0 ? 50 : 0;
		aux1 = w;
		returnPresses (w, set);
		l.push_back ({w, FL, 0, 1, -4 - arrows, 22});
		if (arrows) {
		    l.push_back ({ctl (L"BUTTON", "6", PB, act ([this, np] () { panel.step (np, -1); }), "One step down"), 1, -52, 1, -29, 22});
		    l.push_back ({ctl (L"BUTTON", "5", PB, act ([this, np] () { panel.step (np, 1); }), "One step up"), 1, -27, 1, -4, 22});
		    /* Windows' own font of arrows; vw_font() may not have any */
		    static HFONT f = CreateFontW (0, 0, 0, 0, FW_NORMAL, 0, 0, 0, SYMBOL_CHARSET, 0, 0, 0, 0, L"Marlett");
		    for (size_t k = l.size() - 2; k < l.size(); k++)
			SendMessageW (l[k].w, WM_SETFONT, (WPARAM)f, FALSE);
		}
	    }
	    out.push_back (l);
	};

	if (x.n) {
	    INumberVectorProperty *p = x.n;
	    int set = p->p == IP_RO ? 0 : act ([this, p] () { panel.send (p); });
	    top (p->aux, p->label, set);
	    for (int i = 0; i < p->nnp; i++) {
		INumber *e = &p->np[i];
		one (e->label, indi_number (e->format, e->value), p->p, e->aux0, e->aux1, set, e);
	    }
	} else if (x.t) {
	    ITextVectorProperty *p = x.t;
	    int set = p->p == IP_RO ? 0 : act ([this, p] () { panel.send (p); });
	    top (p->aux, p->label, set);
	    for (int i = 0; i < p->ntp; i++)
		one (p->tp[i].label, p->tp[i].text, p->p, p->tp[i].aux0, p->tp[i].aux1, set, NULL);
	} else if (x.s) {
	    ISwitchVectorProperty *p = x.s;
	    top (p->aux, p->label, 0);
	    Line l;
	    int at = I2;
	    for (int i = 0; i < p->nsp; i++) {
		ISwitch *e = &p->sp[i];
		int id = act ([this, e, p] () {
		    SetFocus (list);		/* 68: see ctl() */
		    bool on = e->s != ISS_ON;
		    if (p->r == ISR_1OFMANY && !on)
			return;			/* one is always on */
		    if (p->r != ISR_NOFMANY && on)
			for (int k = 0; k < p->nsp; k++)
			    if (&p->sp[k] != e) {
				p->sp[k].s = ISS_OFF;
				showSwitch (&p->sp[k]);
			    }
		    panel.toggled (e, on);
		    showSwitch (e);
		});
		bool radio = p->r == ISR_1OFMANY;
		HWND w = ctl (L"BUTTON", e->label, radio ? (DWORD)BS_RADIOBUTTON : BS_CHECKBOX | WS_TABSTOP, id);
		int wd = width (w, e->label, 30);
		if (i > 0 && at + wd > 430) {	/* 68: the original's row just went on */
		    out.push_back (l);
		    l.clear();
		    at = I2;
		}
		l.push_back ({w, 0, at, 0, at + wd, 22});
		at += wd + 8;
		e->aux = w;
		showSwitch (e);
	    }
	    out.push_back (l);
	} else if (x.l) {
	    ILightVectorProperty *p = x.l;
	    top (p->aux, p->label, 0);
	    for (int i = 0; i < p->nlp; i++) {
		HWND w = light();
		p->lp[i].aux = w;
		out.push_back ({{w, 0, I2 + 8, 0, I2 + 8 + LIGHT + 2, 20}, {ctl (L"STATIC", p->lp[i].label, LB, 0), 0, I2 + 30, 1, -2, 20}});
	    }
	} else if (x.b) {
	    IBLOBVectorProperty *p = x.b;
	    int set = p->p == IP_RO ? 0 : act ([this, p] () { panel.send (p); });
	    top (p->aux, p->label, set);
	    for (int i = 0; i < p->nbp; i++) {
		IBLOB *e = &p->bp[i];
		Line l = {{ctl (L"STATIC", e->label, LB, 0), 0, I2, .28, 0, 22}};
		HWND w = ctl (L"EDIT", "", ED, 0, p->p == IP_WO ? "Name of file to send" : p->p == IP_RO ? "Name of file to save" :
		    "Name of file to send or save");
		e->aux2 = w;
		if (set)
		    returnPresses (w, set);
		if (p->p != IP_WO) {
		    int id = act ([this, p] () { panel.enableBLOBs (p); });
		    HWND d = ctl (L"BUTTON", "Auto display", CB, id, "Automatically display each incoming FITS image");
		    HWND s = ctl (L"BUTTON", "Auto save to:", CB, id, "Automatically save each incoming image");
		    e->aux0 = d;
		    e->aux1 = s;
		    l.push_back ({d, .28, 0, .28, 104, 22});
		    l.push_back ({s, .28, 106, .28, 216, 22});
		    l.push_back ({w, .28, 220, 1, -4, 22});
		} else
		    l.push_back ({w, .28, 0, 1, -4, 22});
		out.push_back (l);
	    }
	}
	place();
}

/* each row under the other, those of closed sections hidden */
void
IndiWin::place ()
{
	RECT r;

	if (!list || laying)
	    return;
	laying = true;				/* a scroll bar comes or goes: once more, below */
	SendMessageW (list, WM_SETREDRAW, FALSE, 0);
	for (int pass = 0; pass < 2; pass++) {
	    GetClientRect (list, &r);
	    int y = 2, off = GetScrollPos (list, SB_VERT), wd = r.right;
	    auto put = [&] (const Line &l, bool show) {
		int h = 0;
		for (const Cell &c : l) {
		    if (show) {
			int x0 = (int)(c.l*wd) + c.x0, x1 = (int)(c.r*wd) + c.x1;
			SetWindowPos (c.w, NULL, x0, y - off, std::max (4, x1 - x0), c.h, SWP_NOZORDER | SWP_NOACTIVATE | SWP_SHOWWINDOW);
			h = std::max (h, c.h);
		    } else
			ShowWindow (c.w, SW_HIDE);
		}
		if (h)
		    y += h + 2;
	    };
	    for (IndiDevice *d : panel.devices) {
		Section *s = static_cast<Section *>(d->aux0);
		put (s->head, true);
		for (IndiGroup *g : d->groups) {
		    Section *t = static_cast<Section *>(g->aux);
		    if (!t)
			continue;		/* it is just being made */
		    put (t->head, s->open);
		    for (const Line &l : t->lines)
			put (l, s->open && t->open);
		}
		y += 2;
	    }
	    rowsHeight (list, y);
	    if (GetScrollPos (list, SB_VERT) == off) {
		RECT n;
		GetClientRect (list, &n);
		if (n.right == wd)
		    break;
	    }
	}
	SendMessageW (list, WM_SETREDRAW, TRUE, 0);
	RedrawWindow (list, NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN | RDW_FRAME);
	laying = false;
}

void
IndiWin::clear ()
{
	for (IndiDevice *d : panel.devices) {
	    delete static_cast<Section *>(d->aux0);
	    for (IndiGroup *g : d->groups)
		delete static_cast<Section *>(g->aux);
	}
	rowsClear (list);
	rowsHeight (list, 0);
	acts.clear();
	nextid = IN_FIRST;
}

/* drawDevLt */
void
IndiWin::lights (IndiDevice *d)
{
	for (const IndiVec &x : d->vecs) {
	    setLight (x.aux(), x.state());
	    for (int i = 0; x.l && i < x.l->nlp; i++)
		setLight (x.l->lp[i].aux, x.l->lp[i].s);
	}
	setLight (static_cast<Section *>(d->aux0)->light, d->worst());
}

LRESULT
IndiWin::message (UINT m, WPARAM w, LPARAM, bool &done)
{
	int id = LOWORD (w);

	if (m != WM_COMMAND || HIWORD (w) != BN_CLICKED)
	    return (0);
	done = true;
	if (id >= IN_FIRST) {
	    auto it = acts.find (id);
	    if (it != acts.end()) {
		std::function<void ()> f = it->second;	/* the panel may be gone when it returns */
		f();
	    }
	} else if (id == IN_ERASE)
	    SetWindowTextW (msg, L"");
	else if (id == IN_CLOSE)
	    close();
	else if (id == IN_CONNECT) {
	    if (isset (hwnd, IN_CONNECT))
		connect();
	    else
		disconnect();
	} else if (id == IN_TRACE) {			/* traceon_cb: what there is already too */
	    if (isset (hwnd, IN_TRACE)) {
		std::vector<wchar_t> b ((size_t)GetWindowTextLengthW (msg) + 1);
		GetWindowTextW (msg, b.data(), (int)b.size());
		std::string s;
		for (const wchar_t *p = b.data(); *p; p++)
		    if (*p != '\r')
			s += *p < 256 ? (char)*p : '?';
		trace (s);
	    }
	} else
	    done = false;
	return (0);
}

IndiWin &
win ()
{
	static IndiWin *w = new IndiWin;	/* never deleted: its controls outlive main */
	return (*w);
}

} // namespace

void
indi_open ()
{
	win().start();

	/* just for testing, build GUI from test file if found */
	win().panel.testFile();
	win().open();
}

void
indi_start ()
{
	win().start();
}

IndiProps &
indi_props ()
{
	return (win().panel);
}
