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
/* marsview.cpp: the Mars view (see marsview.h).  [patched] 15, requested by Forrest Cowcat: moved
 * line for line from GUI/xephem/marsmenu.cpp (m_stats, m_setnewpos, mars_cml, xy2ll, ll2xy,
 * m_eqproject, mxim_setup, closeFeature, m_readFeatures, m_drawpm, m_grid, m_drFeatures,
 * m_orientation, m_sizecal); what was an X call is now an entry in a DrawList, in the same order.
 */
#include <ctype.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "marsview.h"
#include "xedata.h"
#include "strfill.h"

#define	POLE_RA		degrad(317.61)
#define	POLE_DEC	degrad(52.85)
#define	LONG0		0	/* long of left side, degs */
#define	IMH		MARS_IMH
#define	IMW		MARS_IMW
#define	BORD		MARS_BORD
#define	WINR		(winsz/2)	/* handy window radius */
#define	GSP	degrad(15.0)	/* grid spacing */
#define	FSP	(GSP/5.)	/* fine spacing */
#define	XRAD		5	/* radius of central mark, pixels */
#define	LANDSR 		3	/* radius of landing site symbol */
#define	MARSD		6776.	/* mars diam, km */

#define	IX2XX(x)	mars_ix2xx (mv, (x))
#define	IY2XY(y)	mars_iy2xy (mv, (y))

/* return:
 *   *cmlp: Martian central meridian longitude;
 *   *sltp: subearth latitude
 *   *pap:  position angle of N pole (ie, rads E of N)
 * all angles in rads.
 */

#define M_CML0  degrad(325.845)         /* Mars' CML towards Aries at M_MJD0 */
#define M_MJD0  (2418322.0 - MJD0)      /* mjd date of M_CML0 */
#define M_PER   degrad(350.891962)      /* Mars' rotation period, rads/day */

static void
mars_cml(const MarsView &mv, Now * np, double * cmlp, double * sltp, double * pap)
{
	Obj *marsop = mv.op;
	Obj *sp;
	double a;	/* angle from Sun ccw to Earth seen from Mars, rads */
	double Ae;	/* planetocentric longitude of Earth from Mars, rads */
	double cml0;	/* Mar's CML towards Aries, rads */
	double lc;	/* Mars rotation correction for light travel, rads */
	double tmp;

	sp = db_basic (SUN);
	db_update (sp);

	a = asin (sp->s_edist/marsop->s_edist*sin((double)(marsop->s_hlong-sp->s_hlong)));
	Ae = marsop->s_hlong + PI + a;
	cml0 = M_CML0 + M_PER*(mjd-M_MJD0) + PI/2;
	range(&cml0, 2*PI);
	lc = LTAU * marsop->s_edist/SPD*M_PER;
	*cmlp = cml0 - Ae - lc;
	range (cmlp, 2*PI);

	solve_sphere (POLE_RA - marsop->s_gaera, PI/2-POLE_DEC, mv.sm_dec, mv.cm_dec,
								    &tmp, pap);

	/* from Green (1985) "Spherical Astronomy", Cambridge Univ. Press,
	 * p.428. Courtesy Jim Bell.
	 */
        *sltp = asin (-sin(POLE_DEC)*sin((double)marsop->s_gaedec) -
					cos(POLE_DEC)*cos((double)marsop->s_gaedec)
						* cos(marsop->s_gaera-POLE_RA));
}

/* m_stats without the labels */
void
mars_view_now (MarsView &mv, Now *np)
{
	/* get fresh mars info */
	mv.op = db_basic (MARS);
	db_update (mv.op);
	mv.cm_dec = cos((double)mv.op->s_gaedec);
	mv.sm_dec = sin((double)mv.op->s_gaedec);

	/* compute the CML and SLT and polar position angle */
	mars_cml (mv, np, &mv.cml, &mv.slt, &mv.pa);
	mv.sslt = sin(mv.slt);
	mv.cslt = cos(mv.slt);
	mv.spa = sin(mv.pa);
	mv.cpa = cos(mv.pa);

	/* reset fake flag */
	mv.fakepos = 0;
}

/* m_setnewpos without the labels: install a new lat/long with pa 0 */
void
mars_view_newpos (MarsView &mv, double l, double L)
{
	mv.slt = l;
	mv.sslt = sin(mv.slt);
	mv.cslt = cos(mv.slt);
	mv.cml = L;
	mv.pa = 0.0;
	mv.spa = 0.0;
	mv.cpa = 1.0;
	mv.fakepos = 1;
}

/* convert [x,y] to true mars lat/long, in rads.
 *   x: centered, +right, -WINR .. x .. WINR
 *   y: centered, +down,  -WINR .. y .. WINR
 * return 0 if x,y are really over the planet, else -1.
 * caller can be assured -PI/2 .. l .. PI/2 and 0 .. L .. 2*PI.
 * N.B. it is up to the caller to deal wth flipping.
 */
int
mars_xy2ll (const MarsView &mv, int x, int y, double * lp, double * Lp)
{
	int winsz = mv.winsz;
	double R = sqrt ((double)(x*x + y*y));
	double a;
	double ca, B;

	if (R >= WINR)
	    return (-1);

	if (y == 0)
	    a = x < 0 ? -PI/2 : PI/2;
	else 
	    a = atan2((double)x,(double)y);
	solve_sphere (a, asin(R/WINR), mv.sslt, mv.cslt, &ca, &B);

	*lp = PI/2 - acos(ca);
	*Lp = mv.cml + B;
	range (Lp, 2*PI);

	return (0);
}

/* convert true mars lat/long, in rads, to [x,y].
 *   x: centered, +right, -WINR .. x .. WINR
 *   y: centered, +down,  -WINR .. y .. WINR
 * return 0 if loc is on the front face, else -1 (but still compute x,y);
 * N.B. it is up to the caller to deal wth flipping of the resulting locs.
 */
int
mars_ll2xy (const MarsView &mv, double l, double L, int * xp, int * yp)
{
	int winsz = mv.winsz;
	double sR, cR;
	double A, sA, cA;

	solve_sphere (L - mv.cml, PI/2 - l, mv.sslt, mv.cslt, &cR, &A);
	sR = sqrt(1.0 - cR*cR);
	sA = sin(A);
	cA = cos(A);

	*xp = (int)floor(WINR*sR*sA + 0.5);
	*yp = (int)floor(WINR*sR*cA + 0.5);

	return (cR > 0 ? 0 : -1);
}

/* m_eqproject: find x and y such that they will be in the same orientation as the image, given
 * ra and dec near mars.
 * N.B. this only works when ra and dec are near mars.
 * N.B. this uses pa.
 */
static void
eqproject (const MarsView &mv, double ra, double dec, int * xp, int * yp)
{
	Obj *marsop = mv.op;
	double scale = mv.winsz/degrad(marsop->s_size/3600.0); /* pix/rad */
	double xr, yr;
	double x, y;

	/* find x and y so +x is celestial right/east and +y is down/north */
	x = scale*(ra - marsop->s_gaera)*mv.cm_dec;
	y = scale*(dec - marsop->s_gaedec);

	/* rotate by position angle, pa.
	 */
	xr = x*mv.cpa - y*mv.spa;
	yr = x*mv.spa + y*mv.cpa;

	*xp = (int)floor(xr + 0.5);
	*yp = (int)floor(yr + 0.5);
}

/* mxim_setup: the disk from mimage and current circumstances.
 * out is winszxwinsz, mimage is 2*IMH wide x IMH high.
 */
void
mars_image (const MarsView &mv, const unsigned char *mimage, std::vector<unsigned char> &out,
void (*progress) (int pct))
{
#define	SQR(x)	((x)*(x))
	Obj *marsop = mv.op;
	int winsz = mv.winsz;
	int pixseeing = (int)(winsz*mv.seeing/marsop->s_size/10);
	int tb = mv.flip_tb;
	int lr = mv.flip_lr;
	double csh;
	int lsh;
	int x, y;

	/* make working copy -- background is 0 */
	std::vector<unsigned char> pict ((size_t)winsz*winsz, 0);

	/* make seeing temp array if non-0 seeing */
	std::vector<unsigned char> see (pixseeing > 0 ? (size_t)winsz : 0);

	out.assign ((size_t)winsz*winsz, 0);

	/* scan to build up the morphed relief map, and allow for flipping */
	for (y = -WINR; y < WINR; y++) {
	    int iy = (tb ? -y-1 : y) + WINR;
	    unsigned char *prow = &pict[(size_t)iy*winsz];

	    if (progress)
		(*progress) ((y+WINR)*50/winsz);

	    for (x = -WINR; x < WINR; x++) {
		int ix = (lr ? -x-1 : x) + WINR;
		unsigned char *px = &prow[ix];

		if (x*x + y*y < WINR*WINR) {
		    double l, L;
		    int mx, my;

		    if (mars_xy2ll (mv, x, y, &l, &L) == 0) {
			/* find the mimage pixel at l/L */
			my = (int)(IMH*(PI/2-l)/PI);
			L = degrad(LONG0) - L;
			range (&L, 2*PI);
			mx = (int)(IMW*L/(2*PI));
			*px = mimage[my*IMW+mx];
			if (!*px)
			    *px = 1;
		    }
		}
	    }
	}

	/* find cos of shadow foreshortening angle based on planar
	 * sun-mars-earth triangle and earth-sun == 1.
	 * if we are faking it, turn off the shadow.
	 */
	csh = mv.fakepos ? 1.0 : (SQR(marsop->s_sdist) + SQR(marsop->s_edist) - 1)
					/ (2*marsop->s_sdist*marsop->s_edist);

	/* shadow is on left if elongation is positive and flipped lr
	 * or elongation is negative and not flipped lr.
	 */
	lsh = (marsop->s_elong > 0.0 && lr) || (marsop->s_elong < 0.0 && !lr);

	/* scan again to blur, add shadow and place real pixels */
	for (y = -WINR; y < WINR; y++) {
	    int iy = y + WINR;
	    unsigned char *prow = &pict[(size_t)iy*winsz];
	    int lx, rx;

	    if (progress)
		(*progress) (50+(y+WINR)*50/winsz);

	    if (lsh) {
		lx = (int)(-csh*sqrt((double)(WINR*WINR - y*y)) + .5);
		rx = WINR;
	    } else {
		lx = -WINR;
		rx = (int)(csh*sqrt((double)(WINR*WINR - y*y)) + .5);
	    }

	    /* fill in seeing table for this row */
	    if (pixseeing > 0) {
		for (x = -WINR; x < WINR; x++) {
		    int ix = x + WINR;
		    int s = (pixseeing+1)/2;
		    int nsc = 0;
		    int sc = 0;
		    int dx, dy;
		    int step;

		    /* is center within mars circle? */
		    if (x*x + y*y > WINR*WINR)
			continue;

		    /* establish sample step size, some fraction of seeing */
		    step = s/7;
		    if (step < 1)
			step = 1;

		    /* average a sampled circle about ix,iy */
		    for (dy = -s; dy <= s; dy += step) {
			int sy = y + dy;
			int maxdxdx = s*s - dy*dy;
			int maxsxsx = WINR*WINR - sy*sy;
			const unsigned char *py = &pict[(size_t)(sy+WINR)*winsz];
			for (dx = -s; dx <= s; dx += step) {
			    if (dx*dx <= maxdxdx) {  /* within seeing circle? */
				int sx = x + dx;
				if (sx*sx <= maxsxsx) {	/* within mars ? */
				    sc += py[sx+WINR];
				    nsc++;
				}
			    }
			}
		    }

		    see[ix] = (unsigned char)(nsc > 0 ? sc/nsc : 0);
		}
	    }

	    for (x = -WINR; x < WINR; x++) {
		int ix = x + WINR;
		int c;

		if (x < lx || x > rx || x*x + y*y >= WINR*WINR)
		    c = 0;
		else if (pixseeing > 0)
		    c = see[ix];
		else
		    c = prow[ix];

		out[(size_t)iy*winsz + ix] = (unsigned char)c;
	    }
	}
#undef SQR
}

/* closeFeature: find the smallest entry in mf that [x,y] is within.
 * if find one return it else NULL.
 * x and y are in image coords.
 */
const MarsFeature *
mars_close_feature (const MarsView &mv, const MarsFeatures &mf, int x, int y)
{
	const MarsFeature *smallp;
	double lt, lg;		/* location of [x,y] */
	double forsh;		/* foreshortening (cos of angle from center) */
	double minr;

	/* find forshortening */
	if (mars_xy2ll (mv, x, y, &lt, &lg) < 0)
	    return (NULL);
	solve_sphere (lg - mv.cml, PI/2-mv.slt, sin(lt), cos(lt), &forsh, NULL);

	minr = 1e6;
	smallp = NULL;
	for (const MarsFeature &f : mf.f) {
	    const MarsFeature *mfp = &f;
	    int sz;			/* radius, in pixels */
	    int dx, dy;
	    int fx, fy;
	    double r;

	    /* find pixels from cursor */
	    if (mars_ll2xy (mv, mfp->lt, mfp->lg, &fx, &fy) < 0)
		continue;
	    dx = fx - x;
	    dy = fy - y;
	    r = sqrt((double)dx*dx + (double)dy*dy);

	    /* it's a candidate if we are inside its (foreshortened) size
	     * or we are within RSLOP pixel of it.
	     */
	    sz = (int)(mfp->dia*(mv.winsz/MARSD/2));
	    if (r <= sz*forsh && r < minr) {
		smallp = mfp;
		minr = r;
	    }
	}

	return (smallp);
}

/* discard trailing whitespace in name IN PLACE */
static void
noTrWhite (char * name)
{
	int l;

	for (l = (int)strlen(name)-1; l >= 0 && isspace((unsigned char)name[l]); --l)
	    name[l] = '\0';
}

/* findMFSel: look through mf.t for type.
 * if first time for this type, add to list.
 * increment count.
 * return index into mf.t.
 */
static int
find_type (MarsFeatures &mf, const char * type)
{
	/* check for existing */
	for (size_t i = 0; i < mf.t.size(); i++)
	    if (!strcmp (type, mf.t[i].type)) {
		mf.t[i].n++;
		return ((int)i);
	    }

	/* add one */
	MarsFeatureType t;
	strcpy (t.type, type);
	t.n = 1;
	mf.t.push_back (t);
	return ((int)mf.t.size()-1);
}

/* given two pointers to MarsFeature sort by name, qsort-style */
static int
mf_qsort (const void *p1, const void *p2)
{
	const MarsFeature *f1 = (const MarsFeature*)p1;
	const MarsFeature *f2 = (const MarsFeature*)p2;
	return (strcmp (f1->name, f2->name));
}

/* m_readFeatures: read in the mars_db features list.
 * features in mf.f will be sorted by name.
 */
int
mars_read_features (FILE *fp, MarsFeatures &mf)
{
	char buf[1024];

	mf.f.clear();
	mf.t.clear();

	/* read and add each feature and unique feature type */
	while (fgets (buf, sizeof(buf), fp)) {
	    MarsFeature f;
	    MarsFeature *mfp = &f;
	    char type[sizeof(((MarsFeatureType*)0)->type)];
	    char name[128];
	    int nf;

	    /* ignore all lines that do not follow the pattern.
	     * [patched] 15, BUGFIXES 18: the widths keep a long name or type inside name[] and type[]
	     */
	    nf = sscanf(buf,"%127[^|]| %lf | %lf | %lf | %127[^\n]", name,
					&mfp->lt, &mfp->lg, &mfp->dia, type);
	    if (nf != 5)
		continue;
	    mfp->lt = degrad(mfp->lt);
	    mfp->lg = degrad(mfp->lg);

	    /* remove trailing white space */
	    noTrWhite(type);
	    noTrWhite(name);
	    str_fill(mfp->name, name, sizeof(mfp->name));

	    /* find type, creating new if first time seen */
	    mfp->type = find_type (mf, type);

	    /* add */
	    mf.f.push_back (f);
	}

	/* sort features by name */
	if (mf.f.size() > 1)
	    qsort (mf.f.data(), mf.f.size(), sizeof(MarsFeature), mf_qsort);

	return ((int)mf.f.size());
}

/* m_grid: draw a coordinate grid over the image */
void
mars_describe_grid (const MarsView &mv, DrawList &dl)
{
	double fsp = FSP;
	double lt, lg;
	int x, y;

	/* lines of constant lat */
	for (lt = -PI/2 + GSP; lt < PI/2; lt += GSP) {
	    std::vector<int> xpt;
	    const int maxpts = (int)(2*PI/FSP)+2;

	    for (lg = 0; lg <= 2*PI+fsp; lg += fsp) {
		if (mars_ll2xy(mv, lt, lg, &x, &y) < 0) {
		    if (!xpt.empty()) {
			dl.lines (MA_ANNOT, true, xpt, 0);
			xpt.clear();
		    }
		    continue;
		}

		if ((int)xpt.size()/2 >= maxpts) {
		    printf ("Mars lat grid overflow\n");
		    abort();
		}
		xpt.push_back (IX2XX(x));
		xpt.push_back (IY2XY(y));
	    }

	    if (!xpt.empty())
		dl.lines (MA_ANNOT, true, xpt, 0);
	}

	/* lines of constant longitude */
	for (lg = 0; lg < 2*PI; lg += GSP) {
	    std::vector<int> xpt;
	    const int maxpts = (int)(2*PI/FSP)+1;

	    for (lt = -PI/2; lt <= PI/2; lt += fsp) {
		if (mars_ll2xy(mv, lt, lg, &x, &y) < 0) {
		    if (!xpt.empty()) {
			dl.lines (MA_ANNOT, true, xpt, 0);
			xpt.clear();
		    }
		    continue;
		}

		if ((int)xpt.size()/2 >= maxpts) {
		    printf ("Mars lng grid overflow\n");
		    abort();
		}
		xpt.push_back (IX2XX(x));
		xpt.push_back (IY2XY(y));
	    }

	    if (!xpt.empty())
		dl.lines (MA_ANNOT, true, xpt, 0);
	}

	/* X marks the center, unless rotated by hand */
	if (!mv.fakepos) {
	    dl.line (MA_ANNOT, true, IX2XX(-XRAD), IY2XY(-XRAD), IX2XX(XRAD), IY2XY(XRAD));
	    dl.line (MA_ANNOT, true, IX2XX(-XRAD), IY2XY(XRAD), IX2XX(XRAD), IY2XY(-XRAD));
	}
}

/* m_drFeatures: label the selected features */
static void
features (const MarsView &mv, const MarsFeatures &mf, const MarsDrawIn &in, DrawList &dl)
{
	for (int sel : in.selected) {
	    const MarsFeature *mfp = &mf.f[sel-1];
	    int width, ascent;
	    int r, x, y;
	    int l;

	    /* find map location in X windows coords */
	    if (mars_ll2xy (mv, mfp->lt, mfp->lg, &x, &y) < 0)
		continue;
	    x = IX2XX(x);
	    y = IY2XY(y);

	    /* find radius if crater or single mountain or 0, in X pixels */
	    if (!strncmp (mf.t[mfp->type].type, "Crater", 6)
					    || strstr (mfp->name, "Mons"))
		r = (int)(mv.winsz*mfp->dia/MARSD)/2;
	    else if (!strncmp (mf.t[mfp->type].type, "Landing", 7))
		r = LANDSR;
	    else
		r = 0;

	    /* center and display the name */
	    l = (int)strlen(mfp->name);
	    (*in.extents) (mfp->name, l, &width, &ascent, in.extarg);
	    dl.string (MA_ANNOT, true, x-width/2, y-(r+2), mfp->name, l);
	    if (r > 0)
		dl.arc (MA_ANNOT, true, x-r, y-r, 2*r, 2*r, 0, 360*64);
	}
}

/* m_orientation: the N/S E/W labels */
static void
orientation (const MarsView &mv, DrawList &dl)
{
	Obj *marsop = mv.op;
	double mr, mra, mdec;
	double ra, dec;
	int x, y;

	/* celestial plane has not meaning at arbitrary orientations */
	if (mv.fakepos)
	    return;

	mr = degrad(marsop->s_size/3600.0)/2 * 1.1;
	mra = marsop->s_gaera;
	mdec = marsop->s_gaedec;

	ra = mra + mr/mv.cm_dec;
	dec = mdec;
	eqproject (mv, ra, dec, &x, &y);
	x = IX2XX(x);
	y = IY2XY(y);
	dl.string (MA_ANNOT, true, x, y, "E", 1);

	ra = mra - mr/mv.cm_dec;
	eqproject (mv, ra, dec, &x, &y);
	x = IX2XX(x);
	y = IY2XY(y);
	dl.string (MA_ANNOT, true, x, y, "W", 1);

	ra = mra;
	dec = mdec + mr;
	eqproject (mv, ra, dec, &x, &y);
	x = IX2XX(x);
	y = IY2XY(y);
	dl.string (MA_ANNOT, true, x, y, "N", 1);

	dec = mdec - mr;
	eqproject (mv, ra, dec, &x, &y);
	x = IX2XX(x);
	y = IY2XY(y);
	dl.string (MA_ANNOT, true, x, y, "S", 1);
}

/* m_sizecal: the size calibration */
static void
sizecal (const MarsView &mv, const MarsDrawIn &in, DrawList &dl)
{
	int winsz = mv.winsz;
	int width, ascent;
	char buf[64];
	int l;

	(void) snprintf (buf, sizeof(buf), "%.1f\"", mv.op->s_size);
	l = (int)strlen (buf);
	(*in.extents) (buf, l, &width, &ascent, in.extarg);

	dl.line (MA_ANNOT, true, BORD, winsz+3*BORD/2, winsz+BORD, winsz+3*BORD/2);
	dl.line (MA_ANNOT, true, BORD, winsz+3*BORD/2-3, BORD, winsz+3*BORD/2+3);
	dl.line (MA_ANNOT, true, BORD+winsz, winsz+3*BORD/2-3, BORD+winsz, winsz+3*BORD/2+3);
	dl.string (MA_ANNOT, true, BORD+winsz/2-width/2, winsz+3*BORD/2+ascent+6, buf, l);
}

/* m_drawpm: the whole view */
void
mars_describe (const MarsView &mv, const MarsFeatures &mf, const MarsDrawIn &in, DrawList &dl)
{
	int winsz = mv.winsz;

	/* clear, and the disk within BORDER */
	dl.fillRect (MA_BG, true, 0, 0, winsz+2*BORD, winsz+2*BORD);
	dl.hook (MA_HOOK_IMAGE);
	dl.hook (MA_HOOK_PSPIXMAP);

	/* add grid, if enabled */
	if (in.grid)
	    mars_describe_grid (mv, dl);

	/* add feature labels, as enabled */
	features (mv, mf, in, dl);

	/* add orientation markings */
	orientation (mv, dl);

	/* and the size calibration */
	sizecal (mv, in, dl);

	/* user annotation */
	dl.hook (MA_HOOK_ANNOT);
}
