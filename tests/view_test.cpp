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
/* view_test.cpp: the planet-with-moons views described without a GUI (data/moonview.h).
 * [patched] 14, requested by Forrest Cowcat.
 * 15: the Mars view (data/marsview.h).
 * usage: view_test <share dir>      exit 0 = pass
 */
#include <math.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <string>
#include <vector>

#include "xedata.h"
#include "host.h"
#include "moonview.h"
#include "marsview.h"
#include "solsysview.h"

static int bad;
#define CHECK(x) do { if (!(x)) { printf ("FAIL line %d: %s\n", __LINE__, #x); bad++; } } while (0)

/* a map with one row of guard on each side: a pixel from outside the map shows up as GUARD */
#define	GUARD	255
static std::vector<unsigned char> mapbuf;
static const unsigned char *
test_map (int w, int h)
{
	mapbuf.assign ((size_t)(w*h + 2*w), GUARD);
	for (int i = 0; i < w*h; i++)
	    mapbuf[w + i] = (unsigned char)(i % 251);
	return (&mapbuf[w]);
}

static int
count_kind (const DrawList &dl, DLKind k)
{
	int n = 0;
	for (const DLOp &op : dl.ops)
	    n += op.kind == k;
	return (n);
}

/* pixels from outside the map in every image of dl */
static long
outside (const DrawList &dl)
{
	long n = 0;
	for (const DLOp &op : dl.ops)
	    if (op.kind == DL_IMAGE)
		for (short p : op.img)
		    n += p == GUARD;
	return (n);
}

static void
jupiter (const char *share)
{
	Now *np = xehost().now();
	Obj *sop = db_basic (SUN), *jop = db_basic (JUPITER);
	char dir[1024];
	MoonViewIn in;
	long nout = 0;
	int nimg = 0;

	snprintf (dir, sizeof(dir), "%s/auxil", share);
	memset (&in, 0, sizeof(in));
	in.nx = in.ny = 600;
	in.tnx = in.tny = 400;
	in.want_top = 1;
	in.fmag = 20;
	in.font = DLFont{8, 13, 10};
	in.mappix = test_map (JUP_MAPW, JUP_MAPH);
	in.tags = 1;

	/* every 10 days for 12 years: Jupiter goes once round the sky, its pole tilts both ways */
	for (int day = 0; day < 12*366; day += 10) {
	    for (int sv = 0; sv <= 100; sv += 50) {
		MoonData md[J_NMOONS];
		double jupsize, cmlI, cmlII, pole_ra, pole_dec;
		DrawList m, t;

		cal_mjd (1, 1.0 + day, 2026, &np->n_mjd);
		db_update (sop);
		db_update (jop);
		jupiter_data (np->n_mjd, dir, sop, jop, &jupsize, &cmlI, &cmlII, &pole_ra, &pole_dec,
									md);
		in.sv = sv;
		in.flip_tb = (day/10) & 1;
		in.flip_lr = (day/20) & 1;
		jup_describe (in, jop, jupsize, cmlII, pole_ra, pole_dec, md, m, t);

		CHECK (m.ops.size() > 0 && m.ops[0].kind == DL_FILLRECT && m.ops[0].color == MV_BG);
		CHECK (count_kind (m, DL_IMAGE) == 1 && count_kind (t, DL_IMAGE) == 1);
		CHECK (count_kind (m, DL_HOOK) == 2);	/* PS pixmap, annotation: no sky */
		CHECK (count_kind (t, DL_PICKRESET) == 1);
		nout += outside (m) + outside (t);
		nimg++;
	    }
	}
	printf ("jupiter: %d drawings, %ld image pixels from outside the map\n", nimg, nout);
	CHECK (nout == 0);

	/* no map: no image, the rest is drawn */
	{
	    MoonData md[J_NMOONS];
	    double jupsize, cmlI, cmlII, pole_ra, pole_dec;
	    DrawList m, t;
	    in.mappix = NULL;
	    in.skybkg = 1;
	    jupiter_data (np->n_mjd, dir, sop, jop, &jupsize, &cmlI, &cmlII, &pole_ra, &pole_dec, md);
	    jup_describe (in, jop, jupsize, cmlII, pole_ra, pole_dec, md, m, t);
	    CHECK (count_kind (m, DL_IMAGE) == 0 && count_kind (t, DL_IMAGE) == 0);
	    CHECK (count_kind (m, DL_HOOK) == 3);
	}

	/* the annotation conversion goes both ways */
	{
	    double X = 3.25, Y = -1.5, X2, Y2;
	    int x, y;
	    mv_main_xy (MV_JUPITER, 600, 600, 40, 0, 1, &X, &Y, &x, &y, 1);
	    mv_main_xy (MV_JUPITER, 600, 600, 40, 0, 1, &X2, &Y2, &x, &y, 0);
	    CHECK (fabs (X2 - X) < 0.1 && fabs (Y2 - Y) < 0.1);
	}
}

/* Saturn, Uranus, Mars moons: the drawing has the expected shape, the picks are the drawn moons */
static void
others (const char *share)
{
	Now *np = xehost().now();
	Obj *sunp = db_basic (SUN);
	char dir[1024];
	MoonViewIn in;
	int n = 0;

	snprintf (dir, sizeof(dir), "%s/auxil", share);
	memset (&in, 0, sizeof(in));
	in.nx = in.ny = 600;
	in.tnx = in.tny = 400;
	in.want_top = 1;
	in.fmag = 20;
	in.font = DLFont{8, 13, 10};
	in.tags = 1;
	in.mappix = test_map (SAT_MAPW, SAT_MAPH);

	for (int day = 0; day < 13*366; day += 23) {	/* the moon tables in auxil/ end in 2040 */
	    MoonData md[X_MAXNMOONS];
	    double size, etilt, stlit, pra, pdec;
	    DrawList m, t;
	    Obj *op;

	    cal_mjd (1, 1.0 + day, 2026, &np->n_mjd);
	    db_update (sunp);
	    in.flip_tb = (day/23) & 1;
	    in.flip_lr = (day/46) & 1;

	    /* Saturn with and without its picture */
	    op = db_basic (SATURN);
	    db_update (op);
	    saturn_data (np->n_mjd, dir, sunp, op, &size, &etilt, &stlit, &pra, &pdec, md);
	    CHECK (abs (sat_closesttilt (etilt)) <= 24);
	    CHECK ((sat_closesttilt (etilt) < 0) == (etilt < 0) || sat_closesttilt (etilt) == 0);
	    in.mappix = (day/23) % 3 ? test_map (SAT_MAPW, SAT_MAPH) : NULL;
	    sat_describe (in, op, etilt, size, pra, pdec, md, m, t);
	    CHECK (count_kind (m, DL_IMAGE) == (in.mappix ? 1 : 0));
	    CHECK (outside (m) == 0);
	    CHECK (count_kind (t, DL_ARC) == 2);
	    n++;

	    /* Uranus */
	    m.ops.clear(); t.ops.clear();
	    op = db_basic (URANUS);
	    db_update (op);
	    uranus_data (np->n_mjd, dir, sunp, op, &size, &pra, &pdec, md);
	    uranus_describe (in, op, size, md, m, t);
	    CHECK (count_kind (m, DL_IMAGE) == 0 && count_kind (m, DL_FILLARC) == 1);
	    CHECK (count_kind (m, DL_LINE) == 8);		/* calibration line with 7 ticks */
	    n++;

	    /* Mars moons: tags and the calibration line are on the screen only */
	    m.ops.clear(); t.ops.clear();
	    op = db_basic (MARS);
	    db_update (op);
	    marsm_data (np->n_mjd, dir, sunp, op, &size, &pra, &pdec, md);
	    marsm_describe (in, op, size, md, m, t);
	    int picks = 0, drawn = 0;
	    for (const DLOp &o : m.ops) {
		if (o.kind == DL_LINE)
		    CHECK (!o.ps);
		if (o.kind == DL_PICK && o.list == MV_SO_MAIN)
		    picks++;
		if ((o.kind == DL_STAR || o.kind == DL_POINT) && o.color == MV_XOR)
		    drawn++;
		/* 17: the moon's record is all clear apart from what was filled in */
		if (o.kind == DL_PICK && o.obj.o_type != PLANET)
		    CHECK (o.obj.o_type == 0 && o.obj.o_flags == 0);
	    }
	    CHECK (picks == drawn + 1);			/* + the planet */
	    n++;
	}
	printf ("saturn, uranus, mars moons: %d drawings\n", n);
}

/* the Mars view (15) */
static void
ext (const char *s, int l, int *w, int *a, void *arg)
{
	*w = 6*l;
	*a = 9;
}

static void
mars (const char *share)
{
	Now *np = xehost().now();
	char fn[1024];
	MarsFeatures mf;
	MarsView mv;
	FILE *fp;

	/* the features */
	snprintf (fn, sizeof(fn), "%s/auxil/mars_db", share);
	fp = fopen (fn, "r");
	CHECK (fp != NULL);
	if (!fp)
	    return;
	int n = mars_read_features (fp, mf);
	fclose (fp);
	int ntypes = (int)mf.t.size(), sum = 0;
	for (const MarsFeatureType &t : mf.t)
	    sum += t.n;
	printf ("mars: %d features of %d types\n", n, ntypes);
	CHECK (n == 843 && sum == n && ntypes == 26);	/* auxil/mars_db of 4.3.0 */
	for (size_t i = 1; i < mf.f.size(); i++)
	    CHECK (strcmp (mf.f[i-1].name, mf.f[i].name) <= 0);

	/* 18: a name or type longer than 127 characters is skipped, not written past the buffer */
	fp = tmpfile ();
	if (fp) {
	    std::string longname (300, 'x');
	    fprintf (fp, "%s| 1 | 2 | 3 | Crater, craters\nGood | 4 | 5 | 6 | Mons\n", longname.c_str());
	    rewind (fp);
	    MarsFeatures m2;
	    CHECK (mars_read_features (fp, m2) == 1 && !strcmp (m2.f[0].name, "Good"));
	    fclose (fp);
	}

	/* now */
	cal_mjd (12, 18.5, 2026, &np->n_mjd);
	memset (&mv, 0, sizeof(mv));
	mv.winsz = 458;
	mars_view_now (mv, np);
	CHECK (mv.fakepos == 0 && mv.op != NULL && mv.cml >= 0 && mv.cml < 2*PI);

	/* lat/long and back */
	int bad0 = bad;
	for (int y = -200; y <= 200; y += 40)
	    for (int x = -200; x <= 200; x += 40) {
		double l, L;
		int x2, y2;
		if (mars_xy2ll (mv, x, y, &l, &L) < 0)
		    continue;
		CHECK (mars_ll2xy (mv, l, L, &x2, &y2) == 0 || x*x + y*y > 220*220);
		CHECK (abs (x2 - x) <= 1 && abs (y2 - y) <= 1);
	    }
	CHECK (bad == bad0);
	double l, L;
	CHECK (mars_xy2ll (mv, 229, 0, &l, &L) < 0);	/* off the disk */

	/* the disk: background outside, lit inside, with and without seeing */
	std::vector<unsigned char> map ((size_t)MARS_IMW*MARS_IMH);
	for (size_t i = 0; i < map.size(); i++)
	    map[i] = (unsigned char)(i % 200 + 20);
	for (int seeing = 0; seeing <= 20; seeing += 20) {
	    std::vector<unsigned char> im;
	    mv.seeing = seeing;
	    mars_image (mv, map.data(), im, NULL);
	    CHECK ((int)im.size() == mv.winsz*mv.winsz);
	    CHECK (im[0] == 0 && im[(size_t)(mv.winsz/2)*mv.winsz + mv.winsz/2] != 0);
	}
	mv.seeing = 0;

	/* the drawing */
	MarsDrawIn in;
	in.grid = 1;
	in.extents = ext;
	in.extarg = NULL;
	for (int i = 1; i <= (int)mf.f.size(); i++)
	    in.selected.push_back (i);
	DrawList dl;
	mars_describe (mv, mf, in, dl);
	CHECK (dl.ops.size() > 10 && dl.ops[0].kind == DL_FILLRECT && dl.ops[0].color == MA_BG);
	CHECK (dl.ops[1].kind == DL_HOOK && dl.ops[1].hook == MA_HOOK_IMAGE);
	CHECK (dl.ops.back().kind == DL_HOOK && dl.ops.back().hook == MA_HOOK_ANNOT);
	CHECK (count_kind (dl, DL_LINES) > 10);
	int ns = count_kind (dl, DL_STRING);
	CHECK (ns > 100 && ns < (int)mf.f.size() + 5);	/* front side only, + E W N S, size */

	/* hand-placed centre: no compass letters, no centre mark */
	mars_view_newpos (mv, degrad (20), degrad (100));
	DrawList d2;
	mars_describe (mv, mf, in, d2);
	CHECK (mv.fakepos == 1 && count_kind (d2, DL_LINE) == 3);	/* the size bar only */

	/* picking a feature where it is drawn */
	const MarsFeature *big = NULL;
	for (const MarsFeature &f : mf.f) {
	    int x, y;
	    if (mars_ll2xy (mv, f.lt, f.lg, &x, &y) == 0 && x*x + y*y < 100*100 && f.dia > 200
			&& (!big || f.dia > big->dia))
		big = &f;
	}
	CHECK (big != NULL);
	if (big) {
	    int x, y;
	    mars_ll2xy (mv, big->lt, big->lg, &x, &y);
	    const MarsFeature *got = mars_close_feature (mv, mf, x, y);
	    CHECK (got != NULL);
	}
	printf ("mars: %zu ops drawn\n", dl.ops.size());
}

static void
picks ()
{
	PickList pl;
	Obj o;
	memset (&o, 0, sizeof(o));
	pl.v.push_back (PickObj{o, 100, 100});
	pl.v.push_back (PickObj{o, 105, 100});
	CHECK (pl.closest (103, 100, 10) == &pl.v[1]);
	CHECK (pl.closest (102, 100, 10) == &pl.v[0]);	/* closer one; ties go to the first */
	CHECK (pl.closest (100, 111, 10) == NULL);	/* 11 away */
	CHECK (pl.closest (100, 110, 10) == &pl.v[0]);
	pl.reset();
	CHECK (pl.closest (100, 100, 10) == NULL);
}

/* 18: the Solar System view */
static int
dateok_all (Now *np, Obj *op)
{
	return (dateRangeOK (np, op) == 0 ? 0 : -1);
}

static int ndateok;
static int
dateok_count (Now *np, Obj *op)
{
	ndateok++;
	return (dateok_all (np, op));
}

static void
solsys (const char *share)
{
	Now *np = xehost().now();
	SolSysEye e;
	HLoc h;

	np->n_mjd = 47162.5 + 10000;	/* 2015 */

	/* the eye: the three scales as the original turned them into numbers */
	ss_eye (e, 50, 90, 0, 20);
	CHECK (fabs (e.scale - 3.0*pow (250.0/3.0, 0.5)) < 1e-12);
	CHECK (fabs (e.selt - 1) < 1e-12 && fabs (e.celt) < 1e-12);
	CHECK (fabs (e.selg - 1) < 1e-12 && fabs (e.celg) < 1e-12);	/* lng + 90 */
	CHECK (e.parallax == 20);

	/* the sun is in the middle; from straight above with longitude 0, +y goes right and +x
	 * down (the eye's longitude is turned by 90) */
	memset (&h, 0, sizeof(h));
	ss_loc (&h, e, 400, 300);
	CHECK (h.sx == 200 && h.sy == 150);
	CHECK (h.stx == 200 + 20);		/* the sun is offset by the parallax */
	h.x = 1;
	ss_loc (&h, e, 400, 300);
	CHECK (h.sx == 200 && h.sy == (int)(150 + e.scale));
	h.x = 0; h.y = 1;
	ss_loc (&h, e, 400, 300);
	CHECK (h.sy == 150 && h.sx == (int)(200 + e.scale));
	/* far behind the eye's back plane: no parallax */
	memset (&h, 0, sizeof(h));
	h.z = -1000;
	ss_loc (&h, e, 400, 300);
	CHECK (h.stx == h.sx);

	/* a favorite's place: Earth from the SUN, tagged MOON, about 1 AU away */
	HLoc he, hm;
	ss_hloc (&he, db_basic (MOON), np, 1);
	CHECK (he.o.pl_code == MOON);
	double r = sqrt (he.x*he.x + he.y*he.y + he.z*he.z);
	CHECK (r > 0.98 && r < 1.02);
	CHECK (he.trts.t == np->n_mjd && he.trts.lbl == 1);
	ss_hloc (&hm, db_basic (MARS), np, 0);
	r = sqrt (hm.x*hm.x + hm.y*hm.y + hm.z*hm.z);
	CHECK (r > 1.38 && r < 1.67);
	CHECK (!(hm.o.o_flags & SS_WANTLBL));

	/* the drawing: Sun, Earth (with 3 trail points), Mars, and a star that is skipped */
	std::string edb = std::string (share) + "/../../tests/solsys_test.edb";
	int n0 = db_n();
	db_read ((char *)edb.c_str());
	int nadded = db_n() - n0;
	CHECK (nadded == 135);

	Obj *favs[4] = {db_basic (SUN), db_basic (MOON), db_basic (MARS), NULL};
	Obj star;
	memset (&star, 0, sizeof(star));
	star.o_type = FIXED;
	strcpy (star.o_name, "Vega");
	favs[3] = &star;
	std::vector<HLoc> pts[4];
	pts[0].resize (1); ss_hloc (&pts[0][0], favs[0], np, 0);
	pts[1].resize (4);
	for (int k = 0; k < 4; k++) {
	    double m0 = np->n_mjd;
	    np->n_mjd = m0 + 7*k;
	    ss_hloc (&pts[1][k], favs[1], np, k == 1);
	    np->n_mjd = m0;
	}
	pts[2].resize (1); ss_hloc (&pts[2][0], favs[2], np, 0);
	int npoints[4] = {1, 4, 1, 0};
	HLoc *points[4] = {pts[0].data(), pts[1].data(), pts[2].data(), NULL};

	for (int st = 0; st < 2; st++)
	    for (int legs = 0; legs < 2; legs++) {
		SolSysIn in;
		SolSysOut out;
		DrawList dl;

		ss_eye (in.eye, 40, 30, 45, 15);
		in.stview = st;
		in.nx = 400; in.ny = 350;
		in.ecliptic = 1; in.dbtoo = 1; in.trails = 1; in.legs = legs; in.nametags = 1;
		in.np = np;
		in.dateok = dateok_count;
		in.nfavs = 4; in.favs = favs; in.npoints = npoints; in.points = points;
		ndateok = 0;
		ss_describe (dl, in, out);

		const DLOp &first = dl.ops.front();
		CHECK (first.kind == DL_FILLRECT && first.color == SS_BG && !first.ps
					&& first.w == 400 && first.h == 350);
		CHECK (dl.ops[1].kind == DL_HOOK && dl.ops[1].hook == SS_HOOK_EFONT);
		CHECK (dl.ops[2].kind == DL_STRING && dl.ops[2].color == SS_ECL
					&& dl.ops[2].ps == !st && dl.ops[2].text.find (" AU") != std::string::npos);
		CHECK (dl.ops.back().kind == DL_HOOK && dl.ops.back().hook == SS_HOOK_ANNOT);
		CHECK (ndateok == nadded);		/* every comet and minor planet, once */
		CHECK (out.allop != NULL);
		CHECK ((int)out.allp.size() == (st ? 0 : nadded));

		/* the ecliptic: ellipses on the main view, closed 32-point polylines on the stereo */
		int necl = 0;
		for (const DLOp &op : dl.ops)
		    if (op.color == SS_ECL && (op.kind == DL_ARC || op.kind == DL_LINES)) {
			necl++;
			CHECK (op.kind == (st ? DL_LINES : DL_ARC) && op.ps == !st);
			if (op.kind == DL_LINES)
			    CHECK (op.pts.size() == 64 && op.pts[0] == op.pts[62] && op.pts[1] == op.pts[63]);
		    }
		CHECK (necl >= 5);

		/* "all objects": batches of 50, all drawn with their pen, into PostScript too */
		int nall = 0, nbatch = 0;
		for (const DLOp &op : dl.ops)
		    if (op.color == SS_ALL) {
			CHECK (op.ps);
			if (op.kind == DL_POINTS) { nall += (int)op.pts.size()/2; nbatch++; }
			if (op.kind == DL_ARCS) { nall += (int)op.pts.size()/6; nbatch++; }
			if (op.kind == DL_SEGMENTS)
			    CHECK (legs && op.pts.size() <= 4*50);
			if (op.kind == DL_POINTS || op.kind == DL_ARCS)
			    CHECK ((int)op.pts.size() <= (op.kind == DL_POINTS ? 2 : 6)*50);
		    }
		CHECK (nall == nadded && nbatch == 3);
		if (legs)
		    CHECK (count_kind (dl, DL_POINTS) == 0 && count_kind (dl, DL_SEGMENTS) == 3);
		else
		    CHECK (count_kind (dl, DL_ARCS) == 0 && count_kind (dl, DL_SEGMENTS) == 0);

		/* favorites: the star is skipped, Earth's trail has two segments (points 2 and 3),
		 * names and the Sun's circle */
		int ntrail = 0, nsuncircle = 0, nnames = 0, nfavlines = 0;
		for (const DLOp &op : dl.ops) {
		    if (op.kind == DL_HOOK && op.hook == SS_HOOK_TRAIL) {
			ntrail++;
			CHECK (op.color == SS_FAV + 1 && op.d[0] == 1 && (op.d[1] == 2 || op.d[1] == 3));
		    }
		    if (op.color == SS_FAV + 3)
			bad++, printf ("FAIL: the star was drawn\n");
		    if (op.kind == DL_ARC && op.w == 7 && op.color == SS_FAV)
			nsuncircle++;
		    if (op.kind == DL_STRING && op.color >= SS_FAV)
			nnames++;
		    if (op.kind == DL_LINE && op.color >= SS_FAV)
			nfavlines++;
		}
		CHECK (ntrail == 2 && out.anytrails == 2);
		CHECK (nsuncircle == 1);
		CHECK (nnames == 3);			/* Sun, Earth, Mars: j == 0 only */
		CHECK (nfavlines == (legs ? 6 : 0));	/* a leg for each point drawn */
		int nearth = 0;
		for (const DLOp &op : dl.ops)
		    if (op.kind == DL_STRING && op.text == "Earth")
			nearth++;
		CHECK (nearth == 1);
		/* the points got their places: the stereo x is set too */
		CHECK (pts[1][3].sx != 0 || pts[1][3].sy != 0);
	    }

	/* the trails off: only point 0 of each */
	{
	    SolSysIn in;
	    SolSysOut out;
	    DrawList dl;
	    ss_eye (in.eye, 40, -40, 0, 0);
	    in.stview = 0; in.nx = 300; in.ny = 300;
	    in.ecliptic = 0; in.dbtoo = 0; in.trails = 0; in.legs = 0; in.nametags = 0;
	    in.np = np; in.dateok = dateok_all;
	    in.nfavs = 4; in.favs = favs; in.npoints = npoints; in.points = points;
	    ss_describe (dl, in, out);
	    CHECK (out.anytrails == 0 && out.allop == NULL && out.allp.empty());
	    CHECK (count_kind (dl, DL_STRING) == 0);
	    CHECK (dl.ops.size() == 1 + 3 + 1 + 1);	/* clear, 3 blobs, Sun circle, annotation */
	}
	printf ("solar system: %d minor planets and comets\n", nadded);
}

int
main (int ac, char *av[])
{
	if (ac != 2) {
	    printf ("usage: %s <share dir>\n", av[0]);
	    return (2);
	}
	xehost().setRes ("ShareDir", av[1]);
	Now *np = xehost().now();
	np->n_epoch = J2000;
	np->n_lat = degrad (40.75);
	np->n_lng = degrad (-73.8);
	np->n_pressure = 1010;
	np->n_temp = 10;
	np->n_elev = 0;

	picks ();
	jupiter (av[1]);
	others (av[1]);
	mars (av[1]);
	solsys (av[1]);

	printf ("%s\n", bad ? "VIEW_TEST: FAIL" : "VIEW_TEST: PASS");
	return (bad != 0);
}
