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
/* skyimage_w.cpp: see skyimage_w.h; the bodies are GUI/xephem/skyip.cpp's, skyfits.cpp's and
 * imregmenu.cpp's, with canvases for windows and fields for widgets.  62, requested by Forrest Cowcat.
 */

#include <ctype.h>
#include <fcntl.h>
#include <math.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include <algorithm>

#include "astro.h"
#include "fldstars_w.h"
#include "host.h"
#include "ip.h"
#include "fsmatch.h"
#include "preferences.h"
#include "skyscene_w.h"
#include "xedata.h"

#define	MMH		10	/* map marker height */
#define	MMW		5	/* map marker half-width */
#define	MONUHI		30	/* height of tallest monument, pixels */
#define	NTICKS		5	/* rough number of tick marks in plots */
#define	FOVMORE		1.1	/* size factor over diagonal for wcs fit */
#define	BORDER		8	/* edge to ignore looking for stars */
#define	MINGLSZ		3	/* anything smaller causes several grief */
#define	RSZ		5	/* search region for star, pixels */

static std::string
str (const char *fmt, ...)
{
	char b[2048];
	va_list ap;

	va_start (ap, fmt);
	vsnprintf (b, sizeof(b), fmt, ap);
	va_end (ap);
	return (b);
}

std::string
im_base (const std::string &p)
{
	size_t s = p.find_last_of ("/\\");
	return (s == std::string::npos ? p : p.substr (s + 1));
}

std::string
im_dssname (FImage *fip)
{
	double ra, dec;

	if (xy2RADec (fip, fip->sw/2.0, fip->sh/2.0, &ra, &dec) < 0) {
	    /* no headers! use time I guess */
	    time_t t0 = time (NULL);
	    struct tm *tp = gmtime (&t0);
	    return (str ("%04d%02d%02dT%02d%02d%02d.fts", tp->tm_year+1900, tp->tm_mon+1, tp->tm_mday, tp->tm_hour,
		tp->tm_min, tp->tm_sec));
	}
	ra = radhr(ra);
	dec = raddeg(dec);
	bool dneg = dec < 0;
	dec = fabs (dec);
	int rh = (int)floor(ra), rm = (int)floor((ra - rh)*60.0 + 0.5);
	if (rm == 60) {
	    if (++rh == 24)
		rh = 0;
	    rm = 0;
	}
	int dd = (int)floor(dec), dm = (int)floor((dec - dd)*60.0 + 0.5);
	if (dm == 60) {
	    dd++;
	    dm = 0;
	}
	return (str ("%02d%02d%c%02d%02d.fts", rh, rm, dneg ? '-' : '+', dd, dm));
}

SkyImage::SkyImage ()
{
	memset ((void *)&fim, 0, sizeof(fim));
	memset (&im, 0, sizeof(im));
	memset ((void *)&C, 0, sizeof(C));
	memset (&newstar, 0, sizeof(newstar));
	memset (&refstar, 0, sizeof(refstar));
	memset (&s0, 0, sizeof(s0));
	memset (&s1, 0, sizeof(s1));
	initFImage (&fim);
	gray = vr_gray_ramp();
	C.ngray = (int)gray.size();
	vr_bflag ({"SkyIP", "Contrast", "Reverse", "set"}, C.want_inv);
	vr_bint ({"SkyIP", "GammaScale", "value"}, 75, C.gamma);
	vr_bflag ({"SkyIP", "Slice", "FullScale", "set"}, slmax);

	auto radio = [] (const char *box, const int *v, int n, const char *fmt, int &g) {
	    for (int i = n; --i >= 0; ) {
		std::string t = str (fmt, v[i], v[i]);
		if (vr_flag ({"SkyIP", "Glass", box, t, "set"}))
		    g = v[i];
	    }
	    for (int i = 0; i < n; i++)
		vr_bpick ({"SkyIP", "Glass", box, str (fmt, v[i], v[i]), "set"}, g, v[i]);
	};
	static const int mags[] = {1, 2, 4, 8}, szs[] = {16, 32, 64, 128};
	glassmag = 2;
	glasssz = 64;
	radio ("Mag", mags, 4, "%dx", glassmag);
	radio ("Size", szs, 4, "%dx%d", glasssz);
	vr_bflag ({"SkyIP", "Glass", "Plot", "Row", "set"}, glrow);
	vr_bflag ({"SkyIP", "Glass", "Plot", "Column", "set"}, glcol);
	vr_bres ({"SkyIP", "Gaussian", "RefMag", "value"}, "0", refmag);

	static const struct { const char *label, *kwtip, *vtip, *res; } w[WCS_N] = {
	    {"RA, H:M:S", "FITS field for Center RA", "Center RA", "RA"},
	    {"Dec, D:M:S", "FITS field for Center Dec", "Center Dec", "Dec"},
	    {"\260/Pixel right", "FITS field for sky step right", "Sky angle right, degrees per pixel", "StepRight"},
	    {"\260/Pixel up", "FITS field for sky step up", "Sky angle up, degrees per pixel", "StepUp"},
	    {"Rotate \260EofN", "FITS field for rotation", "Image rotation", "Rotation"}};
	for (int i = 0; i < WCS_N; i++) {
	    std::string f = std::string (w[i].res) + "Field";
	    seed[i] = Seed {w[i].label, w[i].kwtip, w[i].vtip, w[i].res, vr_res ({"WCS", f, "value"}), vr_res ({"WCS", w[i].res, "value"})};
	    vr_bind ({"WCS", f, "value"}, [this, i] () { return (seed[i].kw); });
	    vr_bind ({"WCS", w[i].res, "value"}, [this, i] () { return (seed[i].v); });
	}
	vr_bres ({"WCS", "BurnedOut", "value"}, "", burnt);
	vr_bres ({"WCS", "SNR", "value"}, "", snr);
	vr_bres ({"WCS", "BestAcc", "value"}, "", bsep);
	vr_bres ({"WCS", "WorstAcc", "value"}, "", wsep);

	colors();
	for (int i = 0; i < 4; i++)
	    regtxt[i] = i & 1 ? "Star 2 at" : "Star 1 at";
}

/* the colours, again when the user changed some (66; si_newres) */
void
SkyImage::colors ()
{
	/* mkGCs */
	imbg_p = vr_color ("GraphBGColor");
	img_p = vr_color ("ImGridColor");
	imc1_p = vr_color ("ImPlotColor1");
	imc2_p = vr_color ("ImPlotColor2");
	imc3_p = vr_color ("ImPlotColor3");
	glass_p = vr_color ("GlassBorderColor");
}

SkyImage::~SkyImage ()
{
	off();
	free (C.histo);
	free (C.colormap);
}

/* discard any current FITS image */
void
SkyImage::off ()
{
	if (ok) {
	    resetFImage (&fim);
	    ok = false;
	    serial++;
	}
	im.fip = NULL;
}

/* build pm from fim with the given size, flipping and zoom info, using the current colormap (si_newPixmap) */
void
SkyImage::newPixmap (int w, int h, int lr, int tb, ZM_Undo *zp, int nz)
{
	const CamPix *ip = (const CamPix *)fim.image;

	if (!ok || w <= 0 || h <= 0)
	    return;

	/* decide magnification and offsets */
	im.fip = &fim;
	sic_chooseMag (im, w, h, lr, tb, zp, nz);

	/* fill image via gray map and allow for flipping, centering, monument.
	 * use fast/clean nearest-neighbor interpolation. */
	if (!im.elf)
	    lr = !lr;
	if (!im.nup)
	    tb = !tb;
	int dpix = C.h_maxi - C.h_mini;
	bool wantmonu = monument && dpix > 0;
	std::vector<uint32_t> px ((size_t)w*(size_t)h);
	std::vector<uint32_t> lut ((size_t)C.ngray);
	for (int i = 0; i < C.ngray; i++)
	    lut[(size_t)i] = gray[(size_t)(C.want_inv ? C.ngray-1 - i : i)];
	for (int y = 0; y < h; y++) {
	    int flipy = tb ? h-y-1 : y;
	    const CamPix *rowp = &ip[fim.sw*((int)(flipy/im.fmag+im.fyimoff+.5))];
	    for (int x = 0; x < w; x++) {
		int flipx = lr ? w-x-1 : x;
		int p = rowp[(int)(flipx/im.fmag+im.fximoff+.5)];
		uint32_t xp = lut[(size_t)C.colormap[p]];
		px[(size_t)y*(size_t)w + (size_t)x] = xp;
		if (wantmonu) {
		    int zmax = (int)(MONUHI*im.fmag*(p-C.h_mini)/dpix);
		    for (int z = 1; z < zmax && z <= y; z++)
			px[(size_t)(y-z)*(size_t)w + (size_t)x] = xp;
		}
	    }
	}
	if (pm.width() != w || pm.height() != h)
	    pm.resize (w, h);
	pm.putImage (XPen(), 0, 0, w, h, px.data());
}

/* set nup and elf from fim */
void
SkyImage::ne ()
{
	double ra1, dec1, ra2, dec2;

	/* compare upper left corner to center */
	if (xy2RADec (&fim, fim.sw/2.0, fim.sh/2.0, &ra1, &dec1) < 0) {
	    im.nup = im.elf = 1;	/* good as any */
	    return;
	}
	(void) xy2RADec (&fim, 0.0, 0.0, &ra2, &dec2);
	im.nup = (dec2 > dec1);
	im.elf = (ra2 > ra1);
}

/* fip becomes fim (its memory too); autocon: whether contrast is set automatically */
void
SkyImage::install (FImage *fip, const std::string &fn, int autocon)
{
	double eq;

	/* EQUINOX is preferred, but we'll accept EPOCH in a pinch */
	if (getRealFITS (fip, "EQUINOX", &eq) < 0) {
	    if (getRealFITS (fip, "EPOCH", &eq) < 0)
		setRealFITS (fip, "EQUINOX", 2000.0, 10, "Faked");
	    else
		setRealFITS (fip, "EQUINOX", eq, 10, "Copied from EPOCH");
	}

	resetFImage (&fim);
	fim = *fip;
	ok = true;
	serial++;
	im.fip = &fim;
	name = im_base (fn);

	/* si_newImage */
	sic_wholeStats (C, &fim);
	sic_build_histo (C, &fim);
	C.gamma_set = C.inv_set = 0;
	if (autocon)
	    sic_defContrast (C, &fim);
	recolor();
	ne();
	hasobs = imt_fitsObs (&fim, &obsmjd) == 0;
}

void
SkyImage::setContrast ()
{
	/* lo>hi will imply reverse video */
	setIntFITS (&fim, sic_lopixkw, C.want_inv ? C.hipix : C.lopix, "XEphem: Pixel at low LUT end");
	setIntFITS (&fim, sic_hipixkw, C.want_inv ? C.lopix : C.hipix, "XEphem: Pixel at hi LUT end");
	setRealFITS (&fim, sic_gammakw, C.gamma/100., 4, "XEphem: LUT gamma value");
}

std::string
SkyImage::header () const
{
	std::string t;

	if (!ok)
	    return (t);
	for (int i = 0; i < fim.nvar; i++)
	    t += std::string (fim.var[i], strnlen (fim.var[i], FITS_HCOLS)) + "\n";
	return (t + "END");
}

std::string
SkyImage::stats (int columns) const
{
	if (!ok)
	    return ("");
	std::string center = str ("%s %dW x %dH", name.c_str(), fim.sw, fim.sh);

	return (str ("%*s%s\n   Max: %5d    at:%4d,%4d\n   Min: %5d  Mean: %8.1f\nMedian: %5d StDev: %8.1f",
	    std::max ((columns - (int)center.size())/2, 0), "", center.c_str(), C.wims.max, C.wims.maxatx, C.wims.maxaty,
	    C.wims.min, C.wims.mean, C.wims.median, C.wims.std));
}

void
SkyImage::contrast (void (*f) (SIContrast &))
{
	C.gamma_set = C.inv_set = 0;
	(*f) (C);
	recolor();
}

/* draw histogram, and the lo/hi markers.  we stretch and only show from h_mini .. h_maxi */
void
SkyImage::drawHistogram (XCanvas &cv) const
{
	const int wid = cv.width(), hei = cv.height();
	XPen gc;

	if (wid <= 0 || hei <= 0)
	    return;
	gc.fg = imbg_p;
	cv.fillRectangle (gc, 0, 0, wid, hei);
	if (!ok || !C.histo || C.h_maxi <= C.h_mini)
	    return;

	/* a curve over the pixel values: the largest value of v[] in each x, as y = hei-1 - p*(hei-1)/peak */
	auto curve = [&] (auto v, int peak, bool inside) {
	    std::vector<int> pts;		/* points, x and y */
	    auto flush = [&] () {
		if (pts.size() > 2)
		    cv.drawLines (gc, pts, 0);
	    };
	    for (int x = 0; x < wid; x++) {
		/* find lo and hi pixel values binned into this x */
		int l = histPixel (x, wid), h = histPixel (x + 1, wid), p = 0;
		if (inside && (h < C.lopix || l > C.hipix))
		    continue;
		h = std::min (h, MAXCAMPIX);
		for (int i = l; i < h; i++)
		    p = std::max (p, v (i));
		int y = hei-1 - (int)((long long)p*(hei-1)/peak);
		/* add another line segment if its y changes */
		if (pts.empty() || y != pts.back() || x == wid-1) {
		    pts.push_back (x);
		    pts.push_back (y);
		}
		if (pts.size() == 100) {	/* MAXPTS */
		    flush();
		    pts.erase (pts.begin(), pts.end() - 2);
		}
	    }
	    flush();
	};
	gc.fg = imc1_p;
	if (C.histo[C.h_peaki] > 0)
	    curve ([&] (int i) { return (C.histo[i]); }, C.histo[C.h_peaki], false);
	/* then overlay with the colormap within the lo/hi */
	gc.fg = imc2_p;
	curve ([&] (int i) { return ((int)C.colormap[i]); }, C.ngray-1, true);

	/* add the indicators */
	gc.fg = imc3_p;
	for (int p : {C.lopix, C.hipix}) {
	    int x = (int)((long long)(p - C.h_mini)*wid/(C.h_maxi - C.h_mini));
	    cv.fillPolygon (gc, {x-MMW, 0, x, MMH, x+MMW, 0}, 2, 0);	/* Convex */
	}
}

/* fill glass with a glasssz (screen pixels) view of pm centered at xc,yc.  take care at the edges. */
void
SkyImage::fillGlass (int xc, int yc)
{
	const int isz = glasssz/glassmag;	/* size of patch image */
	const int fpmw = pm.width(), fpmh = pm.height();

	if (glass.size() != (size_t)glasssz*(size_t)glasssz)
	    glass.assign ((size_t)glasssz*(size_t)glasssz, 0);
	auto at = [&] (int x, int y) -> uint32_t & { return (glass[(size_t)y*(size_t)glasssz + (size_t)x]); };

	/* get mag patch from pixmap and save in LR corner of glass image */
	const int o = glasssz-isz;
	for (int y = 0; y < isz; y++)
	    for (int x = 0; x < isz; x++) {
		int sx = xc-isz/2 + x, sy = yc-isz/2 + y;
		if (sx >= 0 && sx < fpmw && sy >= 0 && sy < fpmh)
		    at (o+x, o+y) = pm.pixel (sx, sy) & 0xffffff;
	    }

	/* spread patch out into entire glass in place */
	for (int gy = 0; gy < glasssz; gy += glassmag)
	    for (int gx = 0; gx < glasssz; gx += glassmag) {
		uint32_t p = at (o+gx/glassmag, o+gy/glassmag);
		for (int y = 0; y < glassmag; y++)
		    for (int x = 0; x < glassmag; x++)
			at (gx+x, gy+y) = p;
	    }
}

/* return size of glass in whole image pixels, rounded up */
int
SkyImage::glimsz () const
{
	int proper = (int)ceil(glasssz/glassmag/im.fmag);
	return (proper >= MINGLSZ ? proper : MINGLSZ);
}

/* draw a nice labeled graph (drawGraphGrid) */
void
SkyImage::grid (XCanvas &cv, double xmin, double xmax, double ymin, double ymax) const
{
	const int ww = cv.width(), wh = cv.height();
	double ticks[NTICKS+2];		/* see tickmarks() */
	std::vector<int> xs;
	XPen gc;

	/* erase to background */
	gc.fg = imbg_p;
	cv.fillRectangle (gc, 0, 0, ww, wh);
	gc.fg = img_p;

	/* horizontal */
	int nticks = tickmarks (ymin, ymax, NTICKS, ticks);
	for (int i = 0; i < nticks; i++) {
	    int y = wh - (int)(wh*(ticks[i]-ymin)/(ymax-ymin));
	    if (y < 0 || y > wh)
		continue;
	    xs.insert (xs.end(), {0, y, ww, y});
	    std::string b = str ("%.0f", ticks[i]);
	    cv.drawString (gc, 2, y-1, b.c_str(), (int)b.size());
	}

	/* vertical */
	nticks = tickmarks (xmin, xmax, NTICKS, ticks);
	for (int i = 0; i < nticks; i++) {
	    int x = (int)(ww*(ticks[i]-xmin)/(xmax-xmin));
	    if (x < 0 || x > ww)
		continue;
	    xs.insert (xs.end(), {x, 0, x, wh});
	    std::string b = str ("%.0f", ticks[i]);
	    cv.drawString (gc, x+1, wh-1, b.c_str(), (int)b.size());
	}
	cv.drawSegments (gc, xs);
}

/* plot a run of n pixels from im0, step apart, whose first index is i0 of max along that direction */
static void
plotRun (XCanvas &cv, const XPen &gc, const CamPix *im0, int step, int i0, int n, int max, double bot, double top)
{
	const int daw = cv.width(), dah = cv.height(), divs = n-1;
	std::vector<int> xps;

	for (int i = 0; i < n; i++)
	    if (i + i0 >= 0 && i + i0 < max) {
		CamPix p = im0[i*step];
		int y = (int)(dah - dah*(p-bot)/(top-bot));
		xps.insert (xps.end(), {i*daw/divs - daw/divs/2, y, (i+1)*daw/divs - daw/divs/2, y});
	    }
	if (xps.size() > 2)
	    cv.drawLines (gc, xps, 0);
}

/* plot central row of region r, already clamped; rx and rw are its original rx and rw */
void
SkyImage::drawGlassRow (XCanvas &cv, const ImRegion &r, int rx, int rw) const
{
	XPen gc;

	if (cv.width() <= 0 || cv.height() <= 0 || rw < 2)
	    return;
	grid (cv, rx, rx + rw-1, C.h_mini, C.h_maxi);
	gc.fg = imc1_p;
	plotRun (cv, gc, r.im + (r.ry+r.rh/2)*r.iw + rx, 1, rx, rw, r.iw, C.h_mini, C.h_maxi);
}

void
SkyImage::drawGlassCol (XCanvas &cv, const ImRegion &r, int ry, int rh) const
{
	XPen gc;

	if (cv.width() <= 0 || cv.height() <= 0 || rh < 2)
	    return;
	grid (cv, ry, ry + rh-1, C.h_mini, C.h_maxi);
	gc.fg = imc1_p;
	/* the original starts at the clamped rp->ry and yet counts from ry: the same unless it was clamped */
	plotRun (cv, gc, r.im + ry*r.iw + r.rx + r.rw/2, r.iw, ry, rh, r.ih, C.h_mini, C.h_maxi);
}

/* ---------------- the WCS solver's fields ---------------- */

/* get name of FITS field and load its value for given solver entry */
int
SkyImage::setWCSField (int i, std::string &msg)
{
	Seed &s = seed[i];
	char valu[100];
	double dvalu;

	if (s.kw.empty() || s.kw.back() == ' ') {
	    msg = std::string ("Please specify ") + s.kwtip;
	    return (-1);
	}

	/* relax need for user to type in upper case */
	for (char &c : s.kw)
	    c = (char)toupper ((unsigned char)c);

	/* get from FITS header and copy to our value field */
	if (getStringFITS (&fim, s.kw.c_str(), valu) == 0)
	    s.v = valu;
	else if (getRealFITS (&fim, s.kw.c_str(), &dvalu) == 0)
	    s.v = str ("%g", dvalu);
	else {
	    msg = "Header does not contain a field named '" + s.kw + "'";
	    return (-1);
	}
	return (0);
}

int
SkyImage::getWCSSeed (int i, double *vp) const
{
	const Seed &s = seed[i];
	double v;

	if (f_scansexa (s.v.c_str(), &v) < 0) {
	    host_msg (1, "Missing or ill-formed format for %s", s.label);
	    return (-1);
	}
	if ((i == WCS_RSCALE || i == WCS_USCALE) && v == 0) {
	    host_msg (1, "Missing or 0 for %s", s.label);
	    return (-1);
	}
	*vp = i == WCS_RA ? hrrad(v) : degrad(v);
	return (0);
}

int
SkyImage::initSolverFields ()
{
	std::string msg;
	int all = 1;

	for (int i = 0; i < WCS_N; i++)
	    if (setWCSField (i, msg) < 0)
		all = 0;
	return (all);
}

/* ---------------- the image on the map ---------------- */

/* install fip as the current image and display it (sf_newFITS, si_newfim, si_newImage).
 * N.B. fip's memory is made persistent, do not reset on return.
 * autocon: whether contrast and WCS are set automatically. */
void
SkyScene::im_new (FImage *fip, const std::string &name, int autocon)
{
	double ra, dec;

	/* we support 8 bit images by converting them to 16 */
	if (fip->bitpix == 8) {
	    int n = fip->totbytes;
	    unsigned char *p = (unsigned char *) realloc (fip->image, (size_t)n*2);
	    if (!p) {
		host_msg (1, "Could not realloc %d for pixels", n*2);
		resetFImage (fip);
		return;
	    }
	    for (int i = n-1; i >= 0; --i)
		((unsigned short *)p)[i] = (unsigned short)(256*p[i]);
	    fip->totbytes = n*2;
	    fip->image = (char *)p;
	    fip->bitpix = 16;
	    setIntFITS (fip, "BITPIX", 16, "Bits per pixel");
	}

	xehost().busy (1);
	img.install (fip, name, autocon);

	/* if find seed values but no WCS run solver, else just display */
	if (autocon && img.initSolverFields() && xy2RADec (&img.fim, 0, 0, &ra, &dec) < 0)
	    im_wcsMatch();
	else
	    im_newFITS();
	xehost().busy (0);
}

/* read a FITS file (sf_readFile); false: it has said why */
bool
SkyScene::im_read (const std::string &fn)
{
	char buf[1024];
	FImage f;
	int fd = openh (fn.c_str(), O_RDONLY);

	if (fd < 0) {
	    host_msg (1, "%s: %s", fn.c_str(), syserrstr());
	    return (false);
	}
	int r = readFITS (fd, &f, buf);
	close (fd);
	if (r < 0) {
	    host_msg (1, "%s: %s", fn.c_str(), buf);
	    return (false);
	}
	im_new (&f, fn, 1);
	return (true);
}

/* write it (save_file) */
bool
SkyScene::im_write (const std::string &fn)
{
	char buf[1024];

	if (!img.ok) {
	    host_msg (1, "No current FITS file to save");
	    return (false);
	}
	int fd = openh (fn.c_str(), O_CREAT|O_WRONLY|O_TRUNC, 0666);
	if (fd < 0) {
	    host_msg (1, "%s: %s", fn.c_str(), syserrstr());
	    return (false);
	}
	img.setContrast();
	int r = writeFITS (fd, &img.fim, buf, 1);
	close (fd);
	if (r < 0) {
	    host_msg (1, "%s: %s", fn.c_str(), buf);
	    return (false);
	}
	return (true);
}

/* display a new FITS image (sv_newFITS) */
void
SkyScene::im_newFITS ()
{
	double ra, dec;

	/* set loc and size .. if have WCS fields */
	if (xy2RADec (&img.fim, img.fim.sw/2.0, img.fim.sh/2.0, &ra, &dec) == 0) {
	    /* !aa_mode and sph_proj.  N.B. do this before calling set_scale(). */
	    aa_mode = 0;
	    cyl_proj = 0;

	    /* set aim scales */
	    sv_altdec = dec;
	    set_scale (ALTDEC_S, 1);
	    sv_azra = ra;
	    set_scale (AZRA_S, 1);

	    im_setFOV();
	}

	/* discard zooms */
	zm_noundo();

	/* let's have a look! */
	im_show();
}

/* display an image whose aim and scale have already been set (sv_dspFITS) */
void
SkyScene::im_show ()
{
	im_pixmap (true);
	all();
}

void
SkyScene::im_pixmap (bool zoomed)
{
	img.newPixmap (sv_w, sv_h, flip_lr, flip_tb, zoomed ? zm_undo.data() : NULL, zoomed ? (int)zm_cundo : 0);
}

/* set FOV scales to current /image/ display.  mimic newPixmap's cropping behavior (setImFOVScales). */
void
SkyScene::im_setFOV ()
{
	FImage *fip = &img.fim;
	double ra1, dec1, ra2, dec2, cvfov, vfov;

	/* use image height -- not critical to be exact */
	if (xy2RADec (fip, fip->sw/2.0, 0.0, &ra1, &dec1) == 0) {
	    (void) xy2RADec (fip, fip->sw/2.0, fip->sh-1, &ra2, &dec2);
	    solve_sphere (ra2-ra1, PI/2-dec1, sin(dec2), cos(dec2), &cvfov, 0);
	    vfov = acos (cvfov);
	    if (sv_h*fip->sw < sv_w*fip->sh)
		vfov *= (double)sv_h/sv_w;
	    set_fov (vfov);
	    set_scale (FOV_S, 1);
	}
}

/* draw a circle of radius rad on win over image coords ix/iy (sv_drawimdot) */
void
SkyScene::im_dot (double ix, double iy, int rad, int color)
{
	const uint32_t colrs[] = {eq_p, cnsfig_p, grid_p};
	int wx, wy;

	if (!img.ok)
	    return;
	svv_im2win (img.im, ix, iy, sv_w, sv_h, &wx, &wy);
	if (flip_lr)
	    wx = sv_w - 1 - wx;
	if (flip_tb)
	    wy = sv_h - 1 - wy;
	XPen gc;
	gc.fg = colrs[color % 3];
	rad = std::max (rad, 1);		/* friendly clamp */
	win.drawArc (gc, wx-rad, wy-rad, 2*rad, 2*rad, 0, 360*64);
}

/* walk gradient to brightest pixel (si_findSnap) */
void
SkyScene::im_snap (int wx, int wy, int *sxp, int *syp)
{
	double ix, iy;
	int bx, by, fx, fy;
	ImRegion r;

	*sxp = wx;
	*syp = wy;
	if (!img.ok)
	    return;
	svv_win2im (view(), wx, wy, &ix, &iy);
	r.im = (CamPix *)img.fim.image;
	r.iw = img.fim.sw;
	r.ih = img.fim.sh;
	r.rx = (int)(ix + .5);
	r.ry = (int)(iy + .5);
	r.rw = r.rh = 1;
	brightWalk (&r, NULL, &bx, &by);
	svv_im2win (img.im, bx, by, sv_w, sv_h, &fx, &fy);
	*sxp = flip_lr ? sv_w - 1 - fx : fx;
	*syp = flip_tb ? sv_h - 1 - fy : fy;
}

/* the magnifying glass at [sx,sy]; first: it has just been pressed (si_doGlass) */
void
SkyScene::im_glass (bool first, int sx, int sy, bool stats)
{
	const int g = img.glasssz, h = g/2;

	if (!img.ok)
	    return;
	/* put back what it covered: the image, without what is drawn on it */
	if (!first && gl_on)
	    win.copyArea (XPen(), img.pm, gl_x - gl_h, gl_y - gl_h, 2*gl_h, 2*gl_h, gl_x - gl_h, gl_y - gl_h);
	img.fillGlass (sx, sy);
	win.putImage (XPen(), sx-h, sy-h, g, g, img.glass.data());
	gl_x = sx;
	gl_y = sy;
	gl_h = h;
	gl_on = true;

	/* kinda hard to tell boundry of glass so draw a line around it */
	XPen gc;
	gc.fg = img.glass_p;
	win.drawRectangle (gc, sx-h, sy-h, g-1, g-1);
	if (!stats)
	    return;

	/* find glass region */
	double gix, giy;
	const int gsz = img.glimsz();
	ImRegion r;
	svv_win2im (view(), sx, sy, &gix, &giy);
	int cx = (int)(gix + .5), cy = (int)(giy + .5);
	r.im = (CamPix *)img.fim.image;
	r.iw = img.fim.sw;
	r.ih = img.fim.sh;
	r.rx = cx - gsz/2;
	r.ry = cy - gsz/2;
	r.rw = r.rh = gsz;
	if (clampRegion (&r) < 0 || cx < 0 || cy < 0 || cx >= r.iw || cy >= r.ih)
	    return;

	/* print stats (printGlassStats) */
	ImStats t;
	regionStats (&r, &t);
	img.glasstxt = str ("        %3dW x %dH\nCenter: %5d @:%6.1f,%6.1f\n   Max: %5d @:%4d.0,%4d.0\n   Min: %5d  Mean: %8.1f\nMedian: %5d StDev: %8.1f",
	    r.rw, r.rh, r.im[cy*r.iw + cx], gix, giy, t.max, t.maxatx, t.maxaty, t.min, t.mean, t.median, t.std);

	/* plot desired crosssection through center of glass */
	if (img.glrow)
	    img.drawGlassRow (img.glrowcv, r, cx - gsz/2, gsz);
	if (img.glcol)
	    img.drawGlassCol (img.glcolcv, r, cy - gsz/2, gsz);
	img.ntxt++;
}

/* the cross-sectional slice (si_doSlice): -1 new, 0 erase, 1 draw */
void
SkyScene::im_slice (int state, int wx, int wy)
{
	XPen x;

	if (!img.ok)
	    return;
	x.function = 6;		/* GXxor */
	x.fg = img.imc2_p;
	if (state < 0) {
	    sl_x0 = sl_x1 = wx;
	    sl_y0 = sl_y1 = wy;
	} else if (state == 0)
	    win.drawLine (x, sl_x0, sl_y0, sl_x1, sl_y1);
	else {
	    win.drawLine (x, sl_x0, sl_y0, wx, wy);
	    sl_x1 = wx;
	    sl_y1 = wy;
	    im_drawSlice();
	}
}

/* draw pixels along the slice (drawSlice) */
void
SkyScene::im_drawSlice ()
{
	XCanvas &cv = img.slicecv;
	const CamPix *ip = (const CamPix *)img.fim.image;
	const int w = cv.width(), hh = cv.height();
	const double len = sqrt(sqr((double)(sl_x1-sl_x0))+sqr((double)(sl_y1-sl_y0)))/img.im.fmag;
	const int h = img.slmax ? img.C.h_maxi : img.C.hipix, l = img.slmax ? img.C.h_mini : img.C.lopix;

	if (len == 0 || w <= 0 || hh <= 0 || h <= l)
	    return;
	std::vector<int> xp;
	for (int i = 0; i < w; i++) {
	    double ix, iy;
	    svv_win2im (view(), sl_x0 + i*(sl_x1-sl_x0)/w, sl_y0 + i*(sl_y1-sl_y0)/w, &ix, &iy);
	    int p = ip[(int)(img.fim.sw*(int)(iy + .5) + ix + .5)];
	    xp.push_back (i);
	    xp.push_back (hh - (int)((long long)hh*(p-l)/(h-l)));	/* +y is down */
	}
	img.grid (cv, 0.0, len, l, h);
	XPen gc;
	gc.fg = img.imc1_p;
	cv.drawLines (gc, xp, 0);
	img.ntxt++;
}

/* measure the star at image coords [ix,iy] and show it (imPhotom) */
void
SkyScene::im_photom (double ix, double iy)
{
	char rastr[32], decstr[32];
	std::string vf, hf, magstr;
	double ra, dec, mag, merr;
	ImRegion r;

	if (!img.ok)
	    return;

	/* get star here */
	const int len = img.glimsz(), back = len/2;
	r.im = (CamPix *)img.fim.image;
	r.iw = img.fim.sw;
	r.ih = img.fim.sh;
	r.rx = (int)(ix + .5) - back;
	r.ry = (int)(iy + .5) - back;
	r.rw = r.rh = len;
	if (clampRegion (&r) < 0)
	    return;
	img.ntxt++;
	if (getStar (&r, &img.newstar) < 0) {
	    /* blank out if trouble */
	    XPen gc;
	    gc.fg = img.imbg_p;
	    if (img.glrow)
		img.glrowcv.fillRectangle (gc, 0, 0, img.glrowcv.width(), img.glrowcv.height());
	    if (img.glcol)
		img.glcolcv.fillRectangle (gc, 0, 0, img.glcolcv.width(), img.glcolcv.height());
	    img.phtxt.clear();
	    return;
	}
	img.newstarok = true;
	const Star &s = img.newstar;
	im_dot (s.x, s.y, 5, 1);

	/* find magnitude compared to reference.
	 * if no current reference, then use this one. */
	if (!img.refstarok) {
	    img.refstar = s;
	    img.refstarok = true;
	}
	if (cmpStars (&img.refstar, &img.newstar, &mag, &merr) == 0)
	    magstr = str ("%6.2f \261%6.2f", mag + atof (img.refmag.c_str()), merr);	/* add user's reference value */

	/* print stats of peak */
	double hfwhm = s.hg.s*FWHMSIG, vfwhm = s.vg.s*FWHMSIG;
	if (xy2RADec (&img.fim, s.x, s.y, &ra, &dec) == 0) {
	    fs_sexa (rastr, radhr(ra), 2, 360000);
	    fs_sexa (decstr, raddeg(dec), 3, 36000);
	    hf = str ("%5.1f\"", fabs(hfwhm*img.fim.xinc*3600.));
	    vf = str ("%5.1f\"", fabs(vfwhm*img.fim.yinc*3600.));
	} else {
	    decstr[0] = '\0';
	    strcpy (rastr, " (No WCS)");
	}
	img.phtxt = str ("Mag: %s\n  X: %6.1f  RA:  %s\n  Y: %6.1f Dec: %s\nXFWHM:%4.1fp%6s Base:%6.0f\nYFWHM:%4.1fp%6s Peak:%6.0f",
	    magstr.c_str(), s.x, rastr, s.y, decstr, hfwhm, hf.c_str(), s.hg.B, vfwhm, vf.c_str(), s.hg.B+s.hg.A);
}

/* the star at the given image coords is the new reference, of magnitude mag (si_setPhotomRef) */
void
SkyScene::im_setRef (double ix, double iy, double mag)
{
	img.refmag = str ("%.2f", mag);
	img.refstarok = false;		/* force new refstar, compute and mark */
	im_photom (ix, iy);
	all();				/* erase */
	im_dot (ix, iy, 5, 0);
}

/* stats of the box being drawn (si_doROI) */
void
SkyScene::im_roi ()
{
	double ix, iy;
	ImRegion r;

	if (!img.ok)
	    return;
	r.im = (CamPix *)img.fim.image;
	r.iw = img.fim.sw;
	r.ih = img.fim.sh;

	/* find image coords at each corner */
	svv_win2im (view(), wzm.x0, wzm.y0, &ix, &iy);
	r.rx = (int)(ix + .5);
	r.ry = (int)(iy + .5);
	svv_win2im (view(), wzm.x1, wzm.y1, &ix, &iy);
	int cx = (int)(ix + .5), cy = (int)(iy + .5);
	r.rw = cx - r.rx;
	r.rh = cy - r.ry;

	/* straight if necessary */
	if (r.rw < 0) {
	    r.rw = -r.rw;
	    r.rx -= r.rw;
	}
	if (r.rh < 0) {
	    r.rh = -r.rh;
	    r.ry -= r.rh;
	}

	/* get stats .. need more than 1 pixel to work with */
	if (r.rw * r.rh >= 2) {
	    ImStats t;
	    regionStats (&r, &t);
	    img.roitxt = str ("  Diag:%6.1f   WxH:%4d,%4d\nCursor: %5d    at:%4d,%4d\n   Max: %5d    at:%4d,%4d\n   Min: %5d  Mean: %8.1f\nMedian: %5d StDev: %8.1f",
		sqrt(sqr((double)r.rw) + sqr((double)r.rh)), r.rw, r.rh, r.im[cy*r.iw + cx], cx, cy,
		t.max, t.maxatx, t.maxaty, t.min, t.mean, t.median, t.std);
	} else
	    img.roitxt.clear();
	img.ntxt++;
}

/* ---------------- the WCS solver ---------------- */

static SkyScene *matching;		/* whose im_dot() fsmatch() calls */

static void
matchdot (double x, double y, int rad, int color)
{
	matching->im_dot (x, y, rad, color);
}

static int
objf_qsortf (const void *f1p, const void *f2p)
{
	double magdiff = get_mag((Obj *)f1p) - get_mag((Obj *)f2p);
	return (magdiff == 0 ? 0 : (magdiff < 0 ? -1 : 1));
}

/* find WCS solution for current image. */
void
SkyScene::im_wcsMatch ()
{
	Now *np = &xehost().now()[0];
	double ra0, dec0, right0, up0, rot0;
	double *sx, *sy;
	char msg[1024];
	ObjF *fsp = NULL;

	/* get starting conditions */
	if (!img.ok) {
	    host_msg (1, "First open an image");
	    return;
	}
	if (img.getWCSSeed (SkyImage::WCS_RA, &ra0) < 0 || img.getWCSSeed (SkyImage::WCS_DEC, &dec0) < 0
		|| img.getWCSSeed (SkyImage::WCS_USCALE, &up0) < 0 || img.getWCSSeed (SkyImage::WCS_RSCALE, &right0) < 0
		|| img.getWCSSeed (SkyImage::WCS_ROT, &rot0) < 0) {
	    im_show();
	    return;
	}
	int burnt = atoi (img.burnt.c_str());
	double std = atof (img.snr.c_str()), bestsep = atof (img.bsep.c_str()), worstsep = atof (img.wsep.c_str());

	im_show();	/* clean */

	/* get image stars, sorted by brightness */
	int nis = quickStars (&img.fim, &img.C.wims, BORDER, burnt, std, &sx, &sy);
	if (nis < 0) {
	    host_msg (1, "No memory to find stars");
	    return;
	}
	host_msg (0, "Using %d image stars @ burnt = %d, SNR = %g", nis, burnt, std);

	/* get field stars in vicinity, sort by brightness.
	 * N.B. turn off nodups so we are imune to loaded catalogs */
	double fov = FOVMORE*sqrt (sqr(right0*img.fim.sw) + sqr(up0*img.fim.sh));
	double mag = fov > degrad(10) ? 15 : 20;	/* no USNO if really big */
	int oldnodups = fs_setnodups_w (0);
	int nfs = fs_fetch_w (np, ra0, dec0, fov, mag, &fsp);
	(void) fs_setnodups_w (oldnodups);
	if (nfs <= 0) {
	    free ((void *)sx);
	    free ((void *)sy);
	    host_msg (1, "Field stars are required for pattern matching");
	    return;
	}
	std::stable_sort (fsp, fsp + nfs, [] (const ObjF &a, const ObjF &b) { return (objf_qsortf (&a, &b) < 0); });	/* 71: BUGFIXES 64 */
	host_msg (0, "Using %d field stars, magnitude range %g .. %g", nfs, get_mag ((Obj *)&fsp[0]), get_mag((Obj *)&fsp[nfs-1]));

	/* initial rough coord system.
	 * N.B. take care with tmpfi since this copy shares the same pointers */
	FImage tmpfi = img.fim;
	tmpfi.xref = raddeg(ra0);
	tmpfi.yref = raddeg(dec0);
	tmpfi.xrefpix = img.fim.sw/2;
	tmpfi.yrefpix = img.fim.sh/2;
	tmpfi.xinc = raddeg(right0);
	tmpfi.yinc = raddeg(up0);
	tmpfi.rot = raddeg(rot0);
	strcpy (tmpfi.type, "-TAN");
	tmpfi.wcsset = 1;

	/* here we go */
	matching = this;
	nfs = fsmatch (&tmpfi, matchdot, fsp, nfs, sx, sy, nis, bestsep, worstsep, msg);
	if (nfs < 0)
	    host_msg (1, "%s", msg);
	else {
	    /* ok! install new result; show with its proud new WCS solution */
	    img.fim = tmpfi;
	    (void) img.initSolverFields();
	    img.ne();
	    im_newFITS();

	    /* mark and report stats of solution (matchStats) */
	    std::vector<double> med;
	    double sum = 0, worst = 0, best = 1e9;
	    const char *bestn = "", *worstn = "";
	    for (int i = 0; i < nfs; i++) {
		Obj *op = (Obj *)&fsp[i];
		double x, y;
		RADec2xy (&img.fim, op->f_RA, op->f_dec, &x, &y);
		double err = sqrt(sqr(x-sx[i]) + sqr(y-sy[i]));
		if (err > worst) {
		    worst = err;
		    worstn = op->o_name;
		}
		if (err < best) {
		    best = err;
		    bestn = op->o_name;
		}
		sum += err;
		med.push_back (err);
		im_dot (sx[i], sy[i], 5, 0);
		im_dot (x, y, 7, 1);
	    }
	    if (nfs > 0) {
		double m = dmedian (med.data(), nfs);
		double app = 3600*sqrt(sqr((double)img.fim.xinc) + sqr((double)img.fim.yinc));
		host_msg (pref_get (PREF_CONFIRM) == PREF_CONFIRMON, "Found WCS Solution using %d star pairs\n%5.2fp = %5.2f\" minimum error at %s\n%5.2fp = %5.2f\" maximum error at %s\n%5.2fp = %5.2f\" mean error\n%5.2fp = %5.2f\" median error",
		    nfs, best, best*app, bestn, worst, worst*app, worstn, sum/nfs, sum/nfs*app, m, m*app);
	    }
	}
	free ((void *)fsp);
	free ((void *)sx);
	free ((void *)sy);
}

/* mark the image stars the solver would use (si_markstars_cb) */
void
SkyScene::im_markstars ()
{
	double *sx, *sy;

	if (!img.ok) {
	    host_msg (1, "First open an image");
	    return;
	}
	int burnt = atoi (img.burnt.c_str());
	double std = atof (img.snr.c_str());
	if (burnt < 0 || burnt > 65535) {
	    host_msg (1, "Value for burned out pixel is missing or bogus.\nMust be in range 0 .. 65535");
	    return;
	}
	int nis = quickStars (&img.fim, &img.C.wims, BORDER, burnt, std, &sx, &sy);
	if (nis < 0) {
	    host_msg (1, "No memory to find stars");
	    return;
	}
	host_msg (0, "Found %d image stars @ burnt = %d, SNR = %g", nis, burnt, std);
	all();		/* clean */
	for (int i = 0; i < nis; i++)
	    im_dot (sx[i], sy[i], 5, 0);
	free ((void *)sx);
	free ((void *)sy);
}

/* ---------------- registration (imregmenu.cpp) ---------------- */

/* start with the reference image's stars, or with the other image's; false: there is no image */
bool
SkyScene::im_register (bool other)
{
	if (!img.ok) {
	    host_msg (1, "Please load your reference image");
	    return (false);
	}
	for (int i = 0; i < 2; i++)
	    img.regtxt[(other ? 2 : 0) + i] = i ? "Star 2 at" : "Star 1 at";
	all();		/* clean */
	img.step = other ? SkyImage::S21 : SkyImage::S11;
	return (true);
}

/* the user clicked on a star: find its gaussian center, draw a confirmation circle, then use it as the
 * step says (ir_setstar) */
void
SkyScene::im_regstar (int wx, int wy)
{
	double ix, iy;
	ImRegion r;
	Star t;

	svv_win2im (view(), wx, wy, &ix, &iy);
	r.im = (CamPix *)img.fim.image;
	r.iw = img.fim.sw;
	r.ih = img.fim.sh;
	r.rx = std::max ((int)(ix - RSZ/2), 0);
	r.ry = std::max ((int)(iy - RSZ/2), 0);
	r.rw = r.rh = RSZ;
	/* the original does not look at either answer: near the edges it reads outside the image, and
	 * where there is no star it takes what was in t */
	if (clampRegion (&r) < 0 || getStar (&r, &t) < 0) {
	    host_msg (1, "No star there");
	    return;
	}
	im_dot (t.x, t.y, 5, 1);

	const int s = (int)img.step - (int)SkyImage::S11;	/* 0 .. 3 */
	img.regtxt[s] = str ("Star %d at %7.2f %7.2f", s % 2 + 1, t.x, t.y);
	StarPair &p = s < 2 ? img.s0 : img.s1;
	(s % 2 ? p.x1 : p.x0) = t.x;
	(s % 2 ? p.y1 : p.y0) = t.y;
	switch (img.step) {
	case SkyImage::S11: img.step = SkyImage::S12; break;
	case SkyImage::S21: img.step = SkyImage::S22; break;
	case SkyImage::S22:
	    {				/* doreg */
		FImage d;
		XForm xf;
		cloneFImage (&d, &img.fim, 0);
		imr_find2dXform (&img.s0, &img.s1, &xf);
		imr_imXform (&img.fim, &d, &xf);
		imr_wcsXform (&d, &img.s0, &img.s1, &xf);
		img.step = SkyImage::S_NONE;
		im_new (&d, "registered.fts", 0);
	    }
	    break;
	default: img.step = SkyImage::S_NONE; break;
	}
}
