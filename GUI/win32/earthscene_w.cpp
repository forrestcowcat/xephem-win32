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
/* earthscene_w.cpp: see earthscene_w.h.  54, requested by Forrest Cowcat. */

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "annot_w.h"
#include "astro.h"
#include "host.h"
#include "preferences.h"
#include "xedata.h"
#include "wxmap.h"
#include "drawlist_w.h"
#include "earthscene_w.h"
#include "viewgrab.h"
#include "favs_w.h"
#include "pscap.h"
#include "mainmodel.h"

#define	MAXPDIST	10		/* max screen pick distance, pixels */
#define	MAXZOOM		6.0		/* max zoom, earth diams */
#define	MINZOOM		0.05		/* min zoom, earth diams */
#define	ZOOMSCALE	100		/* max zoom scale */
#define	MI(m)		((m)*0.62137119e-3)	/* m to miles, as there */

static const char etrres[] = "EarthTrailState";		/* trail resource */

EarthScene::EarthScene ()
{
	static const char *const wn[NWANTS] = {"grid", "sites", "sunlight", "livedrag", "mainmarker", "nightlights",
	    "inertial"};
	static const char *const pn[5] = {"cylGraphic", "cylImage", "sphGraphic", "sphImage", "wxmap"};
	int n = 0;

	for (int i = 0; i < NWANTS; i++)
	    vr_bflag ({"Earth", wn[i], "set"}, wants[i]);
	for (int i = 0; i < 5; i++) {
	    vr_bflag ({"Earth", pn[i], "set"}, proj[i]);
	    n += proj[i];
	}
	/* if projection not unique, set default to spherical view */
	if (n != 1) {
	    host_msg (0, "Earth projection conflict -- forcing Sph graphic");
	    for (int i = 0; i < 5; i++)
		proj[i] = i == SPHG;
	}
	memset ((void *)&ev, 0, sizeof(ev));
	setproj();
	setelatlng (0, 0);
	vr_bint ({"Earth", "ZoomScale", "value"}, 0, zoom);
	latsv = longsv = 0;

	defts = {TRLR_2, TRI_5MIN, TRF_TIME, TRR_INTER, TRO_RIGHT, TRS_MEDIUM, 20, 0, 0};
	trw_getres (etrres, defts);

	colors();
	memset ((void *)&refsite_, 0, sizeof(refsite_));
	nsites = [] () { return (0); };
	site = [] (int) { return ((const Site *)NULL); };
}

/* the colours and fonts, again when the user changed some (66; *_newres) */
void
EarthScene::colors ()
{
	static const char *const ecolnames[EV_NCOLORS] = {"EarthBorderColor", "EarthGridColor", "EarthSiteColor",
	    "EarthEclipseColor", "EarthSunColor", "EarthHereColor", "EarthGreatCircleColor"};

	/* e_init_gcs */
	bg = vr_color ("EarthBackground");
	for (int i = 0; i < EV_NCOLORS; i++)
	    ecolors[i] = vr_color (ecolnames[i]);
	strgc.font = vr_font ("cursorTrackingFont");
	strgc.bg = bg;
}

void
EarthScene::setproj ()
{
	for (int i = 0; i < 5; i++)
	    if (proj[i])
		ev.proj = (EVProj)i;
}

/* e_buildfavs' toRGB (1-binsplit (i), ...): a unique number between 0 and 1 for every i, moving
 * along ever finer binary steps */
static double
binsplit (int i)
{
	double oneb = i + 1;		/* 1-based */
	/* divide into base power of two parts */
	double ndiv = pow (2.0, floor(log(oneb)/log(2.0)));

	/* add remainder, divide last evenly on both ends */
	return ((0.5 + oneb - ndiv)/ndiv);
}

/* set up one row for each favorite; preserve existing entries based on same name */
void
EarthScene::buildfavs ()
{
	Obj **favs;

	nfavs = fav_get_loaded (&favs);
	for (int i = 0; i < nfavs; i++) {
	    if (i >= (int)objs.size()) {
		double r, g, b;
		EarthObj o;
		o.trstate = defts;
		dlw_toRGB (1-binsplit (i), 1.0, 1.0, &r, &g, &b);
		o.pix = ((uint32_t)((int)(r*65535) >> 8) << 16) | ((uint32_t)((int)(g*65535) >> 8) << 8) |
								    (uint32_t)((int)(b*65535) >> 8);
		objs.push_back (o);
	    }
	    EarthObj &o = objs[(size_t)i];
	    o.op = favs[i];
	    if (o.name != favs[i]->o_name) {
		o.name = favs[i]->o_name;
		o.show = o.wantlbl = o.wantfoot = o.wantorb = o.showtr = o.track = o.pick = 0;
	    }
	}

	/* turn off any remaining rows */
	for (size_t i = (size_t)nfavs; i < objs.size(); i++)
	    objs[i].op = NULL;

	/* fill in current values */
	update (xehost().now());
}

void
EarthScene::update (Now *np)
{
	/* put np in trail list as current (first) entry.
	 * discard trail info if not being shown.
	 */
	for (int i = 0; i < nfavs; i++)
	    resettrail (objs[(size_t)i], np, !objs[(size_t)i].showtr);
	all();
}

/* make the first entry in the trail list, ie the current position of eop->op,
 * correct as of *np. then, if desired, discard any existing trail history. */
void
EarthScene::resettrail (EarthObj &o, Now *np, int discard)
{
	db_update (o.op);
	if (discard || o.trail.empty()) {
	    o.trail.clear();
	    o.trail.resize (1);
	    memset ((void *)&o.trail[0], 0, sizeof(EarthTrail));
	}

	/* first entry is for the current time, regardless of whether there
	 * are additional entries.
	 */
	EarthTrail &t = o.trail[0];
	t.t_lbl = 0;
	t.t_now = *np;
	t.t_obj = *o.op;
	ev_subobject (&t.t_now, &t.t_obj, &t.t_sublat, &t.t_sublng);
}

/* called from the trails facilty to build up a trail. */
int
EarthScene::mktrail (int i, TrTS ts[], TrState *statep)
{
	EarthObj &o = objs[(size_t)i];
	Now *np = xehost().now();

	if (!o.op)
	    return (0);			/* no longer a favorite */
	bool wastrail = o.trail.size() > 1;

	/* erase all but the first entry (ie, leave current alone) */
	db_update (o.op);
	resettrail (o, np, 1);

	for (int k = 0; k < statep->nticks; k++) {
	    EarthTrail t;

	    /* check date range */
	    memset ((void *)&t, 0, sizeof(t));
	    t.t_now = *np;
	    t.t_now.n_mjd = ts[k].t;
	    if (trw_dateok (&t.t_now, o.op) < 0)
		continue;

	    /* ok, add to trail */
	    t.t_lbl = ts[k].lbl;
	    t.t_obj = *o.op;
	    (void) obj_cir (&t.t_now, &t.t_obj);
	    ev_subobject (&t.t_now, &t.t_obj, &t.t_sublat, &t.t_sublng);
	    o.trail.push_back (t);
	}

	/* save trail setup as next default */
	o.trstate = *statep;
	trw_setres (etrres, *statep);

	/* draw the trail display if desired but beware getting called while not up. */
	if (o.showtr && o.show && pm.width() > 0) {
	    if (wastrail)
		all();		/* erase old and draw new */
	    else {
		/* just draw new */
		int w, h, d, wb, hb;
		getcircle (&w, &h, &d, &wb, &hb);
		drawtrail (o, d, wb, hb);
		copy_pm();
	    }
	}
	return (0);
}

/* set the elat/selat/celat/elng values, taking care to put them into ranges
 * -PI/2 .. elat .. PI/2 and -PI .. elng .. PI. */
void
EarthScene::setelatlng (double lt, double lg)
{
	ev.elat = lt;
	ev.selat = sin(ev.elat);
	ev.celat = cos(ev.elat);
	ev.elng = lg;
	range (&ev.elng, 2*PI);
	if (ev.elng > PI)
	    ev.elng -= 2*PI;

	/* capture new inertial frame if on */
	if (wants[INERTIALF])
	    ev_ll2rd (xehost().now(), ev.elat, ev.elng, &ira, &idec);
}

void
EarthScene::frommain ()
{
	Now *np = xehost().now();

	setelatlng (lat, lng);
	noTrack();
	all();
}

void
EarthScene::fromscales ()
{
	setelatlng (degrad(latsv), degrad(-longsv)); /*want +E but scale is +W */

	/* manually sliding lat or long certainly voids a valid site code */
	refsiteok = 0;
	noTrack();
	all();
}

void
EarthScene::lat0 ()
{
	setelatlng (0.0, degrad(-longsv)); /*want +E but scale is +W */
	refsiteok = 0;
	noTrack();
	all();
}

void
EarthScene::noTrack ()
{
	for (EarthObj &o : objs)
	    o.track = 0;
}

void
EarthScene::tb (int want)
{
	Now *np = xehost().now();
	DrawList dl;
	int w, h, d, wb, hb;

	getcircle (&w, &h, &d, &wb, &hb);

	/* generally we draw just what we need if turning on, everything if off.
	 * this is faster than e_all but can lead to a different overlay order.
	 */
	switch (want) {
	case GRID:
	    if (wants[GRID]) {
		ev_drawgrid (ev, dl, (unsigned)d, (unsigned)wb, (unsigned)hb);
		render (dl);
		copy_pm();
	    } else
		all();
	    break;
	case SITES:
	    if (wants[SITES]) {
		if (nsites() <= 0) {
		    wants[SITES] = 0;
		    host_msg (1, "No Sites file found.");
		} else {
		    drawsites (d, wb, hb);
		    copy_pm();
		}
	    } else
		all();
	    break;
	case SUNLIGHT:
	case NITELITES:
	    if (ev.proj != WXMAP || setupwx (false, true))
		all();
	    break;
	case LIVEDRAG:
	    break;	/* enough to just record it */
	case INERTIALF:
	    if (wants[INERTIALF]) {
		/* capture current ra/dec overhead */
		ev_ll2rd (np, ev.elat, ev.elng, &ira, &idec);
		/* turn off any tracking */
		noTrack();
	    }
	    break;
	case MAINMARKER:
	    if (wants[MAINMARKER]) {
		ev_mainmenuloc (ev, np, dl, (unsigned)d, (unsigned)wb, (unsigned)hb);
		render (dl);
		copy_pm();
	    } else
		all();
	    break;
	}
}

/* e_show_cb, e_wantlbl_cb, e_wantfoot_cb, e_wantorb_cb, e_trail_cb, e_ontrack_cb, e_onpick_cb */
void
EarthScene::changed (int i, int *t)
{
	EarthObj &o = objs[(size_t)i];

	if (t == &o.show) {
	    /* courtesies */
	    if (o.show) {
		if (!o.shownbefore)
		    o.wantfoot = o.wantlbl = o.wantorb = o.shownbefore = 1;
	    } else
		o.track = o.pick = 0;
	    all();
	} else if (t == &o.wantlbl || t == &o.wantfoot || t == &o.wantorb) {
	    /* if coming on, show as a courtesy */
	    if (*t)
		o.show = o.shownbefore = 1;
	    all();
	} else if (t == &o.showtr) {
	    if (!o.showtr) {
		/* erase, if anything to erase */
		if (o.trail.size() > 1)
		    all();
	    } else {
		/* turning on trail.. insure shown too as a friendly gesture */
		if (!o.show)
		    o.show = o.shownbefore = 1;
		all();
	    }
	} else if (t == &o.track) {
	    /* do nothing if turning off */
	    if (!o.track)
		return;
	    /* insure shown as a friendly gesture */
	    o.show = o.shownbefore = 1;
	    /* turn off others to simulate a radio box */
	    for (EarthObj &e : objs)
		if (&e != &o)
		    e.track = 0;
	    /* turn off INERTIAL */
	    wants[INERTIALF] = 0;
	    /* redraw to reorient */
	    all();
	} else if (t == &o.pick) {
	    /* if turning this one on, turn off others to simulate a radio box */
	    if (o.pick)
		for (EarthObj &e : objs)
		    if (&e != &o)
			e.pick = 0;
	}
}

/* e_showtgl_cb, e_wantlbltgl_cb, e_wantfoottgl_cb, e_wantorbtgl_cb */
void
EarthScene::toggleAll (Column c)
{
	for (EarthObj &o : objs) {
	    if (c == SHOW) {
		o.show = !o.show;
		if (o.show) {
		    if (!o.shownbefore)		/* N.B. not the orbit, as there */
			o.wantfoot = o.wantlbl = o.shownbefore = 1;
		} else
		    o.track = o.pick = 0;
	    } else {
		int &t = c == LABEL ? o.wantlbl : c == FOOT ? o.wantfoot : o.wantorb;
		t = !t;
		if (t)
		    o.show = o.shownbefore = 1;
	    }
	}
	all();
}

EarthScene::Stats
EarthScene::stats (int i) const
{
	const EarthObj &o = objs[(size_t)i];
	Now *np = xehost().now();
	Stats s;

	if (!o.op || o.trail.empty())
	    return (s);
	Obj obj = o.trail[0].t_obj, *op = &obj;
	bool english = pref_get (PREF_UNITS) == PREF_ENGLISH;
	auto f = [] (const char *fmt, double v) {
	    DtCell c;
	    dc_double (c, fmt, v);
	    return (c);
	};

	if (trw_dateok (np, op) < 0)
	    return (s);

	/* all objects show sublocation unless invalid date */
	dc_dms_angle (s.slat, o.trail[0].t_sublat);
	dc_dms_angle (s.slng, -o.trail[0].t_sublng);

	if (op->o_type == EARTHSAT) {
	    s.alt = f ("%7.5g", english ? op->s_elev*FTPM/5280.0 : op->s_elev/1000.0);
	    s.range = f ("%7.5g", english ? op->s_range*FTPM/5280.0 : op->s_range/1000.0);
	    s.rrate = f ("%7.5g", english ? op->s_rangev*FTPM : op->s_rangev);
	    s.sun = f ("%.0f", op->s_eclipsed ? 0.0 : 1.0);
	    s.age = f ("%.2f", mjd - op->es_epoch);
	} else if (is_type(op,ELLIPTICALM|HYPERBOLICM|PARABOLICM|PLANETM))
	    s.rrate = f ("%7.5g", ev_edist_rate (np, op)*(english ? FTPM : 1));
	return (s);
}

/* draw everything: the picture (if there is a window for it yet). */
void
EarthScene::all ()
{
	/* point at it if tracking is on */
	for (int i = 0; i < nfavs; i++) {
	    EarthObj &o = objs[(size_t)i];
	    if (o.track) {
		setelatlng (o.trail[0].t_sublat, o.trail[0].t_sublng);
		break;	/* there can only be one On */
	    }
	}

	/* if want inertial frame, use it to set lat/long */
	if (wants[INERTIALF]) {
	    double l, L;
	    ev_rd2ll (xehost().now(), ira, idec, &l, &L);
	    setelatlng (l, L);
	}

	/* update the scale -- remember we want +W longitude, -180..+179 */
	latsv = (int)floor(raddeg(ev.elat)+0.5);
	longsv = (((int)floor(raddeg(-ev.elng)+.5)+180)%360)-180;

	if (pm.width() > 0) {
	    map();
	    copy_pm();
	}
}

void
EarthScene::resized ()
{
	pm.resize (main.width(), main.height(), bg);
	all();
}

void
EarthScene::copy_pm ()
{
	if (pm.width() > 0 && pm.width() == main.width() && pm.height() == main.height())
	    main.copyArea (XPen(), pm, 0, 0, pm.width(), pm.height(), 0, 0);
}

/* find size and borders for drawing earth.
 * if spherical, center a circle of max size that completely fits.
 * if cylindrical, use entire rectangle.
 * if weather map, assume correct (fixed) size, d is horizontal half-width. */
void
EarthScene::getcircle (int *wp, int *hp, int *dp, int *xbp, int *ybp) const
{
	if (ev.proj == WXMAP) {
	    *wp = EV_WXM_W;
	    *hp = EV_WXM_H;
	    *dp = EV_WXM_W - EV_WXM_LX;
	    *xbp = EV_WXM_LX;
	    *ybp = EV_WXM_TY;
	    return;
	}
	*wp = pm.width();
	*hp = pm.height();
	*dp = *wp > *hp ? *hp : *wp;	/* diameter is smaller dimension */
	*dp = (int)(*dp * MINZOOM * pow(MAXZOOM/MINZOOM,(double)zoom/ZOOMSCALE));
	*xbp = (*wp - *dp)/2;		/* x border */
	*ybp = (*hp - *dp)/2;		/* y border */
}

void
EarthScene::hook (const DLOp &op, XCanvas &cv, void *arg)
{
	EarthScene *s = (EarthScene *)arg;
	int pen = (int)op.d[1];

	switch (op.hook) {
	case EVH_LINEW: {
	    XPen &gc = s->gcs[(int)op.d[0] == EV_GC ? EV_GC : EV_OLGC];
	    gc.lineWidth = (int)op.d[1];
	    gc.lineStyle = 0;		/* LineSolid */
	    gc.capStyle = 2;		/* CapRound */
	    gc.joinStyle = 1;		/* JoinRound */
	    break;
	    }
	case EVH_FG:
	    s->gcs[(int)op.d[0] == EV_GC ? EV_GC : EV_OLGC].fg = pen < EV_NCOLORS ? s->ecolors[pen] : s->penpix;
	    break;
	case EVH_ORBNAME:
	    s->name (*s->cur, (int)op.d[0], (int)op.d[1]);
	    break;
	case EVH_TRDRAW: {
	    EarthObj *eop = s->cur;
	    size_t i = (size_t)op.d[0];
	    TrTS ts, lts;

	    ts.t = eop->trail[i].t_now.n_mjd;
	    ts.lbl = eop->trail[i].t_lbl;
	    /* and go back to pick up the first if this is the second tick*/
	    lts.t = eop->trail[1].t_now.n_mjd;
	    lts.lbl = eop->trail[1].t_lbl;
	    trw_draw (cv, s->gcs[EV_OLGC], (int)op.d[1], EV_TICKLN, &ts, i == 2 ? &lts : NULL, eop->trstate,
				(int)op.d[2], (int)op.d[3], (int)op.d[4], (int)op.d[5]);
	    break;
	    }
	}
}

void
EarthScene::render (const DrawList &dl, EarthObj *eop)
{
	DLWTarget t;

	cur = eop;
	t.cv = &pm;
	t.pens = gcs;
	t.lists = NULL;
	t.imgpix = NULL;
	t.imgbg = 0;
	t.hook = hook;
	t.hookarg = this;
	dl_render_w (dl, t);
}

/* loaddei, loadnei */
bool
EarthScene::images ()
{
	auto load = [] (VRGif &g, const char *name) {
	    std::string err;
	    if (!g.pix.empty())
		return (true);
	    if (vr_gif (std::string (getShareDir()) + "/auxil/" + name, g, err))
		return (true);
	    host_msg (1, "%s", err.c_str());
	    return (false);
	};

	return (load (day, "dearth.gif") && load (night, "nearth.gif"));
}

/* render the day and night pictures into the picture */
void
EarthScene::drawei (int ww, int wh, int d, int xb, int yb)
{
	Now *np = xehost().now();
	std::vector<uint32_t> im ((size_t)(ww*wh));
	double lt, lg;

	for (int wy = 0; wy < wh; wy++)
	    for (int wx = 0; wx < ww; wx++) {
		uint32_t p = bg;
		if (ev_uncoord (ev, ev.proj, (unsigned)d, (unsigned)xb, (unsigned)yb, wx, wy, &lt, &lg)) {
		    const VRGif *g = !wants[SUNLIGHT] || ev_issunlit (np, lt, lg) ? &day :
								    wants[NITELITES] ? &night : NULL;
		    if (g) {
			int eix = (int)(g->w*(lg+PI)/(2*PI));
			int eiy = g->w*(int)(g->h*(PI/2-lt)/PI);
			size_t i = (size_t)(eix + eiy);
			if (i < g->pix.size())	/* the south pole itself is one past */
			    p = g->col[g->pix[i]];
		    }
		}
		im[(size_t)(wy*ww + wx)] = p;
	    }
	pm.putImage (XPen(), 0, 0, ww, wh, im.data());
}

/* e_wxisgray: whether the colour p of the weather map is gray: clouds, also seen at night */
bool
EarthScene::wxgray (int p) const
{
	int r = (int)(wx.col[p] >> 16 & 0xff), g = (int)(wx.col[p] >> 8 & 0xff), b = (int)(wx.col[p] & 0xff);
	int mean = (r+g+b)/3;

	return (abs(r-mean)<20 && abs(g-mean)<20 && abs(b-mean)<20);
}

/* e_newwxpm: fill wxpm with the weather map, dark where it is night */
void
EarthScene::newwx ()
{
	Now *np = xehost().now();
	std::vector<uint32_t> im ((size_t)(EV_WXM_W*EV_WXM_H));

	for (int y = 0; y < EV_WXM_H; y++)
	    for (int x = 0; x < EV_WXM_W; x++) {
		size_t i = (size_t)(y*EV_WXM_W + x);
		int gp = wx.pix[i];
		double l, L;
		im[i] = !ev_uncoord (ev, WXMAP, 0, 0, 0, x, y, &l, &L) || !wants[SUNLIGHT] || ev_issunlit (np, l, L) || wxgray (gp)
		    ? wx.col[gp] : 0;
	    }
	wxpm.resize (EV_WXM_W, EV_WXM_H);
	wxpm.putImage (XPen(), 0, 0, EV_WXM_W, EV_WXM_H, im.data());
}

/* e_setupwxpm: see that wxpm is ready */
bool
EarthScene::setupwx (bool reload, bool rebuild)
{
	bool newpm = reload || wxpm.width() <= 0;
	double now = xehost().now()->n_mjd;

	/* insure we have the weather gif (e_getwxgif) */
	if (wx.pix.empty() || reload) {
	    std::vector<unsigned char> raw;
	    std::string err;
	    VRGif g;
	    if (wx_getgif (raw) < 0)
		return (false);
	    if (!vr_gif (raw, g, err)) {
		host_msg (1, "Gif: %s", err.c_str());
		return (false);
	    }
	    if (g.w != EV_WXM_W || g.h != EV_WXM_H) {
		host_msg (1, "Expecting %dx%d but found %dx%d", EV_WXM_W, EV_WXM_H, g.w, g.h);
		return (false);
	    }
	    wx = g;
	}

	/* build the pixmap, as necessary */
	if (rebuild || newpm || (wants[SUNLIGHT] && now != wxmjd)) {
	    newwx();
	    wxmjd = now;
	}
	return (true);
}

/* draw everything centered at elat/elng onto pm. */
void
EarthScene::map ()
{
	Now *np = xehost().now();
	int w, h, d, wb, hb;

	if (pm.width() <= 0)
	    return;
	getcircle (&w, &h, &d, &wb, &hb);
	unsigned ud = (unsigned)d, uwb = (unsigned)wb, uhb = (unsigned)hb;

	/* setup the background and night on screen */
	if (ev.proj == CYLI || ev.proj == SPHI) {
	    if (!images())
		return;	/* bzzt */
	    drawei (w, h, d, wb, hb);
	    gcs[EV_GC].fg = bg;
	    dlw_pspixmap (pm, w, h, bg, false);
	} else if (ev.proj == WXMAP) {
	    if (!setupwx (false, false))
		return;
	    pm.copyArea (XPen(), wxpm, 0, 0, w, h, 0, 0);
	    dlw_pspixmap (pm, w, h, -1, false);
	} else {
	    gcs[EV_GC].fg = bg;
	    pm.fillRectangle (gcs[EV_GC], 0, 0, w, h);
	    if (ev.proj == SPHG)
		pm.fillArc (gcs[EV_GC], wb, hb, d, d, 0, 360*64);
	}

	/* draw sunlit portion of earth */
	if (wants[SUNLIGHT]) {
	    DrawList dl;
	    ev_sunlit (ev, np, dl, ud, uwb, uhb);
	    render (dl);
	}

	/* draw coord grid */
	if (wants[GRID]) {
	    DrawList dl;
	    ev_drawgrid (ev, dl, ud, uwb, uhb);
	    render (dl);
	}

	/* draw each continent border -- just on night side sometimes */
	if (ev.proj == CYLG || ev.proj == SPHG || wants[SUNLIGHT]) {
	    DrawList dl;
	    ev_drawcontinents (ev, np, dl, ud, uwb, uhb);
	    render (dl);
	}

	/* draw each site */
	if (wants[SITES])
	    drawsites (d, wb, hb);

	/* draw each shown object subject to date range and its trails if any */
	for (int i = 0; i < nfavs; i++) {
	    EarthObj &o = objs[(size_t)i];
	    if (trw_dateok (np, o.op) < 0 || !o.show)
		continue;
	    int dreworb = 0;
	    penpix = o.pix;
	    if (is_type(o.op, EARTHSATM) && o.wantorb) {
		DrawList dl;
		EVOrbitOut out = {o.ovis, o.ox, o.oy};
		ev_draworbit (ev, np, o.op, dl, EV_NCOLORS, o.wantlbl, d, wb, hb, out); /* and its name if want */
		o.ovis = out.ovis;
		o.ox = out.ox;
		o.oy = out.oy;
		render (dl, &o);
		dreworb = 1;
	    } else
		o.ovis = 0;

	    EarthTrail &tp = o.trail[0];
	    EVTrailPt t0 = {tp.t_sublat, tp.t_sublng, 0, tp.lvis, tp.lx, tp.ly};
	    DrawList dl;
	    int isvis = ev_drawobject (ev, np, dl, EV_NCOLORS, o.wantfoot, d, wb, hb, t0,
				    tp.t_obj.o_type == EARTHSAT ? tp.t_obj.s_elev : 1e9);
	    tp.lvis = t0.lvis;
	    tp.lx = t0.lx;
	    tp.ly = t0.ly;
	    render (dl, &o);
	    if (isvis && !dreworb && o.wantlbl) {	/* e_drawname */
		short x, y;
		ev_coord (ev, ud, uwb, uhb, tp.t_sublat, tp.t_sublng, &x, &y);
		name (o, x, y);
	    }
	    if (o.showtr)
		drawtrail (o, d, wb, hb);
	}

	/* mark the mainmenu location */
	if (wants[MAINMARKER]) {
	    DrawList dl;
	    ev_mainmenuloc (ev, np, dl, ud, uwb, uhb);
	    render (dl);
	}

	/* mark any solar eclipse location */
	DrawList dl;
	ev_soleclipse (ev, np, dl, ud, uwb, uhb);
	render (dl);

	/* draw any annotation (e_ano) */
	annot_draw ("EarthMap", pm, [&] (double *lt, double *lg, int *xp, int *yp, int w2x, int) {
	    short sx, sy;
	    if (!w2x)
		return (ev_uncoord (ev, ev.proj, ud, uwb, uhb, *xp, *yp, lt, lg));
	    int v = ev_coord (ev, ud, uwb, uhb, *lt, *lg, &sx, &sy);
	    *xp = sx;
	    *yp = sy;
	    return (v);
	});
}

/* e_print: an area 6.5w x 6.5h centered 1in down from top */
void
EarthScene::print (PSOut &out)
{
	Now *np = xehost().now();
	int w, h, d, wb, hb;
	int pw = (int)(6.5*72), px = 1*72;
	PSEarth e;

	getcircle (&w, &h, &d, &wb, &hb);
	if (w < h) {
	    pw = (int)(72*6.5*w/h+.5);	/* width on paper when 6.5 hi */
	    px = (int)((8.5*72-pw)/2);
	}
	dlw_print (out, pm, 0, 0, w, h, pw, px, [&] { map(); });

	e.view = ev.proj == CYLG ? "Cylindrical graphic" : ev.proj == CYLI ? "Cylindrical image" :
	    ev.proj == SPHG ? "Spherical graphic" : ev.proj == SPHI ? "Spherical image" : "Weather Map";
	e.lt = ev.elat;
	e.lg = ev.elng;
	ev_subobject (np, db_basic(SUN), &e.sslat, &e.sslong);
	e.marker = wants[MAINMARKER];
	for (int i = 0; i < nfavs; i++)
	    if (objs[(size_t)i].show)
		e.objs.push_back ({&objs[(size_t)i].trail[0].t_obj, objs[(size_t)i].trail[0].t_sublat,
									objs[(size_t)i].trail[0].t_sublng});
	pscap_earth (out, np, mainmodel().siteName(), e);
}

void
EarthScene::drawsites (int d, int wb, int hb)
{
	DrawList dl;
	std::vector<double> ll;
	int n = nsites();

	for (int i = 0; i < n; i++) {
	    const Site *sp = site (i);
	    ll.push_back (sp->si_lat);
	    ll.push_back (sp->si_lng);
	}
	ev_drawsites (ev, dl, ll.data(), (int)ll.size()/2, (unsigned)d, (unsigned)wb, (unsigned)hb);
	render (dl);
}

/* draw all but the first object in the trails list, connected lines, with tickmarks and possible
 * time stamps. */
void
EarthScene::drawtrail (EarthObj &o, int d, int wb, int hb)
{
	DrawList dl;
	std::vector<EVTrailPt> tr;

	for (EarthTrail &t : o.trail) {
	    EVTrailPt p;
	    p.sublat = t.t_sublat;
	    p.sublng = t.t_sublng;
	    p.eclipsed = is_type(&t.t_obj,EARTHSATM) && t.t_obj.s_eclipsed;
	    p.lvis = t.lvis;
	    p.lx = t.lx;
	    p.ly = t.ly;
	    tr.push_back (p);
	}
	penpix = o.pix;
	ev_drawtrail (ev, dl, EV_NCOLORS, tr.data(), (int)tr.size(), d, wb, hb);
	for (size_t i = 1; i < tr.size(); i++) {
	    o.trail[i].lvis = tr[i].lvis;
	    o.trail[i].lx = tr[i].lx;
	    o.trail[i].ly = tr[i].ly;
	}
	render (dl, &o);
}

/* e_drawname, e_draworbname */
void
EarthScene::name (EarthObj &o, int x, int y)
{
	const char *n = o.trail[0].t_obj.o_name;
	int nl = (int)strlen (n);
	XTextExtent e = XCanvas::textExtents (strgc.font, n, nl);

	strgc.fg = o.pix;
	xps::drawString (pm, strgc, x-e.width/2, y-10-e.descent, n, nl);
}

bool
EarthScene::over (int x, int y, double *lt, double *lg) const
{
	int w, h, d, xb, yb;

	getcircle (&w, &h, &d, &xb, &yb);
	return (d > 0 && ev_uncoord (ev, ev.proj, (unsigned)d, (unsigned)xb, (unsigned)yb, x, y, lt, lg));
}

/* where the pointer is: the numbers both e_track_latlng and e_popup show */
static void
place (double lt, double lg, double *lmt, double *lst, double *dist, double *bear)
{
	Now *np = xehost().now();
	double gst;

	*lmt = mjd_hr(mjd) + radhr(lg);
	range (lmt, 24.0);
	utc_gst (mjd_day(mjd), mjd_hr(mjd), &gst);
	*lst = gst + radhr(lg);
	range (lst, 24.0);
	ev_greatCircle (np, lt, lg, dist, bear);
}

void
EarthScene::track (double lt, double lg)
{
	int w, h, d, xb, yb;
	double lmt, lst, dist, bear;
	char b[64];
	int asc = 0, des = 0;

	getcircle (&w, &h, &d, &xb, &yb);
	int topy = 0, boty = d + 2*yb, wide = d + 2*xb;
	place (lt, lg, &lmt, &lst, &dist, &bear);

	fs_dms_angle (b, bear);
	std::string bears = std::string ("Bearing: ") + b;
	if (pref_get (PREF_UNITS) == PREF_ENGLISH)
	    snprintf (b, sizeof(b), "Distance: %7.1f mi", MI(dist));
	else
	    snprintf (b, sizeof(b), "Distance: %7.1f km", dist*1e-3);
	std::string dists = b;
	fs_dms_angle (b, lt);
	std::string lats = std::string (" Lat: ") + b;
	fs_dms_angle (b, -lg);	/* want +W */
	std::string lngs = std::string ("Long: ") + b;
	fs_time (b, lmt);
	std::string lmts = std::string ("LMT: ") + b;
	fs_time (b, lst);
	std::string lsts = std::string ("LST: ") + b;

	auto wider = [this, &asc, &des] (const std::string &s, int &last) {
	    XTextExtent e = XCanvas::textExtents (strgc.font, s.c_str(), (int)s.size());
	    asc = e.ascent;
	    des = e.descent;
	    if (e.width > last)
		last = e.width;
	};
	auto erase = [this] (int x, int y, int cw, int ch) {
	    strgc.fg = bg;
	    main.fillRectangle (strgc, x, y, cw, ch);
	    strgc.fg = ecolors[EV_SUNC];
	};
	auto text = [this] (int x, int y, const std::string &s) { main.drawString (strgc, x, y, s.c_str(), (int)s.size()); };

	/* draw the strings, first erasing the previous */

	/* lat/long in upper left */
	wider (lats, last_ll_w);
	wider (lngs, last_ll_w);
	erase (0, topy, last_ll_w, 2*(asc+des));
	text (0, topy+asc, lats);
	text (0, topy+2*asc+des, lngs);

	/* dist/bear in upper right */
	wider (dists, last_db_w);
	wider (bears, last_db_w);
	erase (wide-last_db_w, topy, last_db_w, 2*(asc+des));
	text (wide-last_db_w, topy+asc, dists);
	text (wide-last_db_w, topy+2*asc+des, bears);

	/* lmt in lower left */
	wider (lmts, last_lmt_w);
	erase (0, boty-(asc+des), last_lmt_w, asc+des);
	text (0, boty-des, lmts);

	/* lst in lower right */
	wider (lsts, last_lst_w);
	erase (wide-last_lst_w, boty-(asc+des), last_lst_w, asc+des);
	text (wide-last_lst_w, boty-des, lsts);
}

/* draw the great circle through a lat/lng and the Main site. */
void
EarthScene::greatCircle (double lt, double lg)
{
	Now *np = xehost().now();
	double dist, bear, ca, a, B;
	int w, h, d, wb, hb;
	DrawList dl;

	/* draw fresh map */
	map();
	getcircle (&w, &h, &d, &wb, &hb);

	/* find bearing from Main to here */
	ev_greatCircle (np, lt, lg, &dist, &bear);

	/* find point normal to plane define by center, here and Main loc */
	solve_sphere (bear+PI/2, PI/2, sin(lat), cos(lat), &ca, &B);
	a = acos(ca);

	/* draw circle with radius 90 degrees about said point */
	penpix = ecolors[EV_GREATC];
	ev_drawcircle (ev, dl, EV_NCOLORS, (unsigned)d, (unsigned)wb, (unsigned)hb, PI/2-a, lng+B, PI/2);
	render (dl);
	copy_pm();
}

void
EarthScene::drag (int dx, int dy)
{
	int w, h, d, xb, yb;

	getcircle (&w, &h, &d, &xb, &yb);
	if (d <= 0)
	    return;
	double lg = ev.elng - PI*dx/d;
	double lt = ev.elat + PI*dy/d;
	if (lt > PI/2)
	    lt = PI/2;
	else if (lt < -PI/2)
	    lt = -PI/2;
	setelatlng (lt, lg);

	/* site code is certainly voided */
	refsiteok = 0;
	all();
}

/* what the hand has hold of comes under the pointer */
void
EarthScene::grab (HandDrag &g, int dx, int dy)
{
	int w, h, d, xb, yb;
	EVView v = ev;

	getcircle (&w, &h, &d, &xb, &yb);
	if (d <= 0)
	    return;
	double lt = ev.elat, lg = ev.elng;
	vg_turn (g, dx, dy, 2.0/d, -1, 1, [&] (double a, double b, double *ap, double *bp) {
	    v.elat = a;
	    v.selat = sin(a);
	    v.celat = cos(a);
	    v.elng = b;
	    return (ev_uncoord (v, v.proj, (unsigned)d, (unsigned)xb, (unsigned)yb, g.x, g.y, ap, bp));
	}, &lt, &lg);
	setelatlng (lt, lg);
	refsiteok = 0;		/* site code is certainly voided */
	all();
}

/* find the closest thing to x/y and say what we know about it. if nothing is very close, at least
 * the lat/long. */
EarthScene::Popup
EarthScene::popup (int x, int y)
{
	Now *np = xehost().now();
	int mind = 10000000;			/* min pick dist so far */
	const Site *minsip = NULL;		/* closest site so far */
	const EarthTrail *mintp = NULL;		/* closest trail or orbit so far */
	bool english = pref_get (PREF_UNITS) == PREF_ENGLISH;
	int w, h, d, xb, yb;
	char buf[128];
	Popup p;

	auto put = [&p, &buf] (const std::string &label) { p.lines.push_back (label + buf); };

	getcircle (&w, &h, &d, &xb, &yb);

	/* find the closest site in minsip, if sites are enabled */
	if (wants[SITES])
	    for (int i = nsites(); --i >= 0; ) {
		const Site *sip = site (i);
		short sx, sy;

		if (ev_coord (ev, (unsigned)d, (unsigned)xb, (unsigned)yb, sip->si_lat, sip->si_lng, &sx, &sy)) {
		    int md = abs(sx-x) + abs(sy-y);
		    if (md < mind) {
			minsip = sip;
			mind = md;
		    }
		}
	    }

	/* now check object positions, including any trail markers and orbits,
	 *   for anything closer still. if so, put it in mintp.
	 * remember: the object in its current position is also on trail[].
	 */
	for (int i = 0; i < nfavs; i++) {
	    const EarthObj &o = objs[(size_t)i];
	    if (!o.show)
		continue;
	    for (const EarthTrail &t : o.trail)
		if (t.lvis) {
		    int md = abs(t.lx-x) + abs(t.ly-y);
		    if (md < mind) {
			mintp = &t;
			mind = md;
		    }
		}
	    if (o.ovis) {
		int md = abs(o.ox-x) + abs(o.oy-y);
		if (md < mind) {
		    mintp = &o.trail[0];
		    mind = md;
		}
	    }
	}

	if (mind <= MAXPDIST && mintp) {
	    double tzo = pref_get(PREF_ZONE)==PREF_LOCALTZ ? -tz/24.0 : 0;
	    const Obj *op = &mintp->t_obj;

	    /* a trail item was closest. */
	    p.lines.push_back (op->o_name);
	    fs_date (buf, pref_get(PREF_DATE_FORMAT), mjd_day(mintp->t_now.n_mjd+tzo));
	    put ("Date: ");
	    fs_time (buf, mjd_hr(mintp->t_now.n_mjd+tzo));
	    put ("Time: ");
	    if (english)
		snprintf (buf, sizeof(buf), "%.0f mi", op->s_elev*FTPM/5280.);
	    else
		snprintf (buf, sizeof(buf), "%.0f km", op->s_elev/1000.);
	    put ("Alt: ");
	    if (english)
		snprintf (buf, sizeof(buf), "%.0f mi", op->s_range*FTPM/5280.);
	    else
		snprintf (buf, sizeof(buf), "%.0f km", op->s_range/1000.);
	    put ("Range: ");
	    fs_dms_angle (buf, mintp->t_sublat);
	    put ("Sub Lat: ");
	    fs_dms_angle (buf, -mintp->t_sublng); /* want +W */
	    put ("Sub Long: ");
	    if (is_type(op,EARTHSATM))
		p.lines.push_back (op->s_eclipsed ? "Sunlit: No" : "Sunlit: Yes");
	    p.lt = mintp->t_sublat;
	    p.lg = mintp->t_sublng;
	    return (p);
	}

	double lmt, lst, dist, bear;
	if (mind <= MAXPDIST) {
	    /* a site entry was closest. */
	    p.lines.push_back (minsip->si_name);
	    p.lt = minsip->si_lat;
	    p.lg = minsip->si_lng;
	    p.sp = minsip;		/* now we have site info too */
	} else if (!over (x, y, &p.lt, &p.lg))
	    return (p);			/* if not over the earth, forget it. */

	place (p.lt, p.lg, &lmt, &lst, &dist, &bear);
	fs_time (buf, lmt);
	put ("LMT: ");
	fs_time (buf, lst);
	put ("LST: ");
	fs_dms_angle (buf, p.lt);
	put ("Lat: ");
	fs_dms_angle (buf, -p.lg);	/* want +W */
	put ("Long: ");
	if (english)
	    snprintf (buf, sizeof(buf), "%.1f mi", MI(dist));
	else
	    snprintf (buf, sizeof(buf), "%.1f km", dist*1e-3);
	put ("Dist: ");
	fs_dms_angle (buf, bear);
	put ("Bearing: ");

	/* show alt/az of the Popup Ref object (if any) */
	for (int i = 0; i < nfavs; i++) {
	    const EarthObj &o = objs[(size_t)i];
	    if (!o.pick)
		continue;
	    Now now_here = o.trail[0].t_now;
	    Obj obj_here = o.trail[0].t_obj;
	    now_here.n_lat = p.lt;
	    now_here.n_lng = p.lg;
	    (void) obj_cir (&now_here, &obj_here);
	    fs_pangle (buf, obj_here.s_alt);
	    put (std::string (obj_here.o_name) + " Alt: ");
	    fs_pangle (buf, obj_here.s_az);
	    put (std::string (obj_here.o_name) + " Az: ");
	    break;
	}
	return (p);
}

void
EarthScene::point (const Popup &p)
{
	setelatlng (p.lt, p.lg);
	noTrack();
	if ((refsiteok = p.sp != NULL) != 0)
	    refsite_ = *p.sp;
	all();
}
