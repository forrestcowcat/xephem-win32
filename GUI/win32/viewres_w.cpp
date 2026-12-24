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
/* viewres_w.cpp: see viewres_w.h.  52, requested by Forrest Cowcat. */

#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>
#include <map>
#include <memory>

#include "astro.h"
#include "host.h"
#include "ip.h"
#include "preferences.h"
#include "skydraw.h"
#include "xedata.h"
#include "drawlist_w.h"
#include "viewres_w.h"
#include "jpegread.h"

static ResDB *db;

void
vr_setdb (ResDB *d)
{
	db = d;
}

std::string
vr_res (const std::vector<std::string> &path, const char *def)
{
	std::vector<std::string> n = {"XEphem"};

	n.insert (n.end(), path.begin(), path.end());
	const char *v = db ? db->get (n, n) : NULL;
	return (v ? v : def);
}

int
vr_int (const std::vector<std::string> &path, int def)
{
	std::string v = vr_res (path);

	return (v.empty() ? def : atoi (v.c_str()));
}

/* Xt's String -> Boolean */
bool
vr_flag (const std::vector<std::string> &path)
{
	std::string v = vr_res (path);

	for (char &c : v)
	    c = (char)tolower ((unsigned char)c);
	return (v == "true" || v == "on" || v == "yes" || v == "1");
}

void
vr_setres (const std::vector<std::string> &path, const std::string &val)
{
	std::string s = "XEphem";

	/* as the Save dialog writes them: XEphem*Jupiter*Scale.value */
	for (size_t i = 0; i < path.size(); i++)
	    s += (i + 1 == path.size() ? "." : "*") + path[i];
	s += ": " + val;
	if (db)
	    db->putLine (s.c_str(), 1);
}

std::vector<VRBound> &
vr_bound ()
{
	static std::vector<VRBound> b;

	return (b);
}

void
vr_bind (const std::vector<std::string> &path, const std::function<std::string ()> &now)
{
	for (VRBound &b : vr_bound())
	    if (b.path == path) {
		b.now = now;
		return;
	    }
	vr_bound().push_back (VRBound {path, now, now()});
}

uint32_t
vr_color (const char *cname)
{
	const char *cval = xehost().getRes (cname, NULL);
	uint32_t p;

	if (cval && XCanvas::parseColor (cval, p))
	    return (p);
	if (!cval)
	    host_msg (0, "Can not find resource `%.80s' ... using White", cname);
	else
	    host_msg (0, "Can not XAlloc color `%.80s' ... using White", cval);
	return (0xffffff);
}

std::string
vr_font (const char *rn)
{
	const char *fn = xehost().getRes (rn, NULL);

	if (!fn) {
	    host_msg (0, "No resource `%s' .. using fixed", rn);
	    return ("fixed");
	}
	if (!XCanvas::font (fn).ok) {
	    host_msg (0, "No font `%s' for `%s' .. using fixed", fn, rn);
	    return ("fixed");
	}
	return (fn);
}

DLFont
vr_dlfont (const std::string &font)
{
	XFontInfo fi = XCanvas::font (font);
	DLFont f;

	f.cw = fi.maxWidth;
	f.ch = fi.maxAscent + fi.maxDescent;
	f.ascent = fi.ascent;
	return (f);
}

bool
vr_gif (const std::string &path, VRGif &g, std::string &err)
{
	FILE *fp = fopenh (path.c_str(), "rb");

	if (!fp) {
	    err = path + ":\n" + syserrstr();
	    return (false);
	}
	std::vector<unsigned char> raw;
	size_t n;
	unsigned char chunk[8192];
	while ((n = fread (chunk, 1, sizeof(chunk), fp)) > 0)
	    raw.insert (raw.end(), chunk, chunk + n);
	fclose (fp);
	if (!vr_gif (raw, g, err)) {
	    err = path + ":\n" + err;
	    return (false);
	}
	return (true);
}

bool
vr_gif (std::vector<unsigned char> &raw, VRGif &g, std::string &err)
{
	unsigned char r[256], gr[256], b[256], *pix;
	char buf[256];

	if (explodeGIF (raw.data(), (int)raw.size(), &g.w, &g.h, &pix, r, gr, b, buf) < 0) {
	    err = buf;
	    return (false);
	}
	g.pix.assign (pix, pix + (size_t)g.w*g.h);
	free (pix);
	/* gif2X: "don't be too fussy", five bits of each */
	for (int i = 0; i < 256; i++)
	    g.col[i] = ((uint32_t)((r[i] & 0xf8) | 7) << 16) | ((uint32_t)((gr[i] & 0xf8) | 7) << 8) |
							(uint32_t)((b[i] & 0xf8) | 7);
	return (true);
}

std::vector<uint32_t>
vr_ramp (uint32_t base, int n)
{
	std::vector<uint32_t> pix;
	double r, g, b, h, s, v;
	int nunique = 0;

	auto color = [&] (int i, int of) {
	    dlw_toRGB (h, s, v*i/(of-1), &r, &g, &b);
	    return ((uint32_t)((int)(r*65535) >> 8) << 16 | (uint32_t)((int)(g*65535) >> 8) << 8 |
						    (uint32_t)((int)(b*65535) >> 8));
	};
	dlw_toHSV (((base >> 16) & 255)/255., ((base >> 8) & 255)/255., (base & 255)/255., &h, &s, &v);
	for (int i = 0; i < n; i++)
	    pix.push_back (color (i, n));

	/* see how many are actually unique */
	for (int i = 0; i < n; i++) {
	    int j;
	    for (j = i+1; j < n; j++)
		if (pix[(size_t)i] == pix[(size_t)j])
		    break;
	    if (j == n)
		nunique++;
	}
	if (nunique < n) {
	    /* rebuild the ramp using just nunique entries */
	    pix.clear();
	    if (nunique <= 2)
		return {0, 1};
	    for (int i = 0; i < nunique; i++)
		pix.push_back (color (i, nunique));
	}
	return (pix);
}

std::vector<uint32_t>
vr_gray_ramp (void)
{
	return (vr_ramp (0xffffff, 30));	/* MAXGRAY */
}

bool
vr_jpeg (const std::string &path, VRJpeg &j, std::string &err)
{
	char why[256];
	FILE *fp = fopenh (path.c_str(), "rb");

	if (!fp) {
	    err = path + ":\n" + syserrstr();
	    return (false);
	}
	unsigned char *p = jpegRead (fp, &j.w, &j.h, j.r, j.g, j.b, why);
	fclose (fp);
	if (!p) {
	    err = path + ":\n" + why;
	    return (false);
	}
	j.pix.assign (p, p + (size_t)j.w*j.h);
	free (p);
	return (true);
}

void
VRGlass::show (XCanvas &cv, const std::vector<uint32_t> &img, int w, int h, int bord, int x, int y)
{
	const int SZ = 50, MAG = 2, N = SZ*MAG;		/* GLASSSZ, GLASSMAG */
	std::vector<uint32_t> g ((size_t)N*N);
	int xc = x - bord, yc = y - bord;
	XPen p;

	hide (cv);
	if (img.empty())
	    return;
	ux = std::max (x - N/2, 0);
	uy = std::max (y - N/2, 0);
	uw = std::min (x + N/2, cv.width()) - ux;
	uh = std::min (y + N/2, cv.height()) - uy;
	if (uw <= 0 || uh <= 0)
	    return;
	for (int j = 0; j < uh; j++)
	    for (int i = 0; i < uw; i++)
		under.push_back (cv.pixel (ux + i, uy + j));

	for (int gy = 0; gy < N; gy++)
	    for (int gx = 0; gx < N; gx++) {
		int sx = xc - SZ/2 + gx/MAG, sy = yc - SZ/2 + gy/MAG;
		g[(size_t)gy*N + gx] = sx < 0 || sx >= w || sy < 0 || sy >= h ? img[0] : img[(size_t)sy*w + sx];
	    }
	cv.putImage (p, x - N/2, y - N/2, N, N, g.data());
	/* kinda hard to tell boundry of glass so draw a line around it */
	p.fg = vr_color ("GlassBorderColor");
	cv.drawRectangle (p, x - N/2, y - N/2, N-1, N-1);
}

void
VRGlass::hide (XCanvas &cv)
{
	if (!under.empty())
	    cv.putImage (XPen(), ux, uy, uw, uh, under.data());
	under.clear();
}

/* make_objgcs, obj_pickgc: the colours of the resources, by object type and spectral class */
namespace {

const char *const plcolnames[] = {
    "mercuryColor", "venusColor", "marsColor", "jupiterColor", "saturnColor", "uranusColor",
    "neptuneColor", "plutoColor", "sunColor", "moonColor"
};
struct SpColor { char class_[2]; uint32_t p; };
struct ObjColors {
    uint32_t pl[10], solsys, other, esat;
    std::vector<SpColor> sp;
    std::string font;
    ObjColors ()
    {
	font = vr_font ("viewsFont");
	for (int i = 0; i < 10; i++)
	    pl[i] = vr_color (plcolnames[i]);
	solsys = vr_color ("solSysColor");
	other = vr_color ("otherObjColor");
	esat = vr_color ("satellitesColor");
	for (int i = 'A'; i <= 'Z'; i++)
	    for (int j = 0; j <= '9'; j = j ? j+1 : '0') {
		char res[16];
		uint32_t p;
		snprintf (res, sizeof(res), "starSpect%c%c", i, j);
		const char *v = xehost().getRes (res, NULL);
		if (v) {
		    if (!XCanvas::parseColor (v, p))
			p = 0xffffff;
		    sp.push_back (SpColor {{(char)i, (char)j}, p});
		}
	    }
    }
};

std::unique_ptr<ObjColors> objcols;

const ObjColors &
objcolors (void)
{
	if (!objcols)
	    objcols = std::make_unique<ObjColors>();
	return (*objcols);
}

} // namespace

/* obj_newres: the colours of the objects again, from the resources */
void
vr_newobjcolors (void)
{
	objcols.reset();
}

XPen
vr_objpen (Obj *op)
{
	const ObjColors &oc = objcolors();
	const std::vector<SpColor> &sp = oc.sp;
	XPen pen;

	pen.font = oc.font;
	if (is_type (op, PLANETM))
	    pen.fg = oc.pl[op->pl_code];	/* moons share parent color */
	else if (is_ssobj(op))
	    pen.fg = oc.solsys;
	else if (is_type (op, EARTHSATM))
	    pen.fg = oc.esat;
	else {
	    int l, u, m = 0, d = -1, nsp = (int)sp.size();

	    /* all but bonafide stars use "other" */
	    if (is_type (op, FIXEDM) && !strchr ("TBDMSV", op->f_class)) {
		pen.fg = oc.other;
		return (pen);
	    }

	    /* binary search for perfect match */
	    l = 0;
	    u = nsp - 1;
	    while (l <= u) {
		m = (l+u)/2;
		d = strncmp (sp[m].class_, op->f_spect, 2);
		if (d == 0)
		    break;
		if (d < 0)
		    l = m+1;
		else
		    u = m-1;
	    }

	    /* select perfect or +/- 1 if same first char */
	    pen.fg = 0xffffff;
	    if (nsp == 0)
		;
	    else if (d == 0 || op->f_spect[0] == sp[m].class_[0])
		pen.fg = sp[m].p;
	    else if (m > 0 && op->f_spect[0] == sp[m-1].class_[0])
		pen.fg = sp[m-1].p;
	    else if (m < nsp-1 && op->f_spect[0] == sp[m+1].class_[0])
		pen.fg = sp[m+1].p;
	    else if (op->f_spect[0])
		host_msg (0, "No color specified for %s class %c spectral class %.2s", op->o_name,
							    op->f_class, op->f_spect);
	}
	return (pen);
}

/* ps.cpp's doEllipse, the screen half */
void
vr_ellipse (XCanvas &cv, const XPen &gc, int fill, int x, int y, int a0, int w, int h, int a1, int a2)
{
	const int MAXEPTS = 50;
	double ca0 = cos(a0/64.0*PI/180.0);
	double sa0 = sin(a0/64.0*PI/180.0);
	double a = (double)w/2.0;
	double b = (double)h/2.0;
	std::vector<int> pt;
	int maxpt;

	if (a2 == 0)
	    return;
	if (a2 > 360*64)
	    a2 = 360*64;
	else if (a2 < -360*64)
	    a2 = -360*64;
	maxpt = abs (a2*MAXEPTS/(360*64));
	for (int i = 0; i < maxpt; i++) {
	    double theta = PI/180.0*(a1 + i*a2/(maxpt-1))/64.0;
	    double ex = a*cos(theta);
	    double ey = -b*sin(theta);
	    double xp =  ex*ca0 + ey*sa0;
	    double yp = -ex*sa0 + ey*ca0;
	    int px = (short)floor(xp + x + a + 0.5);
	    int py = (short)floor(yp + y + b + 0.5);
	    size_t n = pt.size();
	    if (n == 0 || pt[n-2] != px || pt[n-1] != py) {
		pt.push_back (px);
		pt.push_back (py);
	    }
	}
	if (fill)
	    cv.fillPolygon (gc, pt, 2 /* Convex */, 0);
	else
	    cv.drawLines (gc, pt, 0);
}

/* skyviewmenu5.cpp's sv_draw_hook, the steps object symbols use */
static void
obj_hook (const DLOp &op, XCanvas &cv, void *arg)
{
	std::vector<XPen> &pens = *(std::vector<XPen> *)arg;
	XPen &gc = pens[(size_t)op.d[0]];

	switch (op.hook) {
	case SVH_FG:
	    if ((int)op.d[1] == SVP_WHITE)
		gc.fg = 0xffffff;
	    else if ((int)op.d[1] == SVP_BLACK)
		gc.fg = 0;
	    else if ((int)op.d[1] == SVP_SKY)
		gc.fg = vr_color ("SkyColor");
	    break;
	case SVH_ELLIPSE:
	    {
		const std::vector<int> &e = op.pts;
		vr_ellipse (cv, gc, op.d[1] != 0, e[0], e[1], e[2], e[3], e[4], e[5], e[6]);
		if (e[6] != 0)
		    xps::ellipse (cv, gc, e.data(), op.d[1] != 0);
	    }
	    break;
	}
}

void
vr_draw_obj (XCanvas &cv, const VRObjView &ov, Obj *op, int x, int y, int diam)
{
	static SVObjCache cache;		/* sv_objcache */
	static std::vector<XPen> pens;		/* sv_gctab: by the pen's number */
	SVView v;
	SVDraw D;
	DrawList dl;
	int gc = -1;

	memset ((void *)&v, 0, sizeof(v));
	v.flip_tb = ov.flip_tb;
	v.flip_lr = ov.flip_lr;
	v.aa_mode = ov.aa_mode;
	v.cyl_proj = ov.cyl_proj;
	v.altdec = ov.altdec;
	v.azra = ov.azra;
	v.vfov = ov.vfov;
	v.hfov = ov.hfov;
	v.dfov = 0;
	v.w = ov.w;
	v.h = ov.h;
	memset ((void *)&D, 0, sizeof(D));
	D.dl = &dl;

	if (pens.empty())
	    pens.resize (SVG_NGCS);
	if (op) {
	    XPen p = vr_objpen (op);
	    size_t i;
	    for (i = SVG_NGCS; i < pens.size(); i++)
		if (pens[i].fg == p.fg)
		    break;
	    if (i == pens.size())
		pens.push_back (p);
	    gc = (int)i;
	}
	svd_draw_obj (cache, v, xehost().now(), D, gc, op, x, y, diam, 0);

	DLWTarget t;
	t.cv = &cv;
	t.pens = pens.data();
	t.lists = NULL;
	t.imgpix = NULL;
	t.imgbg = 0;
	t.hook = obj_hook;
	t.hookarg = &pens;
	dl_render_w (dl, t);
}

void
vr_sky_background (XCanvas &cv, PickList &picks, int planet, int fmag, double ra0, double dec0,
    double scale, double rad, int fliptb, int fliplr, ObjF *stars, int nstars)
{
	static int before[NOBJ];
	int w = cv.width(), h = cv.height();
	double cdec0 = cos(dec0);
	DBScan dbs;
	Obj *op;
	VRObjView v = {fliptb, !fliplr, 0, 1, dec0, ra0, h*scale, w*scale, w, h};

	if (!before[planet] && pref_get(PREF_EQUATORIAL) == PREF_GEO) {
	    before[planet] = 1;
	    host_msg (1, "Equatorial preference should probably be set to Topocentric");
	}

	/* scan the database and draw whatever is near */
	for (db_scaninit(&dbs, ALLM, stars, nstars); (op = db_scan (&dbs)) != NULL; ) {
	    double dra, ddec;
	    int dx, dy, x, y;
	    int diam;

	    if (is_planet (op, planet))
		continue;	/* we draw it elsewhere */

	    db_update (op);

	    /* find size, in pixels. */
	    diam = magdiam (fmag, 1, scale, get_mag(op), degrad(op->s_size/3600.0));
	    if (diam <= 0)
		continue;

	    /* find x/y location if it's in the general area */
	    dra = op->s_ra - ra0;	/* + E */
	    ddec = dec0 - op->s_dec;	/* + S */
	    if (fabs(ddec) > rad || delra(dra)*cdec0 > rad)
		continue;
	    dx = (int)(dra/scale);
	    dy = (int)(ddec/scale);
	    x = fliplr ? w/2-dx : w/2+dx;
	    y = fliptb ? h/2+dy : h/2-dy;

	    vr_draw_obj (cv, v, op, x, y, diam);
	    picks.v.push_back (PickObj {*op, x, y});
	}
	vr_draw_obj (cv, v, NULL, 0, 0, 0);	/* flush */
}

std::string
vr_timestamp (Now *np)
{
	char stamp[64];

	fs_timestamp (np, stamp);
	return (stamp);
}
