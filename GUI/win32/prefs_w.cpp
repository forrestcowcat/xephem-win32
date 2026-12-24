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
/* prefs_w.cpp: pref_get, pref_set and mm_mjed for the Windows interface (50).  GUI/xephem has them
 * in preferences.cpp and mainmenu.cpp; libastro/auxil.cpp has stand-ins for programs without a
 * GUI, whose mm_mjed uses the model's deltat(), not the user's DeltaT.  This file is linked into
 * the program itself (not a library), so the linker never pulls auxil.o in.
 */

#include <string.h>
#include <ctype.h>
#include <string>
#include <vector>

#include "astro.h"
#include "prefs_w.h"

/* prefs_init and prefs_choose set these; same start as auxil.cpp */
static int prefs[NPREFS] = {
    PREF_TOPO, PREF_METRIC, PREF_MDY, PREF_UTCTZ, PREF_HIPREC, PREF_NOMSGBELL,
    PREF_PREFILL, PREF_TIPSON, PREF_CONFIRMON, PREF_SUN
};

/* called anytime we want to know a preference.
 */
int
pref_get(Preferences pref)
{
	return (prefs[pref]);
}

/* call to force a certain preference, return the old setting.
 */
int
pref_set (Preferences pref, int new_)
{
	int prior = pref_get(pref);
	prefs[pref] = new_;
	return (prior);
}

/* given an mjd, return it modified for terrestial dynamical time: the user's DeltaT (mainmodel) */
extern double mmw_mjed (Now *np);

double
mm_mjed (Now *np)
{
	return (mmw_mjed (np));
}

/* preferences.cpp's prefsets[]: resource name, tip, label, options (name, label, tip) */
const PrefSet prefsets[] = {
    {"Equatorial", "Whether RA/Dec values are topocentric or geocentric", "&Equatorial",
	{{"Topocentric", "&Topocentric", "local perspective"},
	 {"Geocentric", "&Geocentric", "Earth-centered perspective"}}},
    {"Precision", "Whether numeric values are shown with more or fewer significant digits", "&Precision",
	{{"Hi", "&Hi", "display full precision"}, {"Low", "&Low", "use less room"}}},
    {"LogBell", "Whether to beep when a message is added to the System log", "Log Bell (&M)",
	{{"Off", "O&ff", "other people are busy"}, {"On", "&On", "the beeps are useful"}}},
    {"PromptPreFill", "Whether prompt dialogs are prefilled with their current value", "Prompt Pre&fill",
	{{"No", "&No", "fresh prompt each time"}, {"Yes", "&Yes", "current value is often close"}}},
    {"Units", "Whether to use english or metric units", "&Units",
	{{"English", "&English", "Feet, Fahrenheit"}, {"Metric", "&Metric", "Meters, Celsius"}}},
    {"TZone", "Whether time stamps and the calendar are in local time or UTC", "Time &zone",
	{{"Local", "&Local", "as per TZ Offset"}, {"UTC", "&UTC", "Coordinated Universal Time"}}},
    {"Tips", "Whether to display these little tip boxes!", "Show help &tips",
	{{"No", "&No", "they are in the way"}, {"Yes", "&Yes", "they are faster than reading Help"}}},
    {"Confirm", "Whether to ask before performing irreversible actions", "&Confirmations",
	{{"No", "&No", "just do it"}, {"Yes", "&Yes", "ask first"}}},
    {"WeekStart", "First day of week in calendar", "Start &week on",
	{{"Saturday", "S&aturday", "start each calendar week on Saturday"},
	 {"Sunday", "S&unday", "start each calendar week on Sunday"},
	 {"Monday", "&Monday", "start each calendar week on Monday"}}},
    {"DateFormat", "Format for displaying dates", "&Date format",
	{{"M/D/Y", "&M/D/Y", "Month / Day / Year"}, {"Y/M/D", "&Y/M/D", "Year / Month / Day"},
	 {"D/M/Y", "&D/M/Y", "Day / Month / Year"}}},
};
const int NPREFSETS = (int)(sizeof(prefsets)/sizeof(prefsets[0]));
int prefval[sizeof(prefsets)/sizeof(prefsets[0])];

/* what each option means, in prefsets[] order; redraw: its callback calls redraw_screen (1) */
static const struct { Preferences pref; int val[3]; int redraw; } prefmap[] = {
    {PREF_EQUATORIAL,	{PREF_TOPO, PREF_GEO}, 1},
    {PREF_DPYPREC,	{PREF_HIPREC, PREF_LOPREC}, 1},
    {PREF_MSG_BELL,	{PREF_NOMSGBELL, PREF_MSGBELL}, 0},
    {PREF_PRE_FILL,	{PREF_NOPREFILL, PREF_PREFILL}, 0},
    {PREF_UNITS,	{PREF_ENGLISH, PREF_METRIC}, 1},
    {PREF_ZONE,		{PREF_LOCALTZ, PREF_UTCTZ}, 1},
    {PREF_TIPS,		{PREF_NOTIPS, PREF_TIPSON}, 0},
    {PREF_CONFIRM,	{PREF_NOCONFIRM, PREF_CONFIRMON}, 0},
    {PREF_WEEKSTART,	{PREF_SAT, PREF_SUN, PREF_MON}, 1},
    {PREF_DATE_FORMAT,	{PREF_MDY, PREF_YMD, PREF_DMY}, 1},
};
static_assert (sizeof(prefmap)/sizeof(prefmap[0]) == sizeof(prefsets)/sizeof(prefsets[0]),
							"prefmap[] and prefsets[] go together");

static bool
same (const char *a, const char *b)
{
	while (*a && tolower ((unsigned char)*a) == tolower ((unsigned char)*b))
	    a++, b++;
	return (tolower ((unsigned char)*a) == tolower ((unsigned char)*b));
}

/* a preference's initial state, as the toggle buttons get it from the resources:
 * XEphem*Preferences*<set>*<option>.set (the Motif widget path below, so the user's saved
 * choices and fallbacks[] are found as they are there) */
static bool
pref_resource (const ResDB &db, const PrefSet &p, int opt)
{
	std::vector<std::string> names = {"XEphem", "XephemMain", "MB", "popup_Preferences",
	    "Preferences", std::string ("popup_") + p.pdname, p.pdname, p.op[opt].name, "set"};
	std::vector<std::string> classes = {"XEphem", "XmRowColumn", "XmRowColumn", "XmMenuShell",
	    "XmRowColumn", "XmMenuShell", "XmRowColumn", "XmToggleButton", "Set"};
	const char *v = db.get (names, classes);

	return (v && (same (v, "True") || same (v, "on") || same (v, "yes") || !strcmp (v, "1")));
}

void
prefs_init (const ResDB &db)
{
	for (int i = 0; i < NPREFSETS; i++) {
	    const PrefSet &p = prefsets[i];

	    /* as pref_build: for pairs the first one's state sets the other; of three the first set wins */
	    if (p.op[2].name)
		prefval[i] = pref_resource (db, p, 0) ? 0 : pref_resource (db, p, 1) ? 1
							: pref_resource (db, p, 2) ? 2 : 0;
	    else
		prefval[i] = pref_resource (db, p, 0) ? 0 : 1;
	    (void) pref_set (prefmap[i].pref, prefmap[i].val[prefval[i]]);
	}
}

int
prefs_choose (int set, int opt)
{
	prefval[set] = opt;
	(void) pref_set (prefmap[set].pref, prefmap[set].val[opt]);
	return (prefmap[set].redraw);
}
