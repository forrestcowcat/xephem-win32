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
/* toolscene_w.cpp: see toolscene_w.h.  The functions keep their names and the order of their drawing
 * calls in GUI/xephem; 63, requested by Forrest Cowcat.
 */
#include <dirent.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include <algorithm>

#include "annot_w.h"
#include "net.h"		/* before astro.h (winsock, openssl), as dss.cpp */
#include "drawlist_w.h"
#include "favs_w.h"
#include "mainmodel.h"
#include "toolscene_w.h"
#include "tools_w.h"
#include "xedata.h"
#include "host.h"
#include "pscap.h"

/* ---- plots ---- */

/* binsplit: a unique number between 0 and 1 for every i, along ever finer binary steps */
static double
binsplit (int i)
{
	/* 1-based */
	double oneb = i + 1;
	/* divide into base power of two parts */
	double ndiv = pow (2.0, floor(log(oneb)/log(2.0)));

	/* add remainder, divide last evenly on both ends */
	return ((0.5 + oneb - ndiv)/ndiv);
}

/* a widget's colour resource: "#rrggbb" */
static uint32_t
hexcolor (const std::vector<std::string> &path, uint32_t def)
{
	std::string s = vr_res (path);

	return (s.size() == 7 && s[0] == '#' ? (uint32_t)strtoul (s.c_str() + 1, NULL, 16) : def);
}

PlotScene::PlotScene ()
{
	flipx = vr_flag ({"PlotDisplay", "FlipX", "set"});
	flipy = vr_flag ({"PlotDisplay", "FlipY", "set"});
	grid = vr_flag ({"PlotDisplay", "Grid", "set"});
	xyr = vr_flag ({"PlotDisplay", "XYrAsDate", "set"});
	xjd = vr_flag ({"PlotDisplay", "XJDAsDate", "set"});

	colors();
}

/* the colours and fonts, again when the user changed some (66; plot_newres) */
void
PlotScene::colors ()
{
	/* mk_gcs: a pen per function, around the colour wheel */
	bg.fg = hexcolor ({"PlotMap", "background"}, 0);
	pens.resize (PL_LINE + MAXPLTLINES);
	std::string font = vr_font ("viewsFont");
	for (int i = 0; i < PL_LINE + MAXPLTLINES; i++) {
	    XPen &p = pens[(size_t)i];
	    p.font = font;
	    if (i < PL_LINE)
		p.fg = hexcolor ({"PlotMap", "foreground"}, 0xffffff);
	    else {
		double r, g, b;
		int n = i - PL_LINE;
		dlw_toRGB (binsplit (n), n < MAXPLTLINES/2 ? 1.0 : 0.5, 1.0, &r, &g, &b);
		p.fg = ((uint32_t)(65535*r) >> 8) << 16 | ((uint32_t)(65535*g) >> 8) << 8 | (uint32_t)(65535*b) >> 8;
	    }
	}
}

PlotScene::~PlotScene ()
{
	close();
}

/* by leaving the file open, we gain some protection against it being removed or renamed */
bool
PlotScene::open (const std::string &fn)
{
	close();
	fp = fopend (const_cast<char *>(fn.c_str()), "auxil", "r");
	file = fn;
	return (fp != NULL);
}

void
PlotScene::close ()
{
	if (fp)
	    fclose (fp);
	fp = NULL;
}

static void
plt_extents (const char *s, int l, int *width, int *ascent, int *descent, void *font)
{
	XTextExtent e = XCanvas::textExtents (*(const std::string *)font, s, l);

	*width = e.width;
	*ascent = e.ascent;		/* the font's, as XTextExtents gives them */
	*descent = e.descent;
}

bool
PlotScene::draw (std::string &err)
{
	PlotIn in;
	DrawList dl;
	DLWTarget t;
	char msg[256];

	if (!fp || main.width() <= 0 || main.height() <= 0)
	    return (true);
	in.fp = fp;
	in.flipx = flipx;
	in.flipy = flipy;
	in.grid = grid;
	in.xjd_asdate = xjd;
	in.xyr_asdate = xyr;
	in.nx = main.width();
	in.ny = main.height();
	in.extents = plt_extents;
	in.arg = &pens[PL_FG].font;
	main.fillRectangle (bg, 0, 0, main.width(), main.height());
	rewind (fp);
	if (plot_describe (in, out, dl, msg) < 0) {
	    err = msg;
	    return (false);
	}
	t.cv = &main;
	t.pens = pens.data();
	t.lists = NULL;
	t.imgpix = NULL;
	t.imgbg = 0;
	t.hook = NULL;
	t.hookarg = NULL;
	dl_render_w (dl, t);
	annot_draw ("PlotMap", main, annot_pixels);
	return (true);
}

/* plt_print: an area 6.5w x 8h centered 1in down from top */
void
PlotScene::print (PSOut &o)
{
	int iw = main.width(), ih = main.height();
	int pw = (int)(6.5*72), px = 1*72;
	std::string err;

	if (16*iw < 13*ih) {
	    pw = 72*8*iw/ih;		/* width on paper when 8 hi */
	    px = (int)((8.5*72-pw)/2);
	}
	dlw_print (o, main, 0, 0, iw, ih, pw, px, [&] { (void) draw (err); });
}

bool
PlotScene::coords (int window_x, int window_y)
{
	char buf[64];

	if (!fp || window_x < out.win_minx || window_x > out.win_maxx || window_y < out.win_miny || window_y > out.win_maxy)
	    return (false);

	int wid = out.win_maxx - out.win_minx, hei = out.win_maxy - out.win_miny;
	if (wid <= 0 || hei <= 0)
	    return (false);
	int graphx = window_x - out.win_minx, graphy = window_y - out.win_miny;
	if (flipx)
	    graphx = wid - graphx;
	if (flipy)
	    graphy = hei - graphy;
	double datax = out.data_minx + graphx*(out.data_maxx - out.data_minx)/wid;
	double datay = out.data_maxy - graphy*(out.data_maxy - out.data_miny)/hei; /* window 0 is on top */

	/* erase */
	main.fillRectangle (bg, 30, out.top_border/2, 200, out.top_border/2);
	/* draw */
	int n = snprintf (buf, sizeof(buf), "%.6g", datax);
	main.drawString (pens[PL_FG], 30, out.top_border-2, buf, n);
	n = snprintf (buf, sizeof(buf), "%.6g", datay);
	main.drawString (pens[PL_FG], 120, out.top_border-2, buf, n);
	return (true);
}

/* ---- Night at a glance ---- */

#define	UPLT	3		/* Up-time line thickness, pixels */
#define	TMLT	2		/* major tick mark line thickness, pixels */

static const struct { const char *prompt; DMCol id; const char *tip; } puinfo[] = {
    {"Rise time:", RSTIME_ID, "Time at which this object rises during this 24-hour period, in Preference time zone"},
    {"Rise az:", RSAZ_ID, "Azimuth at which this object rises, degrees E of N"},
    {"Transit time:", TRTIME_ID, "Time at which this object transits during this 24-hour period, in Preference time zone"},
    {"Transit alt:", TRALT_ID, "Altitude at which this object transits during this 24-hour period, DD:MM"},
    {"Transit az:", TRAZ_ID, "Azimuth at which this object achieves maximum elevation during this 24-hour period, DDD:MM"},
    {"Set time:", SETTIME_ID, "Time at which this object sets during this 24-hour period, in Preference time zone"},
    {"Set Az:", SETAZ_ID, "Azimuth at which this object set, degrees E of N"},
};

NightScene::NightScene ()
{
	vr_bflag ({"NaaGlance", "OneColor", "set"}, onecolor);
	colors();
}

/* the colours and fonts, again when the user changed some (66; *_newres) */
void
NightScene::colors ()
{
	vfont = vr_font ("viewsFont");
	vr_bres ({"XmLabel", "fontList"}, "fixed", lfont);
	gray = vr_gray_ramp();
	solid = vr_color ("NaaGOneColor");
}

/* find x positions of line for given rise/set circumstances.
 * we position across ng_w based on local time with 0 in the center.
 * N.B. this is just the geometry, we ignore rp->rs_flags
 */
void
NightScene::rs_x (Now *np, RiseSet *rp, int *xr, int *xs) const
{
	double t;

	t = fmod (mjd_hr(rp->rs_risetm)-tz+36.0, 24.0)/24.0;
	*xr = (int)floor(ng_w*t+0.5);

	t = fmod (mjd_hr(rp->rs_settm)-tz+36.0, 24.0)/24.0;
	*xs = (int)floor(ng_w*t+0.5);
}

/* find x positions of line for given rise/set circumstances.
 * we position across ng_w based on local time where midnight is at midx.
 * N.B. do not use this for EARTHSAT, use rs_es().
 */
int
NightScene::rs_xrs (Now *np, Obj *op, int *xr, int *xs) const
{
	RiseSet rs;
	int nowright;
	int badrise, badset;

	/* find x's */
	if (op->o_type == UNDEFOBJ)
	    return (-1);
	w_riset (np, op, &rs);
	if (rs.rs_flags & (RS_RISERR|RS_SETERR|RS_NEVERUP))
	    return (-1);
	rs_x (np, &rs, xr, xs);

	/* if event occurs on opposite side of midnight as now or does not
	 * occur at all today, redo for opposite day
	 */
	nowright = (nowx > midx);
	badrise = (rs.rs_flags & RS_NORISE) || (*xr > midx) != nowright;
	badset  = (rs.rs_flags & RS_NOSET)  || (*xs > midx) != nowright;
	if (badrise || badset) {
	    Now daynow = *np;
	    RiseSet dayrs;
	    int dayxr, dayxs;

	    daynow.n_mjd += nowright ? -1 : 1;
	    w_riset (&daynow, op, &dayrs);
	    rs_x (&daynow, &dayrs, &dayxr, &dayxs);
	    if (badrise) {
		*xr = dayxr;
		rs.rs_flags &= ~RS_NORISE;	/* definitely known now */
	    }
	    if (badset) {
		*xs = dayxs;
		rs.rs_flags &= ~RS_NOSET;	/* definitely known now */
	    }
	}

	/* catch a few odd cases */
	if (rs.rs_flags & (RS_CIRCUMPOLAR|RS_NORISE))
	    *xr = 0;	/* already up */
	if (rs.rs_flags & (RS_CIRCUMPOLAR|RS_NOSET))
	    *xs = ng_w;	/* still up */

	return (0);
}

/* plot all visible periods for EARTHSAT op.
 * set xrp to left-most rise, xsp to right-most set.
 */
int
NightScene::rs_es (const XPen &p, Now *np, Obj *op, int y, int *xrp, int *xsp)
{
	RiseSet rs;
	Now daynow = *np;
	double emjd;
	int xr, xs;
	int n = 0;

	/* start at beginning of window and go for 1 day */
	daynow.n_mjd = mjd_day(mjd - tz/24.0) + tz/24.0 + 0.5;
	if (nowx > midx)
	    daynow.n_mjd -= 1;

	*xrp = 2*midx;
	*xsp = 0;
	for (emjd = daynow.n_mjd + 1; daynow.n_mjd < emjd; daynow.n_mjd = rs.rs_settm+60./SPD) {
	    w_riset (&daynow, op, &rs);
	    if (rs.rs_flags&(RS_ERROR|RS_RISERR|RS_SETERR|RS_NEVERUP|RS_NORISE))
		break;
	    rs_x (&daynow, &rs, &xr, &xs);
	    if (rs.rs_risetm > emjd)
		break;				/* off right end */
	    if (rs.rs_flags & RS_NOSET) {
		xs = 2*midx;			/* up through end */
		rs.rs_settm = emjd;
	    }
	    if (rs.rs_settm < rs.rs_risetm)
		continue;			/* wrong dir to use */
	    if (rs.rs_settm > emjd)
		xs = 2*midx;			/* sets after end */
	    if (xs < xr+2)
		xs = xr+2;			/* min seeable */
	    xps::drawLine (main, p, xr, y, xs, y);
	    n++;

	    if (xr < *xrp)
		*xrp = xr;
	    if (xs < *xsp)
		*xsp = xs;
	}

	return (n ? 0 : -1);
}

/* draw the entire scene */
void
NightScene::draw (Now *np)
{
	static const char utclabel[] = "UTC";
	char buf[32], buf2[32];
	int risex, setx;
	int dawnx, duskx;
	double dawn, dusk;
	int status;
	RiseSet rs;
	int mincol, maxcol, ncols;
	int x, y, n, x1, x2;
	XPen g;		/* ng_gc */
	const uint32_t black = 0, white = 0xffffff;

	ng_w = main.width();
	ng_h = main.height();
	if (ng_w <= 0 || ng_h <= 0)
	    return;

	/* get size of a typical string in the label font */
	XTextExtent e = XCanvas::textExtents (lfont, "5", 1);
	int fw = e.width, fh = 2*(e.cascent + e.cdescent);	/* room for gap */

	/* find left margin for TZ labels */
	x = (int)(strlen(tznm) + 1);	/* allow hour label moving left to be centered*/
	y = (int)(strlen(utclabel) + 1);	/* " */
	int lmarg = fw * (x > y ? x : y);

	/* find graph height sans room for scale and labeling at bottom */
	skyh = std::max (ng_h - 4*fh, 1);

	/* black-to-white is too harsh, use grays */
	int ncolors = (int)gray.size();
	mincol = ncolors/5;			/* dark */
	maxcol = 4*ncolors/5;			/* bright */
	ncols = maxcol-mincol;			/* rails, not posts */

	/* find x of local midnight and now */
	memset (&rs, 0, sizeof(rs));
	rs.rs_risetm = tz/24.+.5;	/* local midnight as an mjd */
	rs.rs_settm = mjd;		/* now */
	rs_x (np, &rs, &midx, &nowx);

	/* find x of twilight and sunrise/set */
	Obj *op = db_basic (SUN);
	twilight_cir (np, dip, &dawn, &dusk, &status);

	/* local midnight close enough if diurnal cycle lands beyond today */
	rs.rs_risetm = (status&RS_NORISE) ? tz/24+.5 : dawn;
	rs.rs_settm =  (status&RS_NOSET)  ? tz/24+.5 : dusk;
	rs.rs_flags = status & ~(RS_NORISE|RS_NOSET);
	if (rs.rs_flags) {
	    w_riset (np, op, &rs);
	    if (rs.rs_flags & RS_CIRCUMPOLAR) {
		risex = dawnx = 0;
		setx = duskx = ng_w-1;
	    } else if (rs.rs_flags) {
		setx = duskx = 0;
		risex = dawnx = ng_w-1;
	    } else {
		rs_x (np, &rs, &risex, &setx);
		mincol += (maxcol-mincol)/4;	/* no night.. not so dark */
		ncols = maxcol-mincol;
		dawnx = duskx = (risex+setx)/2;
		if (setx > risex) {
		    dawnx += ng_w/2;
		    duskx += ng_w/2;
		}
	    }
	} else {
	    rs_x (np, &rs, &dawnx, &duskx);
	    w_riset (np, op, &rs);
	    if (rs.rs_flags) {
		maxcol -= (maxcol-mincol)/4;	/* no day.. not so bright */
		ncols = maxcol-mincol;
		risex = setx = (duskx+dawnx)/2;
		if (dawnx > duskx) {
		    risex += ng_w/2;
		    setx += ng_w/2;
		}
	    } else
		rs_x (np, &rs, &risex, &setx);
	}

	/* modulo window size */
	dawnx %= ng_w;
	risex %= ng_w;
	setx %= ng_w;
	duskx %= ng_w;

	/* beware sun dip set higher than sun rise/set value */
	if (dawnx > risex)
	    dawnx = risex;
	if (duskx < setx)
	    duskx = setx;

	/* fill block at bottom for annotations */
	g.fg = black;
	main.fillRectangle (g, 0, skyh, ng_w, ng_h-skyh);

	/* draw night and day "sky" */
	auto ramp = [this] (int i) { return (gray[(size_t)std::min (std::max (i, 0), (int)gray.size() - 1)]); };
	g.capStyle = 1;		/* CapButt */
	g.joinStyle = 0;	/* JoinMiter */
	g.fg = ramp (maxcol);
	if (setx > risex)
	    main.fillRectangle (g, risex, 0, setx-risex, skyh);
	else {
	    main.fillRectangle (g, risex, 0, ng_w-risex, skyh);
	    main.fillRectangle (g, 0, 0, setx, skyh);
	}
	g.fg = ramp (mincol);
	if (duskx > dawnx) {
	    main.fillRectangle (g, duskx, 0, ng_w-duskx, skyh);
	    main.fillRectangle (g, 0, 0, dawnx, skyh);
	} else
	    main.fillRectangle (g, duskx, 0, dawnx-duskx, skyh);

	/* thin bands to show twilights -- beware of wrap */
	if (risex < dawnx)
	    risex += ng_w;
	for (x = dawnx; x < risex; x++) {
	    g.fg = ramp (mincol+ncols*(x-dawnx)/(risex-dawnx));
	    main.drawLine (g, x%ng_w, 0, x%ng_w, skyh-1);
	}
	if (setx > duskx)
	    duskx += ng_w;
	for (x = setx; x < duskx; x++) {
	    g.fg = ramp (mincol+ncols*(duskx-x)/(duskx-setx));
	    main.drawLine (g, x%ng_w, 0, x%ng_w, skyh-1);
	}

	/* overlay thin vertical line at current time */
	g.fg = white;
	xps::drawLine (main, g, nowx, 0, nowx, skyh+fh);

	/* overlay the names and thick bars */
	Obj **lfavs;
	int nlfavs = fav_get_loaded (&lfavs);
	g.lineWidth = UPLT;
	g.font = vfont;
	for (int i = 0; i < nlfavs; i++) {
	    /* get rise and set x values, or skip if undef or never up */
	    op = lfavs[i];
	    db_update (op);
	    bool esat = op->o_type == EARTHSAT;
	    if (!esat && rs_xrs (np, op, &risex, &setx) < 0)
		continue;

	    /* set the desired color */
	    g.fg = onecolor ? solid : vr_objpen (op).fg;

	    /* draw line .. beware of wrap */
	    y = (i+1)*skyh/nlfavs-3*UPLT/2;
	    if (esat) {
		if (rs_es (g, np, op, y, &risex, &setx) < 0)
		    continue;
	    } else if (risex < setx) {
		xps::drawLine (main, g, risex, y, setx, y);
	    } else {
		xps::drawLine (main, g, 0, y, setx, y);
		xps::drawLine (main, g, risex, y, ng_w, y);
	    }

	    /* name a little above the line, avoid far right */
	    y -= 3*UPLT/2;
	    const char *name = op->o_name;
	    xps::drawString (main, g, risex > setx && ng_w-risex < 50 ? 10 : risex, y, name, (int)strlen(name));
	}

	/* hours and tick marks */
	g.fg = white;
	g.font = lfont;
	for (int i = 0; i < 24; i++) {
	    int ieven = !(i%2), hw;

	    rs.rs_risetm = (i+tz)/24.+.5;	/* local as an mjd */
	    rs.rs_settm = i/24.+.5;		/* utc as an mjd */
	    rs_x (np, &rs, &x1, &x2);

	    if (x1 > TMLT && x1 < ng_w-TMLT) {
		g.lineWidth = ieven ? TMLT : 0;
		xps::drawLine (main, g, x1, skyh, x1, skyh + (ieven ? 4 : 3)*fh/6);
	    }

	    n = snprintf (buf, sizeof(buf), "%d", i);
	    hw = (fw*n)/2;
	    if (ieven && x1-hw > lmarg && x1+hw < ng_w)
		xps::drawString (main, g, x1-hw, skyh + 2*fh-2, buf, n);
	    if (ieven && x2-hw > lmarg && x2+hw < ng_w)
		xps::drawString (main, g, x2-hw, skyh + 3*fh-2, buf, n);
	}

	/* line to make it an "axis" */
	g.lineWidth = TMLT;
	xps::drawLine (main, g, 0, skyh, ng_w, skyh);

	/* zones at left */
	xps::drawString (main, g, 2, skyh + 2*fh-2, tznm, (int)strlen (tznm));
	xps::drawString (main, g, 2, skyh + 3*fh-2, utclabel, (int)strlen (utclabel));

	/* local dates -- today and the other */
	y = skyh + 4*fh-2;
	if (nowx < midx) {
	    fs_date (buf, pref_get(PREF_DATE_FORMAT), mjd_day(mjd-tz/24.));
	    fs_date (buf2, pref_get(PREF_DATE_FORMAT), mjd_day(mjd-tz/24.+1));
	} else {
	    fs_date (buf, pref_get(PREF_DATE_FORMAT), mjd_day(mjd-tz/24.-1));
	    fs_date (buf2, pref_get(PREF_DATE_FORMAT), mjd_day(mjd-tz/24.));
	}
	n = (int)strlen (buf);
	xps::drawString (main, g, (midx-fw*n)/2, y, buf, n);
	n = (int)strlen (buf2);
	xps::drawString (main, g, (ng_w+midx-fw*n)/2, y, buf2, n);

	/* user annotation (ng_ano): fractions of the graph */
	annot_draw ("Map", main, [&] (double *fx, double *fy, int *xp, int *yp, int w2x, int) {
	    if (w2x) {
		*xp = (int)floor(*fx*ng_w);
		*yp = (int)floor(*fy*skyh);
	    } else {
		*fx = (double)*xp/ng_w;
		*fy = (double)*yp/skyh;
	    }
	    return (1);
	});
}

/* ng_print: fit view in square across the top */
void
NightScene::print (PSOut &out)
{
	Now *np = xehost().now();
	int w = main.width(), h = main.height();
	int pw = (int)(6.5*72), px = 1*72;

	if (w <= h) {
	    pw = (int)(72*6.5*w/h+.5);	/* width on paper as 6.5 hi */
	    px = (int)((8.5*72-pw)/2);
	}
	dlw_print (out, main, 0, 0, w, h, pw, px, [&] { draw (np); });
	pscap_night (out, np, mainmodel().siteName());
}

NightScene::Pick
NightScene::pick (Now *np0, int x, int y)
{
	Pick p;
	Obj **lfavs;
	int nlfavs = fav_get_loaded (&lfavs);

	/* set to time under cursor */
	p.now = *np0;
	p.now.n_mjd += (double)(x-nowx)/std::max (2*midx, 1);	/* 1 day wide */

	/* show stats too if over an object */
	if (y < skyh && y >= 0 && nlfavs > 0) {
	    Obj *op = lfavs[y*nlfavs/skyh];
	    RiseSet rs;
	    p.name = op->o_name;
	    w_riset (&p.now, op, &rs);
	    for (const auto &i : puinfo) {
		std::string s;
		(void) datatable().format (&p.now, op, &rs, i.id, s);
		p.lines.push_back (std::string (i.prompt) + " " + s);
		p.tips.push_back (i.tip);
	    }
	}
	return (p);
}

/* ---- the Sun ---- */

#define	SUNPOLERA	degrad(286.13000)	/* RA of n pole */
#define	SUNPOLEDEC	degrad(63.87000)	/* dec of n pole */
#define	NSREAD		2048			/* size of socket read */

const std::vector<SunScene::Type> SunScene::types = {
    {"EIT171",	"EIT 171",         "eit_171",	  0,  0, degrad(0.00075)},
    {"EIT195",	"EIT 195",         "eit_195",	  0,  0, degrad(0.00075)},
    {"EIT284",	"EIT 284",         "eit_284",	  0,  0, degrad(0.00075)},
    {"EIT304",	"EIT 304",         "eit_304",	  0,  0, degrad(0.00075)},
    {"HMICon",	"HMI Continuum",   "hmi_igr",	  0,  0, degrad(0.00055)},
    {"HMIMag",	"HMI Magnetogram", "hmi_mag",	  0,  0, degrad(0.00055)},
    {"LASC2",	"LASCO C2",        "c2",	-16, 20, degrad(0.00365)},
    {"LASC3",	"LASCO C3",        "c3",	-16, 20, degrad(0.00775)},
};
const std::vector<SunScene::Size> SunScene::sizes = {
    {"512x512",		"512x512",         "512",	2},
    {"1024x1024",	"1024x1024",       "1024",	1},
};

SunScene::SunScene ()
{
	type = size = -1;
	for (size_t i = 0; i < types.size(); i++)
	    if (vr_flag ({"Sun", types[i].name, "set"}))
		type = (int)i;
	for (size_t i = 0; i < types.size(); i++)
	    vr_bpick ({"Sun", types[i].name, "set"}, type, i);
	for (size_t i = 0; i < sizes.size(); i++)
	    if (vr_flag ({"Sun", sizes[i].name, "set"}))
		size = (int)i;
	for (size_t i = 0; i < sizes.size(); i++)
	    vr_bpick ({"Sun", sizes[i].name, "set"}, size, i);
	vr_bflag ({"Sun", "ByType", "set"}, bytype);
	vr_bflag ({"Sun", "BySize", "set"}, bysize);
}

std::vector<std::string>
SunScene::gather () const
{
	std::vector<std::string> l;

	for (const std::string &d : {std::string (expand_home ((std::string (getShareDir()) + "/auxil").c_str())),
							    std::string (xehost().privateDir())}) {
	    DIR *dp = opendir (d.c_str());
	    if (!dp)
		continue;
	    while (struct dirent *e = readdir (dp))
		if (!strncmp (e->d_name, "SOHO", 4) && (!bytype || type < 0 || strstr (e->d_name, types[(size_t)type].file)) &&
			(!bysize || size < 0 || strstr (e->d_name, sizes[(size_t)size].file)))
		    l.push_back (e->d_name);
	    closedir (dp);
	}
	std::sort (l.begin(), l.end());
	return (l);
}

/* displayPic: the picture in the file at path, called fn */
bool
SunScene::display (const std::string &fn, const std::string &path, std::string &err)
{
	std::vector<uint32_t> px;
	int w, h;

	if (fn.find (".gif") != std::string::npos) {
	    VRGif g;
	    if (!vr_gif (path, g, err)) {
		err = "Display GIF: " + fn + ":\n" + err;
		return (false);
	    }
	    w = g.w;
	    h = g.h;
	    px.resize ((size_t)w*(size_t)h);
	    for (size_t i = 0; i < px.size(); i++)
		px[i] = g.col[g.pix[i]];
	} else if (fn.find (".jpg") != std::string::npos) {
	    VRJpeg j;
	    if (!vr_jpeg (path, j, err)) {
		err = "Display JPEG: " + fn + ":\n" + err;
		return (false);
	    }
	    w = j.w;
	    h = j.h;
	    px.resize ((size_t)w*(size_t)h);
	    for (size_t i = 0; i < px.size(); i++) {
		unsigned char c = j.pix[i];
		px[i] = (uint32_t)j.r[c] << 16 | (uint32_t)j.g[c] << 8 | j.b[c];
	    }
	} else {
	    err = "Unknown file type: " + fn;
	    return (false);
	}
	main.resize (w, h);
	main.putImage (XPen(), 0, 0, w, h, px.data());
	ok = true;
	return (true);
}

/* sun_load_cb, sun_display */
bool
SunScene::load (const std::string &name, std::string &err)
{
	std::string path;

	for (const std::string &d : {std::string (xehost().privateDir()), std::string (getShareDir()) + "/auxil"}) {
	    path = d + "/" + name;
	    if (existsh (&path[0]) == 0)
		break;
	}
	if (!display (name, path, err))
	    return (false);
	raw.clear();		/* can not save a file loaded from disk */
	picfn = name;
	/* set type and size in menus to match based on fn */
	for (size_t i = 0; i < types.size(); i++)
	    if (name.find (types[i].file) != std::string::npos) {
		type = (int)i;
		break;
	    }
	for (size_t i = 0; i < sizes.size(); i++)
	    if (name.find (sizes[i].file) != std::string::npos) {
		size = (int)i;
		break;
	    }
	return (true);
}

namespace {

/* what httpsGET gave, read either way */
struct Reply {
	XE_SSL_FD s;
	Reply () { memset (&s, 0, sizeof(s)); }
	~Reply () { SSL_free (s.ssl); if (s.fd > 0) net_close (s.fd); }
	Reply (const Reply &) = delete;
	Reply &operator= (const Reply &) = delete;
	int read (void *p, int n) { return (ssl_readbytes (&s, (unsigned char *)p, n)); }
};

} // namespace

/* readSOHOImage: the latest picture of this type and size */
bool
SunScene::download (std::string &err)
{
	const char *host = xehost().getRes ("SOHOhost", "");
	char buf[1024], filetime[64] = "latest";
	bool isjpeg = false;
	int jpegl = 0;
	Reply r;

	if (type < 0 || size < 0) {
	    err = type < 0 ? "No SOHO type" : "No SOHO size";
	    return (false);
	}
	const Type &t = types[(size_t)type];
	std::string get = std::string ("GET http://") + host + "/data/realtime/" + t.file + "/" + sizes[(size_t)size].file +
	    "/latest.jpg HTTP/1.0\r\nUser-Agent: xephem/" + PATCHLEVEL + "\r\n\r\n";
	if (httpsGET (host, &get[0], buf, &r.s) < 0) {
	    err = std::string ("https get: ") + buf;
	    return (false);
	}

	/* read header (everything to first blank line), looking for jpeg */
	while (ssl_recvline (&r.s, buf, sizeof(buf)) > 1) {
	    host_msg (0, "Rcv: %s", buf);
	    if (strstr (buf, "Content-Type:") && strstr (buf, "image/jpeg"))
		isjpeg = true;
	    if (strstr (buf, "Content-Length:"))
		jpegl = atoi (buf+15);
	    if (strstr (buf, "Last-Modified:")) {
		/* "Last-Modified: Tue, 22 Dec 2026 20:01:02 GMT" */
		static const char mon[] = "JanFebMarAprMayJunJulAugSepOctNovDec";
		char mn[4];
		int d, y, h, m, s;
		if (sscanf (buf+14, " %*[^,], %d %3s %d %d:%d:%d", &d, mn, &y, &h, &m, &s) == 6)
		    if (const char *p = strstr (mon, mn))
			snprintf (filetime, sizeof(filetime), "%04d%02d%02d_%02d%02d%02d", y, (int)(p-mon)/3 + 1, d, h, m, s);
	    }
	}
	if (!isjpeg) {
	    err = "Error talking to SOHO .. see File->System log\n";
	    return (false);
	}
	if (jpegl <= 0) {
	    err = "No Content-Length in header";
	    return (false);
	}

	/* remainder should be a jpeg file */
	std::string jpeg;
	xehost().progressBegin();
	while ((int)jpeg.size() < jpegl) {
	    char b[NSREAD];
	    xehost().progress ((int)(100.0*(double)jpeg.size()/jpegl));
	    int nr = r.read (b, NSREAD);
	    if (nr <= 0) {
		err = std::string (host) + ": the picture ended early";
		break;
	    }
	    jpeg.append (b, (size_t)nr);
	}
	xehost().progressEnd();
	if (!err.empty())
	    return (false);

	char tmpfn[2048];
	(void) tempfilename (tmpfn, "suntmp", ".jpg");
	FILE *fp = fopen (tmpfn, "wb");
	if (!fp || fwrite (jpeg.data(), jpeg.size(), 1, fp) != 1) {
	    if (fp)
		fclose (fp);
	    err = std::string ("Can not create tmp file: ") + tmpfn;
	    return (false);
	}
	fclose (fp);
	std::string fn = std::string (filetime) + "_" + t.file + ".jpg";
	bool good = display (fn, tmpfn, err);
	(void) remove (tmpfn);
	if (good) {
	    picfn = "SOHO_" + std::to_string (main.width()) + "_" + fn;	/* storePicFN */
	    raw = jpeg;
	}
	return (good);
}

/* sun_save_cb */
bool
SunScene::save (std::string &err)
{
	std::string b;
	b.swap (raw);		/* never allowed again until new download */
	if (b.empty()) {
	    err = "No image to save";
	    return (false);
	}
	std::string fn = std::string (xehost().privateDir()) + "/" + picfn;
	FILE *fp = fopenh (fn.c_str(), "wb");
	bool good = fp && fwrite (b.data(), b.size(), 1, fp) == 1;
	if (!good)
	    err = fn + ":\n" + syserrstr();
	if (fp)
	    fclose (fp);
	return (good);
}

/* sun_motion_eh, location: SOHO image is always rotated with N solar axis vertical */
std::string
SunScene::coords (int wx, int wy) const
{
	char buf[128], rbuf[32], dbuf[32];

	if (!ok || type < 0 || size < 0)
	    return ("");
	const Type &t = types[(size_t)type];
	const Size &z = sizes[(size_t)size];
	int x = wx - main.width()/2 - t.dx/z.scale, y = wy - main.height()/2 - t.dy/z.scale;
	double scale = (float)t.scale*z.scale;
	Obj *sop = db_basic (SUN);
	double sd = sin ((double)sop->s_dec);
	double cd = cos ((double)sop->s_dec);
	double p, ra, dec;

	/* find rotation, p, to bring equatoral N up */
	solve_sphere (sop->s_ra-SUNPOLERA, PI/2-SUNPOLEDEC, sd, cd, NULL, &p);
	/* rotate screen coords so eq N is up */
	double cp = cos(p), sp = sin(p);
	double xp =  x*cp - y*sp;
	double yp =  x*sp + y*cp;
	dec = sop->s_dec - yp*scale;
	ra = sop->s_ra - xp*scale/cos(dec);
	range (&ra, 2*PI);
	fs_sexa (rbuf, radhr(ra), 3, 600);
	fs_sexa (dbuf, raddeg(dec), 3, 60);
	snprintf (buf, sizeof(buf), "RA, Dec: %s %s", rbuf, dbuf);
	return (buf);
}

/* carrington coord for current time */
double
SunScene::carrington (Now *np)
{
	return ((1./27.2753)*((mjd+MJD0)-2398167.0) + 1.0);
}

/* sun_ano: fractions of the picture; over what is shown, not onto the picture */
void
SunScene::annotate (XCanvas &cv) const
{
	annot_draw ("SunMap", cv, [this] (double *fx, double *fy, int *xp, int *yp, int w2x, int) {
	    int nx = main.width(), ny = main.height();
	    if (w2x) {
		*xp = (int)floor(*fx*nx + 0.5);
		*yp = (int)floor(*fy*ny + 0.5);
	    } else {
		*fx = (double)*xp/nx;
		*fy = (double)*yp/ny;
	    }
	    return ((int)(*xp>=0 && *xp<nx && *yp>=0 && *yp<ny));
	});
}

/* sun_print */
void
SunScene::print (PSOut &out)
{
	Now *np = xehost().now();
	int s = main.width();

	/* with the annotation, which is not on main */
	XCanvas pm (main.width(), main.height());
	pm.copyArea (XPen(), main, 0, 0, main.width(), main.height(), 0, 0);
	annotate (pm);
	dlw_print (out, pm, 0, 0, s, s, (int)(6.5*72), 1*72, [&] { dlw_pspixmap (pm, s, pm.height(), -1, false); });
	pscap_sun (out, np, carrington (np));
}
