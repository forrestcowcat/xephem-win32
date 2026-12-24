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
/* solsysscene_w.cpp: see solsysscene_w.h.  54, requested by Forrest Cowcat. */

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "annot_w.h"
#include "astro.h"
#include "host.h"
#include "preferences.h"
#include "xedata.h"
#include "drawlist_w.h"
#include "favs_w.h"
#include "solsysscene_w.h"
#include "pscap.h"
#include "mainmodel.h"

#define	PICKRANGE	(10*10)		/* square of picking range, pixels^2 */

static const char sstrres[] = "SolSysTrailState";

SolSysScene::SolSysScene ()
{
	auto flag = [] (const char *n, int &v) { vr_bflag ({"SolarSystem", n, "set"}, v); };

	vr_bint ({"SolarSystem", "DistScale", "value"}, 0, dist);
	vr_bint ({"SolarSystem", "HLatScale", "value"}, 0, hlat);
	vr_bint ({"SolarSystem", "HLongScale", "value"}, 0, hlng);
	vr_bint ({"StereoSolarSystem", "Parallax", "value"}, 0, parallax);
	flag ("Trails", trails);
	flag ("Ecliptic", ecliptic);
	flag ("Labels", nametags);
	flag ("Legs", legs);
	flag ("DBToo", dbtoo);
	flag ("LiveDrag", dragtoo);
	flag ("Stereo", stereo);
	memset ((void *)&trstate, 0, sizeof(trstate));
	trw_getres (sstrres, trstate);

	colors();
}

/* the colours and fonts, again when the user changed some (66; *_newres) */
void
SolSysScene::colors ()
{
	/* mk_gcs */
	pens.resize (SS_FAV);
	pens[SS_BG].fg = vr_color ("SolSysBackground");
	std::string fg = vr_res ({"SolarSystem", "SolSysMap", "foreground"}, "black");
	if (!XCanvas::parseColor (fg.c_str(), pens[SS_ECL].fg))
	    pens[SS_ECL].fg = 0;
	pens[SS_ECL].font = vr_font ("viewsFont");
}

/* add one entry for the given favorite for np.
 * N.B. we tag earth's data (from SUN object) as object MOON. */
int
SolSysScene::add (size_t favi, Now *np, int lbl)
{
	/* just one SUN entry will do since it is fixed at the center */
	if (favs[favi] == db_basic(SUN) && !points[favi].empty())
	    return (0);

	HLoc h;
	memset ((void *)&h, 0, sizeof(h));
	ss_hloc (&h, favs[favi], np, lbl);
	points[favi].push_back (h);
	return (0);
}

/* set the first entry (the one for the current object location) for each
 * new favorite at *np, and erase any other entries. */
void
SolSysScene::reset (Now *np)
{
	Obj **f;
	int n = fav_get_loaded (&f);

	favs.assign (f, f + n);
	points.assign ((size_t)n, std::vector<HLoc>());
	for (size_t i = 0; i < favs.size(); i++) {
	    if (!is_ssobj(favs[i]) || trw_dateok (np, favs[i]) < 0)
		continue;
	    (void) add (i, np, 0);
	}
}

/* create a new set of trails for all solar sys favorites */
int
SolSysScene::newtrail (TrTS ts[], TrState *statep)
{
	Now *np = xehost().now();
	Now n;

	/* discard previous set and just insert the current position */
	reset (np);

	/* work with a local copy since we change mjd */
	n = *np;

	/* add statep->nticks entries for each object */
	for (size_t i = 0; i < favs.size(); i++) {
	    if (!is_ssobj(favs[i]))
		continue;
	    for (int j = 0; j < statep->nticks; j++) {
		n.n_mjd = ts[j].t;
		if (trw_dateok (&n, favs[i]) < 0)
		    continue;
		if (add (i, &n, ts[j].lbl) < 0)
		    break;
	    }
	}

	/* retain state for next time */
	trstate = *statep;
	trw_setres (sstrres, trstate);

	/* enable Trail option as a service */
	trails = 1;
	return (0);
}

void
SolSysScene::hook (const DLOp &op, XCanvas &cv, void *arg)
{
	SolSysScene *s = (SolSysScene *)arg;

	/* SS_HOOK_EFONT: the pen has it already.*/
	if (op.hook == SS_HOOK_ANNOT)
	    annot_draw (&cv == &s->second ? "SSStereo" : "SolSysMap", cv, annot_pixels);
	else if (op.hook == SS_HOOK_TRAIL) {
	    size_t i = (size_t)op.d[0], j = (size_t)op.d[1];
	    HLoc *hp = &s->points[i][j];
	    HLoc *pp = &s->points[i][j-1];	/* prior trail point */

	    trw_draw (cv, s->pens[(size_t)op.color], 0, 0, &hp->trts, j==2 ? &pp->trts : NULL, s->trstate,
				(int)op.d[2], (int)op.d[3], (int)op.d[4], (int)op.d[5]);
	}
}

void
SolSysScene::redraw (int st)
{
	XCanvas &cv = st ? second : main;
	SolSysIn in;
	SolSysOut out;
	DrawList dl;
	std::vector<int> npoints;
	std::vector<HLoc *> pp;

	if (cv.width() <= 0 || cv.height() <= 0)
	    return;
	if (!st)
	    std::vector<AllP>().swap (allp);
	for (std::vector<HLoc> &p : points) {
	    npoints.push_back ((int)p.size());
	    pp.push_back (p.data());
	}
	ss_eye (in.eye, dist, hlat, hlng, parallax);
	in.stview = st;
	in.nx = (unsigned)cv.width();
	in.ny = (unsigned)cv.height();
	in.ecliptic = ecliptic;
	in.dbtoo = dbtoo;
	in.trails = trails;
	in.legs = legs;
	in.nametags = nametags;
	in.np = xehost().now();
	in.dateok = trw_dateok;
	in.nfavs = (int)favs.size();
	in.favs = favs.data();
	in.npoints = npoints.data();
	in.points = pp.data();
	ss_describe (dl, in, out);
	if (!st)
	    allp = out.allp;
	anytrails = out.anytrails;

	/* the pens: obj_pickgc as the original asked for them */
	pens.resize (SS_FAV + favs.size());
	if (out.allop)
	    pens[SS_ALL] = vr_objpen (out.allop);
	for (size_t i = 0; i < favs.size(); i++)
	    if (is_ssobj(favs[i]))
		pens[SS_FAV + i] = vr_objpen (favs[i]);

	DLWTarget t;
	t.cv = &cv;
	t.pens = pens.data();
	t.lists = NULL;
	t.imgpix = NULL;
	t.imgbg = 0;
	t.hook = hook;
	t.hookarg = this;
	dl_render_w (dl, t);
}

/* ss_print: an area 6.5w x 7h centered 1in down from top; the main view, *not* the stereo view */
void
SolSysScene::print (PSOut &out)
{
	unsigned nx = (unsigned)main.width(), ny = (unsigned)main.height();
	int pw = (int)(6.5*72), px = 1*72;

	if (14*nx < 13*ny) {
	    pw = (int)(72*7*nx/ny);	/* width on paper when 7 hi */
	    px = (int)((8.5*72-pw)/2);
	}
	dlw_print (out, main, 0, 0, (int)nx, (int)ny, pw, px, [&] { redraw (0); });

	pscap_solsys (out, xehost().now(), degrad(hlat), degrad(hlng), trails && anytrails ? &trstate : NULL);
}

void
SolSysScene::shortcut (int what, int n)
{
	auto clamp = [] (int v, int lo, int hi) { return (v < lo ? lo : v > hi ? hi : v); };

	switch (what) {
	case 0:			/* rotate */
	    hlng += n;
	    if (hlng < 0)   hlng += 360;
	    if (hlng > 359) hlng -= 360;
	    break;
	case 1:			/* tilt */
	    hlat = clamp (hlat + n, -90, 90);
	    break;
	case 2:			/* zoom */
	    dist = clamp (dist + n, 0, 100);
	    break;
	case 3:			/* perspective */
	    parallax = clamp (parallax + n, -20, 20);
	    break;
	}
}

/* a dot has been picked: find what it is.
 * used for both main and stereo windows */
SolSysScene::Pick
SolSysScene::pick (int st, int x, int y) const
{
	int mind = PICKRANGE+1;		/* min cursor distance so far */
	Pick p = {NULL, 0, 0};

	/* first check the fav objects and their trails */
	for (size_t i = 0; i < points.size(); i++) {
	    if (!is_ssobj(favs[i]))
		continue;
	    for (const HLoc &h : points[i]) {
		int dx = st ? x - h.stx : x - h.sx;
		int d = dx*dx + (y - h.sy)*(y - h.sy);
		if (d < mind) {
		    mind = d;
		    p.op = const_cast<Obj *>(&h.o);
		    p.Mjd = h.trts.t;
		    p.fav = 1;
		}
	    }
	}

	/* then check the other objects for anything closer still */
	for (const AllP &a : allp) {
	    int dx = st ? x - a.stx : x - a.sx;
	    int d = dx*dx + (y - a.sy)*(y - a.sy);
	    if (d < mind) {
		mind = d;
		p.op = a.op;
		p.Mjd = xehost().now()->n_mjd;
		p.fav = 0;
	    }
	}
	return (p);
}

/* display fields the same way they are in main data menu */
std::vector<std::string>
SolSysScene::popup (const Pick &p) const
{
	Obj *op = p.op;
	int earth = is_planet(op, MOON);	/* MOON is used to hold Earth info */
	int sun = is_planet(op, SUN);
	std::vector<std::string> l;
	char buf[128];
	double d;

	auto put = [&l, &buf] (const char *label) { l.push_back (std::string (label) + buf); };

	l.push_back (earth ? "Earth" : op->o_name);
	if (!sun) {
	    fs_date (buf, pref_get(PREF_DATE_FORMAT), mjd_day(p.Mjd));
	    put ("UT Date: ");
	    fs_time (buf, mjd_hr(p.Mjd));
	    put ("UT Time: ");
	}
	if (!earth) {
	    fs_ra (buf, op->s_ra);
	    put ("RA: ");
	    fs_prdec (buf, op->s_dec);
	    put ("Dec: ");
	}
	if (!sun) {
	    fs_pangle (buf, op->s_hlong);
	    put ("Hel Long: ");
	}
	if (!sun && !earth) {
	    fs_pangle (buf, op->s_hlat);
	    put ("Hel Lat: ");
	    d = op->s_edist;
	    snprintf (buf, sizeof(buf), d >= 9.99995 ? "%6.3f" : "%6.4f", d);
	    put ("Earth Dist: ");
	}
	if (!sun) {
	    d = earth ? op->s_edist : op->s_sdist;
	    snprintf (buf, sizeof(buf), d >= 9.99995 ? "%6.3f" : "%6.4f", d);
	    put ("Sun Dist: ");
	}
	if (!sun && !earth) {
	    snprintf (buf, sizeof(buf), "%6.1f", op->s_elong);
	    put ("Elongation: ");
	}
	if (!earth) {
	    snprintf (buf, sizeof(buf), "%.3g", get_mag(op));
	    put ("Mag: ");
	}
	return (l);
}
