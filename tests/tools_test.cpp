/*
 * C++17 port portions Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * Based on XEphem 4.3.0, Copyright (c) 1990-2025 Elwood Charles Downey, MIT License.
 */
/* tools_test.cpp: the tool windows' logic without a GUI.  [patched] 40, requested by Forrest
 * Cowcat.  The Solve tool's four goals (data/solver.cpp) run as the main loop runs them on
 * made-up functions; Close Pairs (data/closepairs.cpp) over Messier.edb, SKY2k65.edb and the
 * planets with several separations, limits and options; trail time stamps and the trail state
 * resource (data/trailtimes.cpp) for every interval, rounding and label code; the sites file
 * (data/sitesfile.cpp): the shipped xephem_sites and a made-up one, sort, abbreviations, glob
 * search, the saved line read back; the image gallery index (data/gallery.cpp): the shipped
 * gallery plus made-up private indexes, sort, lookups by name and by object.
 * Host messages and the progress meter are part of the report.
 * Compared with tests/tools_test.expected.
 * usage: tools_test <share dir> <tmp dir> <expected> [--write]     exit 0 = pass
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <string>
#include <vector>
#include <sys/stat.h>

#include "xedata.h"
#include "db.h"
#include "host.h"
#include "preferences.h"
#include "solver.h"
#include "closepairs.h"
#include "trts.h"
#include "sitesfile.h"
#include "gallery.h"
#include "expected_win.h"	/* 71 */

static std::string out;
static void say (const char *fmt, ...);

/* the GUI's spellings */
static SolverState S;
#define	srch_tmscalled	S.tmscalled
#define	tmlimit		S.tmlimit
static int srch_max (double m, double v, double *t) { return (slv_max (S, m, v, t)); }
static int srch_min (double m, double v, double *t) { return (slv_min (S, m, v, t)); }
static int srch_solve0 (double m, double v, double *t) { return (slv_solve0 (S, m, v, t)); }
static int srch_binary (double m, double v, double *t) { return (slv_binary (S, m, v, t)); }

typedef CPBand Band;
typedef CPPair Pair;
static void pm_set (int p);
static int init_bands (double sep, double mag, Band **bpp) { return (cp_init_bands (sep, mag, bpp, pm_set)); }
static int find_close (Band bp[], int nb, double maxsep, int wander, int ownmoons, Pair **ppp)
	{ return (cp_find_close (bp, nb, maxsep, wander, ownmoons, ppp, pm_set)); }
static void free_band (Band bp[], int nb) { cp_free_band (bp, nb); }
static void dspl_lines (Pair pp[], int np, std::vector<std::string> &lines) { cp_lines (pp, np, lines, pm_set); }
static void count_msg (char buf[128], int ns, double sep) { cp_count_msg (buf, ns, sep); }

static void do_stamps (Now *np, TrState *sp, TrTS *ttp) { trt_stamps (np, sp, ttp); }
static void setres (char *name, TrState *sp) { char val[50]; trt_fmtres (val, sp); say ("  res %s [%s]\n", name, val); }
static const char *resval;
static void
getres (char *name, TrState *sp)	/* tr_getres with resval */
{
	if (*resval) {
	    if (trt_crackres (resval, sp) < 0)
		host_msg (0, "Trail state resource value of %s invalid.", name);
	}
}

static Site *sites;
static int nsites;
static void read_file (FILE *fp) { sf_read_file (fp, &sites, &nsites); }
static int sites_cmpf (const void *a, const void *b) { return (sf_cmpf (a, b)); }
static void sites_abbrev (char *full, char ab[], int maxn) { sf_abbrev (full, ab, maxn); }
static int site_search (int startpos, const char *p) { return (sf_search (sites, nsites, startpos, p)); }
static void site_write (FILE *fp, Site &ns) { sf_writeline (fp, ns); }

static GalIndex G;
#define	gallery		G.gallery
#define	ngallery	G.ngallery
static void readCatalogs (char *s, char *p) { char *dir[2] = {s, p}; gl_readCatalogs (G, dir); }
static void gal_sort () { gl_sort (G); }
static int namefind (char *name) { return (gl_namefind (G, name)); }
static int gal_opfind (Obj *op) { return (gl_opfind (G, op)); }
static char *trimws (char *s) { return (gl_trimws (s)); }

/* ---- shared driver (tests/tools_test.cpp and the one-off oracle) ---- */

static void
say (const char *fmt, ...)
{
	char b[8192];
	va_list ap;
	va_start (ap, fmt);
	vsnprintf (b, sizeof(b), fmt, ap);
	va_end (ap);
	out += b;
}

static const char *share_dir, *tmp_dir;

/* host messages go to the report */
class TestHost : public Host
{
    public:
	Host &h;
	TestHost (Host &hh) : h(hh) {}
	void message (int alert, const char *text) override {
	    std::string t = text;	/* the tmp dir differs from machine to machine */
	    size_t i;
	    while ((i = t.find (tmp_dir)) != std::string::npos)
		t.replace (i, strlen (tmp_dir), "<tmp>");
	    say ("  msg %d [%s]\n", alert, t.c_str());
	}
	void splash (const char *t) override { h.splash (t); }
	void busy (int on) override { h.busy (on); }
	void progressBegin (void) override { h.progressBegin(); }
	void progress (int p) override { h.progress (p); }
	void progressEnd (void) override { h.progressEnd(); }
	void cancelBegin (void) override { h.cancelBegin(); }
	void cancelEnd (void) override { h.cancelEnd(); }
	const char *getRes (const char *n, const char *d) override { return (h.getRes (n, d)); }
	void setRes (const char *n, const char *v) override { h.setRes (n, v); }
	void registerRes (const char *n, char *c) override { h.registerRes (n, c); }
	char *privateDir (void) override { return (h.privateDir()); }
	long watchFd (int fd, HostFdFn fn, void *c) override { return (h.watchFd (fd, fn, c)); }
	void unwatchFd (long id) override { h.unwatchFd (id); }
	int cancelled (void) override { return (h.cancelled()); }
	Now *now (void) override { return (h.now()); }
	int wantAltNames (void) override { return (h.wantAltNames()); }
	int wantFavSingle (void) override { return (h.wantFavSingle()); }
	void objectsChanged (int a) override { h.objectsChanged (a); }
	void catalogsChanged (void) override { h.catalogsChanged(); }
	void favAdd (Obj *op) override { h.favAdd (op); }
	int favLoaded (void) override { return (h.favLoaded()); }
	Obj *favScan (int *np, int tm) override { return (h.favScan (np, tm)); }
};

static unsigned pmhash = 2166136261u;
static int npm;

static void
pm_set (int p)
{
	pmhash = (pmhash ^ (unsigned)p) * 16777619u;
	npm++;
}

/* (solver) made-up functions of time */
static double
fn (int k, double t)
{
	switch (k) {
	case 0: return (sin (t*0.7) + 0.3*cos (t*2.1));
	case 1: return (-(t - 3.3)*(t - 3.3) + 2.0);
	case 2: return (exp (-(t - 1.5)*(t - 1.5)) - 0.5);
	case 3: return (t > 4.37 ? 1.0 : 0.0);
	case 4: return (1.0);			/* flat: too broad */
	default: return (floor (t*3) - 7);	/* steps */
	}
}

static void
solver ()
{
	static int (*goals[4]) (double, double, double *) = {srch_max, srch_min, srch_solve0, srch_binary};
	static const char *gname[4] = {"max", "min", "solve0", "binary"};
	static const double starts[] = {0.0, 2.0, 5.5};
	static const double incs[] = {6.0, -6.0, 0.5, 30.0};
	static const double limits[] = {1.0/60, 1.0/3600, 0.5};

	for (int gi = 0; gi < 4; gi++)
	for (int k = 0; k < 6; k++)
	for (double t0 : starts)
	for (double inc : incs)
	for (double lim : limits) {
	    double t = t0, tminc = inc;
	    int r = 0, n;
	    unsigned h = 2166136261u;
	    tmlimit = lim;
	    srch_tmscalled = 0;
	    say ("solve %s f%d t0 %g inc %g lim %g\n", gname[gi], k, t0, inc, lim);
	    for (n = 0; n < 300; n++) {
		double v = fn (k, t);
		r = (*goals[gi]) (t, v, &tminc);
		srch_tmscalled++;
		char b[64];
		snprintf (b, sizeof(b), "%.12g %.12g", t, tminc);
		for (char *c = b; *c; c++)
		    h = (h ^ (unsigned char)*c) * 16777619u;
		if (n < 6)
		    say ("  %d t %.12g v %.12g tminc %.12g r %d\n", n, t, v, tminc, r);
		if (r < 0)
		    break;
		t += tminc/24.0;
	    }
	    say ("  end n %d t %.12g tminc %.12g r %d hash %08x\n", n, t, tminc, r, h);
	}
}

/* (close pairs) */
static void
closepairs ()
{
	static const struct { double sep, mag; int wander, ownmoons, topo; } cf[] = {
	    {0.1, 6, 0, 0, 0}, {0.5, 5, 0, 1, 0}, {1.0, 4.5, 1, 1, 0}, {2.0, 3, 0, 0, 1},
	    {0.25, 7, 1, 0, 1}, {5.0, 2, 0, 1, 0}, {0.05, 30, 1, 1, 0}, {190, 1, 0, 0, 0}};
	for (auto &c : cf) {
	    Band *bp = NULL;
	    Pair *pp = NULL;
	    int nb, np;
	    double sep = degrad (c.sep);

	    pref_set (PREF_EQUATORIAL, c.topo ? PREF_TOPO : PREF_GEO);
	    pmhash = 2166136261u;
	    npm = 0;
	    say ("close sep %g mag %g wander %d ownmoons %d topo %d\n", c.sep, c.mag, c.wander,
								c.ownmoons, c.topo);
	    nb = init_bands (sep, c.mag, &bp);
	    say ("  bands %d\n", nb);
	    if (nb < 0)
		continue;
	    int nobj = 0;
	    for (int i = 0; i < nb; i++)
		nobj += bp[i].nuse;
	    say ("  in bands %d\n", nobj);
	    np = find_close (bp, nb, sep, c.wander, c.ownmoons, &pp);
	    free_band (bp, nb);
	    say ("  pairs %d\n", np);
	    if (np > 0) {
		std::vector<std::string> lines;
		unsigned h = 2166136261u;
		dspl_lines (pp, np, lines);
		for (size_t i = 0; i < lines.size(); i++) {
		    for (char ch : lines[i])
			h = (h ^ (unsigned char)ch) * 16777619u;
		    if (i < 25 || i + 5 >= lines.size())
			say ("  %s\n", lines[i].c_str());
		}
		char buf[128];
		count_msg (buf, (int)lines.size(), sep);
		say ("  lines %d hash %08x [%s]\n", (int)lines.size(), h, buf);
	    }
	    if (pp)
		free (pp);
	    say ("  progress %d %08x\n", npm, pmhash);
	}
	pref_set (PREF_EQUATORIAL, PREF_TOPO);
}

/* (trails) */
static void
trails ()
{
	static const double mjds[] = {46385.5 + 15000.4583333, 45700.5 + 31.0 + 0.987654, 46000.123456};
	char name[] = "XEphem.TrailTest";
	Now n;
	TrTS ts[40];

	memset (&n, 0, sizeof(n));
	n.n_tz = 5;
	for (int z = 0; z < 2; z++) {
	    pref_set (PREF_ZONE, z ? PREF_LOCALTZ : PREF_UTCTZ);
	    for (double m : mjds)
	    for (int i = 0; i < TRI_N; i++)
	    for (int r = 0; r < TRR_N; r++) {
		TrState st;
		memset (&st, 0, sizeof(st));
		n.n_mjd = m;
		st.i = (TrInt)i;
		st.r = (TrRound)r;
		st.l = (TrLR)((i + r + z) % TRLR_N);
		st.nticks = 1 + (i*3 + r*5 + z) % 13;
		st.nbefore = (i + r) % 4;
		st.customi = 0.0123 + 0.37*r;
		do_stamps (&n, &st, ts);
		say ("trail zone %d mjd %.7f int %d round %d lbl %d n %d before %d\n", z, m, i, r,
							(int)st.l, st.nticks, st.nbefore);
		for (int k = 0; k < st.nticks; k++)
		    say ("  %.9f %d\n", ts[k].t, ts[k].lbl);
	    }
	}
	/* every label code on 13 ticks */
	for (int l = 0; l < TRLR_N; l++) {
	    TrState st;
	    memset (&st, 0, sizeof(st));
	    n.n_mjd = mjds[0];
	    st.i = TRI_HOUR; st.r = TRR_NONE; st.l = (TrLR)l; st.nticks = 13;
	    do_stamps (&n, &st, ts);
	    say ("labels %d:", l);
	    for (int k = 0; k < 13; k++)
		say (" %d", ts[k].lbl);
	    say ("\n");
	}
	pref_set (PREF_ZONE, PREF_UTCTZ);

	/* the resource */
	TrState st;
	memset (&st, 0, sizeof(st));
	st.l = TRLR_FML; st.i = TRI_CUSTOM; st.f = TRF_DATE; st.r = TRR_INTER; st.o = TRO_PATHR;
	st.s = TRS_HUGE; st.nticks = 17; st.nbefore = 3; st.customi = 0.123456789123;
	setres (name, &st);
	static const char *vals[] = {"", "1 2 0 3 4 1 10 2 0.5", "1 2 0 3 4 1 10 2", "x", "8 7 2 3 9 3 99 98 1e-3 extra",
	    "  0 0 0 0 0 0 0 0 0", "1 2 3"};
	for (const char *v : vals) {
	    TrState t = st;
	    resval = v;
	    getres (name, &t);
	    say ("  getres [%s] -> %d %d %d %d %d %d %d %d %.9f\n", v, (int)t.l, (int)t.i, (int)t.f,
			(int)t.r, (int)t.o, (int)t.s, t.nticks, t.nbefore, t.customi);
	    setres (name, &t);
	}
}

/* (sites) */
static void
sitesfile ()
{
	char fn[1024];
	FILE *fp;

	snprintf (fn, sizeof(fn), "%s/auxil/xephem_sites", share_dir);
	fp = fopen (fn, "r");
	if (!fp) {
	    say ("no %s\n", fn);
	    return;
	}
	read_file (fp);
	fclose (fp);
	say ("sites shipped %d\n", nsites);
	snprintf (fn, sizeof(fn), "%s/tools_sites", tmp_dir);
	fp = fopen (fn, "w");
	fputs ("Zeta Test, Somewhere      ; 12 34 56.7 N   ; 123 45 6.5 W   ; 100.5 ; EST5EDT\n"
	       "Alpha Test; 1 2 3 S ; 4 5 6 E ; -3 ;\n"
	       "incomplete line; 1 2 3 N ; 4 5 6 E\n"
	       "\n"
	       "Middle   Test   ;  45 00 00 N ; 0 0 0 E ; 0 ; UTC0\n"
	       "A very long site name that goes on and on past forty chars; 10 20 30 N ; 40 50 59.9 W ; 1234.5 ; PST8PDT,M3.2.0,M11.1.0\n"
	       "Bad Lat; xx 2 3 N ; 4 5 6 E ; 5 ; X\n", fp);
	fclose (fp);
	fp = fopen (fn, "r");
	read_file (fp);
	fclose (fp);
	say ("sites all %d\n", nsites);
	qsort ((void *)sites, nsites, sizeof(Site), sites_cmpf);
	unsigned h = 2166136261u;
	for (int i = 0; i < nsites; i++) {
	    Site *s = &sites[i];
	    char b[256];
	    snprintf (b, sizeof(b), "%s|%.6f|%.6f|%.2f|%s", s->si_name, s->si_lat, s->si_lng,
							s->si_elev, s->si_tzdefn);
	    for (char *c = b; *c; c++)
		h = (h ^ (unsigned char)*c) * 16777619u;
	    if (i < 10 || i % 50 == 0 || strstr (s->si_name, "Test") || strstr (s->si_name, "long"))
		say ("  %d %s\n", i, b);
	}
	say ("  hash %08x\n", h);

	static const int maxns[] = {5, 10, 15, 20, 30, 41, 60};
	for (int i = 0; i < nsites; i += 37)
	    for (int m : maxns) {
		char ab[128] = "untouched";
		sites_abbrev (sites[i].si_name, ab, m);
		say ("  abbrev %d %d [%s]\n", i, m, ab);
	    }
	char empty[] = "";
	char ab[64] = "untouched";
	sites_abbrev (empty, ab, 10);
	sites_abbrev (NULL, ab, 10);
	say ("  abbrev empty [%s]\n", ab);

	static const char *globs[] = {"*Test*", "Chicago*", "*york*", "*, Australia", "[A-C]*", "Nowhere", "?eta*", "*"};
	for (const char *g : globs)
	    for (int sp : {0, 1, 100, nsites - 1})
		say ("  search [%s] from %d -> %d\n", g, sp, site_search (sp, g));

	snprintf (fn, sizeof(fn), "%s/tools_sites_saved", tmp_dir);
	fp = fopen (fn, "w");
	for (int i = 0; i < nsites; i += 23)
	    site_write (fp, sites[i]);
	for (int i = 0; i < nsites; i++)
	    if (strstr (sites[i].si_name, "Test"))
		site_write (fp, sites[i]);
	fclose (fp);
	fp = fopen (fn, "r");
	char line[1024];
	while (fgets (line, sizeof(line), fp))
	    say ("  saved %s", line);
	fclose (fp);
	free (sites);
	sites = NULL;
	nsites = 0;
	fp = fopen (fn, "r");
	read_file (fp);
	fclose (fp);
	say ("  read back %d\n", nsites);
	for (int i = 0; i < nsites; i++)
	    say ("  %s|%.6f|%.6f|%.2f|%s\n", sites[i].si_name, sites[i].si_lat, sites[i].si_lng,
						sites[i].si_elev, sites[i].si_tzdefn);
}

/* (gallery) */
static void
galleryidx ()
{
	char sdir[1024], pdir[1024], fn[1100];

	snprintf (sdir, sizeof(sdir), "%s/gallery", share_dir);
	snprintf (pdir, sizeof(pdir), "%s/gallery_priv", tmp_dir);
	mkdir (pdir, 0755);
	static const char *files[][2] = {
	    {"a.gly", "<gallery>\n <image>\n  <name>  Test Nebula  </name>\n  <name>M 31</name>\n"
		      "  <file>x.jpg</file>\n </image>\n <image><name>zz last</name></image>\n"
		      " <other><name>not an image</name></other>\n</gallery>\n"},
	    {"b.gly", "<notgallery><image><name>Nope</name></image></notgallery>\n"},
	    {"c.gly", "<gallery><image><name>Broken</name></imag></gallery>\n"},
	    {"d.txt", "<gallery><image><name>Not a gly</name></image></gallery>\n"},
	    {"e.gly", ""},
	};
	/* the good ones stay; one bad one each pass (the directory order is the file system's) */
	for (int pass = 0; pass < 4; pass++) {
	    for (int k = 0; k < 5; k++) {
		snprintf (fn, sizeof(fn), "%s/%s", pdir, files[k][0]);
		if (k == 0 || k == 3 || k == pass) {
		    FILE *fp = fopen (fn, "w");
		    fputs (files[k][1], fp);
		    fclose (fp);
		} else
		    remove (fn);
	    }
	    if (pass == 3) {	/* e.gly: empty */
		snprintf (fn, sizeof(fn), "%s/%s", pdir, files[4][0]);
		FILE *fp = fopen (fn, "w");
		fputs (files[4][1], fp);
		fclose (fp);
	    }
	    readCatalogs (sdir, pdir);
	    gal_sort ();
	    say ("gallery pass %d n %d\n", pass, ngallery);
	    for (int i = 0; i < ngallery; i++) {
		char buf[256];
		snprintf (buf, sizeof(buf), "%s", pcdataXMLEle (gallery[i]));
		say ("  %d [%s]\n", i, trimws (buf));
	    }
	}
	static const char *names[] = {"M31", "m 31", "M 1", "Test Nebula", "testnebula", "NGC 2174",
	    "zz last", "", "nothing", "M013", "I0059"};
	for (const char *n : names) {
	    char b[64];
	    snprintf (b, sizeof(b), "%s", n);
	    say ("  namefind [%s] %d\n", n, namefind (b));
	}
	DBScan dbs;
	Obj *op;
	int k = 0;
	for (db_scaninit (&dbs, ALLM, NULL, 0); (op = db_scan (&dbs)) != NULL; k++) {
	    int g = gal_opfind (op);
	    if (g >= 0)
		say ("  opfind %s %d\n", op->o_name, g);
	}
	say ("  scanned %d\n", k);
	static const char *ws[] = {"", "   ", "a", " a ", "\t ab c \n", "abc"};
	for (const char *w : ws) {
	    char b[32];
	    snprintf (b, sizeof(b), "%s", w);
	    say ("  trimws [%s]\n", trimws (b));
	}
}

static void
run_all ()
{
	static TestHost th (xehost());
	char fn[1024];
	Now n;

	host_install (&th);
	memset (&n, 0, sizeof(n));
	n.n_mjd = 46385.5 + 15000.4583333;	/* 2026-12-19 22:00 UTC */
	n.n_lat = degrad (40.7128);
	n.n_lng = degrad (-74.0060);
	n.n_tz = 5;
	n.n_temp = 10;
	n.n_pressure = 1010;
	n.n_elev = 10/ERAD;
	n.n_dip = degrad (18);
	n.n_epoch = EOD;
	*xehost().now() = n;
	for (const char *cat : {"Messier.edb", "SKY2k65.edb"}) {
	    snprintf (fn, sizeof(fn), "%s/catalogs/%s", share_dir, cat);
	    db_read (fn);
	}
	db_invalidate ();

	solver ();
	closepairs ();
	trails ();
	sitesfile ();
	galleryidx ();
	host_install (NULL);
}

/* ---- end of shared driver ---- */

void pm_set_unused () {}

int
main (int ac, char *av[])
{
	if (ac < 4) {
	    printf ("usage: %s <share dir> <tmp dir> <expected> [--write]\n", av[0]);
	    return (2);
	}
	share_dir = av[1];
	tmp_dir = av[2];
	run_all ();

	if (ac > 4 && !strcmp (av[4], "--write")) {
	    fputs (out.c_str(), stdout);
	    return (0);
	}
	FILE *fp = fopen (av[3], "r");
	if (!fp) {
	    perror (av[3]);
	    return (2);
	}
	std::string exp;
	char buf[1024];
	while (fgets (buf, sizeof(buf), fp))
	    exp += buf;
	fclose (fp);
	if (!ew_same (exp, out)) {
	    size_t i = 0;
	    while (i < exp.size() && i < out.size() && exp[i] == out[i])
		i++;
	    size_t ls = out.rfind ('\n', i);
	    ls = ls == std::string::npos ? 0 : ls + 1;
	    printf ("first difference: %s\n", out.substr (ls, out.find ('\n', ls) - ls).c_str());
	    printf ("TOOLS_TEST: FAIL\n");
	    return (1);
	}
	int n = 0;
	for (char c : out)
	    n += c == '\n';
	printf ("%d lines same as expected\nTOOLS_TEST: PASS\n", n);
	return (0);
}
