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
/* tzposix_test.cpp: data/tzposix.cpp against the C library's TZ (glibc), for every rule in
 * auxil/xephem_sites with a rule or a zone of its own, 1968 to 2037: random times and the seconds around each change.  On Windows,
 * whose C library does not know the rules, a few known answers only.  usage: tzposix_test <share>
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <map>
#include <random>
#include <string>
#include <vector>

#include "xedata.h"

#ifndef _WIN32
/* what tz_fromsys gets from the C library */
static void
system_tz (time_t t, double *hrs, char name[], size_t n)
{
	struct tm g = *gmtime (&t);
	g.tm_isdst = 0;
	double gmkt = (double)mktime (&g);
	struct tm l = *localtime (&t);
	l.tm_isdst = 0;
	double lmkt = (double)mktime (&l);
	*hrs = (gmkt - lmkt)/3600.0;
	strftime (name, n, "%Z", &l);
}
#endif

int
main (int ac, char *av[])
{
	int bad = 0, n = 0, nrules = 0;
	static const struct { const char *spec; long long t; long west; const char *name; } known[] = {
	    {"CST6CDT", 1797631200, 21600, "CST"}, {"CST6CDT", 1782000000, 18000, "CDT"},
	    {"EST-10EDT,M10.5.0,M3.5.0", 1797631200, -39600, "EDT"},
	    {"EST-10EDT,M10.5.0,M3.5.0", 1782000000, -36000, "EST"},
	    {"GMT0BST,M3.5.0,M10.5.0", 1774141200, 0, "GMT"},	/* 2026-03-22: not yet, as in the US */
	    {"CST6CDT", -1000000000, 21600, "CST"}, {"IST-5:30", 0, -19800, "IST"},
	};
	for (auto &k : known) {
	    long w = 0;
	    char nm[32] = "";
	    n++;
	    if (!tz_posix (k.spec, k.t, &w, nm, sizeof(nm)) || w != k.west || strcmp (nm, k.name)) {
		printf ("%s at %lld: %ld %s, not %ld %s\n", k.spec, k.t, w, nm, k.west, k.name);
		bad++;
	    }
	}
	(void)ac; (void)av;
#ifndef _WIN32
	std::map<std::string, int> rules;
	std::string fn = std::string (ac > 1 ? av[1] : ".") + "/auxil/xephem_sites";
	FILE *fp = fopen (fn.c_str(), "r");
	char line[1024];
	if (!fp) {
	    perror (fn.c_str());
	    return (1);
	}
	while (fgets (line, sizeof(line), fp)) {
	    char *p = strrchr (line, ';');
	    if (line[0] == '#' || !p)
		continue;
	    std::string r;
	    for (p++; *p; p++)
		if (*p > ' ')
		    r += *p;
	    if (!r.empty())
		rules[r]++;
	}
	fclose (fp);

	std::mt19937 rng (50);
	for (auto &kv : rules) {
	    const char *z = kv.first.c_str();
	    int nb = 0;
	    /* names glibc has no zone for and no rule given: it mixes in New York's (AST4ADT is
	     * "EST" from 2038, EST-5EDT 5 hours west).  And one it can not read, MET-1MET(DST).
	     */
	    if ((strstr (z, "DT") && !strchr (z, ',') && strcmp (z, "EST5EDT") && strcmp (z, "CST6CDT")
			&& strcmp (z, "MST7MDT") && strcmp (z, "PST8PDT")) || strchr (z, '(')) {
		printf ("%-28s not compared (%d sites)\n", z, kv.second);
		continue;
	    }
	    setenv ("TZ", z, 1);
	    tzset();
	    std::vector<time_t> ts;
	    for (int i = 0; i < 3000; i++)
		ts.push_back ((time_t)(-63158400LL + (long long)(rng()/4294967296.0*2208988800.0)));
	    /* every hour where the C library's own answer changes */
	    double h0 = 0, h1;
	    char nm[64], nm2[64];
	    for (time_t t = 1167609600; t < 1167609600 + 12LL*365*86400; t += 3600) {
		struct tm l = *localtime (&t);
		h1 = (double)l.tm_gmtoff;
		if (h1 != h0)
		    for (int d = -7300; d <= 7300; d += 100)
			ts.push_back (t + d);
		h0 = h1;
	    }
	    for (time_t t : ts) {
		long w = 0;
		system_tz (t, &h1, nm, sizeof(nm));
		n++;
		if (!tz_posix (z, (long long)t, &w, nm2, sizeof(nm2)) || w/3600.0 != h1 || strcmp (nm, nm2)) {
		    if (nb++ < 3)
			printf ("%-28s %lld: %g %s, the C library %g %s\n", z, (long long)t, w/3600.0, nm2, h1, nm);
		}
	    }
	    nrules++;
	    if (nb)
		printf ("%-28s %d of %d differ (%d sites)\n", z, nb, (int)ts.size(), kv.second);
	    bad += nb;
	}
#endif
	printf ("%d rules, %d times, %d differ\n", nrules, n, bad);
	printf ("TZPOSIX_TEST RESULT: %s\n", bad ? "FAIL" : "PASS");
	return (bad ? 1 : 0);
}
