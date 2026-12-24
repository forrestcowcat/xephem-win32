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
/* grab_test.cpp: data/viewgrab.h.  59, requested by Forrest Cowcat.  Drag the sky and the globe along a wandering
 * path: what was under the pointer at the start stays there.  Last line: "GRAB RESULT: PASS" or FAIL. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include <algorithm>

#include "astro.h"
#include "earthview.h"
#include "skyview.h"
#include "viewgrab.h"

/* what libip asks of a GUI */
void pm_set (int) {}

static int bad;

static void
check (bool ok, const char *what, double v)
{
	printf ("%s %s: %g\n", ok ? "ok  " : "FAIL", what, v);
	bad += !ok;
}

/* drag from x, y in small steps; the largest distance, in pixels, between the pointer and the held point */
static double
sky (SVView v, int x, int y)
{
	HandDrag h;
	double worst = 0;
	int seen = 0;

	h.press (x, y);
	h.held = svv_unloc (v, x, y, &h.la, &h.lo) != 0;
	for (int i = 1; i <= 60; i++) {
	    int nx = x + (int)(80*sin (i/10.0)), ny = y + (int)(60*sin (i/15.0)), dx, dy, sx, sy;
	    if (!h.move (nx, ny, dx, dy))
		continue;
	    SVView t = v;
	    vg_turn (h, dx, dy, v.vfov/v.h, v.aa_mode ? -1 : 1, 1, [&] (double a, double z, double *ap, double *zp) {
		t.altdec = a;
		t.azra = z;
		return (svv_unloc (t, nx, ny, ap, zp));
	    }, &v.altdec, &v.azra);
	    if (h.held && svv_loc (v, h.la, h.lo, &sx, &sy)) {
		worst = std::max (worst, hypot (sx - nx, sy - ny));
		seen++;
	    }
	}
	return (seen > 50 ? worst : 999);
}

static double
globe (EVProj proj, double lt)
{
	const int d = 400;
	EVView v = EVView();
	HandDrag h;
	double worst = 0;
	const int x = 230, y = 180;

	v.proj = proj;
	v.elat = lt;
	v.selat = sin (lt);
	v.celat = cos (lt);
	h.press (x, y);
	h.held = ev_uncoord (v, proj, d, 0, 0, x, y, &h.la, &h.lo) != 0;
	for (int i = 1; i <= 60; i++) {
	    int nx = x + (int)(90*sin (i/10.0)), ny = y + (int)(70*sin (i/15.0)), dx, dy;
	    double a = v.elat, b = v.elng, l, g;
	    if (!h.move (nx, ny, dx, dy))
		continue;
	    auto at = [&] (double la, double lo, double *ap, double *bp) {
		EVView t = v;
		t.elat = la;
		t.selat = sin (la);
		t.celat = cos (la);
		t.elng = lo;
		return (ev_uncoord (t, proj, d, 0, 0, nx, ny, ap, bp));
	    };
	    vg_turn (h, dx, dy, 2.0/d, -1, 1, at, &a, &b);
	    v.elat = a;
	    v.selat = sin (a);
	    v.celat = cos (a);
	    v.elng = b > PI ? b - 2*PI : b;
	    if (at (v.elat, v.elng, &l, &g)) {
		double c = sin (l)*sin (h.la) + cos (l)*cos (h.la)*cos (g - h.lo);
		worst = std::max (worst, proj == SPHG ? acos (std::min (1.0, c))*d/2 : fabs (sin (g - h.lo))*d/2);
	    }
	}
	return (worst);
}

int
main ()
{
	SVView v = SVView();

	v.w = 500;
	v.h = 400;
	v.aa_mode = 1;
	auto fov = [&v] (double deg) {
	    v.vfov = degrad (deg);
	    v.hfov = v.vfov*v.w/v.h;
	    v.dfov = sqrt (v.hfov*v.hfov + v.vfov*v.vfov);
	};
	static const struct { double fov, alt; int aa, cyl, lr, tb; const char *name; } sk[] = {
	    {30, 45, 1, 0, 0, 0, "sky, Alt-Az, 30 degrees"}, {30, 20, 0, 0, 0, 0, "sky, RA-Dec, 30 degrees"},
	    {5, -60, 1, 0, 1, 0, "sky, flipped left/right"}, {5, 10, 0, 0, 0, 1, "sky, flipped top/bottom"},
	    {90, 30, 1, 0, 0, 0, "sky, 90 degrees"}, {60, 0, 1, 1, 0, 0, "sky, cylinder"}, {60, 0, 0, 1, 1, 1, "sky, cylinder, flipped"}};
	for (const auto &s : sk) {
	    v.altdec = degrad (s.alt);
	    v.azra = degrad (100);
	    v.aa_mode = s.aa;
	    v.cyl_proj = s.cyl;
	    v.flip_lr = s.lr;
	    v.flip_tb = s.tb;
	    fov (s.fov);
	    double w = sky (v, 270, 210);
	    check (w <= 2.5, s.name, w);
	}
	double g = globe (SPHG, degrad (20));
	check (g < 3, "globe", g);
	g = globe (CYLG, 0);
	check (g < 3, "map", g);

	/* off the picture: it still turns, and no further than the poles */
	v = SVView();
	v.w = v.h = 400;
	v.aa_mode = 1;
	v.altdec = degrad (89);
	fov (180);
	HandDrag h;
	double a = v.altdec, z = 1;
	int dx, dy;
	h.press (1, 1);
	check (!h.move (2, 2, dx, dy), "a small move is still a click", dx = 0);
	for (int i = 0; i < 100; i++) {
	    h.move (5 + i, 5 + 3*i, dx, dy);
	    vg_turn (h, dx, dy, v.vfov/v.h, -1, 1, [] (double, double, double *, double *) { return (0); }, &a, &z);
	}
	check (a == PI/2 && z >= 0 && z < 2*PI && !h.held, "off the picture", raddeg (a));

	printf ("GRAB RESULT: %s\n", bad ? "FAIL" : "PASS");
	return (bad != 0);
}
