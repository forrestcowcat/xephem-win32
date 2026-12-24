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
/* earth_test.cpp: the Earth view's geometry without a GUI (data/earthview.h).
 * [patched] 25, requested by Forrest Cowcat.
 * The five projections both ways over a lat/long grid and an x/y grid, from four view centers and
 * two window shapes; the weather map's Mollweide both ways; sub-object points of the Sun, Moon,
 * Mars and an earth satellite, and the rate of change of their distance; ll2rd / rd2ll; viewing
 * circles; sunlit or not over the globe; great circle distance and bearing from the main site;
 * the continents' outline table.  Four moments.  [patched] 27: the map's strokes as drawing lists
 * (sunlit area, grid, continents, sites, viewing circles, cross hairs and plus signs) for each
 * projection, view center and window shape.  [patched] 28: the objects -- an earth satellite's
 * footprint, cross hair, trail (tick hooks), one orbit (name hook) -- the main site's plus sign
 * and a solar eclipse's cross hair.  Compared with tests/earth_test.expected.
 * usage: earth_test <expected> [--write]     exit 0 = pass
 */
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>

#include "xedata.h"
#include "earthview.h"
#include "expected_win.h"	/* 71 */

/* what the driver calls: here data/earthview, in the one-off oracle the 24 earthmenu3.cpp code */
static void t_setview (int proj, double elat, double elng);
static int t_coord (unsigned d, unsigned wb, unsigned hb, double pl, double pL, short *xp, short *yp);
static int t_uncoord (int proj, unsigned d, unsigned xb, unsigned yb, int x, int y, double *ltp, double *lgp);
static void t_mollweide_llxy (double l, double L, short *xp, short *yp);
static int t_mollweide_xyll (int x, int y, double *lp, double *Lp);
static void t_subobject (Now *np, Obj *op, double *latp, double *longp);
static double t_edist_rate (Now *np, Obj *op);
static void t_ll2rd (Now *np, double l, double L, double *rap, double *decp);
static void t_rd2ll (Now *np, double ra, double dec, double *lp, double *Lp);
static void t_viewrad (Now *np, double height, double alt, double *radp);
static int t_issunlit (Now *np, double l, double L);
static void t_greatCircle (Now *np, double lt, double lg, double *dp, double *bp);
/* part 0 grid, 1 sunlit, 2 continents, 3 sites, 4 circles, 5 cross hairs, 6 plus signs */
static std::string t_draw (Now *np, unsigned d, unsigned wb, unsigned hb, int part);
/* part 7 footprint, 8 object with footprint, 9 object, 10 trail, 11 orbit, 12 main site,
 * 13 solar eclipse; trail[0] is now */
struct TPt { Now n; Obj o; double sublat, sublng; int lbl; };
static std::string t_draw2 (Now *np, Obj *sat, TPt *trail, int ntrail, unsigned d, unsigned wb,
							unsigned hb, int part);

static std::string out;

/* ---- shared driver (tests/earth_test.cpp and the one-off oracle) ---- */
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

/* an ISS-like satellite */
static Obj *
satellite ()
{
	static Obj o;
	static int done;
	if (!done) {
	    char msg[256];
	    db_crack_line ((char *)"ISS,E,12/18.5/2026,51.6416,120.5,0.0005,80.1,280.0,15.5,1e-5,50001,0",
								    &o, NULL, 0, msg);
	    done = 1;
	}
	return (&o);
}

static void
run_all ()
{
	struct { int m; double d; int y; } dates[] = {{12, 18.875, 2026}, {6, 21.3, 2026}, {3, 14.29, 2025},
	    {1, 1.0, 1990}};
	struct { double lt, lg; } centers[] = {{40.75, -73.8}, {0, 0}, {-77.8, 166.7}, {89.9, 179.5}};
	struct { unsigned d, wb, hb; } wins[] = {{400, 72, 10}, {157, 3, 40}};

	/* the continents */
	{
	    unsigned long long h = fnv ("", 0);
	    long npts = 0;
	    for (int i = 0; i < nereg; i++) {
		h = fnv (ereg[i].mcp, sizeof(MCoord)*ereg[i].nmcp, h);
		h = fnv (&ereg[i].nmcp, sizeof(int), h);
		npts += ereg[i].nmcp;
	    }
	    putf ("ereg: %d regions %ld points %016llx\n", nereg, npts, h);
	}

	/* the projections */
	for (int proj = CYLG; proj <= WXMAP; proj++)
	    for (auto &c : centers)
		for (auto &w : wins) {
		    t_setview (proj, degrad(c.lt), degrad(c.lg));
		    unsigned long long h = fnv ("", 0);
		    int nvis = 0;
		    for (int lt = -90; lt <= 90; lt += 5)
			for (int lg = -180; lg < 180; lg += 5) {
			    short x = 0, y = 0;
			    int v = t_coord (w.d, w.wb, w.hb, degrad(lt), degrad(lg), &x, &y);
			    int r[3] = {v, x, y};
			    h = fnv (r, sizeof(r), h);
			    nvis += v;
			    if (lt % 45 == 0 && lg % 60 == 0)
				putf (" coord %d %g %g %u: %d %d at %d %d\n", proj, c.lt, c.lg, w.d, lt, lg, x, y);
			    if (lt % 30 == 0 && lg % 30 == 0 && v) {
				double l2 = 0, L2 = 0;
				int u = t_uncoord (proj, w.d, w.wb, w.hb, x, y, &l2, &L2);
				putf (" back %d %g %g %u: %d %d -> %d %.9f %.9f\n", proj, c.lt, c.lg, w.d, lt, lg,
							u, u ? l2 : 0, u ? L2 : 0);
			    }
			}
		    putf ("coord %d %g %g %u: %d visible %016llx\n", proj, c.lt, c.lg, w.d, nvis, h);
		    h = fnv ("", 0);
		    int nin = 0;
		    int maxx = w.d + 2*w.wb + 10, maxy = w.d + 2*w.hb + 10;
		    if (proj == WXMAP) { maxx = EV_WXM_W; maxy = EV_WXM_H; }
		    for (int y = -5; y < maxy; y += 7)
			for (int x = -5; x < maxx; x += 7) {
			    double l2 = 0, L2 = 0;
			    int u = t_uncoord (proj, w.d, w.wb, w.hb, x, y, &l2, &L2);
			    if (u) {
				h = fnv (&l2, sizeof(l2), h);
				h = fnv (&L2, sizeof(L2), h);
			    }
			    h = fnv (&u, sizeof(u), h);
			    nin += u;
			}
		    putf ("uncoord %d %g %g %u: %d inside %016llx\n", proj, c.lt, c.lg, w.d, nin, h);
		}

	/* the weather map */
	for (int lt = -90; lt <= 90; lt += 15)
	    for (int lg = -180; lg <= 360; lg += 45) {
		short x, y;
		double l2 = 0, L2 = 0;
		t_mollweide_llxy (degrad(lt), degrad(lg), &x, &y);
		int u = t_mollweide_xyll (x, y, &l2, &L2);
		putf ("moll %d %d: %d %d -> %d %.9f %.9f\n", lt, lg, x, y, u, l2, L2);
	    }

	/* the moments */
	for (auto &dt : dates) {
	    Now n;
	    memset (&n, 0, sizeof(n));
	    cal_mjd (dt.m, dt.d, dt.y, &n.n_mjd);
	    n.n_lat = degrad (40.75);
	    n.n_lng = degrad (-73.8);
	    n.n_tz = 5;
	    n.n_temp = 10;
	    n.n_pressure = 1010;
	    n.n_elev = 120/ERAD;
	    n.n_epoch = J2000;
	    putf ("== %d/%g/%d\n", dt.m, dt.d, dt.y);

	    Obj *objs[4] = {db_basic (SUN), db_basic (MOON), db_basic (MARS), satellite ()};
	    for (Obj *op : objs) {
		obj_cir (&n, op);
		double sl, sL;
		t_subobject (&n, op, &sl, &sL);
		double rate = t_edist_rate (&n, op);
		obj_cir (&n, op);
		putf (" sub %s: %.9f %.9f rate %.6f\n", op->o_name, sl, sL, rate);
	    }
	    for (int lt = -60; lt <= 60; lt += 40)
		for (int lg = -170; lg <= 170; lg += 85) {
		    double ra, dec, l2, L2;
		    t_ll2rd (&n, degrad(lt), degrad(lg), &ra, &dec);
		    t_rd2ll (&n, ra, dec, &l2, &L2);
		    putf (" rd %d %d: %.9f %.9f -> %.9f %.9f\n", lt, lg, ra, dec, l2, L2);
		}
	    for (double hgt : {-1000.0, 0.0, 400e3, 36e6})
		for (int alt : {0, 10, 30, 60, 90}) {
		    double rad;
		    t_viewrad (&n, hgt, degrad(alt), &rad);
		    putf (" viewrad %g %d: %.9f\n", hgt, alt, rad);
		}
	    {
		std::string lit;
		for (int lt = -90; lt <= 90; lt += 6)
		    for (int lg = -180; lg < 180; lg += 6)
			lit += t_issunlit (&n, degrad(lt), degrad(lg)) ? '1' : '0';
		int nlit = 0;
		for (char ch : lit)
		    nlit += ch == '1';
		putf (" sunlit %d of %d %016llx\n", nlit, (int)lit.size(), fnv (lit.data(), lit.size()));
	    }
	    for (int lt = -80; lt <= 80; lt += 40)
		for (int lg = -180; lg < 180; lg += 45) {
		    double dist, bear;
		    t_greatCircle (&n, degrad(lt), degrad(lg), &dist, &bear);
		    putf (" gc %d %d: %.3f %.9f\n", lt, lg, dist, bear);
		}
	}

	/* [patched] 27: the strokes */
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
	    obj_cir (&n, db_basic (SUN));
	    putf ("== draw %d/%g/%d\n", dt.m, dt.d, dt.y);
	    const char *parts[] = {"grid", "sunlit", "continents", "sites", "circles", "crossh", "pluss"};
	    for (int proj = CYLG; proj <= WXMAP; proj++)
		for (auto &c : centers)
		    for (auto &w : wins) {
			t_setview (proj, degrad(c.lt), degrad(c.lg));
			for (int part = 0; part < 7; part++) {
			    std::string dr = t_draw (&n, w.d, w.wb, w.hb, part);
			    putf (" draw %d %g %g %u %s: %d bytes %016llx\n", proj, c.lt, c.lg, w.d, parts[part],
					(int)dr.size(), fnv (dr.data(), dr.size()));
			    if (&dt == &dates[0] && &c == &centers[0] && &w == &wins[0] && part != 2)
				out += dr;
			}
		    }
	}

	/* [patched] 28: the objects */
	struct { int m; double d; int y; } odates[] = {{12, 18.875, 2026}, {12, 19.3, 2026}, {8, 12.74, 2026}};
	for (auto &dt : odates) {
	    Now n;
	    memset (&n, 0, sizeof(n));
	    cal_mjd (dt.m, dt.d, dt.y, &n.n_mjd);
	    n.n_lat = degrad (40.75);
	    n.n_lng = degrad (-73.8);
	    n.n_tz = 5;
	    n.n_temp = 10;
	    n.n_pressure = 1010;
	    n.n_epoch = J2000;
	    obj_cir (&n, db_basic (SUN));
	    obj_cir (&n, db_basic (MOON));
	    Obj *sat = satellite ();
	    obj_cir (&n, sat);
	    TPt trail[40];
	    for (int i = 0; i < 40; i++) {
		trail[i].n = n;
		trail[i].n.n_mjd = n.n_mjd + i*3.0/1440.0;
		trail[i].o = *sat;
		obj_cir (&trail[i].n, &trail[i].o);
		trail[i].sublat = trail[i].o.s_sublat;
		trail[i].sublng = trail[i].o.s_sublng;
		trail[i].lbl = i % 5 == 0;
	    }
	    obj_cir (&n, sat);
	    putf ("== objects %d/%g/%d\n", dt.m, dt.d, dt.y);
	    const char *parts[] = {"foot", "objfoot", "obj", "trail", "orbit", "main", "eclipse"};
	    for (int proj = CYLG; proj <= WXMAP; proj++)
		for (auto &c : centers)
		    for (auto &w : wins) {
			t_setview (proj, degrad(c.lt), degrad(c.lg));
			for (int part = 7; part <= 13; part++) {
			    std::string dr = t_draw2 (&n, sat, trail, 40, w.d, w.wb, w.hb, part);
			    putf (" draw %d %g %g %u %s: %d bytes %016llx\n", proj, c.lt, c.lg, w.d,
					parts[part-7], (int)dr.size(), fnv (dr.data(), dr.size()));
			    if (&c == &centers[0] && &w == &wins[0] && (proj == CYLG || proj == SPHG))
				out += dr;
			}
		    }
	}
}
/* ---- end of shared driver ---- */

static EVView ev;

static void
t_setview (int proj, double elat, double elng)
{
	ev.proj = (EVProj)proj;
	ev.elat = elat;
	ev.elng = elng;
	ev.selat = sin(elat);
	ev.celat = cos(elat);
}
static int t_coord (unsigned d, unsigned wb, unsigned hb, double pl, double pL, short *xp, short *yp)
{ return (ev_coord (ev, d, wb, hb, pl, pL, xp, yp)); }
static int t_uncoord (int proj, unsigned d, unsigned xb, unsigned yb, int x, int y, double *ltp, double *lgp)
{ return (ev_uncoord (ev, (EVProj)proj, d, xb, yb, x, y, ltp, lgp)); }
static void t_mollweide_llxy (double l, double L, short *xp, short *yp) { ev_mollweide_llxy (l, L, xp, yp); }
static int t_mollweide_xyll (int x, int y, double *lp, double *Lp) { return (ev_mollweide_xyll (x, y, lp, Lp)); }
static void t_subobject (Now *np, Obj *op, double *latp, double *longp) { ev_subobject (np, op, latp, longp); }
static double t_edist_rate (Now *np, Obj *op) { return (ev_edist_rate (np, op)); }
static void t_ll2rd (Now *np, double l, double L, double *rap, double *decp) { ev_ll2rd (np, l, L, rap, decp); }
static void t_rd2ll (Now *np, double ra, double dec, double *lp, double *Lp) { ev_rd2ll (np, ra, dec, lp, Lp); }
static void t_viewrad (Now *np, double height, double alt, double *radp) { ev_viewrad (np, height, alt, radp); }
static int t_issunlit (Now *np, double l, double L) { return (ev_issunlit (np, l, L)); }
static void t_greatCircle (Now *np, double lt, double lg, double *dp, double *bp) { ev_greatCircle (np, lt, lg, dp, bp); }

/* what the drawing list says, as text */
static std::string
dump (const DrawList &dl)
{
	std::string s;
	char b[256];

	for (const DLOp &op : dl.ops) {
	    const char *k = "?";
	    switch (op.kind) {
	    case DL_HOOK:
		if (op.hook == EVH_ORBNAME || op.hook == EVH_TRDRAW)
		    snprintf (b, sizeof(b), "  hook %d %d %d %d %d %d %d\n", op.hook, (int)op.d[0],
			(int)op.d[1], (int)op.d[2], (int)op.d[3], (int)op.d[4], (int)op.d[5]);
		else
		    snprintf (b, sizeof(b), "  hook %d %d %d\n", op.hook, (int)op.d[0], (int)op.d[1]);
		s += b;
		continue;
	    case DL_FILLARC:
		snprintf (b, sizeof(b), "  fillarc %d %d %d %d %d %d %d\n", op.color, op.x, op.y, op.w, op.h,
								op.a1, op.a2);
		s += b;
		continue;
	    case DL_LINES: k = "lines"; break;
	    case DL_SEGMENTS: k = "segments"; break;
	    case DL_POINTS: k = "points"; break;
	    case DL_FILLPOLY: k = "fillpoly"; break;
	    default: break;
	    }
	    snprintf (b, sizeof(b), "  %s %d %d %d %d n %d:", k, op.color, op.ps, op.mode, op.a1,
							(int)op.pts.size());
	    s += b;
	    for (int v : op.pts) {
		snprintf (b, sizeof(b), " %d", (short)v);
		s += b;
	    }
	    s += "\n";
	}
	return (s);
}

static std::string
t_draw (Now *np, unsigned d, unsigned wb, unsigned hb, int part)
{
	static const double sites[] = {0.71, -1.29, -0.59, 2.64, 1.2, 0.3, -1.1, -0.9, 0, 3.1, 0.2, -3.1};
	DrawList dl;

	switch (part) {
	case 0: ev_drawgrid (ev, dl, d, wb, hb); break;
	case 1: ev_sunlit (ev, np, dl, d, wb, hb); break;
	case 2: ev_drawcontinents (ev, np, dl, d, wb, hb); break;
	case 3: ev_drawsites (ev, dl, sites, 6, d, wb, hb); break;
	case 4:
	    for (int i = 0; i < 4; i++) {
		int v = ev_drawcircle (ev, dl, EV_NCOLORS, d, wb, hb, sites[2*i], sites[2*i+1], 0.2 + 0.4*i);
		dl.hook (99, v);
	    }
	    break;
	case 5: case 6:
	    for (int i = 0; i < 6; i++) {
		int v = ev_drawcross (ev, dl, d, wb, hb, sites[2*i], sites[2*i+1], part == 5 ? EV_CROSSH : EV_PLUSS);
		dl.hook (99, v);
	    }
	    break;
	}
	return (dump (dl));
}

static std::string
t_draw2 (Now *np, Obj *sat, TPt *trail, int ntrail, unsigned d, unsigned wb, unsigned hb, int part)
{
	DrawList dl;
	std::string s;
	char b[128];

	switch (part) {
	case 7: {
	    int v = ev_drawfootprint (ev, np, dl, EV_NCOLORS, d, wb, hb, sat->s_sublat, sat->s_sublng,
								    sat->s_elev);
	    dl.hook (99, v);
	    break;
	    }
	case 8: case 9: {
	    EVTrailPt t;
	    t.sublat = trail[0].sublat;
	    t.sublng = trail[0].sublng;
	    t.eclipsed = 0;
	    t.lvis = t.lx = t.ly = -7;
	    int v = ev_drawobject (ev, np, dl, EV_NCOLORS, part == 8, d, wb, hb, t, trail[0].o.s_elev);
	    dl.hook (99, v);
	    snprintf (b, sizeof(b), "  at %d %d %d\n", t.lvis, t.lx, t.ly);
	    s += b;
	    break;
	    }
	case 10: {
	    std::vector<EVTrailPt> t (ntrail);
	    for (int i = 0; i < ntrail; i++) {
		t[i].sublat = trail[i].sublat;
		t[i].sublng = trail[i].sublng;
		t[i].eclipsed = trail[i].o.s_eclipsed;
		t[i].lvis = t[i].lx = t[i].ly = -7;
	    }
	    ev_drawtrail (ev, dl, EV_NCOLORS, t.data(), ntrail, d, wb, hb);
	    for (int i = 0; i < ntrail; i++) {
		snprintf (b, sizeof(b), "  at %d: %d %d %d\n", i, t[i].lvis, t[i].lx, t[i].ly);
		s += b;
	    }
	    break;
	    }
	case 11: {
	    EVOrbitOut o;
	    o.ovis = o.ox = o.oy = -7;
	    ev_draworbit (ev, np, sat, dl, EV_NCOLORS, 1, d, wb, hb, o);
	    snprintf (b, sizeof(b), "  orbit %d %d %d\n", o.ovis, o.ox, o.oy);
	    s += b;
	    break;
	    }
	case 12: ev_mainmenuloc (ev, np, dl, d, wb, hb); break;
	case 13: ev_soleclipse (ev, np, dl, d, wb, hb); break;
	}
	return (s + dump (dl));
}

int
main (int ac, char *av[])
{
	if (ac < 2) {
	    printf ("usage: %s <expected> [--write]\n", av[0]);
	    return (2);
	}
	run_all ();

	if (ac > 2 && !strcmp (av[2], "--write")) {
	    fputs (out.c_str(), stdout);
	    return (0);
	}
	FILE *fp = fopen (av[1], "r");
	if (!fp) {
	    perror (av[1]);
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
	    printf ("EARTH_TEST: FAIL\n");
	    return (1);
	}
	int n = 0;
	for (char c : out)
	    n += c == '\n';
	printf ("%d lines same as expected\nEARTH_TEST: PASS\n", n);
	return (0);
}
