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
/* lunar_test.cpp: the Moon view's image and features without a GUI (data/lunarview.h).
 * [patched] 23, requested by Forrest Cowcat.
 * auxil/moon.fts read at every scale, with and without black and white dithering; both flips and
 * back; image <-> lunar coordinates over the image; sunrise longitude, libration and age on four
 * dates at three points; the earthshine edges and the shaded gray levels for each flip, earthshine
 * and number of grays; lo/lodb.xml, its image locations and the closest feature to points of the
 * image with each flip; the error messages.  [patched] 24: the strokes over the image (umbra,
 * sub-earth and sub-solar points, libration marker, grid, labels, N/S/E/W) as drawing lists, at
 * two scales, with each flip and option, on four dates (one a lunar eclipse).  Compared with tests/lunar_test.expected (checksums
 * of the images, numbers as text).
 * usage: lunar_test <share dir> <expected> [--write]     exit 0 = pass
 */
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>

#include "xedata.h"
#include "host.h"
#include "lunarview.h"

/* what the driver calls: here data/lunarview, in the one-off oracle the 22 moonmenu.cpp code */
static int t_load (const char *share, int f, int bw, char msg[]);
static unsigned char *t_image (int *nr, int *nc, int *tm, int *lm, int *mr);
static void t_fliplr ();
static int t_fliptb (char msg[]);
static int t_xy2ll (int x, int y, double *lt, double *lg);
static int t_ll2xy (double lt, double lg, int *x, int *y);
static MoonInfo t_info (Now *np, double curlt, double curlg);
static int t_esedges (int fliplr, int y, double sinsrl, int right, int *lx, int *rx);
static void t_shade (int fliplr, int fliptb, int esf, int nmgray, std::vector<int> &v);
static int t_readdb (const char *share, char msg[]);
static MoonDB *t_db (int *n);
static void t_dbloc ();
static MoonDB *t_closest (int fliplr, int fliptb, int x, int y);
/* part 0..6: umbra, sub, mark_libr, grid, labels, orientation, wantlabel of every feature */
static std::string t_draw (Now *np, const LVDrawIn &in, int part);

static std::string out;

/* ---- shared driver (tests/lunar_test.cpp and the one-off oracle) ---- */
static unsigned long long
fnv (const void *p, size_t n, unsigned long long h = 1469598103934665603ULL)
{
	const unsigned char *c = (const unsigned char *)p;
	while (n--)
	    h = (h ^ *c++) * 1099511628211ULL;
	return (h);
}

static void
putf (const char *fmt, ...)
#ifdef __GNUC__
    __attribute__((format(printf, 1, 2)))
#endif
    ;
static void
putf (const char *fmt, ...)
{
	char b[1024];
	va_list ap;
	va_start (ap, fmt);
	vsnprintf (b, sizeof(b), fmt, ap);
	va_end (ap);
	out += b;
}

/* the message without the share dir in front of the file name */
static const char *
nodir (const char *msg)
{
	const char *p = strstr (msg, "auxil/");
	if (!p) p = strstr (msg, "lo/");
	return (p ? p : msg);
}

static void
put_image (const char *tag)
{
	int nr, nc, tm, lm, mr;
	unsigned char *im = t_image (&nr, &nc, &tm, &lm, &mr);
	putf ("%s %dx%d marg %d %d rad %d image %016llx\n", tag, nr, nc, tm, lm, mr,
						    fnv (im, (size_t)nr*nc));
}

static void
run_all (const char *share)
{
	char msg[3072];
	int f, bw;

	/* errors */
	int r = t_load ("/nonexistent", 3, 0, msg);
	putf ("load nowhere: %d %s\n", r, nodir (msg));
	r = t_readdb ("/nonexistent", msg);
	putf ("readdb nowhere: %d %s\n", r, nodir (msg));

	/* every scale the menu offers, and 4 and 5 */
	for (f = 1; f <= 6; f++)
	    for (bw = 0; bw < 2; bw++) {
		char tag[32];
		if (t_load (share, f, bw, msg) < 0) {
		    putf ("load %d %d: %s\n", f, bw, nodir (msg));
		    continue;
		}
		snprintf (tag, sizeof(tag), "load f %d bw %d", f, bw);
		put_image (tag);
		if (bw || (f != 1 && f != 3))
		    continue;
		t_fliplr ();
		put_image (" fliplr");
		putf (" fliptb %d\n", t_fliptb (msg));
		put_image (" both");
		t_fliplr ();
		put_image (" fliptb");
		t_fliptb (msg);
		put_image (" back");
	    }

	/* image <-> lunar at scale 2 (f 3) */
	t_load (share, 3, 0, msg);
	{
	    int nr, nc, tm, lm, mr;
	    t_image (&nr, &nc, &tm, &lm, &mr);
	    for (int y = 0; y < nr; y += 23)
		for (int x = 0; x < nc; x += 23) {
		    double lt = 0, lg = 0;
		    int r = t_xy2ll (x, y, &lt, &lg);
		    int x2 = -1, y2 = -1, r2 = 0;
		    if (r == 0)
			r2 = t_ll2xy (lt, lg, &x2, &y2);
		    putf ("xy %d %d: %d %.9f %.9f -> %d %d %d\n", x, y, r, lt, lg, r2, x2, y2);
		}
	    /* the far side and the limb */
	    for (int lgd = 0; lgd < 360; lgd += 15) {
		int x2 = -1, y2 = -1;
		int r2 = t_ll2xy (degrad(20), degrad(lgd), &x2, &y2);
		putf ("ll 20 %d: %d %d %d\n", lgd, r2, x2, y2);
	    }
	}

	/* the numbers in More info..., and the earthshine on that date */
	struct { int m; double d; int y; } dates[] = {{12, 19.9, 2026}, {12, 4.4, 2026}, {3, 3.47, 2026},
	    {1, 1.0, 1990}};
	struct { double lt, lg; } pts[] = {{0, 0}, {30, -40}, {-60, 100}};
	for (auto &dt : dates) {
	    Now n;
	    memset (&n, 0, sizeof(n));
	    cal_mjd (dt.m, dt.d, dt.y, &n.n_mjd);
	    n.n_lat = degrad (40.75);
	    n.n_lng = degrad (-73.8);
	    n.n_tz = 5;
	    n.n_temp = 10;
	    n.n_pressure = 1010;
	    n.n_epoch = J2000;
	    MoonInfo mi;
	    memset (&mi, 0, sizeof(mi));
	    for (int zone = 0; zone < 2; zone++) {
		pref_set (PREF_ZONE, zone ? PREF_UTCTZ : PREF_LOCALTZ);
		for (auto &p : pts) {
		    mi = t_info (&n, degrad(p.lt), degrad(p.lg));
		    putf ("info %d/%g/%d zone %d at %g %g: %.9f %.9f %.9f %.9f %.9f %.9f %.9f %.9f %.9f %.9f"
			    " %.9f %.9f %.9f\n", dt.m, dt.d, dt.y, zone, p.lt, p.lg, mi.curlt, mi.curlg,
			    mi.cursunalt, mi.curnsrt, mi.curnsst, mi.srlng, mi.sslat, mi.llat, mi.llong,
			    mi.limb, mi.tilt, mi.age, mi.cursunalt);
		}
	    }

	    /* image_setup's numbers (it uses the srlng of the last point) */
	    double esrlng = mi.srlng - LV_CLNG;
	    int right = cos(esrlng) < 0;
	    double sinsrl = sin(esrlng);
	    for (int flr = 0; flr < 2; flr++) {
		int nr, nc, tm, lm, mr;
		t_image (&nr, &nc, &tm, &lm, &mr);
		unsigned long long h = fnv ("", 0);
		for (int y = 0; y < nr; y++) {
		    int e[3];
		    e[0] = t_esedges (flr, y, sinsrl, right, &e[1], &e[2]);
		    h = fnv (e, sizeof(e), h);
		    if (y % 40 == 0)
			putf (" es %d y %d: %d %d %d\n", flr, y, e[0], e[1], e[2]);
		}
		putf (" es %d all %016llx\n", flr, h);
		for (int ftb = 0; ftb < 2; ftb++)
		    for (int esf : {0, 3, 10})
			for (int ng : {2, 31, 64}) {
			    std::vector<int> v;
			    t_shade (flr, ftb, esf, ng, v);
			    putf (" shade %d %d esf %d gray %d: %d %016llx\n", flr, ftb, esf, ng, (int)v.size(),
						fnv (v.data(), v.size()*sizeof(int)));
			}
	    }
	}

	/* the feature database at scales 1 (f 6) and 2 (f 3), the closest one with each flip */
	putf ("readdb: %d\n", t_readdb (share, msg));
	for (f = 3; f <= 6; f += 3) {
	    int n, nr, nc, tm, lm, mr;
	    t_load (share, f, 0, msg);
	    t_dbloc ();
	    MoonDB *db = t_db (&n);
	    t_image (&nr, &nc, &tm, &lm, &mr);
	    unsigned long long h = fnv ("", 0);
	    for (int i = 0; i < n; i++) {
		MoonDB *mp = &db[i];
		h = fnv (mp->name, strlen (mp->name), h);
		h = fnv (mp->type, strlen (mp->type), h);
		int xy[3] = {mp->x, mp->y, mp->nlofiles};
		h = fnv (xy, sizeof(xy), h);
		h = fnv (&mp->lt, sizeof(double), h);
		h = fnv (&mp->lg, sizeof(double), h);
		h = fnv (&mp->pl, 1, h);
		for (int j = 0; j < mp->nlofiles; j++)
		    h = fnv (mp->lofiles[j], strlen (mp->lofiles[j]), h);
		if (i < 3 || i == n-1 || i % 200 == 0)
		    putf (" db %d %s [%s] %.9f %.9f at %d %d lo %d%s%s pl %d\n", i, mp->name, mp->type,
				mp->lt, mp->lg, mp->x, mp->y, mp->nlofiles, mp->nlofiles ? " " : "",
				mp->nlofiles ? mp->lofiles[0] : "", mp->pl);
	    }
	    putf ("f %d: %d features %016llx\n", f, n, h);
	    for (int flr = 0; flr < 2; flr++)
		for (int ftb = 0; ftb < 2; ftb++)
		    for (int y = 0; y < nr; y += 29)
			for (int x = 0; x < nc; x += 29) {
			    MoonDB *mp = t_closest (flr, ftb, x, y);
			    if ((x + y) % 3 == 0)
				putf (" closest %d %d %d %d: %s\n", flr, ftb, x, y, mp ? mp->name : "-");
			}
	}

	/* [patched] 24: the strokes, at scales 3X (f 2) and 6X (f 1) */
	struct { int m; double d; int y; } ddates[] = {{3, 14.29, 2025}, {12, 19.9, 2026}, {9, 7.76, 2025},
	    {1, 1.0, 1990}};
	const char *parts[] = {"umbra", "sub", "libr", "grid", "labels", "orientation", "want"};
	for (f = 1; f <= 2; f++) {
	    t_load (share, f, 0, msg);
	    t_dbloc ();
	    int n;
	    MoonDB *db = t_db (&n);
	    for (int i = 0; i < n; i++)		/* some persistent labels */
		db[i].pl = i % 7 == 0;
	    for (auto &dt : ddates) {
		Now nw;
		memset (&nw, 0, sizeof(nw));
		cal_mjd (dt.m, dt.d, dt.y, &nw.n_mjd);
		nw.n_lat = degrad (40.75);
		nw.n_lng = degrad (-73.8);
		nw.n_tz = 5;
		nw.n_temp = 10;
		nw.n_pressure = 1010;
		nw.n_epoch = J2000;
		pref_set (PREF_ZONE, PREF_LOCALTZ);
		*xehost().now() = nw;	/* the database's moment (db_update) */
		db_invalidate ();
		t_info (&nw, 0, 0);
		for (int opt = 0; opt < 16; opt++) {
		    LVDrawIn in;
		    in.fliplr = opt & 1;
		    in.fliptb = (opt >> 1) & 1;
		    in.labels = (opt >> 2) & 1;
		    in.spacecraft = (opt >> 3) & 1;
		    in.shrink = f == 1 ? 1 : 2;
		    in.fw = 7 + opt % 3;
		    in.fa = 9;
		    in.fd = 2 + opt % 2;
		    for (int part = 0; part < 7; part++) {
			std::string d = t_draw (&nw, in, part);
			putf ("draw f %d %d/%g/%d opt %d %s: %d bytes %016llx\n", f, dt.m, dt.d, dt.y, opt,
					parts[part], (int)d.size(), fnv (d.data(), d.size()));
			if (opt % 5 == 0 && part != 3 && part != 6)
			    out += d;
		    }
		}
	    }
	    for (int i = 0; i < n; i++)
		db[i].pl = 0;
	}
}
/* ---- end of shared driver ---- */

/* libip's readFITS shows its progress in the GUI's meter */
void pm_set (int) {}

static LunarView lv;

static int t_load (const char *share, int f, int bw, char msg[]) { return (lv_load (lv, share, f, bw, msg)); }
static unsigned char *
t_image (int *nr, int *nc, int *tm, int *lm, int *mr)
{
	*nr = lv.mnrows; *nc = lv.mncols; *tm = lv.topmarg; *lm = lv.leftmarg; *mr = lv.moonrad;
	return (lv.mimage);
}
static void t_fliplr () { lv_fliplr (lv); }
static int t_fliptb (char msg[]) { return (lv_fliptb (lv, msg)); }
static int t_xy2ll (int x, int y, double *lt, double *lg) { return (lv_xy2ll (lv, x, y, lt, lg)); }
static int t_ll2xy (double lt, double lg, int *x, int *y) { return (lv_ll2xy (lv, lt, lg, x, y)); }
static MoonInfo
t_info (Now *np, double curlt, double curlg)
{
	lv.minfo.curlt = curlt;
	lv.minfo.curlg = curlg;
	lv_info (lv, np);
	return (lv.minfo);
}
static int
t_esedges (int fliplr, int y, double sinsrl, int right, int *lx, int *rx)
{
	return (lv_esedges (lv, fliplr, y, sinsrl, right, lx, rx));
}
static void
t_shade (int fliplr, int fliptb, int esf, int nmgray, std::vector<int> &v)
{
	lv_shade (lv, fliplr, fliptb, esf, nmgray, v);
}
static int t_readdb (const char *share, char msg[]) { return (lv_readdb (lv, share, msg)); }
static MoonDB *t_db (int *n) { *n = lv.nmoondb; return (lv.moondb); }
static void t_dbloc () { lv_dbloc (lv); }
static MoonDB *t_closest (int fliplr, int fliptb, int x, int y) { return (lv_closest (lv, fliplr, fliptb, x, y)); }

static std::string
t_draw (Now *np, const LVDrawIn &in, int part)
{
	DrawList dl;
	std::string s;
	char b[256];

	switch (part) {
	case 0: lv_umbra (lv, np, in, dl); break;
	case 1: lv_sub (lv, in, dl); break;
	case 2: lv_mark_libr (lv, in, dl); break;
	case 3: lv_grid (lv, in, dl); break;
	case 4: lv_labels (lv, in, dl); break;
	case 5: lv_orientation (lv, in, dl); break;
	case 6:
	    for (int i = 0; i < lv.nmoondb; i++)
		s += lv_wantlabel (&lv.moondb[i], in) ? '1' : '0';
	    return (s);
	}
	for (const DLOp &op : dl.ops) {
	    switch (op.kind) {
	    case DL_LINE:
		snprintf (b, sizeof(b), "  line %d %d %d %d %d %d\n", op.color, op.ps, op.x, op.y, op.w, op.h);
		break;
	    case DL_LINES:
		snprintf (b, sizeof(b), "  lines %d %d %d n %d:", op.color, op.ps, op.mode, (int)op.pts.size()/2);
		s += b;
		for (size_t i = 0; i < op.pts.size(); i++) {
		    snprintf (b, sizeof(b), " %d", (short)op.pts[i]);
		    s += b;
		}
		snprintf (b, sizeof(b), "\n");
		break;
	    case DL_STRING:
		snprintf (b, sizeof(b), "  string %d %d %d %d %s\n", op.color, op.ps, op.x, op.y, op.text.c_str());
		break;
	    case DL_ARC: case DL_FILLARC:
		snprintf (b, sizeof(b), "  %s %d %d %d %d %d %d %d %d\n", op.kind == DL_ARC ? "arc" : "fillarc",
			op.color, op.ps, op.x, op.y, op.w, op.h, op.a1, op.a2);
		break;
	    case DL_HOOK:
		snprintf (b, sizeof(b), "  hook %d\n", op.hook);
		break;
	    default:
		snprintf (b, sizeof(b), "  kind %d\n", (int)op.kind);
		break;
	    }
	    s += b;
	}
	return (s);
}

int
main (int ac, char *av[])
{
	if (ac < 3) {
	    printf ("usage: %s <share dir> <expected> [--write]\n", av[0]);
	    return (2);
	}
	run_all (av[1]);
	lv_freedb (lv);
	free (lv.mimage);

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
	char buf[1024];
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
	    printf ("LUNAR_TEST: FAIL\n");
	    return (1);
	}
	int n = 0;
	for (char c : out)
	    n += c == '\n';
	printf ("%d lines same as expected\nLUNAR_TEST: PASS\n", n);
	return (0);
}
