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
/* moonsview_w.cpp: see moonsview_w.h.  52, requested by Forrest Cowcat. */

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <utility>

#include "annot_w.h"
#include "astro.h"
#include "host.h"
#include "preferences.h"
#include "xedata.h"
#include "drawlist_w.h"
#include "moonsview_w.h"
#include "pscap.h"
#include "mainmodel.h"

#define	MINR	10	/* min distance for picking, pixels */

const MoonsKind moonskinds[4] = {
    {MV_JUPITER, JUPITER, J_NMOONS, "JupiterMap", "Jupiter", "JupViewUp", "xephem Jupiter view", "xephem Jupiter info",
	"xephem Jupiter top view", "JupiterStats", "JupiterTV", "JupiterTop", "jupiterColor",
	"JupiterBackground", "viewsFont", "Jupiter radii", "Jupiter", 0.25},
    {MV_SATURN, SATURN, S_NMOONS, "SaturnMap", "Saturn", "SatViewUp", "xephem Saturn view", "xephem Saturn info",
	"xephem Saturn top view", "SaturnStats", "SaturnTV", "SaturnTop", "saturnColor",
	"SaturnBackground", "viewsFont", "Saturn radii", "Saturn", 0.25},
    {MV_URANUS, URANUS, U_NMOONS, "Uranus", "Uranus", "UranusViewUp", "xephem Uranus view", "xephem Uranus info",
	"xephem Uranus top view", "UranusStats", "UranusTV", "UranusTop", "uranusColor",
	"UranusBackground", "viewsFont", "Uranus radii", "Uranus", 0.25},
    {MV_MARS, MARS, M_NMOONS, "MarsMoons", "MarsMoons", NULL, "xephem Mars moon view", "xephem Mars Moon info",
	"xephem Mars Moons top view", "MarsMoonStats", "MarsMoonsTV", "MarsTop", "marsColor",
	"MarsBackground", "moonsFont", "Martian radii", "Mars", 1./12.},
};

const MoonColumn mooncols[MC_N] = {
    {"E", "EVis", "Whether geometrically visible from Earth", 1},
    {"S", "SVis", "Whether in Sun light", 1},
    {"P", "PShad", "Whether shadow falls on planet", 1},
    {"T", "Transit", "Whether moon is transitting face of planet", 1},
    {"X (+E)", "X", "Apparent displacement east of planetary center", 1},
    {"Y (+S)", "Y", "Apparent displacement south of planetary center", 1},
    {"Z (+front)", "Z", " radii towards Earth from planetary center", 1},	/* after zradii */
    {"RA", "RA", "Right Ascension (to Main's settings)", 0},
    {"Dec", "Dec", "Declination (to Main's settings)", 0},
    {"Mag", "Mag", "Apparent visual magnitude", 0},
};

enum { NO_TILT = 12389 };

/* m_loadfs' message */
static const char *
starsFor (int planet)
{
	switch (planet) {
	case JUPITER: return ("Jupiter View");
	case SATURN:  return ("Saturn View");
	case URANUS:  return ("Uranus View");
	default:      return ("Mars Moon View");
	}
}

MoonsScene::MoonsScene (const MoonsKind &kd) : k(kd), stars(starsFor (kd.planet)), gifct(NO_TILT)
{
	vr_bflag ({k.res, "SkyBkg", "set"}, skybkg);
	vr_bflag ({k.res, "BrightMoons", "set"}, brmoons);
	vr_bflag ({k.res, "Tags", "set"}, tags);
	vr_bflag ({k.res, "FlipTB", "set"}, flip_tb);
	vr_bflag ({k.res, "FlipLR", "set"}, flip_lr);
	vr_bint ({k.res, "Scale", "value"}, 0, scale);
	vr_bint ({k.res, "LimMag", "value"}, 0, limmag);
	if (k.kind == MV_JUPITER)
	    vr_bres ({k.stats, "GRSSysIILong", "value"}, "", grsl);

	colors();
}

/* the colours and fonts, again when the user changed some (66; *_newres) */
void
MoonsScene::colors ()
{
	/* make_gcs */
	uint32_t fg = vr_color (k.fg), bg = vr_color (k.bg);
	pens[MV_FG].fg = fg;
	pens[MV_FG].font = dlfont = vr_font (k.font);
	pens[MV_BG].fg = bg;
	pens[MV_XOR].fg = fg ^ bg;
	pens[MV_XOR].function = 6;	/* GXxor */
	pens[MV_XOR].font = vr_font ("moonsFont");
}

/* jm_getgif, sm_getgif: the planet's picture, NULL if there is none */
const unsigned char *
MoonsScene::map (double etilt)
{
	std::string fn = std::string (getShareDir()) + "/auxil/", err;
	int w, h, ct = 0;

	if (k.kind == MV_JUPITER) {
	    if (!gif.pix.empty())
		return (gif.pix.data());
	    fn += "jupitermap.gif";
	    w = JUP_MAPW;
	    h = JUP_MAPH;
	} else if (k.kind == MV_SATURN) {
	    char nm[32];
	    if (noim)
		return (NULL);
	    ct = sat_closesttilt (etilt);
	    if (ct == gifct)
		return (gif.pix.data());
	    snprintf (nm, sizeof(nm), "saturn%02d.gif", abs(ct));
	    fn += nm;
	    w = SAT_MAPW;
	    h = SAT_MAPH;
	} else
	    return (NULL);

	bool ok = vr_gif (fn, gif, err);
	if (ok && (gif.w != w || gif.h != h)) {
	    err = fn + ":\nincorrect file size";
	    ok = false;
	}
	if (!ok) {
	    gif.pix.clear();
	    gifct = NO_TILT;
	    noim = 1;	/* can't load image so draw graphically */
	    host_msg (1, "%s", err.c_str());
	    return (NULL);
	}

	/* Saturn: flip t/b if tilt < 0 */
	if (k.kind == MV_SATURN && etilt < 0)
	    for (int y = 0; y < h/2; y++)
		for (int x = 0; x < w; x++)
		    std::swap (gif.pix[(size_t)y*w + x], gif.pix[(size_t)(h-1-y)*w + x]);
	gifct = ct;
	return (gif.pix.data());
}

void
MoonsScene::hook (const DLOp &op, XCanvas &cv, void *arg)
{
	MoonsScene *s = (MoonsScene *)arg;

	if (op.hook == MV_HOOK_ANNOT) {
	    bool m = &cv == &s->main;
	    annot_draw (m ? s->k.mapwin : s->k.topda, cv, [&] (double *a, double *b, int *x, int *y, int w2x, int) {
		unsigned nx = (unsigned)cv.width(), ny = (unsigned)cv.height();
		return (m ? mv_main_xy (s->k.kind, nx, ny, s->scale, s->flip_tb, s->flip_lr, a, b, x, y, w2x)
			  : mv_top_xy (s->k.kind, nx, ny, s->scale, s->flip_lr, a, b, x, y, w2x));
	    });
	} else if (op.hook == MV_HOOK_PSPIXMAP)
	    dlw_pspixmap (cv, cv.width(), cv.height(), s->pens[MV_BG].fg, true);
	else if (op.hook == MV_HOOK_SKYBKG) {
	    /* 64: update field star list (jm_loadfs ...) */
	    s->stars.load (xehost().now(), op.d[0], op.d[1], degrad(1.0), 20.0, degrad(s->k.planet == URANUS ? .1 : .2));
	    vr_sky_background (cv, s->picks[MV_SO_MAIN], s->k.planet, s->limmag, op.d[0], op.d[1],
					    op.d[2], op.d[3], s->flip_tb, s->flip_lr, s->stars.data(), s->stars.count());
	}
}

void
MoonsScene::update (Now *np, int draw)
{
	static const char f73[] = "%7.3f";
	Obj *eop = db_basic (SUN);
	Obj *pop = db_basic (k.planet);
	MoonData md[X_MAXNMOONS];
	double size = 0, x0 = 0, x1 = 0;	/* CML I, II, or tilt from earth, sun */
	std::string dir = expand_home ((std::string (getShareDir()) + "/auxil").c_str());

	switch (k.kind) {
	case MV_JUPITER:
	    jupiter_data (mjd, &dir[0], eop, pop, &size, &x0, &x1, &pole_ra, &pole_dec, md);
	    break;
	case MV_SATURN:
	    saturn_data (mjd, &dir[0], eop, pop, &size, &x0, &x1, &pole_ra, &pole_dec, md);
	    break;
	case MV_URANUS:
	    uranus_data (mjd, &dir[0], eop, pop, &size, &pole_ra, &pole_dec, md);
	    break;
	case MV_MARS:
	    marsm_data (mjd, &dir[0], eop, pop, &size, &pole_ra, &pole_dec, md);
	    break;
	}

	for (int i = 0; i < k.nmoons; i++) {
	    DtCell *c = cell[i];
	    tag[i] = md[i].tag ? md[i].tag : "";
	    name[i] = md[i].full;
	    if (i > 0) {
		dc_double (c[MC_EV], "%1.0f", md[i].evis);
		dc_double (c[MC_SV], "%1.0f", md[i].svis);
		dc_double (c[MC_PS], "%1.0f", md[i].pshad);
		dc_double (c[MC_TR], "%1.0f", md[i].trans);
		dc_double (c[MC_X], f73, md[i].x);
		dc_double (c[MC_Y], f73, md[i].y);
		dc_double (c[MC_Z], f73, md[i].z);
	    }
	    dc_double (c[MC_MAG], "%4.1f", md[i].mag);
	    dc_ra (c[MC_RA], md[i].ra);
	    dc_prdec (c[MC_DEC], md[i].dec);
	}
	if (k.kind == MV_JUPITER || k.kind == MV_SATURN) {
	    dc_double (extra[0], f73, raddeg(x0));
	    dc_double (extra[1], f73, raddeg(x1));
	}
	stamp = vr_timestamp (np);

	if (!draw || main.width() <= 0 || main.height() <= 0)
	    return;

	/* *_draw_map */
	MoonViewIn in;
	DrawList mdl, tdl;
	DLWTarget t;

	in.nx = (unsigned)main.width();
	in.ny = (unsigned)main.height();
	in.want_top = topview && top.width() > 0 && top.height() > 0;
	in.tnx = in.want_top ? (unsigned)top.width() : 0;
	in.tny = in.want_top ? (unsigned)top.height() : 0;
	in.sv = scale;
	in.fmag = limmag;
	in.flip_tb = flip_tb;
	in.flip_lr = flip_lr;
	in.brmoons = brmoons;
	in.tags = tags;
	in.skybkg = skybkg;
	in.font = vr_dlfont (dlfont);
	in.grsl = k.kind == MV_JUPITER ? atod (grsl.c_str()) : 0;
	in.mappix = map (x0);

	switch (k.kind) {
	case MV_JUPITER:
	    jup_describe (in, pop, size, x1, pole_ra, pole_dec, md, mdl, tdl);
	    break;
	case MV_SATURN:
	    sat_describe (in, pop, x0, size, pole_ra, pole_dec, md, mdl, tdl);
	    break;
	case MV_URANUS:
	    uranus_describe (in, pop, size, md, mdl, tdl);
	    break;
	case MV_MARS:
	    marsm_describe (in, pop, size, md, mdl, tdl);
	    break;
	}

	t.cv = &main;
	t.pens = pens;
	t.lists = picks;
	t.imgpix = gif.col;
	t.imgbg = pens[MV_BG].fg;
	t.hook = hook;
	t.hookarg = this;
	dl_render_w (mdl, t);
	if (in.want_top) {
	    t.cv = &top;
	    dl_render_w (tdl, t);
	}
}

/* *_print: an area 6.5w x 6.5h (other sizes for others) centered 1in down from top */
void
MoonsScene::print (PSOut &out)
{
	Now *np = xehost().now();
	const char *site = mainmodel().siteName();
	const double in = k.kind == MV_JUPITER ? 6.5 : k.kind == MV_URANUS ? 6.0 : 5.5;
	int w = main.width(), h = main.height();
	int pw = (int)(in*72), px = 1*72;

	if (w < h) {
	    pw = (int)(72*in*w/h+.5);	/* width on paper when that hi */
	    px = (int)((8.5*72-pw)/2);
	}
	dlw_print (out, main, 0, 0, w, h, pw, px, [&] { update (np, 1); });
	switch (k.kind) {
	case MV_JUPITER: pscap_jupiter (out, np, site, atod (grsl.c_str())); break;
	case MV_SATURN: pscap_saturn (out, np, site); break;
	case MV_URANUS: pscap_uranus (out, np, site); break;
	case MV_MARS: pscap_marsmoons (out, np, site); break;
	}
}

/* *_da_input_cb, *_fill_popup */
std::vector<std::string>
MoonsScene::pick (int ontop, int x, int y)
{
	std::vector<std::string> l;
	char buf[64], buf2[128];
	int justname = 0;
	PickObj *op = picks[ontop ? MV_SO_TOP : MV_SO_MAIN].closest (x, y, MINR);

	if (!op && !ontop) {
	    op = picks[MV_SO_SHADOW].closest (x, y, MINR);
	    justname = 1;
	}
	if (!op)
	    return (l);
	snprintf (buf2, sizeof(buf2), "%.*s", MAXNM, op->o.o_name);
	l.push_back (buf2);
	if (justname)
	    return (l);
	fs_ra (buf, op->o.s_ra);
	l.push_back (std::string ("RA: ") + buf);
	fs_prdec (buf, op->o.s_dec);
	l.push_back (std::string ("Dec: ") + buf);
	snprintf (buf2, sizeof(buf2), "Mag: %.3g", get_mag(&op->o));
	l.push_back (buf2);
	return (l);
}
