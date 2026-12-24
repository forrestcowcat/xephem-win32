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
/* mainmodel_test.cpp: the Windows interface's main window without a window (50).
 * GUI/win32/mainmodel.cpp (what the main window does) and prefs_w.cpp are played from a script
 * and every field is printed as the Motif program names its widgets.  tests/mainwin_oracle.py
 * makes the real Motif program do the same steps with real mouse clicks and compares.
 *
 * usage: mainmodel_test <resource file> <script> ; the clock is the XE_FAKE_TIME shim's.  Script lines:
 *   snap | update | fwd | back | rt | stepopt N | day N | cut N | month N | year N |
 *   pref SET OPT | prompt FIELD text... | apply FIELD | site N | idle (run the timer until it stops)
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <map>
#include <string>

#include "astro.h"
#include "host.h"
#include "xedata.h"
#include "mainmodel.h"
#include "prefs_w.h"

typedef const char *String;
extern String fallbacks[];		/* GUI/xephem/fallbacks.cpp */

static ResDB db;
static std::map<std::string, std::string> st;	/* what is on the screen */
static long timerms = -1;

/* mm_field_map[]'s names, in MVFid order */
static const char *const fnames[] = {
    "JD", "UTCDate", "UTCTime", "LST", "TZName", "TZone", "LDate", "LTime", "DeltaT",
    "TwiDip", "DawnT", "DuskT", "NightLen", "LSTMN", NULL, "StepSz", "NSteps", "Pause",
    "SiteNm", "Lat", "Long", "Elev", "TempC", "Pres", "Equinox", "MagDec"
};

class TestView : public MainView
{
    public:
	void show (MVFid fid, const char *s) override { st[std::string ("MF/") + fnames[fid]] = s; }
	void status (const char *s) override { st["MainRC/Status"] = s; }
	void goLabel (const char *s) override { st["MainRC/MainUpdate"] = s; }
	void newcir (int on) override { st["NewCir"] = on ? "blinking" : "off"; }
	void timer (long ms) override { timerms = ms; }
	void progress (int) override {}

	void
	markers (int dst, int sunup, int moon) override
	{
	    st["MF/DST"] = dst ? "dst" : "empty";
	    st["MF/SunUp"] = sunup ? "sun" : "empty";
	    st["MF/MoonUp"] = moon < 0 ? "empty" : "moon" + std::to_string (moon);
	}

	void
	calendar (const CalState &c) override
	{
	    st["CalForm/Calendar"] = c.title;
	    st["MB/MonthCB"] = c.month;
	    st["MB/YearCB"] = c.year;
	    for (int i = 0; i < CAL_NYEARS; i++)
		st["YearPD/YearPB#" + std::to_string (i)] = std::to_string (c.years[i]);
	    for (int i = 0; i < CAL_COLS; i++)
		st["CalRC/XX#" + std::to_string (i)] = c.dow[i];
	    for (int i = 0; i < CAL_ROWS*CAL_COLS; i++)
		st["CalRC/CD#" + std::to_string (i)] = c.day[i] + " " + std::to_string (c.date[i]) + " " +
			(c.today[i] == 1 ? "today" : c.today[i] == 2 ? "other" : "month");
	}
};

class TestHost : public Host
{
    public:
	void message (int, const char *text) override { fprintf (stderr, "message: %s\n", text); }
	void splash (const char *) override {}
	void busy (int) override {}
	void progressBegin (void) override {}
	void progress (int) override {}
	void progressEnd (void) override {}
	void cancelBegin (void) override {}
	void cancelEnd (void) override {}
	const char *getRes (const char *name, const char *def) override
	    { const char *v = db.getApp (name); return (v ? v : def); }
	void setRes (const char *name, const char *val) override { db.setApp (name, val); }
	void registerRes (const char *, char *) override {}
	char *privateDir (void) override { static char d[] = "/nonexistent"; return (d); }
	long watchFd (int, HostFdFn, void *) override { return (0); }
	void unwatchFd (long) override {}
	int cancelled (void) override { return (0); }
	Now *now (void) override { return (&mainmodel().now); }
	int wantAltNames (void) override { return (0); }
	int wantFavSingle (void) override { return (0); }
	void objectsChanged (int) override {}
	void catalogsChanged (void) override {}
	void favAdd (Obj *) override {}
	int favLoaded (void) override { return (0); }
	Obj *favScan (int *, int) override { return (NULL); }
};

static MVFid
field_id (const char *name)
{
	for (int i = 0; i < (int)(sizeof(fnames)/sizeof(fnames[0])); i++)
	    if (fnames[i] && !strcmp (fnames[i], name))
		return ((MVFid)i);
	fprintf (stderr, "no field %s\n", name);
	exit (2);
}

int
main (int ac, char *av[])
{
	static TestHost host;
	static TestView view;
	char line[512];
	int nsnap = 0;

	if (ac != 3) {
	    fprintf (stderr, "usage: %s <resource file> <script>\n", av[0]);
	    return (2);
	}
	if (db.loadFile (av[1], 1) < 0) {
	    perror (av[1]);
	    return (2);
	}
	for (String *pp = fallbacks; *pp; pp++)
	    db.putLine (*pp, 0);
	host_install (&host);

	MainModel &m = mainmodel();
	m.attach (&view);
	st["NewCir"] = "off";
	prefs_init (db);
	m.initres();

	FILE *fp = fopen (av[2], "r");
	if (!fp) {
	    perror (av[2]);
	    return (2);
	}
	while (fgets (line, sizeof(line), fp)) {
	    char cmd[32] = "", a[64] = "", b[256] = "";
	    line[strcspn (line, "\r\n")] = '\0';
	    int n = sscanf (line, "%31s %63s %255[^\n]", cmd, a, b);
	    std::string c = cmd;

	    if (n < 1)
		continue;
	    if (c == "snap") {
		printf ("== snap %d\n", nsnap++);
		for (auto &kv : st)
		    printf ("%s\t%s\n", kv.first.c_str(), kv.second.c_str());
	    } else if (c == "update")
		m.gostop (0);
	    else if (c == "fwd")
		m.gostop (1);
	    else if (c == "back")
		m.gostop (-1);
	    else if (c == "rt")
		m.startrt ();
	    else if (c == "stepopt")
		m.stepOption (&mv_step_options[atoi (a)]);
	    else if (c == "day")
		m.calendarPick (0, m.cal.date[atoi (a)]);
	    else if (c == "month")
		m.calendarPick (1, atoi (a));
	    else if (c == "year")
		m.calendarPick (2, m.cal.years[atoi (a)]);
	    else if (c == "cut")
		m.calendarCut (atoi (a));
	    else if (c == "pref") {
		if (prefs_choose (atoi (a), atoi (b)))
		    m.redraw (1);
	    } else if (c == "prompt")
		m.promptOk (field_id (a), b);
	    else if (c == "apply") {
		MainModel::Prompt p = m.prompt (field_id (a));
		printf ("apply %s\t%s\n", a, p.apply.c_str());
		m.promptOk (field_id (a), p.apply.c_str());
	    } else if (c == "label") {
		MainModel::Prompt p = m.prompt (field_id (a));
		std::string l;
		for (char ch : p.label)
		    if (ch == '\n')
			l += "\\n";
		    else
			l += ch;
		printf ("label %s\t%s\n", a, l.c_str());
	    } else if (c == "site") {
		const Site *sp = m.site (atoi (a));
		if (sp)
		    m.setsite (sp, 0);
	    } else if (c == "idle") {
		for (int i = 0; i < 10000 && m.running(); i++)
		    m.tick ();
	    } else {
		fprintf (stderr, "%s?\n", line);
		return (2);
	    }
	}
	fclose (fp);
	return (0);
}
