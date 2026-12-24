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
/* datatable_test.cpp: every Data Table cell without a GUI (data/datatable.h).
 * [patched] 19, requested by Forrest Cowcat.
 * Prints each cell's text, logged value and kind for the objects of tests/datatable_test.fav
 * at 2026-12-19 22:00 UTC, in Hi and Low precision (Low also English units and UTC), and
 * compares with tests/datatable_test.expected.
 * usage: datatable_test <datatable_test.fav> <expected> [--write]     exit 0 = pass
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>
#include <string>
#include <vector>

#include "xedata.h"
#include "host.h"
#include "datatable.h"

static std::vector<Obj>
load_favs (const char *fn)
{
	std::vector<Obj> v;
	FILE *fp = fopen (fn, "r");
	char line[1024], msg[1024];

	if (!fp) {
	    perror (fn);
	    exit (2);
	}
	while (fgets (line, sizeof(line), fp)) {
	    char *b = strstr (line, "'>"), *e = strstr (line, "</favorite>");
	    if (!b || !e)
		continue;
	    *e = '\0';
	    for (b += 2; *b == ' '; b++)
		continue;
	    Obj o;
	    if (db_crack_line (b, &o, NULL, 0, msg) < 0) {
		printf ("FAIL: %s: %s\n", b, msg);
		exit (1);
	    }
	    v.push_back (o);
	}
	fclose (fp);
	return (v);
}

int
main (int ac, char *av[])
{
	if (ac < 3) {
	    printf ("usage: %s <datatable_test.fav> <expected> [--write]\n", av[0]);
	    return (2);
	}
	Now *np = xehost().now();
	cal_mjd (12, 19.0 + 22.0/24.0, 2026, &np->n_mjd);
	np->n_epoch = J2000;
	np->n_lat = degrad (40.75);
	np->n_lng = degrad (-73.8);
	np->n_tz = 5;
	strcpy (np->n_tznm, "EST");
	np->n_pressure = 1010;
	np->n_temp = 10;
	np->n_elev = 0;
	np->n_dip = degrad (0.833);

	/* BUGFIXES 24: refract() used to loop forever here (1010 typed in English units) */
	int rbad = 0;
	for (double tadeg : {-8.17, -8.16, -7.87, -5.65, -5.22}) {
	    double aa, pr = tadeg < -6 ? 1010*33.86 : 2000;
	    refract (pr, 10, degrad(tadeg), &aa);
	    if (aa != degrad(tadeg)) {
		printf ("FAIL: refract (%g hPa, %g deg) = %g\n", pr, tadeg, raddeg(aa));
		rbad++;
	    }
	}
	double aa;
	refract (1010, 10, 0.0, &aa);
	if (fabs (raddeg(aa)*60 - 29.1) > 1) {	/* about half a degree at the horizon */
	    printf ("FAIL: refract at the horizon %g arc minutes\n", raddeg(aa)*60);
	    rbad++;
	}
	if (rbad) {
	    printf ("DATATABLE_TEST: FAIL\n");
	    return (1);
	}

	std::vector<Obj> favs = load_favs (av[1]);
	std::string out;
	char buf[256];

	for (int pass = 0; pass < 2; pass++) {
	    pref_set (PREF_DPYPREC, pass ? PREF_LOPREC : PREF_HIPREC);
	    pref_set (PREF_UNITS, pass ? PREF_ENGLISH : PREF_METRIC);
	    pref_set (PREF_ZONE, pass ? PREF_UTCTZ : PREF_LOCALTZ);
	    Obj sep = favs[pass ? 1 : 0];		/* Moon, then Sun */
	    obj_cir (np, &sep);
	    for (Obj o : favs) {
		RiseSet rs;
		obj_cir (np, &o);
		/* as dm_riset with Limb and Horizon 0 */
		riset_cir (np, &o, degrad(o.s_size/3600./2.0), &rs);
		for (int c = 0; c < NDMCol; c++) {
		    DtCell cell;
		    dt_format (np, &o, &rs, c, &sep, cell);
		    snprintf (buf, sizeof(buf), "%d %-14.14s %2d |%s| %.9g %d\n", pass, o.o_name, c,
							cell.s, cell.v, cell.num);
		    out += buf;
		}
	    }
	}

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
	    printf ("DATATABLE_TEST: FAIL\n");
	    return (1);
	}
	printf ("%zu cells same as expected\nDATATABLE_TEST: PASS\n", (size_t)std::count (out.begin(), out.end(), '\n'));
	return (0);
}
