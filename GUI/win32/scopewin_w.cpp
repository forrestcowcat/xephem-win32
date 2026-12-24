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
/* scopewin_w.cpp: the INDI configuration and the two fifos: scope.cpp and skyfifos.cpp for Windows.  68,
 * requested by Forrest Cowcat.  What is sent and received is data/telescope.cpp's.  The fifos are named
 * pipes here (CowKit's Fifo_win32): \\.\pipe\xephem_in_fifo and \\.\pipe\xephem_loc_fifo.
 */
#include "w32.h"	/* first: see there */
#include "net.h"

#include <string.h>

#include <algorithm>

#include <cowkit_motif/Xm/Fifo_win32.h>

#include "dlg_w.h"
#include "host.h"
#include "mainmodel.h"
#include "telwin_w.h"
#include "telescope.h"

using namespace cowkit::motif;
using namespace dlg;

namespace {

const int M = 10, RH = 27;
enum { CO_HOST = 100, CO_PORT, CO_CLOSE, CO_HELP, CO_ROW = 200 };
enum { F_TB, F_VALUE, F_SLOPE, F_OFFSET, F_X, F_PLUS, F_N };	/* in a row: CO_ROW + F_N*i + these */

const struct Row {
    const char *save;		/* resource name of a toggle that stays, or NULL: a button */
    const char *prompt;		/* its label, or NULL */
    const char *name;		/* base of the fields' names */
    bool scaled;		/* has slope and offset */
} table[] = {
    {NULL, "Send computer time as JD once to", "JD", true},
    {NULL, "Send computer time as POSIX once to", "POSIXTM", false},
    {NULL, "Send lat and long once to", "Latitude", true},
    {NULL, NULL, "Longitude", true},
    {NULL, "Get temp and pressure once from", "Temperature", true},
    {NULL, NULL, "Pressure", true},
    {"EnableEDB", "Enable sending edb target to", "EDB", false},
    {"EnableRADec", "Enable sending RA/Dec goto to", "GotoRA", true},
    {"TelEOD", "Tel uses EOD, else J2000", "GotoDec", true},
    {"SkyMarker", "Enable Sky marker from", "SkyRA", true},
    {NULL, NULL, "SkyDec", true},
};
const int NROWS = (int)(sizeof(table)/sizeof(table[0]));

class ScopeWin : public ViewWin
{
    public:
	ScopeWin () : ViewWin ("INDIConfig", NULL), tel (indi_props())
	{
	    tel.field = [this] (const char *n) { return (field (n)); };
	    tel.on = [this] (const char *n) { return (isset (hwnd, toggle (n))); };
	    tel.off = [this] (const char *n) {
		set (hwnd, toggle (n), false);
		if (!strcmp (n, "SkyMarker"))
		    marker();
	    };
	}
	void update (Now *, int) override {}
	void newdb (int) override {}
	void start (void) { if (!hwnd) create(); }
	Telescope tel;
	std::string host (void) { return (text (hwnd, CO_HOST)); }
	std::string port (void) { return (text (hwnd, CO_PORT)); }

    protected:
	void create (void) override;
	void layout (int w, int h) override;
	LRESULT message (UINT m, WPARAM w, LPARAM l, bool &done) override;

    private:
	TelField field (const char *name);
	static int toggle (const char *save);
	void marker (void);
};

int
ScopeWin::toggle (const char *save)
{
	for (int i = 0; i < NROWS; i++)
	    if (table[i].save && !strcmp (table[i].save, save))
		return (CO_ROW + F_N*i + F_TB);
	return (0);
}

TelField
ScopeWin::field (const char *name)
{
	TelField f;
	for (int i = 0; i < NROWS; i++)
	    if (!strcmp (table[i].name, name)) {
		int id = CO_ROW + F_N*i;
		f.value = text (hwnd, id + F_VALUE);
		if (table[i].scaled) {
		    f.slope = text (hwnd, id + F_SLOPE);
		    f.offset = text (hwnd, id + F_OFFSET);
		}
	    }
	return (f);
}

/* sc_create_w */
void
ScopeWin::create ()
{
	makeWindow ("xephem INDI configuration", {}, 680, 400);
	vw_help (hwnd, CO_HELP, "SkyView_telescope");
	auto edit = [this] (int id, const std::string &name, const char *def, const char *tip) {
	    std::string v = vr_res ({"INDIConfig", name, "value"}, def);
	    keep ({"INDIConfig", name, "value"}, vw_control (hwnd, L"EDIT", v.c_str(), ED, 0, 0, 0, 0, id, tip));
	};
	vw_control (hwnd, L"STATIC", "Host:", LB, M, M, 36, 24, 0, NULL);
	edit (CO_HOST, "Host", "localhost", "Network host for connecting to INDI server");
	vw_control (hwnd, L"STATIC", "Port:", LB, 0, 0, 0, 0, CO_PORT + 50, NULL);
	edit (CO_PORT, "Port", "7624", "Network port number for connecting to INDI server");
	for (int i = 0; i < NROWS; i++) {	/* oneConfigRow */
	    const Row &r = table[i];
	    int id = CO_ROW + F_N*i;
	    std::string n = r.name;
	    if (r.save) {
		vw_control (hwnd, L"BUTTON", r.prompt, CB, 0, 0, 0, 0, id + F_TB, NULL);
		set (hwnd, id + F_TB, vr_flag ({"INDIConfig", r.save, "set"}));
		keep ({"INDIConfig", r.save, "set"}, hwnd, id + F_TB);
	    } else if (r.prompt)		/* the original's toggle acts like a pushbutton */
		vw_control (hwnd, L"BUTTON", r.prompt, PB, 0, 0, 0, 0, id + F_TB, NULL);
	    edit (id + F_VALUE, n + "Value", "", "INDI Device.Property.Element for this quantity");
	    if (r.scaled) {
		vw_control (hwnd, L"STATIC", "x", LB | SS_CENTER, 0, 0, 0, 0, id + F_X, NULL);
		edit (id + F_SLOPE, n + "Slope", "1", "Scale multiplier applied to INDI value");
		vw_control (hwnd, L"STATIC", "+", LB | SS_CENTER, 0, 0, 0, 0, id + F_PLUS, NULL);
		edit (id + F_OFFSET, n + "Offset", "0", "Offset added to INDI value");
	    }
	}
	vw_control (hwnd, L"BUTTON", "Close", PB, 0, 0, 0, 0, CO_CLOSE, "Close this window");
	vw_control (hwnd, L"BUTTON", "Help", PB, 0, 0, 0, 0, CO_HELP, NULL);
	atLeast (620, 2*M + 36 + NROWS*RH + 12 + 26 + 20 + 8);
	RECT r;
	GetClientRect (hwnd, &r);
	layout (r.right, r.bottom);

	/* start listening right away if default for sky marker is On; also keep-vis option in skyview */
	marker();
}

void
ScopeWin::layout (int w, int h)
{
	ViewWin::layout (w, h);
	if (!GetDlgItem (hwnd, CO_HELP))
	    return;
	auto put = [this] (int id, int x, int y, int cw, int ch) {
	    if (HWND c = GetDlgItem (hwnd, id))
		MoveWindow (c, x, y, std::max (cw, 4), ch, TRUE);
	};
	int px = w*70/100;
	put (CO_HOST, M + 38, M, px - M - 38 - 10, 24);
	put (CO_PORT + 50, px, M, 34, 24);
	put (CO_PORT, px + 36, M, w - M - px - 36, 24);
	int vx = std::max (230, w*36/100), ox = w - M - 80, sx = ox - 18 - 80;
	for (int i = 0; i < NROWS; i++) {
	    int id = CO_ROW + F_N*i, y = M + 36 + i*RH;
	    put (id + F_TB, M, y, vx - M - 8, 24);
	    put (id + F_VALUE, vx, y, sx - 18 - vx, 24);
	    put (id + F_X, sx - 18, y, 18, 24);
	    put (id + F_SLOPE, sx, y, 80, 24);
	    put (id + F_PLUS, ox - 18, y, 18, 24);
	    put (id + F_OFFSET, ox, y, 80, 24);
	}
	int y = h - 20 - 8 - 26;
	put (CO_CLOSE, w/4 - 37, y, 74, 26);
	put (CO_HELP, w*3/4 - 37, y, 74, 26);
}

/* marker_cb: start or stop the timer; only show keep-vis in skyview if marker is on */
void
ScopeWin::marker ()
{
	bool on = isset (hwnd, toggle ("SkyMarker"));
	if (on)
	    SetTimer (hwnd, 1, TEL_MARK_INT, NULL);
	else
	    KillTimer (hwnd, 1);
	sky_keeptel (on);
}

LRESULT
ScopeWin::message (UINT m, WPARAM w, LPARAM, bool &done)
{
	if (m == WM_TIMER && w == 1) {		/* marker_tcb */
	    static bool in = false;		/* a message box runs the timer too */
	    Obj o;
	    done = true;
	    if (in)
		return (0);
	    in = true;
	    int ok = tel.marker (&mainmodel().now, &o);
	    if (ok > 0)
		sky_scopemark (&o);
	    else if (ok < 0)
		tel.off ("SkyMarker");
	    in = false;
	    return (0);
	}
	if (m != WM_COMMAND || HIWORD (w) != BN_CLICKED)
	    return (0);
	done = true;
	int id = LOWORD (w), i = (id - CO_ROW)/F_N;
	if (id == CO_CLOSE)
	    close();
	else if (id >= CO_ROW && i < NROWS && (id - CO_ROW)%F_N == F_TB) {
	    const std::string n = table[i].name;
	    if (n == "JD")
		tel.sendJD();
	    else if (n == "POSIXTM")
		tel.sendPosix();
	    else if (n == "Latitude")
		tel.sendPlace (&mainmodel().now);
	    else if (n == "Temperature") {
		if (tel.getWeather (&mainmodel().now))
		    mainmodel().redraw (1);
	    } else if (n == "SkyRA")
		marker();
	} else
	    done = false;
	return (0);
}

ScopeWin &
win ()
{
	static ScopeWin *w = new ScopeWin;	/* never deleted: its controls outlive main */
	return (*w);
}

/* ---- skyfifos.cpp ---- */

win32::FifoOut &
outfifo ()
{
	static win32::FifoOut f;
	return (f);
}

/* sfifo_openin */
void
openin ()
{
	static win32::FifoIn f;
	(void) f.open (L"xephem_in_fifo", [] (const std::string &line) {
	    Obj o;
	    if (tel_fifo_in (&mainmodel().now, line.c_str(), &o))
		sky_scopemark (&o);
	});
}

} // namespace

void
scope_open ()
{
	win().open();
}

void
scope_close ()
{
	if (win().hwnd)
	    win().close();
}

void
scope_gethost (std::string &host, std::string &port)
{
	win().start();
	host = win().host();
	port = win().port();
}

void
tel_start ()
{
	openin();
	win().start();
	indi_start();
}

/* return whether either our fifos or INDI is currently accepting commands */
bool
tel_on ()
{
	win().start();
	bool fifo = outfifo().ready (L"xephem_loc_fifo");
	return (win().tel.gotoOn() || fifo);
}

/* send object to our fifos and INDI, ok if either not open */
void
tel_goto (Obj *op)
{
	/* check horizons: now, not when it was put in the GoTo History */
	Obj o = *op;
	(void) obj_cir (&mainmodel().now, &o);
	if (o.s_alt < 0) {
	    host_msg (1, "%s is below the horizon", op->o_name);
	    return;
	} else if (!sky_hznok (&o)) {
	    host_msg (1, "%s is below Sky View user horizon map", op->o_name);
	    return;
	}

	/* ok */
	(void) outfifo().write (tel_fifo_out (&o));
	win().start();
	if (win().tel.gotoOn())
	    win().tel.point (&mainmodel().now, &o);
}
