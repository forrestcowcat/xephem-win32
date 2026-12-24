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
/* look_w.cpp: see look_w.h.  54, requested by Forrest Cowcat. */

#include "w32.h"	/* first: see there */

#include <string.h>
#include <string>
#include <vector>

#include <cowkit_motif/Xlib/XText_win32.h>
#include <cowkit_motif/Xm/Theme_win32.h>
#include "graphics_w.h"
#include "host.h"
#include "look_w.h"
#include "mainview_w.h"
#include "resfile.h"
#include "viewwin_w.h"

using namespace cowkit::motif;

static const char glassres[] = "Win32Glass", modernres[] = "Win32ModernFonts";
static bool glass = true, modern = true, night = false;
static win32::Theme mine;		/* 66: with the user's own colours in it */

typedef const char *String;
extern String fallbacks[];		/* GUI/xephem/fallbacks.cpp */

/* 66: the value of a resource of the Colors or Fonts window ("XEphem*XmLabel.foreground") when it is not
 * the one the program comes with; else "": then Glass, or Windows, has its way */
static std::string
changed (const char *name)
{
	std::vector<std::string> path;
	const size_t n = strlen (name);

	for (const char *p = name + strlen (W32_APPCLASS) + 1; *p; ) {
	    size_t k = strcspn (p, ".*");
	    path.emplace_back (p, k);
	    p += k + (p[k] != '\0');
	}
	std::string v = vr_res (path);
	for (String *f = fallbacks; *f; f++)
	    if (!strncmp (*f, name, n) && (*f)[n] == ':') {
		const char *d = *f + n + 1;
		while (*d == ' ' || *d == '\t')
		    d++;
		return (v == d ? "" : v);
	    }
	return (v);
}

static COLORREF
rgb (uint32_t c)
{
	return (RGB (c >> 16 & 255, c >> 8 & 255, c & 255));
}

/* a, b/of of the way to b */
static COLORREF
mix (COLORREF a, COLORREF b, int n, int of)
{
	auto m = [n, of] (int x, int y) { return ((BYTE)(x + (y - x)*n/of)); };

	return (RGB (m (GetRValue (a), GetRValue (b)), m (GetGValue (a), GetGValue (b)), m (GetBValue (a), GetBValue (b))));
}

/* the colours all windows have around their pictures: Glass or Windows' own, with those the user set */
static const win32::Theme *
makeTheme (void)
{
	static const struct { const char *res; COLORREF win32::Theme::*c; } cls[] = {
	    {"XEphem*XmLabel.foreground", &win32::Theme::labelText},
	    {"XEphem*XmPushButton.foreground", &win32::Theme::buttonText},
	    {"XEphem*XmToggleButton.foreground", &win32::Theme::toggleText},
	    {"XEphem*XmCascadeButton.foreground", &win32::Theme::menuText},
	    {"XEphem*XmTextField.foreground", &win32::Theme::fieldText},
	    {"XEphem*XmText.foreground", &win32::Theme::boxText},
	    {"XEphem*XmList.foreground", &win32::Theme::listText},
	    {"XEphem.tipForeground", &win32::Theme::tipText},
	    {"XEphem*XmTextField.background", &win32::Theme::field},
	    {"XEphem*XmText.background", &win32::Theme::box},
	    {"XEphem*XmList.background", &win32::Theme::list},
	    {"XEphem.tipBackground", &win32::Theme::tip},
	};
	uint32_t p;
	bool any = false;

	if (glass || night)
	    mine = win32::glassTheme();
	else {
	    /* Windows' own, for when some are the user's */
	    const COLORREF face = GetSysColor (COLOR_BTNFACE), text = GetSysColor (COLOR_BTNTEXT), sh = GetSysColor (COLOR_BTNSHADOW),
		hl = GetSysColor (COLOR_HIGHLIGHT);
	    mine = win32::Theme();
	    mine.dark = false;
	    mine.window = mine.menu = face;
	    mine.text = text;
	    mine.disabled = GetSysColor (COLOR_GRAYTEXT);
	    mine.base = GetSysColor (COLOR_WINDOW);
	    mine.button1 = mix (face, RGB (255, 255, 255), 1, 2);
	    mine.button2 = face;
	    mine.hot1 = mine.hot2 = mix (face, hl, 1, 6);
	    mine.select1 = mine.select2 = mine.highlight = hl;
	    mine.selectText = GetSysColor (COLOR_HIGHLIGHTTEXT);
	    mine.edge = mine.separator = sh;
	    mine.hotEdge = mine.defaultEdge = hl;
	    mine.tip = GetSysColor (COLOR_INFOBK);
	    mine.tipText = GetSysColor (COLOR_INFOTEXT);
	    win32::resetPalette();
	    mine.palette = win32::palette();
	}
	if (night) {
	    /* installNVBg, installNVFg */
	    const COLORREF c = rgb (vr_color ("NightColor")), k = RGB (0, 0, 0);
	    mine.window = mine.base = mine.menu = mine.tip = k;
	    mine.text = mine.selectText = c;
	    mine.disabled = mix (k, c, 1, 2);
	    mine.button1 = mix (k, c, 1, 6);
	    mine.button2 = mix (k, c, 1, 12);
	    mine.hot1 = mix (k, c, 1, 4);
	    mine.hot2 = mix (k, c, 1, 6);
	    mine.select1 = mine.select2 = mine.edge = mix (k, c, 2, 5);
	    mine.separator = mix (k, c, 1, 4);
	    mine.hotEdge = mine.defaultEdge = mine.highlight = mix (k, c, 3, 5);
	    mine.palette = {k, c, mix (k, c, 1, 12), mix (k, c, 2, 5), mix (k, c, 1, 8), mix (k, c, 1, 5)};
	    return (&mine);
	}
	for (const auto &e : cls) {
	    std::string v = changed (e.res);
	    if (!v.empty() && XCanvas::parseColor (v.c_str(), p)) {
		mine.*e.c = rgb (p);
		any = true;
	    }
	}
	std::string v = changed ("XEphem*XmScale.foreground");
	if (!v.empty() && XCanvas::parseColor (v.c_str(), p)) {
	    mine.palette.foreground = rgb (p);
	    any = true;
	}
	v = changed ("XEphem*background");
	if (!v.empty() && XCanvas::parseColor (v.c_str(), p)) {
	    /* src_setbg: and the shades that go with it (XmGetColors) */
	    const COLORREF c = rgb (p), w = RGB (255, 255, 255), k = RGB (0, 0, 0);
	    mine.window = mine.menu = mine.palette.background = c;
	    mine.button1 = mix (c, w, 1, 8);
	    mine.button2 = c;
	    mine.hot1 = mix (c, w, 1, 4);
	    mine.hot2 = mix (c, w, 1, 8);
	    mine.edge = mine.separator = mix (c, w, 1, 4);
	    mine.palette.trough = mix (c, k, 1, 6);
	    mine.palette.topShadow = mix (c, w, 1, 3);
	    mine.palette.bottomShadow = mix (c, k, 1, 2);
	    mine.palette.slider = mix (c, w, 1, 8);
	    any = true;
	}
	return (any ? &mine : glass ? &win32::glassTheme() : NULL);
}

/* the fonts of the kinds of controls the user chose one for */
static win32::ThemeFonts
makeFonts (void)
{
	auto f = [] (const char *res) {
	    std::string v = changed (res);
	    return (v.empty() ? (HFONT)NULL : win32::windowsFont (v));
	};
	win32::ThemeFonts t;

	t.button = f ("XEphem*XmPushButton.fontList");
	t.toggle = f ("XEphem*XmToggleButton.fontList");
	t.menu = f ("XEphem*XmCascadeButton.fontList");
	t.field = f ("XEphem*XmTextField.fontList");
	t.box = f ("XEphem*XmText.fontList");
	t.list = f ("XEphem*XmList.fontList");
	t.label = f ("XEphem*XmLabel.fontList");
	t.scale = f ("XEphem*XmScale.fontList");
	t.tip = f ("XEphem.tipFont");
	return (t);
}

static bool
wanted (const char *name)
{
	const char *v = w32_res().getApp (name);

	return (!v || strcasecmp (v, "False") != 0);
}

/* in the user's resource file at once, as the Motif program's Use Cowcat Blue */
void
look_keep (const char *name, const char *value, const char *def)
{
	std::string fb = std::string (W32_APPCLASS) + "." + name + ": " + def;
	char msg[2048];
	int nrepl, nnew;
	RFEntry e;

	w32_res().setApp (name, value);
	e.fb = fb.c_str();
	e.val = value;
	e.save = 1;
	if (rf_save (w32_resfile(), W32_APPCLASS, &e, 1, &nrepl, &nnew, msg, (int)sizeof(msg)) < 0)
	    host_msg (1, "%s", msg);
}

HFONT
look_font (void)
{
	static HFONT f[2];
	HFONT &r = f[modern];

	if (!r && modern) {
	    NONCLIENTMETRICSW nm;
	    nm.cbSize = sizeof(nm);
	    if (SystemParametersInfoW (SPI_GETNONCLIENTMETRICS, sizeof(nm), &nm, 0))
		r = CreateFontIndirectW (&nm.lfMessageFont);
	}
	if (!r)
	    r = (HFONT)GetStockObject (DEFAULT_GUI_FONT);
	return (r);
}

void
look_start (void)
{
	glass = wanted (glassres);
	modern = wanted (modernres);
	XCanvas::setTextEngine (modern ? win32::windowsText() : NULL);
	graphics_text (modern);
	night = vr_flag ({"Colors", "NightMode", "set"});		/* 66: sr_chknightv */
	win32::themeSetFont (look_font());
	win32::themeSetFonts (makeFonts());
	win32::themeStart (makeTheme());
}

bool look_glass (void) { return (glass); }
bool look_modern (void) { return (modern); }
bool look_night (void) { return (night); }

void
look_newres (void)
{
	win32::setTheme (makeTheme());
	win32::themeSetFonts (makeFonts());
	graphics_colors();
	ViewWin::allNewres();
	ViewWin::allRestyle();
}

void
look_setnight (bool on)
{
	night = on;
	look_newres();
}

void
look_setglass (bool on)
{
	glass = on;
	win32::setTheme (makeTheme());
	ViewWin::allRestyle();		/* 56: the Sky View's picture has the windows' colour in it */
	look_keep (glassres, on ? "True" : "False", "True");
}

void
look_setmodern (bool on)
{
	modern = on;
	XCanvas::setTextEngine (on ? win32::windowsText() : NULL);
	win32::themeSetFont (look_font());
	ViewWin::allRestyle();
	graphics_text (on);
	look_keep (modernres, on ? "True" : "False", "True");
}
