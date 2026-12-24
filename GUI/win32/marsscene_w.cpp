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
/* marsscene_w.cpp: see marsscene_w.h.  53, requested by Forrest Cowcat. */

#include <ctype.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <utility>

#include "annot_w.h"
#include "astro.h"
#include "host.h"
#include "xedata.h"
#include "drawlist_w.h"
#include "marsscene_w.h"
#include "pscap.h"
#include "mainmodel.h"

#define	REDCOLORS	50	/* n red ramp colors in map */

MarsScene::MarsScene ()
{
	vr_bflag ({"Mars", "HalfSize", "set"}, halfsize);
	vr_bflag ({"Mars", "FlipTB", "set"}, flip_tb);
	vr_bflag ({"Mars", "FlipLR", "set"}, flip_lr);
	vr_bflag ({"Mars", "Grid", "set"}, grid);
	memset ((void *)&mv, 0, sizeof(mv));
	vr_bint ({"Mars", "MarsStats", "Seeing", "value"}, 0, mv.seeing);
	mv.flip_lr = flip_lr;
	mv.flip_tb = flip_tb;

	colors();
	setsize();
}

/* the colours and fonts, again when the user changed some (66; *_newres) */
void
MarsScene::colors ()
{
	/* m_init_gcs */
	uint32_t fg = vr_color ("marsColor"), bg = vr_color ("MarsBackground");
	pens[MA_FG].fg = fg;
	pens[MA_FG].bg = bg;
	pens[MA_BG].fg = bg;
	pens[MA_BG].bg = fg;
	pens[MA_ANNOT].fg = vr_color ("MarsAnnotColor");
	pens[MA_ANNOT].bg = bg;
	pens[MA_ANNOT].font = vr_font ("viewsFont");
	std::vector<uint32_t> reds = vr_ramp (fg, REDCOLORS);
	int nreds = (int)reds.size();
	mcolors.clear();
	if (nreds < REDCOLORS)
	    host_msg (0, "Wanted %d but only found %d colors for Mars.", REDCOLORS, nreds);
	for (int i = 0; i < REDCOLORS; i++)
	    mcolors.push_back (reds[(size_t)(nreds*i/REDCOLORS)]);
	if (!flip_tb)
	    swap_colors();
}

bool
MarsScene::load (std::string &err)
{
	std::string fn = std::string (getShareDir()) + "/auxil/marsmap.jpg";
	VRJpeg j;

	if (!vr_jpeg (fn, j, err))
	    return (false);
	/* make some sanity checks */
	if (j.w != MARS_IMW || j.h != MARS_IMH) {
	    char buf[128];
	    snprintf (buf, sizeof(buf), ":\nExpected %d x %d but found %d x %d", MARS_IMW, MARS_IMH, j.w, j.h);
	    err = fn + buf;
	    return (false);
	}
	/* convert colormap index to gray using SMPTE convention */
	for (unsigned char &p : j.pix)
	    p = (unsigned char)(.33*j.r[p] + .5*j.g[p] + .17*j.b[p]);
	mimage.swap (j.pix);

	fn = std::string (getShareDir()) + "/auxil/mars_db";
	FILE *fp = fopenh (fn.c_str(), "r");
	if (!fp) {
	    err = fn + ":\n" + syserrstr();
	    return (false);
	}
	mars_read_features (fp, feats);
	fclose (fp);
	host_msg (0, "Read %d features from mars_db", (int)feats.f.size());

	/* the toggles: their name is the first word of the type */
	typeset.clear();
	for (const MarsFeatureType &t : feats.t) {
	    std::string n;
	    for (const char *p = t.type; isalpha ((unsigned char)*p); p++)
		n += *p;
	    size_t i = typeset.size();
	    typeset.push_back (vr_flag ({"Mars", "MarsFeatures", "SRC", n, "set"}));
	    vr_bind ({"Mars", "MarsFeatures", "SRC", n, "set"}, [this, i] () { return (std::string (typeset[i] ? "True" : "False")); });
	}
	setselected();
	return (true);
}

void
MarsScene::setselected ()
{
	selected.clear();
	for (const MarsFeature &f : feats.f)
	    selected.push_back (typeset[(size_t)f.type]);
}

/* swap dark-bright color map.
 * this is used to keep mountains looking like mountains when flipping t/b */
void
MarsScene::swap_colors ()
{
	for (size_t i = 0; i < REDCOLORS/2; i++)
	    std::swap (mcolors[i], mcolors[REDCOLORS-1-i]);
}

void
MarsScene::setsize ()
{
	/* full size is IMH/(PI/2) because of wrapping cyl onto sphere */
	int fullsz = (int)(MARS_IMH/(PI/2));

	mv.winsz = halfsize ? fullsz/2 : fullsz;
}

void
MarsScene::stats (Now *np)
{
	mars_view_now (mv, np);
}

void
MarsScene::flipped (int tb)
{
	mv.flip_lr = flip_lr;
	mv.flip_tb = flip_tb;
	if (tb)
	    swap_colors();
}

void
MarsScene::redraw (int newim)
{
	noglass();
	if (main.width() <= 0 || main.height() <= 0 || mimage.empty())
	    return;
	if (newim || xim.size() != (size_t)mv.winsz*mv.winsz) {		/* mxim_setup */
	    std::vector<unsigned char> c;
	    mars_image (mv, mimage.data(), c, NULL);	/* 72: no progress: it never came to 100, "Working... 99%" stayed */
	    xim.resize (c.size());
	    for (size_t i = 0; i < c.size(); i++)
		xim[i] = c[i] ? mcolors[(size_t)(c[i]*REDCOLORS/256)] : pens[MA_BG].fg;
	}

	/* m_drawpm */
	MarsDrawIn in;
	DrawList dl;
	in.grid = grid;
	for (size_t i = 0; i < selected.size(); i++)
	    if (selected[i])
		in.selected.push_back ((int)i + 1);
	in.extents = [] (const char *s, int l, int *width, int *ascent, void *arg) {
	    XTextExtent e = XCanvas::textExtents (*(std::string *)arg, s, l);
	    *width = e.width;
	    *ascent = e.cascent;
	};
	in.extarg = &pens[MA_ANNOT].font;
	mars_describe (mv, feats, in, dl);
	dlw_paper (pens[MA_BG].fg);
	render (dl);
}

/* m_print */
void
MarsScene::print (PSOut &out)
{
	dlw_print (out, main, MARS_BORD, MARS_BORD, mv.winsz, mv.winsz, (int)(6.5*72), 1*72, [&] { redraw (1); });
	pscap_mars (out, xehost().now(), mainmodel().siteName(), mv);
}

void
MarsScene::addgrid ()
{
	DrawList dl;

	noglass();
	mars_describe_grid (mv, dl);
	render (dl);
}

void
MarsScene::hook (const DLOp &op, XCanvas &cv, void *arg)
{
	MarsScene *s = (MarsScene *)arg;

	if (op.hook == MA_HOOK_ANNOT)
	    annot_draw ("MarsMap", cv, [s] (double *lt, double *lg, int *xp, int *yp, int w2x, int) {	/* m_ano */
		int x, y;
		if (w2x) {
		    if (mars_ll2xy (s->mv, *lt, *lg, &x, &y) < 0)
			return (0);
		    *xp = mars_ix2xx (s->mv, x);
		    *yp = mars_iy2xy (s->mv, y);
		    return (1);
		}
		x = mars_xx2ix (s->mv, *xp);
		y = mars_xy2iy (s->mv, *yp);
		return (mars_xy2ll (s->mv, x, y, lt, lg) < 0 ? 0 : 1);
	    });
	else if (op.hook == MA_HOOK_IMAGE)
	    cv.putImage (s->pens[MA_FG], MARS_BORD, MARS_BORD, s->mv.winsz, s->mv.winsz, s->xim.data());
	else if (op.hook == MA_HOOK_PSPIXMAP)
	    dlw_pspixmap (cv, s->mv.winsz+2*MARS_BORD, s->mv.winsz+2*MARS_BORD, s->pens[MA_BG].fg, true);
}

void
MarsScene::render (const DrawList &dl)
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

bool
MarsScene::where (int x, int y, double *lt, double *lg) const
{
	return (mars_xy2ll (mv, mars_xx2ix (mv, x), mars_xy2iy (mv, y), lt, lg) == 0);
}

std::vector<std::string>
MarsScene::popup (int x, int y) const
{
	std::vector<std::string> l;
	double lt, lg;
	char buf[64];

	if (!where (x, y, &lt, &lg))
	    return (l);
	const MarsFeature *f = mars_close_feature (mv, feats, mars_xx2ix (mv, x), mars_xy2iy (mv, y));
	int prec = 3600;
	if (f) {
	    const char *type = feats.t[(size_t)f->type].type;
	    l.push_back (f->name);
	    l.push_back (std::string (type, strcspn (type, " ,-")));
	    snprintf (buf, sizeof(buf), "%.1f km", f->dia);
	    l.push_back (buf);
	    lt = f->lt;
	    lg = f->lg;
	    prec = 60;
	}
	fs_sexa (buf, raddeg(lt), 3, prec);
	l.push_back (std::string (buf) + " N");
	fs_sexa (buf, raddeg(lg), 3, prec);
	l.push_back (std::string (buf) + " W");
	return (l);
}
