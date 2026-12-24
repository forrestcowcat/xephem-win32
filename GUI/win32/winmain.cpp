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
/* winmain.cpp: the start of the native Windows interface (GUI/xephem/xephem.cpp's main).
 * 48, requested by Forrest Cowcat.
 */

#include "w32.h"	/* first: see there */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "astro.h"
#include "host.h"
#include "graphics_w.h"
#include "../xephem/finddata.h"
#include "look_w.h"
#include "patchlevel.h"
#include "xedata.h"
#include "mainmodel.h"
#include "prefs_w.h"
#include "setwins_w.h"
#include "viewwin_w.h"
#include "toolwin_w.h"

typedef const char *String;
extern String fallbacks[];		/* GUI/xephem/fallbacks.cpp, shared with Motif */
extern char Version_resource[50];

HINSTANCE w32_inst;

ResDB &
w32_res (void)
{
	static ResDB db;

	return (db);
}

std::wstring
w32_wide (const char *s)
{
	if (!s || !*s)
	    return (std::wstring());
	int n = MultiByteToWideChar (CP_UTF8, 0, s, -1, NULL, 0);
	std::wstring w (n > 0 ? n - 1 : 0, L'\0');
	if (n > 1)
	    MultiByteToWideChar (CP_UTF8, 0, s, -1, &w[0], n);
	return (w);
}

std::string
w32_utf8 (const wchar_t *s)
{
	if (!s || !*s)
	    return (std::string());
	int n = WideCharToMultiByte (CP_UTF8, 0, s, -1, NULL, 0, NULL, NULL);
	std::string u (n > 0 ? n - 1 : 0, '\0');
	if (n > 1)
	    WideCharToMultiByte (CP_UTF8, 0, s, -1, &u[0], n, NULL, NULL);
	return (u);
}

/* the user's resource file: XEphem.resfile, else <private dir>/XEphem, as saveres.cpp's
 * userResFile; the Motif program reads and writes the same one */
const char *
w32_resfile (void)
{
	static std::string f;

	if (f.empty()) {
	    const char *rf = w32_res().getApp ("resfile");
	    if (rf)
		f = rf;
	    else
		f = std::string (xehost().privateDir()) + "/" + W32_APPCLASS;
	}
	return (f.c_str());
}

/* as addOurDBs: $TELHOME/archive/config/XEphem, then the user's file, both overriding; then
 * fallbacks[] where nothing was given */
static void
load_resources (void)
{
	ResDB &db = w32_res();
	const char *p;

	sprintf (Version_resource, "%s.Version: %s", W32_APPCLASS, PATCHLEVEL);
	if ((p = getenv ("TELHOME")) != NULL) {
	    std::string tel = std::string (p) + "/archive/config/XEphem";
	    db.loadFile (tel.c_str(), 1);
	}
	db.loadFile (w32_resfile(), 1);
	for (String *pp = fallbacks; *pp; pp++)
	    db.putLine (*pp, 0);
}

int WINAPI
wWinMain (HINSTANCE inst, HINSTANCE, PWSTR, int show)
{
	WSADATA wsa;
	MSG msg;

	w32_inst = inst;
	/* 52: as xephem.cpp's main: Windows has no HOME, and ~/.xephem was not found without it */
	if (!getenv ("HOME") && getenv ("USERPROFILE"))
	    (void) setenv ("HOME", getenv ("USERPROFILE"), 1);
	xe_find_data();			/* 74: a double click finds this version's data */
	WSAStartup (MAKEWORD (2, 2), &wsa);

	/* the data layer talks to us through this */
	host_win32_install();
	load_resources();
	vr_setdb (&w32_res());		/* 63: here, the tools read theirs with the main window */

	graphics_start();		/* 58 */
	look_start();			/* 54: before the first window */
	HWND w = w32_create_main();
	if (!w) {	/* Windows' own box: without the main window there is no theme yet */
	    MessageBoxW (NULL, L"Can not create the main window.", L"XEphem", MB_ICONERROR);
	    return (1);
	}
	/* 66: preferences.cpp's prefsets registers the first of two options, all of three */
	for (int i = 0; i < NPREFSETS; i++)
	    for (int k = 0; k < (prefsets[i].op[2].name ? 3 : 1); k++)
		vr_bind ({prefsets[i].pdname, prefsets[i].op[k].name, "set"}, [i, k] () {
		    return (std::string (prefval[i] == k ? "True" : "False")); });
	save_start();			/* 66: before anything changes a resource */
	colors_start();
	ShowWindow (w, show);
	UpdateWindow (w);
	net_start();

	/* 52: the object databases (DBinitialFiles), then the views that were up last time */
	db_loadinitial();
	/* 63: the rise and set options, for all who show such times */
	static const std::string hzn = vr_res ({"DataSetup", "Horizon", "value"}, "0");
	mainmodel().hzndeg = atof (hzn.c_str());
	vr_bind ({"DataSetup", "Horizon", "value"}, [] () {
	    char b[32];
	    snprintf (b, sizeof(b), "%g", mainmodel().hzndeg);
	    return (mainmodel().hzndeg == atof (hzn.c_str()) ? hzn : std::string (b));
	});
	vr_bflag ({"DataSetup", "Limb", "set"}, mainmodel().limb);
	datawin();		/* in all_update's order (but Earth, between moonswin's four) */
	marswin();
	moonswin (0);
	nightwin();
	earthwin();
	solsyswin();
	sunwin();
	skywin();
	moonwin();
	pairswin();
	coordswin();
	ViewWin::openAtStart();

	while (GetMessageW (&msg, NULL, 0, 0) > 0) {
	    HWND top = msg.hwnd ? GetAncestor (msg.hwnd, GA_ROOT) : NULL;
	    if (w32_translate (&msg) || (top && IsDialogMessageW (top, &msg)))	/* 50: Tab between the fields */
		continue;
	    TranslateMessage (&msg);
	    DispatchMessageW (&msg);
	}
	WSACleanup();
	return ((int)msg.wParam);
}
