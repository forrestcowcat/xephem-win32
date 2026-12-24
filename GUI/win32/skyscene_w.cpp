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
/* skyscene_w.cpp: see skyscene_w.h.  56, requested by Forrest Cowcat. */

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>

#include "annot_w.h"
#include "astro.h"
#include "host.h"
#include "xedata.h"
#include "skyscene_w.h"
#include "viewgrab.h"
#include "drawlist_w.h"
#include "eyeps_w.h"
#include "fldstars_w.h"
#include "hznprof_w.h"
#include "rottext_w.h"
#include "pscap.h"
#include "mainmodel.h"

#define	TICKLEN		2	/* length of trail tickmarks, pixels */
#define	MAGBOXN		6	/* number of mag steps to show in box */
#define	MAXPMOK		30	/* min days for fs reload (Barnard's ~ 1"/mo) */
#define	MAXFSFOV	30.0	/* max fov we ever load field stars, degs */
#define	TBORD		4	/* tracking border from edge, pixels */
#define	SCROLL_WHEEL_ZOOM 1.1	/* factor by which scrollwheel affects FOV */
#define	PICKRANGE	10	/* dist allowed from pointer */

enum { P_DIM = SVG_NGCS, P_TM, P_OBJ };	/* pens[]: after SVG_*: dimgc, sv_tmgc, the objects' colours */

static const char svtrres[] = "SkyViewTrailState";

const std::vector<SkyFilterCat> &
skyfilters ()
{
	static const std::vector<SkyFilterCat> f = {
	    {"Solar System:", "Whether to display Planets, asteroids, comets, Earth satellites", {
		{"Planets",	"Planets",	PLANET,		0},
		{"Elliptical",	"Elliptical",	ELLIPTICAL,	0},
		{"Hyperbolic",	"Hyperbolic",	HYPERBOLIC,	0},
		{"Parabolic",	"Parabolic",	PARABOLIC,	0},
		{"Earth Sat",	"EarthSat",	EARTHSAT,	0}}},
	    {"Clusters:", "Whether to display various types of star clusters", {
		{"C Globular",	"GlobularCl",	FIXED,		'C'},
		{"O Open",	"OpenCl",	FIXED,		'O'},
		{"U in Nebula",	"ClInNeb",	FIXED,		'U'}}},
	    {"Other:", "Whether to display a variety of miscellaneous classes of objects", {
		{"Q Quasars",	"Quasars",	FIXED,		'Q'},
		{"L Pulsars",	"Pulsars",	FIXED,		'L'},
		{"J Radio",	"Radio",	FIXED,		'J'},
		{"Y Supernova",	"Supernova",	FIXED,		'Y'},
		{"R S/N Rem",	"SNRemnants",	FIXED,		'R'}}},
	    {"Galaxies:", "Whether to display galaxies and clusters of galaxies", {
		{"G Spiral",	"SpiralGal",	FIXED,		'G'},
		{"H Spherical",	"SphericalGal",	FIXED,		'H'},
		{"A Clusters",	"GalClusters",	FIXED,		'A'}}},
	    {"Nebulae:", "Whether to display various types of nebulae, and planetary nebulae", {
		{"N Bright",	"BrightNeb",	FIXED,		'N'},
		{"F Diffuse",	"DiffuseNeb",	FIXED,		'F'},
		{"K Dark",	"DarkNeb",	FIXED,		'K'},
		{"P Planetary",	"PlanetaryNeb",	FIXED,		'P'}}},
	    {"Stars:", "Whether to display various classes of stars and star-like objects", {
		{"S Single",	"Stars",	FIXED,		'S'},
		{"B Binary",	"Binary",	BINARYSTAR,	0},
		/* B as a subfield of FIXED merged into D as of BINARYSTAR */
		{"D Double",	"Double",	FIXED,		'D'},
		{"M Multiple",	"Multiple",	FIXED,		'M'},
		{"V Variable",	"Variable",	FIXED,		'V'},
		{"T Star-like",	"Stellar",	FIXED,		'T'}}},
	};
	return (f);
}

static Now *
nowp (void)
{
	return (&xehost().now()[0]);
}

SkyScene::SkyScene ()
{
	auto op = [] (const char *n, int &v) { vr_bflag ({"SkyOps", n, "set"}, v); };
	auto grid_ = [] (const char *n, int &v) { vr_bflag ({"SkyOps", "Grid", n, "set"}, v); };

	/* the Options window (sv_create_options) */
	op ("AltAzMode", aa_mode);
	op ("CylProj", cyl_proj);
	grid_ ("Grid", want_grid);
	grid_ ("Auto", want_autogrid);
	grid_ ("AltAz", want_aagrid);
	grid_ ("Labels", want_gridlbl);
	vr_bres ({"SkyOps", "Grid", "VGrid", "value"}, "", vgrid);
	vr_bres ({"SkyOps", "Grid", "HGrid", "value"}, "", hgrid);
	op ("JustDots", justdots);
	op ("FlipLR", flip_lr);
	op ("FlipTB", flip_tb);
	op ("Equator", want_eq);
	op ("Ecliptic", want_ec);
	op ("Galactic", want_ga);
	op ("Eyepieces", want_eyep);
	op ("MagScale", want_magscale);
	op ("Compass", want_compass);
	op ("AutoMag", want_automag);
	op ("FieldStars", want_fs);
	op ("LiveDrag", want_livedrag);
	op ("HznMap", want_hznmap);
	op ("ClipObjects", want_clipping);
	op ("LiveReport", want_report);
	user_automagoff = !want_automag;	/* off at first: as if it had been turned off */
	op ("CnsFigures", want_conf);
	op ("CnsBoundaries", want_conb);
	op ("CnsNames", want_conn);
	op ("CnsAbbr", want_cona);
	static const struct { int k; const char *n, *m, *b; } lbl[] = {
	    {SVL_ST, "LblStName", "LblStMag", "LblNStars"}, {SVL_FS, "LblFSName", "LblFSMag", "LblNFStars"},
	    {SVL_SS, "LblSSName", "LblSSMag", "LblNSolSys"}, {SVL_DS, "LblDSName", "LblDSMag", "LblNDeepSky"}};
	for (const auto &l : lbl) {
	    int k = l.k;
	    lblflags[k] = (vr_flag ({"SkyOps", l.n, "set"}) ? OBJF_NLABEL : 0) | (vr_flag ({"SkyOps", l.m, "set"}) ? OBJF_MLABEL : 0);
	    vr_bind ({"SkyOps", l.n, "set"}, [this, k] () { return (std::string (lblflags[k] & OBJF_NLABEL ? "True" : "False")); });
	    vr_bind ({"SkyOps", l.m, "set"}, [this, k] () { return (std::string (lblflags[k] & OBJF_MLABEL ? "True" : "False")); });
	    vr_bint ({"SkyOps", l.b, "value"}, 0, brightest[k]);
	}

	/* the constellation figures (load_deffig) */
	cnsfile = xehost().getRes ("CnsFigFile", "");
	{
	    char msg[1024];
	    FILE *fp = fopendq (cnsfile.c_str(), "auxil", "r");
	    if (!fp)
		host_msg (1, "can not find %s", cnsfile.c_str());
	    else {
		if (cns_loadfigs (fp, msg) < 0)
		    host_msg (1, "%s: %s", cnsfile.c_str(), msg);
		fclose (fp);
	    }
	}

	/* the filter (svf_create, svf_apply) */
	memset (&F, 0, sizeof(F));
	for (const SkyFilterCat &c : skyfilters())
	    for (const SkyFilterItem &i : c.items)
		{
		    const SkyFilterItem *ip = &i;
		    filterSet (i, vr_flag ({"SkyFilter", i.name, "set"}));
		    vr_bind ({"SkyFilter", i.name, "set"}, [this, ip] () { return (std::string (filterOn (*ip) ? "True" : "False")); });
		}
	vr_bint ({"SkyFilter", "StarMag", "value"}, 0, F.stmag);
	vr_bint ({"SkyFilter", "SolSysMag", "value"}, 0, F.ssmag);
	vr_bint ({"SkyFilter", "DeepSkyMag", "value"}, 0, F.dsmag);
	vr_bint ({"SkyFilter", "MagStep", "value"}, 1, F.magstp);

	colors();

	/* where it looks (sv_create_svshell) */
	vr_bint ({"SkyView", "FOVScale", "value"}, FOV_MAX, scale[FOV_S]);
	vr_bint ({"SkyView", "AltDecScale", "value"}, ALTDEC_MAX, scale[ALTDEC_S]);
	vr_bint ({"SkyView", "AzRAScale", "value"}, 2160, scale[AZRA_S]);
	read_scale (AZRA_S);
	set_scale (AZRA_S, 1);
	read_scale (ALTDEC_S);
	set_scale (ALTDEC_S, 1);
	read_scale (FOV_S);
	set_scale (FOV_S, 1);

	memset (&wzm, 0, sizeof(wzm));
	trstate = TrState {TRLR_FL, TRI_DAY, TRF_DATE, TRR_NONE, TRO_PATHL, TRS_MEDIUM, 10, 0, 0};
	trw_getres (svtrres, trstate);
}

/* the colours and fonts, again when the user changed some (66; *_newres) */
void
SkyScene::colors ()
{
	/* colors, fonts and pens (sv_mk_gcs) */
	bg_p = 0;
	{
	    std::string bg = vr_res ({"SkyView", "SkyMap", "background"});
	    if (bg.empty() || !XCanvas::parseColor (bg.c_str(), bg_p))
		bg_p = 0x3b4f47;	/* the Motif program's */
	}
	annot_p = vr_color ("SkyAnnotColor");
	sky_p = vr_color ("SkyColor");
	hzn_p = vr_color ("HorizonColor");
	cnsfig_p = vr_color ("SkyCnsFigColor");
	cnsbnd_p = vr_color ("SkyCnsBndColor");
	cnsnam_p = vr_color ("SkyCnsNamColor");
	grid_p = vr_color ("SkyGridColor");
	eq_p = vr_color ("SkyEqColor");
	mw_p = vr_color ("SkyMWColor");
	eyep_p = vr_color ("SkyEyePColor");
	rf = vr_font ("SkyGridFont");
	tf = vr_font ("cursorTrackingFont");
	cf = vr_font ("CnsFont");
	pf = vr_font ("viewsFont");
	gf = vr_font ("viewsGreekFont");
	pens.resize (P_OBJ);
	pens[SVG_GC].font = rf;
	pens[SVG_GGC].font = gf;
	pens[P_DIM].fg = vr_color ("DimStarColor");
	pens[P_DIM].font = pf;
	pens[P_TM].fg = sky_p ^ annot_p;
	pens[P_TM].function = 6;	/* GXxor */
	zm_xorgc.fg = sky_p ^ 0xffffff;
	zm_xorgc.function = 6;
}

SkyScene::~SkyScene () {}

/* ---------------- the filter ---------------- */

bool
SkyScene::filterOn (const SkyFilterItem &i) const
{
	return ((i.type == FIXED ? F.fclass_table[i.cls] : F.type_table[i.type]) != 0);
}

void
SkyScene::filterSet (const SkyFilterItem &i, bool on)
{
	(i.type == FIXED ? F.fclass_table[i.cls] : F.type_table[i.type]) = on;
}

void
SkyScene::setmaglimits (int st, int ss, int ds, int s)
{
	F.stmag = st;
	F.ssmag = ss;
	F.dsmag = ds;
	F.magstp = s;
}

/* set mag limits based on fov (rads) */
void
SkyScene::automag (double fov)
{
	/* establish table sorted in ascending order by r if first time */
	if (amtab.empty()) {
	    std::string am = xehost().getRes ("AutoMag", "");
	    SVAutoMag *amp;
	    int n = svf_initautomag_d (am.empty() ? NULL : am.c_str(), &amp);

	    if (n > 0) {
		amtab.assign (amp, amp + n);
		free ((void *)amp);
	    } else
		amtab.push_back (SVAutoMag {degrad(360.0), 6, 6, 8, 1});
	}

	/* search for largest entry <= current fov. */
	const SVAutoMag &a = amtab[(size_t)svf_automag_pick (amtab.data(), (int)amtab.size(), fov)];
	setmaglimits (a.st, a.ss, a.ds, a.s);
}

void
SkyScene::dimmer (int n)
{
	amagoff();
	setmaglimits (F.stmag + n, F.ssmag + n, F.dsmag + n, F.magstp);
	all();
}

/* ---------------- the aim ---------------- */

SVView
SkyScene::view () const
{
	SVView v;

	v.aa_mode = aa_mode;
	v.cyl_proj = cyl_proj;
	v.flip_lr = flip_lr;
	v.flip_tb = flip_tb;
	v.altdec = sv_altdec;
	v.azra = sv_azra;
	v.vfov = sv_vfov;
	v.hfov = sv_hfov;
	v.dfov = sv_dfov;
	v.w = sv_w;
	v.h = sv_h;
	v.imon = imon;
	v.im = im;
	return (v);
}

int
SkyScene::loc (double altdec, double azra, int *xp, int *yp) const
{
	return (svv_loc (view(), altdec, azra, xp, yp));
}

int
SkyScene::unloc (int x, int y, double *altdecp, double *azrap) const
{
	return (svv_unloc (view(), x, y, altdecp, azrap));
}

int
SkyScene::objdiam (Obj *op) const
{
	return (svv_objdiam (view(), op, F.stmag, F.ssmag, F.dsmag, F.magstp));
}

void
SkyScene::si_off ()
{
	img.off();
}

void
SkyScene::set_fov (double vfov)
{
	if (vfov > degrad(180.))
	    vfov = degrad(180.);
	sv_vfov = vfov;
	sv_hfov = sv_h ? sv_vfov*sv_w/sv_h : 0;
	sv_dfov = sqrt(sv_hfov*sv_hfov + sv_vfov*sv_vfov);
}

void
SkyScene::read_scale (Scale s)
{
	double a = degrad(scale[s]/(60./FOV_STEP));

	switch (s) {
	case FOV_S:	set_fov (a); break;
	case ALTDEC_S:	sv_altdec = a; break;
	case AZRA_S:	sv_azra = a; break;
	}
}

/* set one of the scales from the current real values; also possibly reset any unzoom records. */
void
SkyScene::set_scale (Scale s, int cutzoom)
{
	auto step = [] (double a) { return ((int)floor(raddeg(a)*(60./FOV_STEP) + 0.5)); };

	switch (s) {
	case ALTDEC_S:
	    scale[s] = step (sv_altdec);
	    break;
	case AZRA_S:
	    scale[s] = step (sv_azra);
	    if (scale[s] >= 4320)	/* beware of round-up */
		scale[s] -= 4320;
	    break;
	case FOV_S:
	    scale[s] = std::min (std::max (step (sv_vfov), 1), (int)FOV_MAX);

	    /* turn on automag when changing FOV unless user turned it off */
	    if (!user_automagoff) {
		want_automag = 1;
		automag (sv_vfov);
	    }
	    break;
	}

	/* check for desired resets */
	if (cutzoom) {
	    zm_cutundo();
	    zoomok = false;
	}
}

std::string
SkyScene::label (Scale s) const
{
	char buf[128];

	switch (s) {
	case ALTDEC_S:
	    strcpy (buf, aa_mode ? "Alt: " : "Dec: ");
	    fs_dm_angle (buf+5, sv_altdec);
	    break;
	case AZRA_S:
	    if (aa_mode) {
		strcpy (buf, "Az: ");
		fs_sexa (buf+4, raddeg(sv_azra), 3, 60);
	    } else {
		strcpy (buf, "RA: ");
		fs_sexa (buf+4, radhr(sv_azra), 2, 3600);
	    }
	    break;
	case FOV_S:
	    {
		char vbuf[32], hbuf[32];

		fs_dm_angle (vbuf, sv_vfov);
		fs_dm_angle (hbuf, sv_hfov);
		if (strcmp (vbuf, hbuf))
		    snprintf (buf, sizeof(buf), "FOV: %sW x %sH", hbuf, vbuf);
		else
		    snprintf (buf, sizeof(buf), "FOV: %s", hbuf);
	    }
	    break;
	}
	return (buf);
}

const char *
SkyScene::gridlabel (int h) const
{
	return (h ? (want_aagrid ? "Az: " : "RA: ") : (want_aagrid ? "Alt: " : "Dec: "));
}

/* the drawing area's size has changed (sv_da_exp_cb) */
void
SkyScene::resized (int w, int h)
{
	if (w <= 0 || h <= 0 || (w == sv_w && h == sv_h))
	    return;
	main.resize (w, h, bg_p);
	win.resize (w, h, bg_p);
	sv_w = w;
	sv_h = h;
	zm_noundo();			/* coords no longer valid if unzoom */
	if (imon) {
	    im_pixmap (false);
	    im_setFOV();
	} else {
	    set_fov (sv_vfov);		/* update angular dimensions */
	    set_scale (FOV_S, 1);
	}
	all();
}

/* ---------------- drawing ---------------- */

void
SkyScene::extents (void *arg, int font, int, const char *str, int l, SVExtents &e)
{
	const SkyScene *s = (const SkyScene *)arg;
	XTextExtent t = XCanvas::textExtents (font == SVF_PF ? s->pf : font == SVF_CF ? s->cf : s->gf, str, l);

	e.dir = t.direction;
	e.font_ascent = t.ascent;
	e.font_descent = t.descent;
	e.lbearing = t.lbearing;
	e.rbearing = t.rbearing;
	e.width = t.width;
	e.ascent = t.cascent;
	e.descent = t.cdescent;
}

void
SkyScene::drawinit (SVDraw &D, DrawList &dl)
{
	memset ((void *)&D, 0, sizeof(D));
	D.dl = &dl;
	D.extents = extents;
	D.arg = this;
	D.ps_drawing = dlw_ps.out != NULL;
	D.want_conn = want_conn;
	D.want_cona = want_cona;
	D.want_conf = want_conf;
	for (int i = 0; i < SVG_NGCS; i++)
	    D.gcfont[i] = -1;
	D.want_aagrid = want_aagrid;
	D.want_gridlbl = want_gridlbl;
	D.want_autogrid = want_autogrid;
	D.want_clipping = want_clipping;
	D.si_on = imon;
	D.eyep_is_sky = eyep_p == sky_p;
	D.hzn_n = hznp_n;
	D.hzn_profile = hznp_profile;
	D.hzn_alt = hznp_alt;
	D.have_ggc = 1;
	D.want_hznmap = want_hznmap;
	D.dateok = trw_dateok;
}

/* sv_draw_hook */
void
SkyScene::hook (const DLOp &op, XCanvas &cv, void *arg)
{
	SkyScene &s = *(SkyScene *)arg;
	XPen &gc = s.pens[(size_t)op.d[0]];
	const uint32_t cols[] = {s.eq_p, s.cnsbnd_p, s.cnsfig_p, s.cnsnam_p, s.hzn_p, s.annot_p, s.eyep_p, s.sky_p,
									    0xffffff, 0};

	switch (op.hook) {
	case SVH_FONT:
	    gc.font = (int)op.d[1] == SVF_PF ? s.pf : (int)op.d[1] == SVF_CF ? s.cf : s.gf;
	    break;
	case SVH_FG:
	    gc.fg = cols[(int)op.d[1]];
	    break;
	case SVH_LINE:
	    gc.lineWidth = (int)op.d[1];
	    gc.lineStyle = (int)op.d[2] == SV_DASHED;	/* LineOnOffDash or LineSolid */
	    gc.capStyle = 1;
	    gc.joinStyle = 0;
	    break;
	case SVH_CNSDASH:
	    /* only when it changes: the lines' other settings are kept (sv_set_dashed_cnsgc) */
	    if (s.last_dashed != (int)op.d[0]) {
		s.last_dashed = (int)op.d[0];
		s.pens[SVG_CNS].lineStyle = s.last_dashed != 0;
	    }
	    break;
	case SVH_ROTSTR:
	    rt_draw (cv, gc, s.rf, op.d[1], 1.0, (int)op.d[2], (int)op.d[3], op.text.c_str(), RT_BCENTRE);
	    break;
	case SVH_GCFG:
	    gc.fg = s.pens[(size_t)op.d[1]].fg;
	    break;
	case SVH_ELLIPSE:
	    {
		const std::vector<int> &e = op.pts;
		vr_ellipse (cv, gc, op.d[1] != 0, e[0], e[1], e[2], e[3], e[4], e[5], e[6]);
		if (e[6] != 0)
		    xps::ellipse (cv, gc, e.data(), op.d[1] != 0);
	    }
	    break;
	case SVH_TRDRAW:
	    {
		TrailObj *top = s.trtop;
		int i = (int)op.d[1] / 8, f = (int)op.d[1] % 8;
		trw_draw (cv, gc, f & 1, TICKLEN, (f & 2) ? &top->sky[(size_t)i].trts : NULL,
		    (f & 4) ? &top->sky[0].trts : NULL, top->trs, (int)op.d[2], (int)op.d[3], (int)op.d[4],
		    (int)op.d[5]);
	    }
	    break;
	}
}

void
SkyScene::render (const DrawList &dl, XCanvas &cv)
{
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

/* the number of the pen op is drawn with at diameter d (objGC) */
int
SkyScene::objgc (Obj *op, int d)
{
	if (d <= 1)
	    return (P_DIM);
	XPen p = vr_objpen (op);
	size_t i;
	for (i = P_OBJ; i < pens.size(); i++)
	    if (pens[i].fg == p.fg)
		break;
	if (i == pens.size())
	    pens.push_back (p);
	return ((int)i);
}

/* draw everything subject to any filtering. */
void
SkyScene::all (Now *np)
{
	XPen &gc = pens[SVG_GC];

	if (!sv_w)
	    return;
	xehost().busy (1);

	/* print "sky" as paper */
	dlw_paper (sky_p);

	/* use current time if none provided */
	if (!np)
	    np = nowp();

	/* put up the timestamp */
	stamp = vr_timestamp (np);

	/* the strokes of one of data/skydraw.cpp's functions */
	auto play = [&] (auto fn) {
	    DrawList dl;
	    SVDraw D;
	    drawinit (D, dl);
	    fn (D);
	    render (dl, main);
	};

	/* rebuild a clean sky */
	gc.fg = sky_p;
	if (!imon)
	    xps::fillRectangle (main, gc, 0, 0, sv_w, sv_h);
	gc.fg = bg_p;
	if (imon) {
	    double ra, dec;
	    main.copyArea (XPen(), img.pm, 0, 0, sv_w, sv_h, 0, 0);
	    dlw_pspixmap (img.pm, img.pm.width(), img.pm.height(), -1, false);	/* si_ps */
	    if (xy2RADec (&img.fim, 0.0, 0.0, &ra, &dec) < 0) {
		/* no WCS coords, so can't draw anything else */
		copy_sky();
		xehost().busy (0);
		return;
	    }
	} else if (!cyl_proj && sv_dfov > PI) {
	    /* full horizon will show */
	    int w = (int)(PI*sv_h/sv_vfov);
	    xps::drawArc (main, gc, (sv_w - w)/2, (sv_h - w)/2, w, w, 0, 360*64);
	} else
	    xps::drawRectangle (main, gc, 0, 0, sv_w-1, sv_h-1);

	/* draw eyepieces next so everything is on top of them */
	if (want_eyep)
	    play ([&] (SVDraw &D) {
		D.eyep = eyepieces().placed.data();
		D.neyep = (int)eyepieces().placed.size();
		svd_eyep (view(), nowp(), D, SVG_GC);
		neyepr = D.neyep ? std::max (D.neyepr, 1) : 0;
		if (D.neyep && D.largeyepr) {
		    eyepw = D.largeyepr->eyepw;
		    eyeph = D.largeyepr->eyeph;
		} else
		    neyepr = 0;
	    });

	/* draw the coord grid if desired */
	if (want_grid) {
	    gc.fg = grid_p;
	    play ([&] (SVDraw &D) {
		snprintf (D.grid_h, sizeof(D.grid_h), "%s", hgrid.c_str());
		snprintf (D.grid_v, sizeof(D.grid_v), "%s", vgrid.c_str());
		svd_grid (view(), nowp(), D, SVG_GC);
		if (D.grid_set) {
		    hgrid = D.grid_h;
		    vgrid = D.grid_v;
		}
	    });
	}

	/* draw the equator if desired */
	if (want_eq) {
	    gc.fg = eq_p;
	    play ([&] (SVDraw &D) { svd_equator (view(), np, D, SVG_GC); });
	}

	/* draw the galactic isophote, poles and eq if desired */
	if (want_ga) {
	    gc.fg = eq_p;
	    play ([&] (SVDraw &D) { svd_galactic (view(), np, D, SVG_GC); });
	    gc.fg = mw_p;
	    play ([&] (SVDraw &D) { svd_milkyway (view(), np, D, SVG_GC); });
	}

	/* draw the ecliptic */
	if (want_ec) {
	    gc.fg = eq_p;
	    play ([&] (SVDraw &D) { svd_ecliptic (view(), np, D, SVG_GC); });
	}

	/* draw constellation boundaries if desired */
	if (want_conb)
	    play ([&] (SVDraw &D) { svd_cnsbounds (view(), np, D); });

	/* draw constellation figures and/or names if desired */
	if (want_conf || want_conn || want_cona)
	    play ([&] (SVDraw &D) { svd_cns (view(), np, D); });

	/* go through the trailobj list and display that stuff too. */
	tobj_display_all();

	/* draw umbra (late, so shows over moon) */
	if (want_ec) {
	    gc.fg = eq_p;
	    play ([&] (SVDraw &D) { svd_umbra (view(), np, D, SVG_GC); });
	}

	/* draw horizon map if desired, late so skyline can do clipping */
	if (want_hznmap)
	    play ([&] (SVDraw &D) { svd_hznmap (view(), nowp(), D, SVG_GC); });

	/* draw all the objects -- they do their own clipping so this way their names are not clipped */
	allobjs();

	/* draw the magnitude scale last so it always covers everything else */
	if (want_magscale)
	    magscale();

	/* user annotation */
	annot_draw ("SkyMap", main, [this] (double *ap, double *bp, int *xp, int *yp, int w2x, int arg) {
	    return (svv_ano (view(), nowp(), ap, bp, xp, yp, w2x, arg));
	}, aa_mode);

	/* compass rose */
	if (want_compass)
	    play ([&] (SVDraw &D) { svd_compass (view(), nowp(), D); });

	/* and we're done */
	copy_sky();
	xehost().busy (0);
}

/* sv_print: fit view in square across the top */
void
SkyScene::print (PSOut &out)
{
	Now *np = nowp();
	int pw = (int)(6.5*72), px = 1*72;
	PSSky p;

	if (sv_w <= sv_h) {
	    pw = (int)(72*6.5*sv_w/sv_h+.5);	/* width on paper as 6.5 hi */
	    px = (int)((8.5*72-pw)/2);
	}
	dlw_print (out, main, 0, 0, sv_w, sv_h, pw, px, [&] { all (np); });

	svv_fullwhere (np, sv_altdec, sv_azra, aa_mode, &p.alt, &p.az, &p.ra, &p.dec);	/* sv_getcenter */
	p.fov = sv_vfov > sv_hfov ? sv_vfov : sv_hfov;
	if ((p.image = img.ok) != false) {
	    char on[256];
	    if (getStringFITS (&img.fim, (char *)"OBJECT", on) < 0 && getStringFITS (&img.fim, (char *)"TARGET", on) < 0)
		*on = '\0';
	    p.imgfile = img.name;
	    p.imgobj = on;
	}
	p.aa = aa_mode;
	p.trails = anytrails;
	p.compass = want_compass;
	p.altdec = sv_altdec;
	p.vfov = sv_vfov;
	p.fliptb = flip_tb;
	p.fliplr = flip_lr;
	p.grid = want_grid;
	p.aagrid = want_aagrid;
	p.hgrid = hgrid;
	p.vgrid = vgrid;
	if (want_eyep) {
	    p.neyep = neyepr;
	    p.eyepw = eyepw;
	    p.eyeph = eyeph;
	}
	pscap_sky (out, np, mainmodel().siteName(), p);
}

/* what draw_allobjs is asked, with the view and the settings of all its objects at hand */
struct AllObjs {
    SkyScene *s;
    SVView v;
    DrawList dl;
    SVDraw D;
    int (SkyScene::*gc) (Obj *op, int d);
};

typedef std::vector<SVXRect> Region_;	/* an X region, for what the labels need of one */

void
SkyScene::allobjs ()
{
	DrawList dl;
	SVDraw D;
	SVAllObjs A;
	AllObjs a;

	a.s = this;
	a.v = view();
	drawinit (a.D, a.dl);
	a.gc = &SkyScene::objgc;
	drawinit (D, dl);
	A.fldstars = fldstars.empty() ? NULL : fldstars.data();
	A.nfldstars = (int)fldstars.size();
	A.want_fs = want_fs;
	A.justdots = justdots;
	for (int i = 0; i < SVL_N; i++) {
	    A.nwant[i] = brightest[i];
	    A.lblflags[i] = lblflags[i];
	}
	A.arg = &a;
	A.objloc = [] (void *arg, Obj *op, int *xp, int *yp, int *dp) {
	    AllObjs &o = *(AllObjs *)arg;
	    return (svd_dbobjloc (o.v, nowp(), o.D, o.s->F, op, xp, yp, dp));
	};
	A.objgc = [] (void *arg, Obj *op, int d) {
	    AllObjs &o = *(AllObjs *)arg;
	    return ((o.s->*o.gc) (op, d));
	};
	A.rcreate = [] (void *) -> void * { return (new Region_); };
	A.rrectin = [] (void *, void *r, int x, int y, unsigned w, unsigned h) {
	    for (const SVXRect &b : *(Region_ *)r)
		if (b.x + b.width > x && b.x < x + (int)w && b.y + b.height > y && b.y < y + (int)h)
		    return (1);
	    return (0);
	};
	A.runion = [] (void *, const SVXRect *xr, void *src, void *dst) {
	    if (!xr->width || !xr->height)
		return;		/* as Xlib's: the new region stays empty */
	    *(Region_ *)dst = *(const Region_ *)src;
	    ((Region_ *)dst)->push_back (*xr);
	};
	A.rdestroy = [] (void *, void *r) { delete (Region_ *)r; };
	svd_allobjs (cache, a.v, nowp(), D, A);
	render (dl, main);
}

/* an object's symbol, or what is waiting in the cache (op NULL) */
void
SkyScene::symbol (XCanvas &cv, const XPen &pen, Obj *op, int x, int y, int diam)
{
	DrawList dl;
	SVDraw D;
	SVObjCache c;

	drawinit (D, dl);
	pens.push_back (pen);
	svd_draw_obj (c, view(), nowp(), D, (int)pens.size() - 1, op, x, y, diam, 0);
	svd_draw_obj (c, view(), nowp(), D, -1, NULL, 0, 0, 0, 0);
	render (dl, cv);
	pens.pop_back();
}

/* draw the magnitude scale, based on the near-sky setting (sv_magscale) */
void
SkyScene::magscale ()
{
	char buf[16];
	XPen &gc = pens[SVG_GC];

	/* get size of a typical digit -- none have descenders */
	XTextExtent e = XCanvas::textExtents (pf, "3", 1);
	int cw = e.width, ch = e.ascent;

	/* establish box height. */
	int boxh = (ch*3/2+1)*MAGBOXN + ch/2;

	/* set box width based on longest string to be displayed */
	int boxw = 0;
	for (int i = 0; i < MAGBOXN; i++) {
	    snprintf (buf, sizeof(buf), "%d", F.stmag - i*F.magstp);
	    boxw = std::max (boxw, (int)strlen(buf)*cw);
	}
	boxw += 3*cw;

	/* position in lower left corner with a small gap for fun */
	int x0 = 5, y0 = sv_h - boxh - 5;

	/* draw a solid sky box with a bg border. */
	gc.fg = sky_p;
	if (imon)
	    dlw_paper (bg_p);
	xps::fillRectangle (main, gc, x0, y0, boxw, boxh);
	if (imon)
	    dlw_paper (sky_p);
	gc.fg = bg_p;
	xps::drawRectangle (main, gc, x0, y0, boxw-1, boxh-1);

	/* ok, draw the scale */
	Obj o;
	memset ((void *)&o, 0, sizeof(o));
	o.o_type = FIXED;
	o.f_class = 'S';
	o.f_spect[0] = 'G';
	o.s_size = 0;
	auto draw = [&] (int n, Obj *op, int x, int y, int d) {
	    DrawList dl;
	    SVDraw D;
	    drawinit (D, dl);
	    svd_draw_obj (cache, view(), nowp(), D, n, op, x, y, d, op != NULL);
	    render (dl, main);
	};
	for (int i = 0; i < MAGBOXN; i++) {
	    set_smag (&o, F.stmag - i*F.magstp);
	    int d = objdiam (&o);
	    int n = objgc (&o, d);
	    int y = y0 + (ch*3/2 + 1)*(i+1);
	    draw (n, &o, x0 + cw, y - ch/2, d);
	    snprintf (buf, sizeof(buf), "%g", get_mag(&o));
	    xps::drawString (main, pens[(size_t)n], x0 + 5*cw/2, y, buf, (int)strlen(buf));
	}
	draw (-1, NULL, 0, 0, 0);	/* flush */
}

/* copy the pixmap to the drawing area and add zoom box if on. */
void
SkyScene::copy_sky ()
{
	if (!sv_w)
	    return;
	win.copyArea (XPen(), main, 0, 0, sv_w, sv_h, 0, 0);
	if (zoomok)
	    zm_draw();
	sv_tmon = false;
	gl_on = false;
}

/* copy a part of main back to win */
static void
putback (const XCanvas &from, XCanvas &to, int x, int y, int w, int h)
{
	int x1 = std::min (x + w, from.width()), y1 = std::min (y + h, from.height());

	x = std::max (x, 0);
	y = std::max (y, 0);
	if (x1 <= x || y1 <= y)
	    return;
	to.copyArea (XPen(), from, x, y, x1 - x, y1 - y, x, y);
}

/* ---------------- updating ---------------- */

/* called whenever the time or place changes (sv_update) */
void
SkyScene::update ()
{
	/* remove trails not on now */
	trailobj.remove_if ([] (const TrailObj &t) { return (!t.on); });

	if (track_op) {
	    db_update (track_op);
	    if (mark (track_op, 1, 1, 0, 1, 0, 0.0) < 0)
		all();		/* still need it even if mark failed */
	} else
	    all();
}

void
SkyScene::newdb (int appended)
{
	if (!appended)
	    tobj_newdb();
}

/* ---------------- the options ---------------- */

void
SkyScene::set_cyl (int cyl)
{
	cyl_proj = cyl;
	si_off();		/* deactivate any FITS image */
	zm_noundo();		/* discard zoom history */
	all();
}

void
SkyScene::set_aa (int aa)
{
#define	POLEERR		degrad(90 - 1.0/3600.0)	/* polar ambiguous area */
	double alt, az, ra, dec;

	/* save the ambiguous polar angle if at the pole for later restore */
	if (fabs(sv_altdec) > POLEERR)
	    (aa_mode ? last_az_polar : last_ra_polar) = sv_azra;

	/* prepare for current coords in opposite coord system */
	svv_fullwhere (nowp(), sv_altdec, sv_azra, aa_mode, &alt, &az, &ra, &dec);

	/* engage */
	aa_mode = aa != 0;
	sv_altdec = aa ? alt : dec;
	sv_azra = aa ? az : ra;

	/* restore the ambiguous polar angle if came back */
	if (fabs(sv_altdec) > POLEERR)
	    sv_azra = aa_mode ? last_az_polar : last_ra_polar;

	si_off();
	zm_noundo();
	set_scale (ALTDEC_S, 0);
	set_scale (AZRA_S, 0);

	/* redraw */
	if (!track_op || mark (track_op, 1, 1, 1, 1, 0, 0.0) < 0)
	    all();		/* still need it even if mark failed */
}

void
SkyScene::option (int *p)
{
	/* load fstars immediately, rather than wait for timer */
	if (p == &want_fs && want_fs)
	    loadfs (0);

	/* insure horizon editing off if hzn being turn off */
	if (p == &want_hznmap && !want_hznmap)
	    horizon().editing = false;

	/* capture manual user desire about automag.
	 * also, no need to redraw if just turning it off. */
	if (p == &want_automag) {
	    user_automagoff = !want_automag;
	    if (!want_automag)
		return;
	    automag (sv_vfov);
	}

	/* no need to do anything if changing live-dragging option */
	if (p == &want_livedrag)
	    return;

	/* special consideration for turning on eyepieces when there aren't any now */
	if (p == &want_eyep && want_eyep && eyepieces().placed.empty())
	    return;

	/* constellation names work like a radio pair but ok if both off */
	if (p == &want_cona && want_cona)
	    want_conn = 0;
	if (p == &want_conn && want_conn)
	    want_cona = 0;

	/* if flipping, update undoes and make a new picture of the image */
	if (p == &flip_lr || p == &flip_tb) {
	    zm_flip (p == &flip_lr);
	    if (imon)
		im_pixmap (true);
	}

	/* redraw everything to pick up the new option state */
	all();
}

void
SkyScene::grid (int *p)
{
	/* no need to actually redraw if already off or just turning off auto */
	if (p != &want_grid && !want_grid)
	    return;
	if (p == &want_autogrid && !want_autogrid)
	    return;
	all();
}

void
SkyScene::gridtext ()
{
	/* turns off Auto as a side effect */
	want_autogrid = 0;
	if (want_grid)
	    all();
}

bool
SkyScene::loadcns (const std::string &fn)
{
	char msg[1024];
	std::string name = fn;
	FILE *fp = fopend (&name[0], "auxil", "r");		/* says so if fails */

	if (!fp)
	    return (false);
	bool ok = cns_loadfigs (fp, msg) >= 0;
	fclose (fp);
	if (!ok) {
	    host_msg (1, "%s:\n%s", fn.c_str(), msg);
	    return (false);
	}
	cnsfile = fn;
	xehost().setRes ("CnsFigFile", fn.c_str());
	if (want_conf)
	    all();
	return (true);
}

/* turn a group off, or back on as it was when last turned off */
void
SkyScene::tb_constel (int set)
{
	int *w[4] = {&want_conb, &want_conf, &want_conn, &want_cona};
	int *o = cns_atoff;

	if (!set || o[0] < 0)
	    for (int i = 0; i < 4; i++)
		o[i] = *w[i];
	if (set && !o[0] && !o[1] && !o[2] && !o[3])
	    o[1] = 1;
	for (int i = 0; i < 4; i++)
	    *w[i] = set ? o[i] : 0;
	all();
}

void
SkyScene::tb_names (int set)
{
	int *o = lbl_atoff;

	if (!set || o[0] < 0)
	    memcpy (o, lblflags, sizeof(lblflags));
	if (set && !o[SVL_ST] && !o[SVL_SS] && !o[SVL_DS])
	    o[SVL_ST] = o[SVL_SS] = o[SVL_DS] = OBJF_NLABEL;
	for (int i = 0; i < SVL_N; i++)
	    lblflags[i] = set ? o[i] : 0;
	all();
}

void
SkyScene::tb_planes (int set)
{
	int *w[3] = {&want_eq, &want_ga, &want_ec};
	int *o = pl_atoff;

	if (!set || o[0] < 0)
	    for (int i = 0; i < 3; i++)
		o[i] = *w[i];
	if (set && !o[0] && !o[1] && !o[2])
	    o[0] = o[1] = o[2] = 1;
	for (int i = 0; i < 3; i++)
	    *w[i] = set ? o[i] : 0;
	all();
}

void
SkyScene::tb_grid ()
{
	want_grid = !want_grid;
	if (want_grid)
	    want_aagrid = aa_mode;	/* match grid coord to display mode */
	all();
}

/* ---------------- moving ---------------- */

/* the arrow keys and the like (sv_shortcuts): 0 pan horizontal, 1 vertical, 2 zoom */
void
SkyScene::shortcut (int what, double factor)
{
	si_off();		/* disable any image display */
	switch (what) {
	case 0:
	    {
		/* the azimuth lines draw together at the zenith: find where they are farthest apart
		 * in the view, and turn at a decent speed there */
		double lower_alt = sv_altdec - sv_vfov/2.0;	/* at bottom of view */
		double upper_alt = sv_altdec + sv_vfov/2.0;	/* at top of view */
		double fattest = upper_alt < 0.0 ? upper_alt : lower_alt > 0.0 ? lower_alt : 0.0;

		factor /= cos(fattest);
		sv_azra += factor * sv_dfov * ((aa_mode ^ flip_lr) ? 1 : -1);
		range (&sv_azra, 2*PI);
		set_scale (AZRA_S, 0);
	    }
	    break;
	case 1:
	    /* account for flipping */
	    sv_altdec += factor*sv_vfov*(flip_tb ? -1 : 1);
	    sv_altdec = std::min (std::max (sv_altdec, -PI/2), PI/2);
	    set_scale (ALTDEC_S, 0);
	    break;
	case 2:
	    set_fov (sv_vfov*factor);
	    set_scale (FOV_S, 0);
	    break;
	}
	all();
}

void
SkyScene::wheel (int in)
{
	set_fov (in ? sv_vfov / SCROLL_WHEEL_ZOOM : sv_vfov * SCROLL_WHEEL_ZOOM);
	set_scale (FOV_S, 0);
	all();
}

/* the sky was dragged with button 2 from [fromx,fromy] to [tox,toy] */
void
SkyScene::drag (int fromx, int fromy, int tox, int toy)
{
	double altdec, azra, dar;

	if (!unloc (tox, toy, &altdec, &azra))
	    return;
	sv_altdec -= sv_vfov*(fromy - toy)/sv_h*(flip_tb?-1:1);
	sv_altdec = std::min (std::max (sv_altdec, -PI/2), PI/2);
	dar = sv_vfov*(tox - fromx)/sv_h*(flip_lr?-1:1);
	if (fabs(altdec) < PI/2)
	    dar /= cos(altdec);
	sv_azra -= aa_mode ? dar : -dar;
	range (&sv_azra, 2*PI);

	/* update scales, redraw */
	set_scale (ALTDEC_S, 1);
	set_scale (AZRA_S, 1);
	all();
	want_keeptelvis = 0;	/* turn off following remote inputs when dragging */
}

/* what the hand has hold of comes under the pointer */
void
SkyScene::grab (HandDrag &h, int dx, int dy)
{
	SVView v = view();
	int f = flip_lr ? -1 : 1;

	vg_turn (h, dx, dy, sv_vfov/sv_h, aa_mode ? -f : f, flip_tb ? -1 : 1, [&] (double a, double z, double *ap, double *zp) {
	    v.altdec = a;
	    v.azra = z;
	    return (svv_unloc (v, h.x, h.y, ap, zp));
	}, &sv_altdec, &sv_azra);
	set_scale (ALTDEC_S, 1);
	set_scale (AZRA_S, 1);
	all();
	want_keeptelvis = 0;	/* turn off following remote inputs when dragging */
}

bool
SkyScene::dragScale (Scale s, bool done)
{
	si_off();		/* disables any image display */
	read_scale (s);
	set_scale (s, 1);

	/* only do the map work if this is the final value or want live drag */
	if (!want_livedrag && !done)
	    return (false);
	all();
	want_keeptelvis = 0;	/* turn off following remote inputs when told explicitly to point */
	return (true);
}

void
SkyScene::set_altdec (int deg)
{
	si_off();
	sv_altdec = degrad(deg);
	set_scale (ALTDEC_S, 1);
	all();
}

void
SkyScene::fov90 ()
{
	si_off();
	set_fov (degrad(90));
	set_scale (FOV_S, 1);
	all();
}

void
SkyScene::point (double altdec, double azra)
{
	si_off();
	sv_altdec = altdec;
	set_scale (ALTDEC_S, 1);
	sv_azra = azra;
	set_scale (AZRA_S, 1);
	all();
}

/* ---------------- zooming ---------------- */

void
SkyScene::zm_noundo ()
{
	zoomok = false;
	zm_undo.clear();
	zm_cundo = 0;
}

void
SkyScene::zm_flip (int lr)
{
	auto flip = [&] (ZM_Undo &z) {
	    if (lr) {
		z.x0 = sv_w - z.x0;
		z.x1 = sv_w - z.x1;
	    } else {
		z.y0 = sv_h - z.y0;
		z.y1 = sv_h - z.y1;
	    }
	};

	/* flip working zoom and all on stack */
	flip (wzm);
	for (ZM_Undo &z : zm_undo)
	    flip (z);
}

/* add the current settings in a new zoom undo entry and install.
 * false with no change if zoom box center is not in map. */
bool
SkyScene::zm_addundo ()
{
	double ad, ar;

	/* always add to end of list */
	zm_cutundo();

	/* compute new center.  just use x/y if image has no WCS */
	if (!unloc ((wzm.x0+wzm.x1)/2, (wzm.y0+wzm.y1)/2, &ad, &ar)) {
	    if (!imon) {
		host_msg (1, "Center of zoom box must be inside window");
		return (false);
	    }
	    ad = sv_altdec;
	    ar = sv_azra;
	}

	/* save current settings in new entry */
	ZM_Undo z = wzm;
	z.ad = sv_altdec;
	z.ar = sv_azra;
	z.fov = sv_vfov;
	zm_undo.push_back (z);
	zm_cundo++;

	/* compute new fov */
	double ratio = (double)std::max (abs(wzm.x0 - wzm.x1), abs(wzm.y0 - wzm.y1))/sv_h;
	double newfov = ratio*sv_vfov;

	/* install */
	sv_altdec = ad;
	set_scale (ALTDEC_S, 0);
	sv_azra = ar;
	set_scale (AZRA_S, 0);
	set_fov (newfov);
	set_scale (FOV_S, 0);
	return (true);
}

/* install the zm_cundo entry of the zoom undo stack */
void
SkyScene::zm_installundo ()
{
	const ZM_Undo z = zm_undo.at (zm_cundo);

	/* set new center and fov */
	sv_altdec = z.ad;
	set_scale (ALTDEC_S, 0);
	sv_azra = z.ar;
	set_scale (AZRA_S, 0);
	set_fov (z.fov);
	set_scale (FOV_S, 0);

	/* set to new aoi box */
	wzm.x0 = z.x0;
	wzm.y0 = z.y0;
	wzm.x1 = z.x1;
	wzm.y1 = z.y1;
}

bool
SkyScene::zoomin ()
{
	/* use undo list if in the middle somewhere else create new */
	if (zm_undo.size() >= zm_cundo + 2) {
	    zm_cundo++;
	    zm_installundo();
	    zoomok = true;
	} else {
	    if (!zm_addundo())
		return (false);		/* error already reported */
	    zoomok = false;
	}
	if (imon)
	    im_show();
	else
	    all();
	return (true);
}

void
SkyScene::unzoom ()
{
	if (!unzoomok())
	    return;
	--zm_cundo;
	zm_installundo();
	zoomok = true;
	if (imon)
	    im_show();
	else
	    all();
}

void
SkyScene::zm_draw ()
{
	win.drawLines (zm_xorgc, {wzm.x0, wzm.y0, wzm.x1, wzm.y0, wzm.x1, wzm.y1, wzm.x0, wzm.y1, wzm.x0, wzm.y0}, 0);
}

/* ---------------- trails and marks ---------------- */

SkyScene::TrailObj *
SkyScene::tobj_find (Obj *op)
{
	for (TrailObj &t : trailobj) {
	    if (t.op == op)
		return (&t);
	    for (TSky &s : t.sky)
		if (&s.o == op)
		    return (&t);
	}
	return (NULL);
}

/* remove the trail that contains op, if any: its object or one of its points */
void
SkyScene::tobj_rmobj (Obj *op)
{
	TrailObj *t = tobj_find (op);

	if (t)
	    trailobj.remove_if ([t] (const TrailObj &o) { return (&o == t); });
}

/* remove each trail that refers to a db object, including field stars, no longer around.
 * also reset the tracked object if it is gone. */
void
SkyScene::tobj_newdb ()
{
	auto gone = [&] (Obj *o) {
	    DBScan dbs;
	    Obj *op;
	    for (db_scaninit (&dbs, ALLM, fldstars.empty() ? NULL : fldstars.data(), (int)fldstars.size());
							    (op = db_scan (&dbs)) != NULL; )
		if (o == op)
		    return (false);
	    return (true);
	};

	trailobj.remove_if ([&] (const TrailObj &t) { return (gone (t.op)); });
	if (track_op && gone (track_op))
	    track_op = NULL;
}

/* display every trail that is on (tobj_display_all) */
void
SkyScene::tobj_display_all ()
{
	auto draw = [&] (auto fn) {
	    DrawList dl;
	    SVDraw D;
	    drawinit (D, dl);
	    fn (D);
	    render (dl, main);
	};

	anytrails = 0;
	for (TrailObj &t : trailobj) {
	    if (!t.on)
		continue;
	    int d = objdiam (t.op);
	    int gc = objgc (t.op, d);

	    /* warn about aa trails and topo ra/dec first time only */
	    if (!aatrailwarn && aa_mode && t.sky.size() > 1) {
		aatrailwarn = true;
		host_msg (1, "%s",
"\n\
Please be aware that due to diurnal motion Alt/Az trails can be\n\
very misleading when viewed against the fixed background of stars.\n\
\n\
              This message will only appear one time");
	    }

	    trtop = &t;
	    draw ([&] (SVDraw &D) {
		svd_trail (view(), D, gc, d, t.sky.data(), (int)t.sky.size(), lblflags, &anytrails);
	    });
	}
	trtop = NULL;
	draw ([&] (SVDraw &D) { svd_draw_obj (cache, view(), nowp(), D, -1, NULL, 0, 0, 0, 0); });	/* flush */
}

/* make a new trail for trop at the times ts */
bool
SkyScene::mktrail (Obj *trop, const TrTS *ts, const TrState *statep)
{
	DBScan dbs;
	Obj *op;

	/* the database may have changed while the trail was being set up */
	for (db_scaninit(&dbs, ALLM, want_fs && !fldstars.empty() ? fldstars.data() : NULL, (int)fldstars.size());
							(op = db_scan (&dbs)) != NULL; )
	    if (trop == op)
		break;
	if (!op) {
	    host_msg (1, "Object has disappeared -- no trail created");
	    return (false);
	}

	/* turn on watch cursor for really slow systems */
	xehost().busy (1);

	/* discard any preexisting trails for this object. */
	tobj_rmobj (trop);

	/* work with a copy of Now because we modify n_mjd */
	Now now = *nowp();
	TrailObj t;
	t.on = 1;
	t.op = trop;
	t.trs = *statep;
	t.sky.resize ((size_t)statep->nticks);
	for (size_t i = 0; i < t.sky.size(); i++) {
	    TSky &s = t.sky[i];
	    s.flags = 0;
	    s.trts = ts[i];
	    s.o = *trop;
	    now.n_mjd = ts[i].t;
	    (void) obj_cir (&now, &s.o);
	}
	trailobj.push_front (std::move (t));

	/* retain setup state as default for next time */
	trstate = *statep;
	trw_setres (svtrres, trstate);

	/* redraw everything with the new trail */
	all();
	xehost().busy (0);
	return (true);
}

/* draw the transient window marker at [x,y] using sv_tmgc */
void
SkyScene::drawtm (int x, int y)
{
	DrawList dl;
	SVDraw D;

	drawinit (D, dl);
	svd_drawtm (D, P_TM, x, y);
	render (dl, win);
}

/* mark the given object, possibly reaiming depending on the center flags.
 * then if newfov is not 0, change to new fov, silently enforcing limits.
 * N.B. we do *not* update the s_ fields of op. */
int
SkyScene::mark (Obj *op, int in_center, int out_center, int mark_, int xemsg, int use_window, double newfov)
{
	double altdec = aa_mode ? op->s_alt : op->s_dec;
	double azra   = aa_mode ? op->s_az  : op->s_ra;
	int x, y;

	/* see if it's within the current fov.
	 * maybe complain if it's not and we have no permission to recenter. */
	int onscrn = loc (altdec, azra, &x, &y);
	if (!onscrn && !out_center) {
	    if (xemsg)
		host_msg (1, "`%.*s' is outside the field of view.\n", MAXNM, op->o_name);
	    if (sv_tmon) {
		drawtm (sv_tmx, sv_tmy);	/* erase */
		sv_tmon = false;
	    }
	    return (-1);
	}

	/* recenter if we can/may */
	if ((onscrn && in_center) || (!onscrn && out_center)) {
	    si_off();
	    if (newfov != 0.0) {
		set_fov (newfov);
		set_scale (FOV_S, 1);
	    }
	    sv_altdec = altdec;
	    set_scale (ALTDEC_S, 1);
	    sv_azra = azra;
	    set_scale (AZRA_S, 1);
	    all();
	    (void) loc (altdec, azra, &x, &y);	/* get window loc at new view */
	}

	/* and mark if asked to.  by now we are certainly visible. */
	if (mark_) {
	    if (use_window) {
		/* transient marker drawn/erased */
		if (sv_tmon)
		    drawtm (sv_tmx, sv_tmy);	/* erase */
		drawtm (x, y);
		sv_tmx = x;
		sv_tmy = y;
		sv_tmon = true;
	    } else {
		/* transient marker drawn on pixmap to be stickier */
		DrawList dl;
		SVDraw D;
		drawinit (D, dl);
		svd_drawm (D, x, y);
		render (dl, main);
		copy_sky();
	    }

	    /* if want it, no buttons and off-screen then show marker coords */
	    if (want_report && !ptr.buttons) {
		double caltdec, cazra;
		if (!ptr.in || !unloc (ptr.x, ptr.y, &caltdec, &cazra))
		    report (0, 0, ptr.x, ptr.y, altdec, azra);
	    }
	}
	return (0);
}

/* ---------------- field stars ---------------- */

/* load fresh set of field stars if new circumstances and yet stable.
 * base mag limit on value of near-sky mag limit.
 * we are called every second to monitor for change and steady state.
 * set force to disregard tests for stable conditions. */
bool
SkyScene::loadfs (int force)
{
	Now *np = nowp();
	double alt, az, ra, dec;

	/* check some basic conditions */
	if (!up)
	    return (false);

	/* wait until things are not changing and meet basic requirements */
	bool chging = lcazra != sv_azra || lcaltdec != sv_altdec || lcfov != sv_dfov;
	lcazra = sv_azra;
	lcaltdec = sv_altdec;
	lcfov = sv_dfov;
	if ((!force && chging) || !want_fs)
	    return (false);

	/* get current display values */
	svv_fullwhere (np, sv_altdec, sv_azra, aa_mode, &alt, &az, &ra, &dec);

	/* skip unless forced if nearly the same as last time displayed */
	double epsfov = sv_dfov/10.;				/* "small" fov change */
	if (!force  && fabs(lsdec-dec) < epsfov			/* small dec move */
		    && delra(lsra-ra)*cos(dec) < epsfov		/* small ra move */
		    && fabs(lsfov-sv_dfov) < epsfov		/* small zoom */
		    && lsmag >= F.stmag				/* brighter limit */
		    && (!fs_pmon_w() || fabs(lsmjd-np->n_mjd) < MAXPMOK)) /*small propmo*/
	    return (false);

	/* remove any existing stars */
	if (!fldstars.empty()) {
	    fldstars.clear();
	    tobj_newdb();	/* in case a FS was tracked or trailed */
	}

	/* no reload if fov now too large */
	if (sv_dfov > degrad(MAXFSFOV))
	    return (false);

	/* ok, now we can go */
	xehost().busy (1);
	ObjF *fsp = NULL;
	int n = fs_fetch_w (np, ra, dec, sv_dfov, F.stmag, &fsp);
	lsra = ra;
	lsdec = dec;
	lsfov = sv_dfov;
	lsmag = F.stmag;
	lsmjd = np->n_mjd;
	if (n < 0)
	    want_fs = 0;	/* fs_fetch() has already put up the error message */
	else if (n > 0) {
	    char rastr[32], decstr[32];
	    fldstars.assign (fsp, fsp + n);
	    free ((void *)fsp);
	    fs_sexa (rastr, radhr(ra), 2, 36000);
	    fs_sexa (decstr, raddeg(dec), 3, 3600);
	    host_msg (0, "Loaded %5d field stars to mag %2d @ %s %s diam %g deg", n, F.stmag, rastr, decstr,
									    raddeg(sv_dfov));
	}

	/* show */
	all();
	xehost().busy (0);
	return (true);
}

/* ---------------- under the pointer ---------------- */

/* draw the coordinates in the corners.  new_: reset the angular reference; sep: show separations
 * from it, else absolute coords. */
void
SkyScene::report (int new_, int sep, int winx, int winy, double altdec, double azra)
{
	Now *np = nowp();
	double alt, az, ra, dec, ha, gl, gL, pa, ca;
	std::string strp[12];
	bool lo = pref_get(PREF_DPYPREC) == PREF_LOPREC;
	int p1 = lo ? 60 : 3600;		/* the angles' steps */
	char buf[128];

	/* alt/az and ra/dec regardless of current display mode */
	svv_fullwhere (np, altdec, azra, aa_mode, &alt, &az, &ra, &dec);

	/* gal coords */
	double asra = ra, asdec = dec;
	double e = np->n_epoch == EOD ? np->n_mjd : np->n_epoch;
	if (np->n_epoch == EOD)
	    ap_as (np, np->n_mjd, &asra, &asdec);
	eq_gal (e, asra, asdec, &gl, &gL);

	/* HA and Parallactic angle */
	radec2ha (np, ra, dec, &ha);
	pa = parallacticLHD (np->n_lat, ha, dec);

	/* save if new reference */
	if (new_) {
	    start_altdec = altdec;
	    start_azra = azra;
	    start_gl = gl;
	    start_gL = gL;
	    start_pa = pa;
	}

	auto sexa = [&] (const char *lbl, double a, int w, int frac) {
	    fs_sexa (buf, a, w, frac);
	    return (std::string (lbl) + buf);
	};
	auto with = [&] (const char *lbl, auto fn, double a) {
	    fn (buf, a);
	    return (std::string (lbl) + buf);
	};
	auto wrap = [] (double dx, double r) {
	    dx += r/2;
	    range (&dx, r);
	    return (dx - r/2);
	};

	/* down left side: ra ha dec sep cns fits, then down right: alt zd az gal lat, long, pa */
	if (sep) {
	    double salt, saz, sra, sdec;
	    svv_fullwhere (np, start_altdec, start_azra, aa_mode, &salt, &saz, &sra, &sdec);
	    strp[6] = sexa ("dAlt:", raddeg(alt-salt), 5, p1);
	    strp[7] = sexa ("dZD: ", raddeg(salt-alt), 5, p1);
	    strp[8] = sexa ("dAz: ", wrap (raddeg(az-saz), 360.), 5, p1);
	    strp[9] = sexa ("dGLat:", wrap (raddeg(gl-start_gl), 360.), 4, p1);
	    strp[10] = sexa ("dGLng:", raddeg(gL-start_gL), 4, p1);
	    strp[0] = sexa ("dRA:", wrap (radhr(ra-sra), 24.), 6, lo ? 600 : 360000);
	    strp[1] = sexa ("dHA:", wrap (radhr(sra-ra), 24.), 6, lo ? 600 : 360000);
	    strp[2] = sexa ("dDec:", raddeg(dec-sdec), 5, lo ? 600 : 36000);
	    strp[11] = sexa ("dPA:", raddeg(pa - start_pa), 6, p1);
	} else {
	    strp[6] = with ("Alt:   ", fs_pangle, alt);
	    strp[7] = with ("ZD:    ", fs_pangle, PI/2 - alt);
	    strp[8] = with ("Az:    ", fs_pangle, az);
	    strp[0] = with ("RA:    ", fs_ra, ra);
	    strp[1] = sexa ("HA:   ", radhr(ha), 3, lo ? 600 : 360000);
	    strp[2] = with ("Dec:  ", fs_prdec, dec);
	    strp[9] = sexa ("GLat:  ", raddeg(gl), 3, p1);
	    strp[10] = sexa ("GLong: ", raddeg(gL), 3, p1);
	    strp[11] = sexa ("PA:   ", raddeg(pa), 4, p1);
	}
	strp[4] = cns_name (cns_pick (ra, dec, np->n_epoch == EOD ? np->n_mjd : np->n_epoch)) + 5; /* skip abbr */
	solve_sphere (azra - start_azra, PI/2-start_altdec, sin(altdec), cos(altdec), &ca, &pa);
	strp[3] = with ("Sep:  ", fs_pangle, acos(ca));
	snprintf (buf, sizeof(buf), "@%.2f", fmod(540-raddeg(pa),360.0));
	strp[3] += buf;
	if (imon) {
	    double ix, iy;
	    svv_win2im (view(), winx, winy, &ix, &iy);
	    int p = ((const CamPix *)im.fip->image)[(int)(im.fip->sw*(int)(iy + .5) + ix + .5)];
	    snprintf (buf, sizeof(buf), "%5d @ %6.1f %6.1f", p, ix, iy);
	    strp[5] = buf;
	}

	/* find largest string in each side */
	XPen &gc = pens[SVG_STR];
	int maxlw = 0, maxh = 0, asc = 0;
	gc.font = tf;
	for (int i = 0; i < 12; i++) {
	    XTextExtent t = XCanvas::textExtents (tf, strp[i].c_str(), (int)strp[i].size());
	    int w = t.width + (XCanvas::textEngine() ? 2 : 0);	/* an outline font reaches past it */
	    (i < 6 ? maxlw : maxrw) = std::max (i < 6 ? maxlw : maxrw, w);
	    asc = t.ascent;
	    maxh = std::max (maxh, asc + t.descent);
	}

	/* the box is large enough for both: we assume the left half is always widest */
	if (trk_w < maxlw || trk_h < 6*maxh) {
	    trk_w = maxlw;
	    trk_h = 6*maxh;
	}
	XCanvas trk (trk_w, trk_h);
	for (int side = 0; side < 2; side++) {
	    gc.fg = sky_p;
	    trk.fillRectangle (gc, 0, 0, trk_w, trk_h);
	    gc.fg = annot_p;
	    for (int i = 0; i < 6; i++) {
		const std::string &s = strp[side*6 + i];
		trk.drawString (gc, 0, asc + i*maxh, s.c_str(), (int)s.size());
	    }
	    int w = side ? std::min (maxrw, trk_w) : trk_w;
	    win.copyArea (XPen(), trk, 0, 0, w, trk_h, side ? sv_w-TBORD-maxrw : TBORD, TBORD);
	}
}

/* erase the tracking coords by copying back from main */
void
SkyScene::erase_report ()
{
	putback (main, win, TBORD, TBORD, trk_w, trk_h);
	putback (main, win, sv_w-TBORD-trk_w, TBORD, trk_w, trk_h);
}

void
SkyScene::draw_hznProfile ()
{
	DrawList dl;
	SVDraw D;

	drawinit (D, dl);
	svd_hznProfile (view(), nowp(), D, SVG_GC);
	pens[SVG_GC].function = 6;	/* GXxor */
	render (dl, win);
	pens[SVG_GC].function = 3;	/* GXcopy */
}

/* find what is at [wx,wy] */
SkyScene::Pick
SkyScene::pick (int wx, int wy)
{
	double altdec, azra;	/* cursor location */
	double maxcsep = 0.0;	/* cos(separation), max so far */
	Pick found;
	DBScan dbs;
	Obj *op;

	if (!unloc (wx, wy, &altdec, &azra))
	    return (found);

	/* find object with largest cos from current pos */
	double caltdec = cos(altdec), saltdec = sin(altdec);
	auto csep = [&] (const Obj *o) {
	    double ad = aa_mode ? o->s_alt : o->s_dec;
	    double ar = aa_mode ? o->s_az  : o->s_ra;
	    return (saltdec*sin(ad) + caltdec*cos(ad)*cos(azra-ar));
	};

	/* search the trailed stuff first */
	for (TrailObj &t : trailobj) {
	    if (!t.on)
		continue;
	    for (TSky &s : t.sky) {
		double c = csep (&s.o);
		if (c > maxcsep) {
		    found.tsp = &s;
		    maxcsep = c;
		}
	    }
	}

	/* search the database too -- might be something closer */
	for (db_scaninit(&dbs, ALLM, want_fs && !fldstars.empty() ? fldstars.data() : NULL, (int)fldstars.size());
							(op = db_scan (&dbs)) != NULL; ) {
	    if (!(op->o_flags & OBJF_ONSCREEN))
		continue;
	    double c = csep (op);
	    if (c > maxcsep) {
		found.op = op;
		maxcsep = c;
	    }
	}

	/* the closest object, if near */
	op = found.op ? found.op : found.tsp ? &found.tsp->o : NULL;
	int x, y;
	if (!op || !loc (aa_mode ? op->s_alt : op->s_dec, aa_mode ? op->s_az : op->s_ra, &x, &y)
				|| abs(x-wx) > PICKRANGE || abs(y-wy) > PICKRANGE)
	    return (Pick());
	if (found.op)
	    found.tsp = NULL;
	return (found);
}
