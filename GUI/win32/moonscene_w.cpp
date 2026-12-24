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
/* moonscene_w.cpp: see moonscene_w.h.  53, requested by Forrest Cowcat. */

#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "annot_w.h"
#include "astro.h"
#include "host.h"
#include "preferences.h"
#include "xedata.h"
#include "drawlist_w.h"
#include "moonscene_w.h"
#include "pscap.h"
#include "mainmodel.h"

#define	FMAG	12	/* faintest mag of sky background object */
#define	MAXR	10	/* max gap when picking sky objects, pixels */

MoonScene::MoonScene ()
{
	vr_bflag ({"Moon", "Spacecraft", "set"}, spacecraft);
	vr_bflag ({"Moon", "Labels", "set"}, labels);
	vr_bflag ({"Moon", "SkyBkg", "set"}, skybkg);
	vr_bflag ({"Moon", "Umbra", "set"}, umbra);
	vr_bflag ({"Moon", "FlipTB", "set"}, flip_tb);
	vr_bflag ({"Moon", "FlipLR", "set"}, flip_lr);
	vr_bflag ({"Moon", "Grid", "set"}, grid);
	for (int i = 1; i <= MAXSHRINK; i++) {
	    if (MAXSHRINK%i)
		continue;	/* just advertise whole values */
	    std::string n = "Scale" + std::to_string (MAXSHRINK/i) + "X";
	    vr_bind ({"Moon", n, "set"}, [this, i] () { return (std::string (shrink == i ? "True" : "False")); });
	    if (vr_flag ({"Moon", n, "set"})) {
		if (shrink != 0)
		    host_msg (0, "Multiple setting: ignoring Moon*%s", n.c_str());
		else
		    shrink = i;
	    }
	}
	if (shrink == 0) {
	    host_msg (0, "No Moon*Scale<n>X resource -- defaulting to 1");
	    shrink = MAXSHRINK;
	}
	vr_bint ({"Moon", "MoonEShine", "Earthshine", "value"}, 0, eshine);
	if (eshine <= 0 || eshine > LV_ESHINEF) {
	    host_msg (0, "Bogus moon Earthshine values -- setting defaults");
	    eshine = 4;
	}
	memset ((void *)&lv, 0, sizeof(lv));

	colors();
}

/* the colours and fonts, again when the user changed some (66; *_newres) */
void
MoonScene::colors ()
{
	/* m_init_gcs */
	uint32_t fg = 0xffffff;
	std::string s = vr_res ({"Moon", "MoonMap", "foreground"});
	if (!s.empty())
	    (void) XCanvas::parseColor (s.c_str(), fg);
	mbg = vr_color ("MoonBackground");
	pens[LV_FG].fg = fg;
	pens[LV_FG].bg = mbg;
	bgpen.fg = mbg;
	pens[LV_ANNOT].fg = vr_color ("MoonAnnotColor");
	pens[LV_ANNOT].bg = mbg;
	font = vr_font ("viewsFont");

	/* build gray-scale ramp for image; color 0 is the background */
	mgray = vr_gray_ramp();
	mgray[0] = mbg;
}

/* m_shrink, and m_readdb once */
bool
MoonScene::load (std::string &err)
{
	char msg[3072];

	if (!dbread) {
	    dbread = true;
	    int r = lv_readdb (lv, getShareDir(), msg);
	    if (r != 0)
		host_msg (r < 0 ? 1 : 0, "%s", msg);
	}
	noglass();
	if (lv_load (lv, getShareDir(), shrink, 0, msg) < 0) {
	    err = msg;
	    return (false);
	}
	if (flip_tb)
	    flipped (1);
	if (flip_lr)
	    flipped (0);
	/* recompute location of db on image at this scale */
	lv_dbloc (lv);
	return (true);
}

bool
MoonScene::flipped (int tb)
{
	char msg[128];

	if (!tb)
	    lv_fliplr (lv);
	else if (lv_fliptb (lv, msg) < 0) {
	    host_msg (1, "%s", msg);
	    flip_tb ^= 1;
	    return (false);
	}
	return (true);
}

LVDrawIn
MoonScene::drawin () const
{
	XTextExtent e = XCanvas::textExtents (font, "W", 1);
	LVDrawIn in;

	in.fliplr = flip_lr;
	in.fliptb = flip_tb;
	in.labels = labels;
	in.spacecraft = spacecraft;
	in.shrink = shrink;
	in.fw = e.width;
	in.fa = e.cascent;
	in.fd = e.cdescent;
	return (in);
}

void
MoonScene::hook (const DLOp &op, XCanvas &, void *arg)
{
	MoonScene *s = (MoonScene *)arg;

	switch (op.hook) {
	case LVH_FONT:
	    s->pens[LV_ANNOT].font = s->font;
	    break;
	case LVH_DASH:
	    s->pens[LV_FG].lineStyle = 1;	/* LineOnOffDash */
	    break;
	case LVH_SOLID:
	    s->pens[LV_FG].lineStyle = 0;
	    break;
	}
}

void
MoonScene::render (const DrawList &dl)
{
	DLWTarget t;

	t.cv = &main;
	t.pens = pens;
	t.lists = NULL;
	t.imgpix = NULL;
	t.imgbg = 0;
	t.hook = hook;
	t.hookarg = this;
	dl_render_w (dl, t);
}

void
MoonScene::redraw (Now *np)
{
	const int mncols = lv.mncols, mnrows = lv.mnrows;
	std::vector<int> v;

	noglass();
	if (!lv.mimage)
	    return;
	info (np);
	if (main.width() <= 0 || main.height() <= 0)
	    return;

	/* image_setup */
	lv_shade (lv, flip_lr, flip_tb, eshine, (int)mgray.size(), v);
	xim.resize (v.size());
	for (size_t i = 0; i < v.size(); i++)
	    xim[i] = mgray[(size_t)v[i]];

	/* mi_draw */
	dlw_paper (bgpen.fg);
	xps::fillRectangle (main, bgpen, 0, 0, width(), height());
	skyobjs.reset();
	if (skybkg)
	    drawsky();

	/* the picture, through the mask of its pixels that are not 0 */
	std::vector<uint32_t> px = xim;
	for (int y = 0; y < mnrows; y++)
	    for (int x = 0; x < mncols; x++) {
		size_t i = (size_t)y*mncols + x;
		if (!lv.mimage[i])
		    px[i] = main.pixel (x + LV_BORD, y + LV_BORD);
	    }
	main.putImage (pens[LV_FG], LV_BORD, LV_BORD, mncols, mnrows, px.data());
	dlw_pspixmap (main, mncols+2*LV_BORD, mnrows+2*LV_BORD, bgpen.fg, true);

	/* add eclipse pen/umbra boundaries and sub points, if enabled */
	if (umbra)
	    addumbra (np);
	/* add the libration marker */
	DrawList dl;
	lv_mark_libr (lv, drawin(), dl);
	render (dl);
	if (grid)
	    addgrid();
	addlabels();
	/* add orientation markings */
	DrawList ol;
	lv_orientation (lv, drawin(), ol);
	render (ol);

	/* user annotation; m_ano: relative to the moon's center */
	annot_draw ("MoonMap", main, [this] (double *fx, double *fy, int *xp, int *yp, int w2x, int) {
	    LVDrawIn in = drawin();
	    auto FX = [&] (double x) { return (in.fliplr ? lv.mncols-1-x : x); };
	    auto FY = [&] (double y) { return (in.fliptb ? lv.mnrows-1-y : y); };
	    if (w2x) {
		*xp = (int)floor (FX (*fx*lv.moonrad+lv.leftmarg+lv.moonrad) + LV_BORD + 0.5);
		*yp = (int)floor (FY (*fy*lv.moonrad+lv.topmarg+lv.moonrad) + LV_BORD + 0.5);
	    } else {
		*fx = (double)(FX (*xp - LV_BORD) - (lv.leftmarg+lv.moonrad))/lv.moonrad;
		*fy = (double)(FY (*yp - LV_BORD) - (lv.topmarg+lv.moonrad))/lv.moonrad;
	    }
	    return (1);
	});
}

/* m_print */
void
MoonScene::print (PSOut &out)
{
	Now *np = xehost().now();

	dlw_print (out, main, LV_BORD, LV_BORD, lv.mncols, lv.mnrows, (int)(6.5*72), 1*72, [&] { redraw (np); });
	pscap_moon (out, np, mainmodel().siteName(), lv.minfo, skybkg);
}

void
MoonScene::addgrid ()
{
	DrawList dl;

	noglass();
	lv_grid (lv, drawin(), dl);
	render (dl);
}

void
MoonScene::addumbra (Now *np)
{
	DrawList dl, sl;

	noglass();
	lv_umbra (lv, np, drawin(), dl);
	render (dl);
	lv_sub (lv, drawin(), sl);
	render (sl);
}

void
MoonScene::addlabels ()
{
	DrawList dl;

	noglass();
	lv_labels (lv, drawin(), dl);
	render (dl);
}

/* m_sky */
void
MoonScene::drawsky ()
{
	static int before;
	Now *np = xehost().now();
	double scale, mra, mdec, cmdec, mlat, mlng, cmlat, maxr;
	const int mncols = lv.mncols, mnrows = lv.mnrows;
	const int w = width(), h = height();
	Obj *moonop, *op;
	DBScan dbs;

	if (!before && pref_get(PREF_EQUATORIAL) == PREF_GEO) {
	    host_msg (1, "Equatorial preference should probably be set to Topocentric");
	    before = 1;
	}

	/* get current moon info and derive scale, etc */
	moonop = db_basic (MOON);
	db_update (moonop);
	mra = moonop->s_ra;
	mdec = moonop->s_dec;
	cmdec = cos(mdec);
	eq_ecl (mjd, mra, mdec, &mlat, &mlng);
	cmlat = cos(mlat);
	scale = (degrad(moonop->s_size/3600.0)/2.0) / lv.moonrad;
	maxr = 2*(sqrt((double)mnrows*mnrows + mncols*mncols) + LV_BORD)*scale;
	VRObjView ov = {flip_tb, flip_lr, 0, 1, mdec, mra, h*scale, w*scale, w, h};

	/* 64: update field star list (m_loadfs) */
	stars.load (np, mra, mdec, degrad(3.0), (double)FMAG, degrad(.2));

	/* scan the database and draw whatever is near */
	for (db_scaninit(&dbs, ALLM, stars.data(), stars.count()); (op = db_scan (&dbs)) != NULL; ) {
	    double ra, dec, olat, olng, dlat, dlng;
	    int dx, dy, x, y, diam;

	    if (is_planet (op, MOON))
		continue;	/* we draw it elsewhere :-) */

	    db_update (op);
	    ra = op->s_ra;
	    dec = op->s_dec;

	    /* find size, in pixels; reject if too faint */
	    diam = magdiam (FMAG, 2, scale, get_mag(op), degrad(op->s_size/3600.0));
	    if (diam <= 0)
		continue;

	    /* or if it's obviously outside field of view */
	    if (fabs(mdec - dec) > maxr || delra(mra - ra)*cmdec > maxr)
		continue;

	    /* ecliptic coords match moons tilt far better than equatorial */
	    eq_ecl (mjd, ra, dec, &olat, &olng);

	    /* find [x,y] relative to image center */
	    dlat = mlat - olat;
	    dlng = mlng - olng;
	    dx = (int)floor((dlng*cmlat)/scale + 0.5);	/* + right */
	    dy = (int)floor(dlat/scale + 0.5);		/* + down */

	    /* allow for flipping and shift to find window coords */
	    x = fx (dx+mncols/2) + LV_BORD;
	    y = fy (dy+mnrows/2) + LV_BORD;

	    vr_draw_obj (main, ov, op, x, y, diam);
	    skyobjs.v.push_back (PickObj {*op, x, y});
	}
	vr_draw_obj (main, ov, NULL, 0, 0, 0);	/* flush */
}

bool
MoonScene::over (int x, int y) const
{
	x -= LV_BORD + lv.leftmarg + lv.moonrad;
	y -= LV_BORD + lv.topmarg  + lv.moonrad;
	return (x*x + y*y <= lv.moonrad*lv.moonrad);
}

bool
MoonScene::where (int x, int y, double *lt, double *lg) const
{
	return (lv_xy2ll (lv, fx (x - LV_BORD), fy (y - LV_BORD), lt, lg) == 0);
}

MoonDB *
MoonScene::feature (int x, int y) const
{
	return (lv_closest (lv, flip_lr, flip_tb, x - LV_BORD, y - LV_BORD));
}

Obj *
MoonScene::sky (int x, int y)
{
	PickObj *p = skyobjs.closest (x, y, MAXR);

	return (p ? &p->o : NULL);
}

std::vector<std::string>
MoonScene::popup (Now *np, const MoonDB *f, int x, int y) const
{
	std::vector<std::string> l;
	double lt = 0, lg = 0, a;
	char str[64];

	if (f) {
	    l.push_back (f->name);
	    l.push_back (f->type);
	    lt = f->lt;
	    lg = f->lg;
	} else
	    (void) where (x, y, &lt, &lg);
	fs_dm_angle (str, fabs (lt));
	l.push_back (std::string ("Lat: ") + str + (lt < 0 ? " S" : " N"));
	fs_dm_angle (str, lg > PI ? 2*PI-lg : lg);
	l.push_back (std::string ("Long: ") + str + (lg > PI ? " W" : " E"));
	moon_colong (mjd+MJD0, lt, lg, NULL, NULL, &a, NULL);
	fs_dm_angle (str, a);
	l.push_back (std::string ("Sun alt: ") + str);
	return (l);
}

/* m_pinfo */
DtCell
MoonScene::number (int i) const
{
	const MoonInfo &m = lv.minfo;
	DtCell c;

	switch (i) {
	case LAT: dc_dm_angle (c, m.curlt); break;
	case LNG: dc_dm_angle (c, m.curlg); break;
	case SUNALT: dc_dm_angle (c, m.cursunalt); break;
	case NSRT: dc_mtime (c, mjd_hr(m.curnsrt)); break;
	case NSRD: dc_date (c, mjd_day(m.curnsrt)); break;
	case NSST: dc_mtime (c, mjd_hr(m.curnsst)); break;
	case NSSD: dc_date (c, mjd_day(m.curnsst)); break;
	case SRLNG: dc_dm_angle (c, m.srlng); break;
	case SSLAT: dc_dm_angle (c, m.sslat); break;
	case LLAT: dc_dm_angle (c, m.llat); break;
	case LLONG: dc_dm_angle (c, m.llong); break;
	case LIMB: dc_dm_angle (c, m.limb); break;
	case TILT: dc_double (c, "%6.3f", m.tilt); break;
	case AGE: dc_double (c, "%6.3f", m.age); break;
	default: dc_string (c, "");
	}
	return (c);
}
