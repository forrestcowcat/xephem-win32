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
/* trailwin_w.cpp: the dialog that asks how to make a trail (GUI/xephem/trailmenu.cpp's tr_setup and
 * its form) for the Windows interface.  54, requested by Forrest Cowcat.
 */

#include "w32.h"	/* first: see there */

#include <stdlib.h>
#include <string.h>

#include "host.h"
#include "mainmodel.h"
#include "trails_w.h"
#include "xedata.h"
#include "viewwin_w.h"

using namespace cowkit::motif;

namespace {

/* a radio box of the options: label, tip */
struct Option { const char *label, *tip; };

/* N.B. in the order of TrLR, TrInt, TrFormat, TrRound, TrOrient, TrSize */
const Option l_options[TRLR_N] = {
    {"Every 1",   "Label each tick mark"},
    {"Every 2",   "Label every other tick mark"},
    {"Every 5",   "Label every 5th tick mark"},
    {"Every 10",  "Label every 10th tick mark"},
    {"First+Last","Label only the first and last tick mark"},
    {"Mid+Last",  "Label only the middle and last tick mark"},
    {"First+Mid", "Label only the first and middle tick mark"},
    {"F+M+L",     "Label only the first, middle and last tick mark"},
    {"None",      "Do not label any tick marks"},
};
const Option i_options[TRI_N] = {
    {"1 Minute",  "One tick mark every minute"},
    {"5 Minutes", "One tick mark every 5 minutes"},
    {"1 Hour",    "One tick mark each hour"},
    {"1 Day",     "One tick mark each day"},
    {"1 Week",    "One tick mark each 7 days"},
    {"1 Month",   "One tick mark per month"},
    {"1 Year",    "One tick mark per year"},
    {"Custom",    "One tick mark for each interval, below"},
};
const Option f_options[TRF_N] = {
    {"H:M:S","Label tick marks as Hour:Minutes:Seconds"},
    {"H:M",  "Label tick marks as Hour:Minutes"},
    {"Date", "Label tick marks according to the current Date format Preference"},
};
const Option r_options[TRR_N] = {
    {"Whole min", "Begin tick marks at the next whole minute"},
    {"Whole day", "Begin tick marks at the next whole day"},
    {"Whole interval", "Begin tick marks at the next whole interval selection"},
    {"Now", "Begin tick marks at the current Main menu time"},
};
const Option o_options[TRO_N] = {
    {"Up",   "Labels written up from tick mark, tilt head left to read"},
    {"Down", "Labels written down from tick mark, tilt head right to read"},
    {"Left", "Labels written to left of tick mark"},
    {"Right","Labels written to right of tick mark"},
    {"Above","Labels centered above tick mark"},
    {"Below","Labels centered below tick mark"},
    {"Up 45","Labels at 45 degree angle up and right of tick mark"},
    {"Down 45","Labels at 45 degree angle down and right of tick mark"},
    {"Path-Left","Labels would be to your left if you walked the trail"},
    {"Path-Right","Labels would be to your right if you walked the trail"},
};
const Option s_options[TRS_N] = {
    {"Small",  "Tick mark labels are small"},
    {"Medium", "Tick mark labels are medium size"},
    {"Large",  "Tick mark labels are large"},
    {"Huge",   "Tick mark labels are huge"},
};

enum { TW_OK = 100, TW_APPLY, TW_CLOSE, TW_HELP, TW_CUSTOM, TW_BEFORE, TW_AFTER,
    TW_O = 200, TW_I = 220, TW_L = 240, TW_F = 260, TW_S = 280, TW_R = 300 };

struct TrailWin {
    HWND w = NULL, custom = NULL, before = NULL, after = NULL;
    TrwCB cb;

    int
    chosen (int id0, int n) const
    {
	for (int i = 0; i < n; i++)
	    if (SendMessageW (GetDlgItem (w, id0 + i), BM_GETCHECK, 0, 0) == BST_CHECKED)
		return (i);
	return (0);		/* a radio box: there is always one */
    }

    int options (TrState &s) const;
    int trails (void);
};

/* get_options: 0 ok, -1 after saying why not */
int
TrailWin::options (TrState &s) const
{
	s.l = (TrLR)chosen (TW_L, TRLR_N);
	s.i = (TrInt)chosen (TW_I, TRI_N);
	if (s.i == TRI_CUSTOM) {
	    wchar_t t[64];
	    double days;

	    GetWindowTextW (custom, t, 64);
	    std::string str = w32_utf8 (t);
	    if (strchr (str.c_str(), 'y'))
		days = strtod (str.c_str(), NULL)*365.0;
	    else if (strchr (str.c_str(), 'd'))
		days = strtod (str.c_str(), NULL);
	    else if (f_scansexa (str.c_str(), &days) == 0)
		days /= 24.0;
	    else {
		host_msg (1, "Format must be one of h:m:s  <x>d  <x>y");
		return (-1);
	    }
	    if (days <= 0.0) {
		host_msg (1, "Please specify a positive custom interval.");
		return (-1);
	    }
	    s.customi = days;
	}
	s.r = (TrRound)chosen (TW_R, TRR_N);
	s.f = (TrFormat)chosen (TW_F, TRF_N);
	s.s = (TrSize)chosen (TW_S, TRS_N);
	s.o = (TrOrient)chosen (TW_O, TRO_N);

	/* get total number of tickmarks */
	int i = win32::scaleGetValue (before), j = win32::scaleGetValue (after);
	if (i + j < 2) {
	    host_msg (1, "Please specify at least 2 tick marks.");
	    return (-1);
	}
	s.nbefore = i;
	s.nticks = i + j;
	return (0);
}

/* do_trails */
int
TrailWin::trails ()
{
	TrState s;

	memset ((void *)&s, 0, sizeof(s));
	if (options (s) < 0)
	    return (-1);
	std::vector<TrTS> ts ((size_t)s.nticks);
	trt_stamps (&mainmodel().now, &s, ts.data());
	return (cb (ts.data(), &s));
}

} // namespace

void
tr_setup_w (HWND owner, const char *title, const char *hdr, const TrState &init, const TrwCB &cb)
{
	static constexpr int W = 470, CW = 142, RH = 19;	/* 71: static: MSVC wants a plain const captured (C3493) */
	TrailWin *t = new TrailWin;

	t->cb = cb;
	t->w = vw_window (owner, title, WS_POPUP | WS_CAPTION | WS_SYSMENU, W, 100,	/* the group boxes are see-through */
	    [t] (HWND h, UINT m, WPARAM w, LPARAM, bool &done) -> LRESULT {
		int id = LOWORD (w);
		if (m == WM_CLOSE) {
		    DestroyWindow (h);
		    done = true;
		} else if (m == WM_DESTROY)
		    delete t;		/* no message uses it any more */
		else if (m == WM_COMMAND) {
		    done = true;
		    if (id == TW_OK || id == IDOK) {
			if (t->trails() == 0)
			    DestroyWindow (h);
		    } else if (id == TW_APPLY)
			(void) t->trails();
		    else if (id == TW_CLOSE || id == IDCANCEL)
			DestroyWindow (h);
		    else if (id >= TW_I && id < TW_I + TRI_N)
			EnableWindow (t->custom, SendMessageW (GetDlgItem (h, TW_I + TRI_CUSTOM), BM_GETCHECK, 0, 0) ==
										    BST_CHECKED);
		}
		return (0);
	    });

	vw_control (t->w, L"STATIC", hdr, SS_CENTER | SS_NOPREFIX, 0, 8, W, 18, 0, NULL);

	/* three columns of two boxes */
	auto box = [t] (int x, int y, int h, const char *name, int id0, const Option *op, int n, int on) {
	    for (int i = 0; i < n; i++) {
		HWND b = vw_control (t->w, L"BUTTON", op[i].label, BS_AUTORADIOBUTTON | (i ? 0 : WS_GROUP | WS_TABSTOP), x + 10,
						    y + 20 + i*RH, CW - 18, RH - 1, id0 + i, op[i].tip);
		if (i == on)
		    SendMessageW (b, BM_SETCHECK, BST_CHECKED, 0);
	    }
	    vw_control (t->w, L"BUTTON", name, BS_GROUPBOX | WS_GROUP | WS_CLIPSIBLINGS, x, y, CW, h, 0, NULL);
	};
	const int x1 = 12, x2 = x1 + CW + 10, x3 = x2 + CW + 10, y1 = 30, h1 = 28 + 10*RH, y2 = y1 + h1 + 8, h2 = 28 + 4*RH;
	box (x1, y1, h1, "Orientation:", TW_O, o_options, TRO_N, init.o);
	box (x2, y1, h1, "Interval:", TW_I, i_options, TRI_N, init.i);
	box (x3, y1, h1, "Label:", TW_L, l_options, TRLR_N, init.l);
	box (x1, y2, h2, "Format:", TW_F, f_options, TRF_N, init.f);
	box (x2, y2, h2, "Font:", TW_S, s_options, TRS_N, init.s);
	box (x3, y2, h2, "Start:", TW_R, r_options, TRR_N, init.r);

	char buf[64] = "0:30";		/* XEphem*Trails*CustomInterval.value */
	if (init.i == TRI_CUSTOM)
	    fs_sexa (buf, init.customi*24.0, 2, 3600);
	t->custom = vw_control (t->w, L"EDIT", buf, WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL, x2 + 10, y1 + 22 + 8*RH, CW - 20, 20,
				    TW_CUSTOM, "Enter a custom tick mark interval, h:m:s  <x>d  <x>y");
	EnableWindow (t->custom, init.i == TRI_CUSTOM);
	SetWindowPos (t->custom, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);

	/* the counts, the buttons */
	int y = y2 + h2 + 10;
	win32::ScaleArgs a;
	a.vertical = false;
	a.maximum = 256;
	a.multiple = 1;
	a.showValue = true;
	a.maxOnLeft = true;
	a.value = init.nbefore;
	a.tip = L"Set number of desired tick marks before Start time";
	t->before = win32::createScale (t->w, TW_BEFORE, a);
	a.maxOnLeft = false;
	a.value = init.nticks - init.nbefore;
	a.tip = L"Set number of desired tick marks after Start time";
	t->after = win32::createScale (t->w, TW_AFTER, a);
	SendMessageW (t->before, WM_SETFONT, (WPARAM)vw_font(), FALSE);
	SendMessageW (t->after, WM_SETFONT, (WPARAM)vw_font(), FALSE);
	int th = win32::scaleThickness (t->before);
	vw_control (t->w, L"STATIC", "Ticks before Start:", SS_RIGHT, 8, y + th - 17, 120, 17, 0, NULL);
	MoveWindow (t->before, 134, y, 140, th, FALSE);
	vw_control (t->w, L"STATIC", "after:", SS_RIGHT, 276, y + th - 17, 40, 17, 0, NULL);
	MoveWindow (t->after, 320, y, 140, th, FALSE);
	y += th + 8;
	vw_control (t->w, L"STATIC", "", SS_ETCHEDHORZ, 6, y, W - 12, 2, 0, NULL);
	y += 10;
	static const struct { const char *label; int id; const char *tip; } b[] = {
	    {"Ok", TW_OK, "Use settings to create trail, close dialog"},
	    {"Apply", TW_APPLY, "Use settings to create trail, leave dialog up"},
	    {"Close", TW_CLOSE, "Close dialog, make no trails"},
	    {"Help", TW_HELP, "More detailed information"},
	};
	for (int i = 0; i < 4; i++)
	    vw_control (t->w, L"BUTTON", b[i].label, WS_TABSTOP | WS_GROUP | BS_PUSHBUTTON, 24 + i*112, y, 86, 24, b[i].id, b[i].tip);
	vw_help (t->w, TW_HELP, "Trails");
	vw_fit (t->w, W, y + 34);
	ShowWindow (t->w, SW_SHOW);
}
