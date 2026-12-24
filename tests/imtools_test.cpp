/*
 * C++17 port portions Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * Based on XEphem 4.3.0, Copyright (c) 1990-2025 Elwood Charles Downey, MIT License.
 */
/* imtools_test.cpp: the image tools' numbers without a GUI.  [patched] 41, requested by Forrest
 * Cowcat.  data/imtools.cpp: the histogram, every contrast step from every other one, the
 * colormap and the FITS keywords XEphem writes, on made-up images (one has saturated 65535
 * pixels, BUGFIXES 29); the zoom magnification for image and window shapes, flips and zoom
 * stacks; the 2-star registration transform, applied to the pixels and the WCS; the time of
 * observation from JD, EPOCH and DATE-OBS headers.  data/mainview.cpp: a site's location and
 * time zone, the external file scan.
 * Compared with tests/imtools_test.expected.
 * usage: imtools_test <tmp dir> <expected> [--write]     exit 0 = pass
 */
#include <stdint.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <time.h>
#include <string>

#include "xedata.h"
#include "imtools.h"
#include "mainview.h"
#include "expected_win.h"	/* 71 */

static std::string out;

/* the GUI's spellings */
static FImage fim;
static double fmag, fximoff, fyimoff;
static int nup, elf;
static int gamma_scale, gamma_setcount, inv_setcount;
static SIContrast C;
#define	ngray		C.ngray
#define	lopix		C.lopix
#define	hipix		C.hipix
#define	histo		C.histo
#define	h_mini		C.h_mini
#define	h_maxi		C.h_maxi
#define	h_peaki		C.h_peaki
#define	colormap	C.colormap
#define	want_inv	C.want_inv
#define	wims		C.wims
#define	lopixkw	sic_lopixkw
#define	hipixkw	sic_hipixkw
#define	gammakw	sic_gammakw
static void
si_gamma (void (*f)(SIContrast &))
{
	C.gamma = gamma_scale;
	C.gamma_set = 0;
	C.inv_set = 0;
	(*f) (C);
	if (C.inv_set)
	    inv_setcount++;
	if (C.gamma_set) {
	    gamma_scale = C.gamma;
	    gamma_setcount++;
	}
}
static void build_histo () { sic_build_histo (C, &fim); }
static void build_colormap () { si_gamma (sic_build_colormap); }
static void dc (SIContrast &c) { sic_defContrast (c, &fim); }
static void defContrast () { si_gamma (dc); }
static void si_mcontrast () { si_gamma (sic_mcontrast); }
static void si_sharper () { si_gamma (sic_sharper); }
static void si_duller () { si_gamma (sic_duller); }
static void si_narrow () { si_gamma (sic_narrow); }
static void si_wide () { si_gamma (sic_wide); }
static void si_full () { si_gamma (sic_full); }
static void si_brighter () { si_gamma (sic_brighter); }
static void si_darker () { si_gamma (sic_darker); }
static void findWholeImageStats () { sic_wholeStats (C, &fim); }
static void
chooseMag (int ww, int wh, int lr, int tb, ZM_Undo * zp, int nz)
{
	SVImage im;
	im.fip = &fim;
	im.fmag = fmag;
	im.fximoff = fximoff;
	im.fyimoff = fyimoff;
	im.nup = nup;
	im.elf = elf;
	sic_chooseMag (im, ww, wh, lr, tb, zp, nz);
	fmag = im.fmag;
	fximoff = im.fximoff;
	fyimoff = im.fyimoff;
}
static void find2dXform (StarPair *a, StarPair *b, XForm *x) { imr_find2dXform (a, b, x); }
static void imXform (FImage *s, FImage *d, XForm *x) { imr_imXform (s, d, x); }
static void wcsXform (FImage *im, StarPair *a, StarPair *b, XForm *x) { imr_wcsXform (im, a, b, x); }
static int fitsObs (FImage *fip, double *mjdp) { return (imt_fitsObs (fip, mjdp)); }
static void setsite (Now *np, Site *sp) { mv_setsite_ll (np, sp); mv_setsite_tz (np, sp); }
static int ext_scan (FILE *fp, Now *np) { return (mv_ext_scan (fp, np)); }

/* ---- shared driver (tests/imtools_test.cpp and the one-off oracle) ---- */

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

static uint64_t rnd_s;	/* 71: was unsigned long: 32 bits on Windows */
static unsigned
rnd (void)
{
	rnd_s = rnd_s*1103515245UL + 12345UL;
	return ((unsigned)(rnd_s >> 16) & 0x7fff);
}

/* a made-up sw x sh image: kind 0 sky + noise + stars, 1 constant v, 2 ramp, 3 two levels,
 * 4 sky near the top of the range with saturated stars
 */
static void
mkimage (FImage *fip, int sw, int sh, int kind, int v)
{
	initFImage (fip);
	fip->bitpix = 16;
	fip->sw = sw;
	fip->sh = sh;
	setSimpleFITSHeader (fip);
	fip->totbytes = fip->nbytes = sw*sh*(int)sizeof(CamPix);
	fip->image = (char *) malloc (fip->totbytes);
	CamPix *p = (CamPix *) fip->image;
	rnd_s = (uint64_t)(sw*7919 + sh*104729 + kind*31 + v);
	for (int y = 0; y < sh; y++)
	    for (int x = 0; x < sw; x++) {
		int pv = 0;
		switch (kind) {
		case 0: pv = v + (int)(rnd() % 200) - 100; break;
		case 1: pv = v; break;
		case 2: pv = v + (x*37 + y*11) % 3000; break;
		case 3: pv = (x < sw/3) ? v : v + 900; break;
		case 4: pv = 60000 + (int)(rnd() % 3000); break;
		}
		if (kind == 0 || kind == 4) {
		    for (int s = 0; s < 6; s++) {
			int sx = (s*53 + 17) % sw, sy = (s*29 + 11) % sh;
			int d2 = (x-sx)*(x-sx) + (y-sy)*(y-sy);
			if (d2 < 16)
			    pv += (kind == 4 ? 9000 : (6-s)*1500) / (1 + d2);
		    }
		}
		if (pv < 0) pv = 0;
		if (pv > MAXCAMPIX) pv = MAXCAMPIX;
		*p++ = (CamPix)pv;
	    }
}

static uint64_t
cmsum (void)
{
	uint64_t s = 0;
	for (int i = 0; i < MAXCAMPIX; i++)
	    s = s*131 + (unsigned char)colormap[i] + (uint64_t)i;
	return (s);
}

static uint64_t
imsum (FImage *fip)
{
	uint64_t s = 0;
	CamPix *p = (CamPix *) fip->image;
	for (int i = 0; i < fip->sw*fip->sh; i++)
	    s = s*31 + p[i];
	return (s);
}

static void
showc (const char *what)
{
	say ("  %-10s lo %5d hi %5d gamma %3d sets %d inv %d invsets %d", what, lopix, hipix,
					gamma_scale, gamma_setcount, want_inv, inv_setcount);
	say (" cm %llu\n", (unsigned long long)(build_colormap(), cmsum()));
}

static void
contrast (void)
{
	struct { int sw, sh, kind, v; } ims[] = {
	    {64, 48, 0, 1000}, {40, 40, 1, 500}, {40, 40, 1, 0}, {33, 21, 2, 10},
	    {30, 30, 3, 2000}, {50, 50, 4, 0}, {17, 17, 1, MAXCAMPIX},
	};
	void (*ops[])(void) = {si_mcontrast, si_sharper, si_duller, si_narrow, si_wide,
					si_full, si_brighter, si_darker};
	const char *opn[] = {"mcontrast", "sharper", "duller", "narrow", "wide", "full",
					"brighter", "darker"};

	say ("contrast\n");
	for (auto &d : ims) {
	    mkimage (&fim, d.sw, d.sh, d.kind, d.v);
	    say (" image %dx%d kind %d v %d sum %llu\n", d.sw, d.sh, d.kind, d.v, (unsigned long long)imsum (&fim));
	    findWholeImageStats ();
	    say ("  wims min %d max %d at %d,%d median %d mean %.6f std %.6f\n", wims.min,
		wims.max, wims.maxatx, wims.maxaty, wims.median, wims.mean, wims.std);
	    build_histo ();
	    say ("  histo mini %d maxi %d peaki %d [mini] %d [peaki] %d\n", h_mini, h_maxi,
		    h_peaki, histo[h_mini], histo[h_peaki]);
	    for (int ng : {2, 32, 200}) {
		ngray = ng;
		say (" ngray %d\n", ng);
		gamma_scale = 75;
		want_inv = 0;
		defContrast ();
		showc ("default");
		/* each op from each preset, then a run of 6 of one op */
		for (int a = 0; a < 8; a++) {
		    for (int b = 0; b < 8; b++) {
			gamma_scale = (a*37 + b*11) % 300 + 34;
			ops[a]();
			ops[b]();
			char w[32];
			snprintf (w, sizeof(w), "%.4s+%.4s", opn[a], opn[b]);
			showc (w);
		    }
		    gamma_scale = 75;
		    ops[a]();
		    for (int i = 0; i < 6; i++) {
			ops[a]();
			showc (opn[a]);
		    }
		}
		/* the gamma limits on duller and darker */
		for (int g : {33, 34, 43, 44, 289, 290, 299, 300}) {
		    gamma_scale = g;
		    si_full ();
		    gamma_scale = g;
		    si_duller ();
		    showc ("lim duller");
		    gamma_scale = g;
		    lopix = h_peaki;
		    hipix = h_maxi;
		    si_darker ();
		    showc ("lim darker");
		}
	    }
	    /* our keywords */
	    struct { int lo, hi; double g; int setlo, sethi, setg; } kw[] = {
		{0, 0, 0, 0, 0, 0},
		{h_mini, h_maxi, 1.0, 1, 1, 1},
		{h_maxi, h_mini, 2.0, 1, 1, 1},
		{h_mini - 1, h_maxi, 1.0, 1, 1, 1},
		{h_mini, h_maxi + 1, 1.0, 1, 1, 1},
		{h_mini, h_maxi, 0.3, 1, 1, 1},
		{h_mini, h_maxi, 0.34, 1, 1, 1},
		{h_mini, h_maxi, 3.0, 1, 1, 1},
		{h_mini, h_maxi, 3.01, 1, 1, 1},
		{h_mini, h_maxi, 1.0, 1, 0, 1},
		{h_mini, h_maxi, 1.0, 1, 1, 0},
		{h_peaki, h_peaki, 1.5, 1, 1, 1},
	    };
	    ngray = 64;
	    for (auto &k : kw) {
		FImage f2;
		cloneFImage (&f2, &fim, 1);
		if (k.setlo) setIntFITS (&f2, lopixkw, k.lo, "lo");
		if (k.sethi) setIntFITS (&f2, hipixkw, k.hi, "hi");
		if (k.setg) setRealFITS (&f2, gammakw, k.g, 4, "gamma");
		resetFImage (&fim);
		fim = f2;
		gamma_scale = 120;
		want_inv = 0;
		defContrast ();
		say ("  kw %d %d %g %d%d%d", k.lo, k.hi, k.g, k.setlo, k.sethi, k.setg);
		showc ("");
	    }
	    resetFImage (&fim);
	}
}

static void
zoom (void)
{
	say ("zoom\n");
	struct { int sw, sh; } ims[] = {{640, 480}, {100, 1000}, {1000, 100}, {1, 1}, {333, 333}};
	struct { int ww, wh; } wins[] = {{800, 600}, {300, 900}, {900, 300}, {1, 1}};
	ZM_Undo z[4] = {
	    {10, 20, 300, 200, 0, 0, 0},
	    {250, 190, 30, 5, 0, 0, 0},
	    {0, 0, 799, 599, 0, 0, 0},
	    {40, 40, 41, 43, 0, 0, 0},
	};
	for (auto &i : ims) {
	    initFImage (&fim);
	    fim.sw = i.sw;
	    fim.sh = i.sh;
	    for (auto &w : wins)
		for (int f = 0; f < 16; f++) {
		    nup = f & 1; elf = (f >> 1) & 1;
		    int lr = (f >> 2) & 1, tb = (f >> 3) & 1;
		    for (int nz = 0; nz <= 4; nz++) {
			fmag = 99; fximoff = fyimoff = -99;
			chooseMag (w.ww, w.wh, lr, tb, z, nz);
			say (" im %dx%d win %dx%d nup %d elf %d lr %d tb %d nz %d: %.9g %.9g %.9g\n",
			    i.sw, i.sh, w.ww, w.wh, nup, elf, lr, tb, nz, fmag, fximoff, fyimoff);
		    }
		}
	}
}

static void
showwcs (FImage *fip, const char *what)
{
	double v;
	char s[80];
	say ("  %s wcsset %d ref %.9g %.9g pix %.9g %.9g inc %.9g %.9g rot %.9g type %s\n", what,
		fip->wcsset, fip->xref, fip->yref, fip->xrefpix, fip->yrefpix, fip->xinc,
		fip->yinc, fip->rot, fip->type);
	for (const char *k : {"CRVAL1", "CRVAL2", "CRPIX1", "CRPIX2", "CDELT1", "CDELT2",
							"CROTA1", "CROTA2"})
	    if (getRealFITS (fip, k, &v) == 0)
		say ("   %s %.10g\n", k, v);
	if (getStringFITS (fip, "CTYPE1", s) == 0)
	    say ("   CTYPE1 %s\n", s);
}

static void
registration (void)
{
	say ("registration\n");
	StarPair sp[][2] = {
	    {{10, 10, 50, 30}, {12, 11, 52, 31}},
	    {{10, 10, 50, 30}, {30, 5, 10, 45}},
	    {{20, 20, 40, 20}, {20, 20, 20, 60}},
	    {{5.5, 7.25, 60.75, 40.5}, {6.5, 8.25, 31.0, 22.0}},
	    {{0, 0, 10, 0}, {63, 47, 53, 47}},
	};
	FImage s;
	mkimage (&s, 64, 48, 0, 1000);
	setStringFITS (&s, "CTYPE1", "RA---TAN", "");
	setStringFITS (&s, "CTYPE2", "DEC--TAN", "");
	setRealFITS (&s, "CRVAL1", 83.8221, 10, "");
	setRealFITS (&s, "CRVAL2", -5.3911, 10, "");
	setRealFITS (&s, "CRPIX1", 32.5, 10, "");
	setRealFITS (&s, "CRPIX2", 24.5, 10, "");
	setRealFITS (&s, "CDELT1", -0.000277, 10, "");
	setRealFITS (&s, "CDELT2", 0.000277, 10, "");
	setRealFITS (&s, "CROTA1", 0.0, 10, "");
	setRealFITS (&s, "CROTA2", 12.5, 10, "");
	FImage nowcs;
	mkimage (&nowcs, 64, 48, 2, 10);
	for (auto &p : sp) {
	    XForm xf;
	    find2dXform (&p[0], &p[1], &xf);
	    say (" pair %g,%g %g,%g -> %g,%g %g,%g\n", p[0].x0, p[0].y0, p[0].x1, p[0].y1,
		    p[1].x0, p[1].y0, p[1].x1, p[1].y1);
	    say ("  A %.12g B %.12g C %.12g D %.12g E %.12g F %.12g scale %.12g theta %.12g\n",
		    xf.A, xf.B, xf.C, xf.D, xf.E, xf.F, xf.scale, xf.theta);
	    for (FImage *src : {&s, &nowcs}) {
		FImage d;
		cloneFImage (&d, src, 0);
		imXform (src, &d, &xf);
		say ("  pixels %llu\n", (unsigned long long)imsum (&d));
		wcsXform (&d, &p[0], &p[1], &xf);
		showwcs (&d, src == &s ? "wcs" : "nowcs");
		resetFImage (&d);
	    }
	}
	resetFImage (&s);
	resetFImage (&nowcs);
}

static void
obstime (void)
{
	say ("obstime\n");
	struct { const char *kw; double v; const char *s; } h[] = {
	    {NULL, 0, NULL},
	    {"JD", 2451545.0, NULL},
	    {"EPOCH", 2000.5, NULL},
	    {"DATE-OBS", 0, "2024-03-14T05:38:00"},
	    {"DATE-OBS", 0, "2024-03-14T05:38:00.5"},
	    {"DATE-OBS", 0, "1999-12-31"},
	    {"DATE-OBS", 0, "1999/12/31"},
	    {"DATE-OBS", 0, "12/31/99"},
	    {"DATE-OBS", 0, "01-02-49"},
	    {"DATE-OBS", 0, "01-02-50"},
	    {"DATE-OBS", 0, "13/02/99"},
	    {"DATE-OBS", 0, "12/32/99"},
	    {"DATE-OBS", 0, "12/31/100"},
	    {"DATE-OBS", 0, "1900-01-01"},
	    {"DATE-OBS", 0, "31.12.1999"},
	    {"DATE-OBS", 0, "garbage"},
	    {"DATE-OBS", 0, ""},
	};
	for (auto &e : h) {
	    FImage f;
	    double m = -1;
	    initFImage (&f);
	    setSimpleFITSHeader (&f);
	    if (e.kw && e.s)
		setStringFITS (&f, e.kw, e.s, "");
	    else if (e.kw)
		setRealFITS (&f, e.kw, e.v, 12, "");
	    int r = fitsObs (&f, &m);
	    say (" %s %s %.12g: %d %.9f\n", e.kw ? e.kw : "-", e.s ? e.s : "-", e.v, r, m);
	    if (e.kw && !strcmp (e.kw, "JD")) {
		/* JD wins over the others */
		setRealFITS (&f, "EPOCH", 1950.0, 12, "");
		setStringFITS (&f, "DATE-OBS", "2024-03-14T05:38:00", "");
		r = fitsObs (&f, &m);
		say ("  all three: %d %.9f\n", r, m);
	    }
	    resetFImage (&f);
	}
}

static void
sites (void)
{
	say ("sites\n");
	Site s[] = {
	    {0.7105f, -1.2916f, 10, "UTC", "New York"},
	    {-0.5916f, 2.6370f, 58, "AEST-10AEDT,M10.1.0,M4.1.0/3", "Sydney"},
	    {-1.3561f, 2.9221f, 24, "NZST-12NZDT,M9.5.0,M4.1.0/3", "McMurdo"},
	    {0.6010f, -2.0640f, 2200, "MST7", "Kitt Peak"},
	    {0.9f, 0.2f, -30, "EST5EDT,M3.2.0,M11.1.0", "made up"},
	    {0.9f, 0.2f, 0, "", "empty tz"},
	};
	double mjds[] = {25000.5, 25100.25, 26000.0};
	for (auto &si : s) {
	    for (double m : mjds) {
		Now n;
		memset (&n, 0, sizeof(n));
		n.n_mjd = m;
		setsite (&n, &si);
		say (" %s %.4f: lat %.9g lng %.9g elev %.12g tz %.6g tznm %s\n", si.si_name, m,
			n.n_lat, n.n_lng, n.n_elev, n.n_tz, n.n_tznm);
	    }
	}
	unsetenv ("TZ");
	tzset ();
}

static void
extfile (const char *tmpdir)
{
	say ("extfile\n");
	char fn[1024];
	snprintf (fn, sizeof(fn), "%s/imtools_ext.txt", tmpdir);
	FILE *fp = fopen (fn, "w");
	fputs ("# header line\n"
	       "2451545.0 0.7 1.2\n"
	       "not numbers\n"
	       "\n"
	       "2451546.25 -0.5 -2.5 extra words\n"
	       "2451547 0.1\n"
	       "2451548.5\t0.2\t0.3\n"
	       "  2451549.125   1e-1  -1e-1\n", fp);
	/* a line longer than the buffer: the tail is read as its own line */
	for (int i = 0; i < 1100; i++)
	    fputc (i < 1023 ? ' ' : "2451550 0.4 0.5\n"[(i - 1023) % 16], fp);
	fputs ("\n2451551.0 0.6 0.7", fp);	/* no newline at the end */
	fclose (fp);
	fp = fopen (fn, "r");
	Now n;
	memset (&n, 0, sizeof(n));
	int r;
	while ((r = ext_scan (fp, &n)) == 0)
	    say (" %d: mjd %.9f lat %.9g lng %.9g\n", r, n.n_mjd, n.n_lat, n.n_lng);
	say (" end %d\n", r);
	fclose (fp);
	remove (fn);
}

static void
run_all (const char *tmpdir)
{
	contrast ();
	zoom ();
	registration ();
	obstime ();
	sites ();
	extfile (tmpdir);
}

/* ---- end of shared driver ---- */

void pm_set (int) {}

int
main (int ac, char *av[])
{
	if (ac < 3) {
	    printf ("usage: %s <tmp dir> <expected> [--write]\n", av[0]);
	    return (2);
	}
	run_all (av[1]);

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
	if (!ew_same (exp, out)) {
	    size_t i = 0;
	    while (i < exp.size() && i < out.size() && exp[i] == out[i])
		i++;
	    size_t ls = out.rfind ('\n', i);
	    ls = ls == std::string::npos ? 0 : ls + 1;
	    printf ("first difference: %s\n", out.substr (ls, out.find ('\n', ls) - ls).c_str());
	    printf ("IMTOOLS_TEST: FAIL\n");
	    return (1);
	}
	int n = 0;
	for (char c : out)
	    n += c == '\n';
	printf ("%d lines same as expected\nIMTOOLS_TEST: PASS\n", n);
	return (0);
}
