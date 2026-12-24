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
/* resdb_test.cpp: the Windows interface's resource database (CowKit's cowkit_motif/Xlib/Xrm) against
 * libX11's own Xrm, on Linux.  Both get the same entries in the same order as the Motif
 * program (addOurDBs: the user's file, then fallbacks[] without override); then every
 * resource name in them, with assorted extra levels where a '*' allows them, assorted class
 * names, and mixtures, is looked up in both.  The answers must be the same.
 * 48, requested by Forrest Cowcat.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>
#include <random>

#include <X11/Xlib.h>
#include <X11/Xresource.h>

#include "resdb.h"

typedef const char *String;	/* as GUI/win32/xshim/Xm/Xm.h */
extern String fallbacks[];
extern char Version_resource[50];	/* in fallbacks.cpp */

static std::vector<std::string>
split (const char *line, std::vector<bool> &loose)
{
	std::vector<std::string> out;
	std::string cur;
	bool l = false;
	const char *p = line;

	loose.clear();
	while (*p == ' ' || *p == '\t')
	    p++;
	for (; *p && *p != ':'; p++) {
	    if (*p == '.' || *p == '*') {
		if (!cur.empty()) {
		    out.push_back (cur);
		    loose.push_back (l);
		    cur.clear();
		    l = false;
		}
		if (*p == '*')
		    l = true;
	    } else if (*p != ' ')
		cur += *p;
	}
	if (!cur.empty()) {
	    out.push_back (cur);
	    loose.push_back (l);
	}
	return (out);
}

int
main (int argc, char *argv[])
{
	if (argc < 2) {
	    fprintf (stderr, "usage: resdb_test <tests/resdb_test.res>\n");
	    return (2);
	}
	sprintf (Version_resource, "XEphem.Version: 4.3.0.48");
	XrmInitialize();

	/* as addOurDBs: user's file into the display db, then fallbacks[] not overriding */
	XrmDatabase xdb = NULL, fbdb = NULL;
	XrmCombineFileDatabase (argv[1], &xdb, True);
	for (String *pp = fallbacks; *pp; pp++)
	    XrmPutLineResource (&fbdb, *pp);
	XrmCombineDatabase (fbdb, &xdb, False);

	ResDB rdb;
	if (rdb.loadFile (argv[1], 1) < 0) {
	    printf ("can not read %s\n", argv[1]);
	    return (2);
	}
	for (String *pp = fallbacks; *pp; pp++)
	    rdb.putLine (*pp, 0);

	/* every spec from both sources */
	std::vector<std::string> specs;
	for (String *pp = fallbacks; *pp; pp++)
	    specs.push_back (*pp);
	FILE *fp = fopen (argv[1], "r");
	char buf[1024];
	while (fp && fgets (buf, sizeof(buf), fp))
	    if (buf[0] != '!' && strchr (buf, ':'))
		specs.push_back (buf);
	if (fp)
	    fclose (fp);

	std::vector<std::string> words;
	for (auto &s : specs) {
	    std::vector<bool> lo;
	    for (auto &w : split (s.c_str(), lo))
		words.push_back (w);
	}
	/* Xrm itself strays from its rules in one corner: with "XEphem.Foo*Bar", "XEphem.Foo.Baz.Bar"
	 * and any "XEphem*A*B" in the database, XEphem.height.Foo.Mars.Bar finds the first, which
	 * does not match it (the second is what triggers it: a tight chain below a tight child that
	 * also has a loose part).  XEphem's fallbacks[] have no tight entry of more than one level
	 * and Save writes only XEphem*... or XEphem.name, so it can not happen to XEphem; that corner
	 * is left out of tests/resdb_test.res.  The application's own name is kept to the top level
	 * too (no widget of XEphem is called XEphem). */
	std::vector<std::string> w2;
	for (auto &w : words)
	    if (w != "XEphem")
		w2.push_back (w);
	words.swap (w2);
	words.push_back ("AnyClass");
	words.push_back ("XmForm");
	words.push_back ("Unknown");

	std::mt19937 rng (48);
	auto pick = [&](const std::vector<std::string> &v) { return v[rng() % v.size()]; };

	long n = 0, bad = 0, found = 0;
	auto check = [&](std::vector<std::string> names, std::vector<std::string> classes) {
	    std::vector<XrmQuark> nq, cq;
	    for (auto &x : names) nq.push_back (XrmStringToQuark (x.c_str()));
	    for (auto &x : classes) cq.push_back (XrmStringToQuark (x.c_str()));
	    nq.push_back (NULLQUARK);
	    cq.push_back (NULLQUARK);
	    XrmRepresentation type;
	    XrmValue v;
	    const char *xv = NULL;
	    if (XrmQGetResource (xdb, nq.data(), cq.data(), &type, &v) && v.addr)
		xv = (const char *)v.addr;
	    const char *rv = rdb.get (names, classes);
	    n++;
	    if (xv)
		found++;
	    if ((!xv) != (!rv) || (xv && strcmp (xv, rv))) {
		if (bad++ < 20) {
		    printf ("DIFF:");
		    for (size_t i = 0; i < names.size(); i++)
			printf (" %s(%s)", names[i].c_str(), classes[i].c_str());
		    printf ("\n  Xrm: %s\n  ResDB: %s\n", xv ? xv : "(none)", rv ? rv : "(none)");
		}
	    }
	};

	for (int round = 0; round < 40; round++) {
	    for (auto &s : specs) {
		std::vector<bool> lo;
		std::vector<std::string> comps = split (s.c_str(), lo);
		std::vector<std::string> names, classes;
		for (size_t i = 0; i < comps.size(); i++) {
		    /* a '*' may stand for no level or for several */
		    if (lo[i] || (i == 0 && round % 3 == 1)) {
			int extra = (round == 0) ? 0 : (int)(rng() % 3);
			for (int k = 0; k < extra; k++) {
			    names.push_back (round % 2 ? pick (words) : "Lvl" + std::to_string (k));
			    classes.push_back (rng() % 4 ? "XmForm" : pick (words));
			}
		    }
		    std::string nm = comps[i] == "?" ? pick (words) : comps[i];
		    if (rng() % 7 == 0)
			nm = pick (words);
		    names.push_back (nm);
		    classes.push_back (rng() % 5 == 0 ? pick (words) : (rng() % 2 ? "AnyClass" : "C" + nm));
		}
		if (names.empty() || names[0] != "XEphem") {
		    names.insert (names.begin(), "XEphem");
		    classes.insert (classes.begin(), "XEphem");
		}
		check (names, classes);
	    }
	}
	/* the application resources, as getXRes asks */
	for (auto &w : words)
	    check ({"XEphem", w}, {"XEphem", "AnyClass"});

	/* a few answers by hand */
	struct { const char *name, *want; } apps[] = {
	    {"ShareDir", "/tmp/share"}, {"viewsFont", "fixed"}, {"Version", "4.3.0.48"},
	    {"LongLine", "one two three"}, {"Esc", "a\nb\\cAx"}, {"Spaces", "lead and trail   "},
	};
	for (auto &a : apps) {
	    const char *v = rdb.getApp (a.name);
	    if (!v || strcmp (v, a.want)) {
		printf ("getApp(%s) = %s, want %s\n", a.name, v ? v : "(none)", a.want);
		bad++;
	    }
	}
	rdb.setApp ("ShareDir", "C:\\xephem\nignored");
	const char *v = rdb.getApp ("ShareDir");
	if (!v || strcmp (v, "C:xephem")) {	/* "\x" is x, as Xrm reads it */
	    printf ("setApp: %s\n", v ? v : "(none)");
	    bad++;
	}

	printf ("%ld lookups, %ld found, %ld differ; %zu entries\n", n, found, bad, rdb.size());
	printf ("RESDB_TEST RESULT: %s\n", bad ? "FAIL" : "PASS");
	return (bad ? 1 : 0);
}
