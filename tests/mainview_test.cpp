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
/* mainview_test.cpp: the main window's numbers without a GUI (data/mainview.h).
 * [patched] 21, requested by Forrest Cowcat.
 * Five sites (New York, Svalbard, Sydney, 0/0, McMurdo) on four dates, with two sets of
 * preferences: the Night box, the Local and Time boxes, the magnetic declination, every kind of
 * time step forwards and backwards (not the computer's clock), and the Step field for each step
 * kind and size; text, logged value and kind of each, compared with tests/mainview_test.expected.
 * usage: mainview_test <share dir> <expected> [--write]     exit 0 = pass
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>

#include "xedata.h"
#include "host.h"
#include "mainview.h"

typedef DtCell Cell1;
static void put (const char *tag, const Cell1 &c);
static void my_riset (Now *np, Obj *op, RiseSet *rsp);
static std::string &outs ();

static void
do_twilight (Now n)
{
	MVTwilight t;
	mv_twilight (&n, t);
	put ("dawn", t.dawn_c); put ("dusk", t.dusk_c); put ("lon", t.lon_c); put ("dip", t.dip_c);
	put ("lstm", t.lstm_c);
}

static void
do_now (Now n, int autodt, double DeltaT)
{
	MVNow f;
	mv_now (&n, 1, autodt, DeltaT, f);
	put ("tzn", f.tzn_c); put ("tzone", f.tzone_c); put ("ld", f.ld_c); put ("lt", f.lt_c);
	put ("dt", f.dt_c); put ("ut", f.ut_c); put ("ud", f.ud_c); put ("jd", f.jd_c);
	put ("lst", f.lst_c); put ("lat", f.lat_c); put ("lng", f.lng_c); put ("elev", f.elev_c);
	put ("temp", f.temp_c); put ("pres", f.pres_c); put ("epoch", f.epoch_c);
}

static void
do_magdecl (Now n)
{
	DtCell c;
	char msg[1024] = "", b[1200];
	int s = mv_magdecl (&n, c, msg);
	put ("mag", c);
	const char *m = strstr (msg, "wmm.cof");	/* not the share dir, which differs */
	snprintf (b, sizeof(b), "  magdecl %d %s\n", s, s < 0 ? (m ? m : msg) : "");
	outs() += b;
}

static void
do_step (Now n, int sc, int rev, double tminc)
{
	char msg[128] = "", b[256];
	int r = mv_step (&n, (StepCode)sc, rev, tminc, my_riset, msg);
	snprintf (b, sizeof(b), "  step %d %d: %d %.9f %s\n", sc, rev, r, n.n_mjd, r < 0 ? msg : "");
	outs() += b;
}

static void
do_tminc (int sc, const char *title, double inc)
{
	DtCell c;
	mv_tminc ((StepCode)sc, title, inc, c);
	put ("tminc", c);
}

/* ---- shared driver (tests/mainview_test.cpp and the one-off oracle) ---- */
static std::string out;
static void
put (const char *tag, const Cell1 &c)
{
	char b[256];
	snprintf (b, sizeof(b), "  %-6s |%s| %.9g %d\n", tag, c.s, c.v, c.num);
	out += b;
}

static void
my_riset (Now *np, Obj *op, RiseSet *rsp)
{
	/* as dm_riset with the Data Table's defaults: Limb, horizon 0 */
	riset_cir (np, op, degrad(op->s_size/3600./2.0), rsp);
}

static void
run_all ()
{
	struct { double slat, slng, stz; const char *sname; } sites[] = {
	    {40.75, -73.8, 5, "EST"}, {78.2, 15.6, -1, "CET"}, {-33.9, 151.2, -11, "AEDT"},
	    {0, 0, 0, "UTC"}, {-77.8, 166.7, -13, "NZDT"}};
	struct { int m; double d; int y; } dates[] = {{12, 19.9, 2026}, {6, 21.3, 2026}, {3, 20.5, 2027},
	    {1, 1.0, 1990}};
	char b[256];

	for (auto &st : sites)
	    for (auto &dt : dates) {
		Now n;
		memset (&n, 0, sizeof(n));
		cal_mjd (dt.m, dt.d, dt.y, &n.n_mjd);
		n.n_lat = degrad (st.slat);
		n.n_lng = degrad (st.slng);
		n.n_tz = st.stz;
		strcpy (n.n_tznm, st.sname);
		n.n_temp = 10;
		n.n_pressure = 1010;
		n.n_elev = 120/ERAD;
		n.n_dip = degrad (18);
		n.n_epoch = J2000;
		snprintf (b, sizeof(b), "== %s %d/%g/%d\n", st.sname, dt.m, dt.d, dt.y);
		out += b;
		for (int pass = 0; pass < 2; pass++) {
		    pref_set (PREF_ZONE, pass ? PREF_UTCTZ : PREF_LOCALTZ);
		    pref_set (PREF_UNITS, pass ? PREF_ENGLISH : PREF_METRIC);
		    pref_set (PREF_DATE_FORMAT, pass ? PREF_YMD : PREF_MDY);
		    pref_set (PREF_DPYPREC, pass ? PREF_LOPREC : PREF_HIPREC);
		    Now n2 = n;
		    if (pass) {
			n2.n_epoch = EOD;
			n2.n_dip = degrad (6);
		    }
		    snprintf (b, sizeof(b), " pass %d\n", pass);
		    out += b;
		    do_twilight (n2);
		    do_now (n2, pass, 74.61 + pass);
		    do_magdecl (n2);
		    for (int sc = 0; sc <= STEPMOONSET_SS; sc++) {
			if (sc == RTC_SS)
			    continue;	/* steps by the computer's clock */
			for (int rev = 0; rev < 2; rev++)
			    do_step (n2, sc, rev, pass ? 27.3215*24. : 1.0);
		    }
		}
	    }

	const char *titles[] = {"Dawn", "Clock", "Full moon"};
	double incs[] = {0, 1.0, -1.0, 5./60., 24.*SIDRATE, 47.99, 48.0, -72.5, 27.3215*24., 1e5};
	for (int sc = 0; sc <= STEPMOONSET_SS; sc++)
	    for (double inc : incs)
		do_tminc (sc, titles[sc % 3], inc);
}

static std::string &outs () { return (out); }

int
main (int ac, char *av[])
{
	if (ac < 3) {
	    printf ("usage: %s <share dir> <expected> [--write]\n", av[0]);
	    return (2);
	}
	xehost().setRes ("ShareDir", av[1]);
	run_all ();

	if (ac > 3 && !strcmp (av[3], "--write")) {
	    fputs (out.c_str(), stdout);
	    return (0);
	}
	FILE *fp = fopen (av[2], "r");
	if (!fp) {
	    perror (av[2]);
	    return (2);
	}
	std::string exp;
	char buf[512];
	while (fgets (buf, sizeof(buf), fp))
	    exp += buf;
	fclose (fp);
	if (exp != out) {
	    size_t i = 0;
	    while (i < exp.size() && i < out.size() && exp[i] == out[i])
		i++;
	    size_t ls = out.rfind ('\n', i);
	    ls = ls == std::string::npos ? 0 : ls + 1;
	    printf ("first difference: %s\n", out.substr (ls, out.find ('\n', ls) - ls).c_str());
	    printf ("MAINVIEW_TEST: FAIL\n");
	    return (1);
	}
	int n = 0;
	for (char c : out)
	    n += c == '\n';
	printf ("%d lines same as expected\nMAINVIEW_TEST: PASS\n", n);
	return (0);
}
