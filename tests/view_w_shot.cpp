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
/* view_w_shot.cpp: the Windows interface's views drawn without a window (52, requested by Forrest
 * Cowcat).  Reads a resource file as the program does, draws one view at the size of the Motif
 * program's drawing area and writes it as a PPM; tests/view_w_compare.py makes the calls and
 * compares with tests/view_shots.py's screenshots of the Motif program.
 *
 * usage: view_w_shot <resource file> <view> <w> <h> <out.ppm> [<top w> <top h> <top.ppm>]
 *   view: Jupiter Saturn Uranus MarsMoons; Mars Moon (w and h ignored: these have a size of their own);
 *   SolarSystem, SolarSystem+trails (Create Trails..., Ok; the second picture is the stereo view);
 *   Sky, Sky+eyep (its Eyepieces window is open), Sky+trail (the Moon's, every hour), Sky+at:X,Y,
 *   Sky+bg:RRGGBB (the drawing area's background), Sky+fits:FILE (last: that image, four times Duller
 *   and once Brighter), Sky+tools:FILE (the same, then its glass, slice, box and a star measured, on OUT);
 *   Earth, Earth+objs (its Objects window: Show for the third and the first favorite, the third's
 *   trail), Earth+at:X,Y (the pointer there).  The clock is VIEW_SHOTS_EPOCH's (a Unix time).
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "annot_w.h"
#include "astro.h"
#include "host.h"
#include "xedata.h"
#include "mainmodel.h"
#include "earthscene_w.h"
#include "favs_w.h"
#include "marsscene_w.h"
#include "moonscene_w.h"
#include "moonsview_w.h"
#include "prefs_w.h"
#include "eyeps_w.h"
#include "skyscene_w.h"
#include "toolscene_w.h"
#include "solsysscene_w.h"
#include "psout.h"

typedef const char *String;
extern String fallbacks[];

static ResDB db;

class ShotHost : public Host
{
    public:
	void message (int, const char *text) override { fprintf (stderr, "%s\n", text); }
	const char *getRes (const char *name, const char *def) override
	{
	    const char *v = db.getApp (name);
	    return (v ? v : def);
	}
	void setRes (const char *name, const char *val) override { db.setApp (name, val); }
	void registerRes (const char *, char *) override {}
	void progressBegin (void) override {}
	void progress (int) override {}
	void progressEnd (void) override {}
	void cancelBegin (void) override {}
	void cancelEnd (void) override {}
	int cancelled (void) override { return (0); }
	long watchFd (int, HostFdFn, void *) override { return (0); }
	void unwatchFd (long) override {}
	int wantAltNames (void) override { return (0); }
	int wantFavSingle (void) override { return (0); }
	void objectsChanged (int) override { fav_newdb(); }
	void catalogsChanged (void) override {}
	void favAdd (Obj *op) override { fav_add (op); }
	int favLoaded (void) override { return (fav_get_loaded (NULL)); }
	Obj *favScan (int *np, int m) override { return (fav_scan (np, m)); }
	char *privateDir (void) override
	{
	    static std::string d;
	    d = expand_home ("~/.xephem");
	    return (&d[0]);
	}
	Now *now (void) override { return (&mainmodel().now); }
	void splash (const char *) override {}
	void busy (int) override {}
};
static ShotHost host;

class NoView : public MainView
{
    public:
	void show (MVFid, const char *) override {}
	void status (const char *) override {}
	void goLabel (const char *) override {}
	void newcir (int) override {}
	void markers (int, int, int) override {}
	void timer (long) override {}
	void calendar (const CalState &) override {}
	void progress (int) override {}
};
static NoView nv;

/* libip's FITS reader reports its progress to it */
void pm_set (int);
void pm_set (int) {}

static int
ppm (const XCanvas &c, const char *fn)
{
	FILE *fp = fopen (fn, "wb");

	if (!fp) {
	    perror (fn);
	    return (-1);
	}
	fprintf (fp, "P6\n%d %d\n255\n", c.width(), c.height());
	for (int i = 0; i < c.width()*c.height(); i++) {
	    uint32_t p = c.pixels()[i];
	    putc ((int)(p >> 16) & 255, fp);
	    putc ((int)(p >> 8) & 255, fp);
	    putc ((int)p & 255, fp);
	}
	fclose (fp);
	return (0);
}

/* 67: what Print... writes, to VIEW_PS's file, as the Print window's settings say */
template <class S> static void
print (S &s)
{
	const char *fn = getenv ("VIEW_PS");
	PSOut out;
	FILE *fp;

	if (!fn || !(fp = fopen (fn, "wb")))
	    return;
	out.color = vr_flag ({"Print", "Color", "set"});
	out.a4 = vr_flag ({"Print", "A4", "set"});
	out.thick = vr_flag ({"Print", "Thick", "set"});
	out.open (fp);
	s.print (out);
	(void) out.close ("");
}

int
main (int ac, char *av[])
{
#ifdef _WIN32
	/* Wine keeps its caller's HOME to itself: view_w_compare.py says it again */
	if (getenv ("VIEW_SHOTS_HOME"))
	    (void) setenv ("HOME", getenv ("VIEW_SHOTS_HOME"), 1);
#endif
	if (ac != 6 && ac != 9) {
	    fprintf (stderr, "usage: view_w_shot res view w h out.ppm [topw toph top.ppm]\n");
	    return (1);
	}
	db.loadFile (av[1], 1);
	for (String *pp = fallbacks; *pp; pp++)
	    db.putLine (*pp, 0);
	host_install (&host);
	vr_setdb (&db);
	time_fromsys (&mainmodel().now);
	prefs_init (db);
	mainmodel().attach (&nv);
	mainmodel().initres();

	if (getenv ("VIEW_SHOTS_EPOCH")) {
	    /* as time_fromsys, which view_shots.py's shim freezes for the Motif program */
	    mainmodel().now.n_mjd = 25567.5 + atof (getenv ("VIEW_SHOTS_EPOCH"))/3600.0/24.0;
	    mainmodel().DeltaT = deltat (mainmodel().now.n_mjd);
	    tz_fromsys (&mainmodel().now);	/* summer time or not, then (56) */
	    mainmodel().redraw (1);
	}
	db_loadinitial();

	if (char *a = strstr (av[2], "+ano")) {		/* 68: the user annotation */
	    std::string msg;
	    *a = '\0';
	    if (!annots().load ("annotation.ano", msg))
		fprintf (stderr, "%s\n", msg.c_str());
	}

	int w = atoi (av[3]), h = atoi (av[4]);
	for (const MoonsKind &k : moonskinds)
	    if (!strcmp (k.res, av[2])) {
		MoonsScene s (k);
		s.main.resize (w, h);
		if (ac == 9) {
		    s.topview = 1;
		    s.top.resize (atoi (av[6]), atoi (av[7]));
		}
		s.update (&mainmodel().now, 1);
		print (s);
		return (ppm (s.main, av[5]) < 0 || (ac == 9 && ppm (s.top, av[8]) < 0));
	    }
	std::string err;
	if (!strcmp (av[2], "Mars")) {
	    MarsScene s;
	    if (!s.load (err)) {
		fprintf (stderr, "%s\n", err.c_str());
		return (1);
	    }
	    s.main.resize (s.size(), s.size());
	    s.stats (&mainmodel().now);
	    s.redraw (1);
	    print (s);
	    return (ppm (s.main, av[5]) < 0);
	}
	if (!strcmp (av[2], "Moon")) {
	    MoonScene s;
	    if (!s.load (err)) {
		fprintf (stderr, "%s\n", err.c_str());
		return (1);
	    }
	    s.main.resize (s.width(), s.height());
	    s.redraw (&mainmodel().now);
	    print (s);
	    return (ppm (s.main, av[5]) < 0);
	}
	if (!strncmp (av[2], "Sky", 3)) {	/* 56 */
	    SkyScene s;
	    const char *at = strstr (av[2], "+bg:");
	    if (at)
		s.bg_p = (uint32_t)strtoul (at + 4, NULL, 16);
	    if (strstr (av[2], "+eyep"))
		eyepieces().start();
	    s.up = true;
	    s.resized (w, h);
	    if (strstr (av[2], "+trail")) {
		DBScan dbs;
		Obj *op;
		for (db_scaninit (&dbs, PLANETM, NULL, 0); (op = db_scan (&dbs)) != NULL; )
		    if (is_planet (op, MOON))
			break;
		TrState t = s.trstate;
		t.i = TRI_HOUR;
		std::vector<TrTS> ts ((size_t)t.nticks);
		trt_stamps (&mainmodel().now, &t, ts.data());
		s.mktrail (op, ts.data(), &t);
	    }
	    if ((at = strstr (av[2], "+at:")) != NULL) {
		double altdec, azra;
		if (sscanf (at, "+at:%d,%d", &s.ptr.x, &s.ptr.y) == 2 && s.unloc (s.ptr.x, s.ptr.y, &altdec, &azra))
		    s.report (0, 0, s.ptr.x, s.ptr.y, altdec, azra);
	    }
	    if ((at = strstr (av[2], "+fits:")) != NULL || (at = strstr (av[2], "+tools:")) != NULL) {	/* 62 */
		if (!s.im_read (strchr (at, ':') + 1))
		    return (1);
		for (int i = 0; i < 4; i++)
		    s.img.contrast (sic_duller);
		s.img.contrast (sic_brighter);
		s.im_show();
	    }
	    if (strstr (av[2], "+tools:")) {
		int x, y;
		for (XCanvas *c : {&s.img.glrowcv, &s.img.glcolcv, &s.img.slicecv})
		    c->resize (300, 120);
		s.img.glrow = s.img.glcol = 1;
		s.im_slice (-1, 60, 80);
		s.im_slice (1, 300, 200);
		s.im_snap (w/2, h/2, &x, &y);
		s.im_glass (true, x, y, true);
		double ix, iy;
		svv_win2im (s.view(), x, y, &ix, &iy);
		s.im_photom (ix, iy);
		s.wzm.x0 = 100; s.wzm.y0 = 120; s.wzm.x1 = 180; s.wzm.y1 = 170;
		s.zoomok = true;
		s.zm_draw();
		s.im_roi();
		printf ("%s\n%s\n%s\n%s\n", s.img.stats (40).c_str(), s.img.glasstxt.c_str(), s.img.phtxt.c_str(), s.img.roitxt.c_str());
		XCanvas hist (300, 50);
		s.img.drawHistogram (hist);
		std::string o = av[5];
		(void) ppm (hist, (o + ".hist").c_str());
		(void) ppm (s.img.glrowcv, (o + ".row").c_str());
		(void) ppm (s.img.glcolcv, (o + ".col").c_str());
		(void) ppm (s.img.slicecv, (o + ".slice").c_str());
	    }
	    print (s);
	    return (ppm (s.win, av[5]) < 0);
	}
	if (!strncmp (av[2], "SolarSystem", 11)) {
	    SolSysScene s;
	    s.main.resize (w, h);
	    s.reset (&mainmodel().now);
	    if (strstr (av[2], "+trails")) {
		TrState t = s.trstate;
		std::vector<TrTS> ts ((size_t)t.nticks);
		trt_stamps (&mainmodel().now, &t, ts.data());
		s.newtrail (ts.data(), &t);
	    }
	    s.redraw (0);
	    if (ac == 9) {
		s.second.resize (atoi (av[6]), atoi (av[7]));
		s.redraw (1);
	    }
	    print (s);
	    return (ppm (s.main, av[5]) < 0 || (ac == 9 && ppm (s.second, av[8]) < 0));
	}
	if (!strncmp (av[2], "Earth", 5)) {
	    EarthScene s;
	    s.nsites = [] () { return (mainmodel().nsites()); };
	    s.site = [] (int i) { return (mainmodel().site (i)); };
	    s.buildfavs();
	    s.setelatlng (mainmodel().now.n_lat, mainmodel().now.n_lng);
	    s.main.resize (w, h);
	    s.resized();
	    if (strstr (av[2], "+objs") && s.nfavs > 2) {
		for (int i : {2, 0}) {
		    s.objs[(size_t)i].show = 1;
		    s.changed (i, &s.objs[(size_t)i].show);
		}
		EarthObj &o = s.objs[2];
		o.showtr = 1;
		s.changed (2, &o.showtr);
		TrState t = o.trstate;
		std::vector<TrTS> ts ((size_t)t.nticks);
		trt_stamps (&mainmodel().now, &t, ts.data());
		s.mktrail (2, ts.data(), &t);
	    }
	    if (const char *p = strstr (av[2], "+at:")) {	/* the pointer's place, written over the picture */
		int x = 0, y = 0;
		double lt, lg;
		if (sscanf (p, "+at:%d,%d", &x, &y) == 2 && s.over (x, y, &lt, &lg))
		    s.track (lt, lg);
	    }
	    print (s);
	    return (ppm (s.main, av[5]) < 0);
	}
	if (!strncmp (av[2], "Plot:", 5)) {		/* 63: with the pointer at x,y before the file's name */
	    PlotScene s;
	    int x = -1, y = -1, n = 0;
	    const char *fn = av[2] + 5;
	    if (sscanf (fn, "%d,%d:%n", &x, &y, &n) == 2 && n)
		fn += n;
	    s.main.resize (w, h);
	    if (!s.open (fn) || !s.draw (err)) {
		fprintf (stderr, "%s: %s\n", fn, err.c_str());
		return (1);
	    }
	    if (x >= 0)
		s.coords (x, y);
	    print (s);
	    return (ppm (s.main, av[5]) < 0);
	}
	if (!strcmp (av[2], "Night")) {
	    NightScene s;
	    s.main.resize (w, h);
	    s.draw (&mainmodel().now);
	    print (s);
	    return (ppm (s.main, av[5]) < 0);
	}
	if (!strcmp (av[2], "Sun")) {
	    SunScene s;
	    std::vector<std::string> f = s.gather();
	    if (f.empty() || !s.load (f[0], err)) {
		fprintf (stderr, "Sun: %s\n", err.c_str());
		return (1);
	    }
	    print (s);
	    return (ppm (s.main, av[5]) < 0);
	}
	fprintf (stderr, "no view %s\n", av[2]);
	return (1);
}
