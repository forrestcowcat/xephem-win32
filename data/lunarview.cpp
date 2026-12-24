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
/* lunarview.cpp: see lunarview.h.  [patched] 23, requested by Forrest Cowcat. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <unistd.h>

#include "xedata.h"
#include "ip.h"
#include "lilxml.h"
#include "lunarview.h"

/* the original's names for lv's members and constants, so the code reads as it did */
#define	mimage		lv.mimage
#define	topmarg		lv.topmarg
#define	leftmarg	lv.leftmarg
#define	moonrad		lv.moonrad
#define	mnrows		lv.mnrows
#define	mncols		lv.mncols
#define	minfo		lv.minfo
#define	moondb		lv.moondb
#define	nmoondb		lv.nmoondb
#define	XEVERS		LV_XEVERS
#define	MOONRAD		LV_MOONRAD
#define	TOPMARG		LV_TOPMARG
#define	LEFTMARG	LV_LEFTMARG
#define	MNROWS		LV_MNROWS
#define	MNCOLS		LV_MNCOLS
#define	CLNG		LV_CLNG
#define	CLAT		LV_CLAT
#define	SYNP		LV_SYNP
#define	ESHINEF		LV_ESHINEF
#define	FX(x)		(fliplr ? mncols-1-(x) : (x))
#define	FY(y)		(fliptb ? mnrows-1-(y) : (y))

int
lv_load (LunarView &lv, const char *sharedir, int f, int bw, char msg[])
{
	char fn[1024];
	FImage moonfits;
	unsigned char *newim, *im;
	int imnr, imnc;
	int newnr, newnc;
	int v;
	int fd;
	char fitsmsg[1024];

	/* open moon image */
	(void) sprintf (fn, "%s/auxil/moon.fts",  sharedir);
	fd = openh (fn, 0);
	if (fd < 0) {
	    sprintf (msg, "%s: %s\n", fn, syserrstr());
	    return (-1);
	}

	/* read moon file into moonfits */
	if (readFITS (fd, &moonfits, fitsmsg) < 0) {
	    sprintf (msg, "%s: %s", fn, fitsmsg);
	    (void) close (fd);
	    return (-1);
	}
	(void) close (fd);

	/* make sure it's the new flipped version */
	if (getIntFITS (&moonfits, "XEVERS", &v) < 0 || v != XEVERS) {
	    sprintf (msg, "%s: Incorrect version", fn);
	    return (-1);
	}

	/* make some local shortcuts */
	im = (unsigned char *) moonfits.image;
	imnr = moonfits.sh;
	imnc = moonfits.sw;

	/* make some sanity checks */

	if (moonfits.bitpix != 8 || imnr != MNROWS || imnc != MNCOLS) {
	    sprintf (msg, "%s: Expected %d x %d but found %d x %d",
						fn, MNROWS, MNCOLS, imnr, imnc);
	    resetFImage (&moonfits);
	    return (-1);
	}

	/* set newim to resized version of im (it _is_ im if f is just 1) */
	if (f != 1) {
	    unsigned char *newmem;

	    newnr = imnr / f;
	    newnc = imnc / f;

	    /* get memory for resized copy */
	    newmem = (unsigned char *) malloc (newnr * newnc);
	    if (!newmem) {
		sprintf (msg, "No mem for 1/%dX %d x %d -> %d x %d resize",
						f, imnr, imnc, newnr, newnc);
		free ((void *)im);
		return (-1);
	    }

	    lv_resize (im, MNROWS, MNCOLS, f, newmem);
	    newim = newmem;
	    free ((void *)im);
	} else {
	    newim = im;
	    newnr = MNROWS;
	    newnc = MNCOLS;
	}

	/* commit newim to mimage -- set global metrics */
	if (mimage) {
	    free ((void *)mimage);
	    mimage = NULL;
	}
	mimage = newim;
	mnrows = newnr;
	mncols = newnc;
	topmarg = (int)((double)TOPMARG/f + 0.5);
	leftmarg = (int)((double)LEFTMARG/f + 0.5);
	moonrad = (int)((double)MOONRAD/f + 0.5);

	/* dither mimage if we only have 2 colors to work with */
	if (bw)
	    lv_bwdither (lv);

	/* (flips, the X image and the rest are the GUI's) */
	return (0);
}

void
lv_resize (unsigned char * in, int nr, int nc, int f, unsigned char * out)
{
	int outx, outy;
	int noutx, nouty;

	noutx = nc/f;
	nouty = nr/f;
	for (outy = 0; outy < nouty; outy++) {
	    unsigned char *inrp = &in[outy*f*nr];
	    for (outx = 0; outx < noutx; outx++) {
		*out++ = *inrp;
		inrp += f;
	    }
	}
}

void
lv_bwdither (LunarView &lv)
{
	int idx[4];
	int y;

	idx[0] = 0;
	idx[1] = 1;
	idx[2] = mncols;
	idx[3] = mncols+1;

	for (y = 0; y < mnrows - 1; y += 2) {
	    unsigned char *mp = &mimage[y*mncols];
	    unsigned char *lp;

	    for (lp = mp + mncols - 1; mp < lp; mp += 2) {
		int sum, numon;
		int i;

		sum = 0;
		for (i = 0; i < 4; i++)
		    sum += (int)mp[idx[i]];
		numon = sum*5/1021;	/* 1021 is 255*4 + 1 */

		for (i = 0; i < 4; i++)
		    mp[idx[i]] = 0;

		switch (numon) {
		case 0:
		    break;
		case 1:
		case 2:
		    mp[idx[0]] = 255;
		    break;
		case 3:
		    mp[idx[0]] = 255;
		    mp[idx[1]] = 255;
		    mp[idx[3]] = 255;
		    break;
		case 4:
		    mp[idx[0]] = 255;
		    mp[idx[1]] = 255;
		    mp[idx[2]] = 255;
		    mp[idx[3]] = 255;
		    break;
		default:
		    printf ("Bad numon: %d\n", numon);
		    abort();
		}
	    }
	}
}

void
lv_fliplr (LunarView &lv)
{
	int x, y;

	for (y = 0; y < mnrows; y++) {
	    unsigned char *rp = &mimage[y*mncols];
	    for (x = 0; x < mncols/2; x++) {
		unsigned char tmp = rp[x];
		rp[x] = rp[mncols-x-1];
		rp[mncols-x-1] = tmp;
	    }
	}
}

int
lv_fliptb (LunarView &lv, char msg[])
{
	char buf[2048];		/* plenty :-) */
	int y;

	if (mncols > (int)sizeof(buf)) {
	    sprintf (msg, "Can not flip -- rows are longer than %ld",
							    (long)sizeof(buf));
	    return (-1);
	}
	    

	for (y = 0; y < mnrows/2; y++) {
	    unsigned char *r0 = &mimage[y*mncols];
	    unsigned char *r1 = &mimage[(mnrows-y-1)*mncols];

	    (void) memcpy (buf, (void *)r0, mncols);
	    (void) memcpy ((void *)r0, (void *)r1, mncols);
	    (void) memcpy ((void *)r1, buf, mncols);
	}
	return (0);
}

int
lv_xy2ll (const LunarView &lv, int x, int y, double * ltp, double * lgp)
{
	double cx, cy;
	double lt, lg;

	/* convert to image center, scaled to radius */
	cx = (double)(x - (leftmarg + moonrad))/moonrad;	/* + right */
	cy = (double)((topmarg + moonrad)  - y)/moonrad;	/* + up */

	if (cx*cx + cy*cy > 1.0)
	    return (-1);

	lt = asin (cy);
	lg = asin(cx/cos(lt));

	lt += CLAT;
	lg += CLNG;
	if (lt > PI/2) {
	    lt = PI - lt;
	    lg += PI;
	} else if (lt < -PI/2) {
	    lt = -PI - lt;
	    lg += PI;
	}

	*ltp = lt;
	*lgp = lg;
	range (lgp, 2*PI);

	return (0);
}

int
lv_ll2xy (const LunarView &lv, double lt, double lg, int *xp, int *yp)
{
	double cx, cy, cz;
	double coslt, sinlt;

	lt -= CLAT;
	lg -= CLNG;
	if (lt > PI/2) {
	    lt = PI - lt;
	    lg += PI;
	} else if (lt < -PI/2) {
	    lt = -PI - lt;
	    lg += PI;
	}

	coslt = cos(lt);
	cz = moonrad*coslt*cos(lg);

	sinlt = sin(lt);
	cx = moonrad*coslt*sin(lg);
	cy = moonrad*sinlt;

	*xp = (int)(cx + (leftmarg + moonrad) + 0.5);
	*yp = (int)((topmarg + moonrad) -  cy + 0.5);

	return (cz < 0 ? -1 : 0);
}

void
lv_info (LunarView &lv, Now * np)
{
	double tzo = pref_get(PREF_ZONE)==PREF_LOCALTZ ? -tz/24.0 : 0;
	double srlng;
	double t;
	double nfmjd, nm, fm;

	moon_colong (mjd+MJD0, minfo.curlt, minfo.curlg, &srlng, NULL,
						&minfo.cursunalt, &minfo.sslat);

	/* convert colong to sunrise longitude */
	srlng = -srlng;
	range (&srlng, 2*PI);
	minfo.srlng = srlng;

	t = srlng-minfo.curlg;
	range (&t, 2*PI);
	minfo.curnsrt = mjd + tzo + t/(2*PI)*SYNP;

	t = srlng-minfo.curlg+PI;
	range (&t, 2*PI);
	minfo.curnsst = mjd + tzo + t/(2*PI)*SYNP;

	/* libration info */
	llibration (mjd+MJD0, &minfo.llat, &minfo.llong);
	minfo.limb = atan2 (-minfo.llong, minfo.llat);
	if (minfo.limb < 0.0)
	    minfo.limb += 2*PI;	/* limb angle is traditionally 0..360 */
	minfo.tilt =
		raddeg(sqrt(minfo.llat*minfo.llat + minfo.llong*minfo.llong));

	/* age, days from prev new moon */
	for (nfmjd = mjd, nm = mjd+1; nm > mjd; nfmjd -= 7)
	    moonnf (nfmjd, &nm, &fm);
	minfo.age = mjd - nm;
}

int
lv_esedges (const LunarView &lv, int fliplr, int y, double sinsrl, int right, int * lxp, int * rxp)
{
	int lx, rx;	/* left and right edge of scan line to darken */
	int yc;		/* y with respect to moon center */
	int ret;	/* return value */

	yc = y - (topmarg + moonrad);

	/* find left and right edge of shadow */
	if (abs(yc) <= moonrad) {
	    int r;		/* pixels to limb at this y */

	    r = (int)(sqrt((double)(moonrad*moonrad - yc*yc))+1); /* round up */

	    /* compute shadow edges with respect to center */
	    if (right) {
		rx = r;
		lx = -(int)(r * sinsrl);
	    } else {
		lx = -r;
		rx = (int)(r * sinsrl);
	    }

	    /* convert to X coords */
	    lx += leftmarg + moonrad;
	    rx += leftmarg + moonrad;

	    ret = 0;
	} else {
	    /* above or below moon image so no shadow */
	    lx = -1;
	    rx = mncols;
	    ret = -1;
	}

	/* allow for flipping */
	if (fliplr) {
	    int tmp = lx;
	    lx = FX(rx);
	    rx = FX(tmp);
	}

	*lxp = lx;
	*rxp = rx;

	return (ret);
}

void
lv_shade (const LunarView &lv, int fliplr, int fliptb, int esf, int nmgray, std::vector<int> &out)
{
	double esrlng = minfo.srlng-CLNG; /* correct for earth viewpoint */
	int right = cos(esrlng) < 0;	  /*whther shadw reaches to right limb*/
	double sinsrl = sin(esrlng);
	unsigned char *mp;
	int x, y;

	out.assign ((size_t)mnrows*mncols, 0);

	/* copy intensities through mgray[] map to get pixels */
	for (y = 0; y < mnrows; y++) {
	    int lx, rx;		/* left and right edge of scan line to darken */
	    int fy;		/* (possibly) flipped y */

	    (void) lv_esedges (lv, fliplr, y, sinsrl, right, &lx, &rx);
	    fy = FY(y);

	    /* scan across the whole row, drawing shadow between lx and rx */
	    mp = &mimage[fy*mncols];
	    for (x = 0; x < mncols; x++) {
		int i = (int)(*mp++);
		int v;

		if (x >= lx && x <= rx)
		    v = i*nmgray*esf/ESHINEF/256; /* shadow */
		else
		    v = i*nmgray/256;

		out[(size_t)fy*mncols + x] = v;	/* XPutPixel (m_xim, x, fy, mgray[v]) */
	    }
	}
}

int
lv_readdb (LunarView &lv, const char *sharedir, char msg[])
{
#define	NDBCHUNKS	32	/* malloc room for these many more each time */
	LilXML *xp;
	XMLEle *root, *ep;
	char buf[1024];
	char fn[1024];
	int ndb;
	FILE *fp;

	/* open file */
	(void) sprintf (fn, "%s/lo/lodb.xml",  sharedir);
	fp = fopenh (fn, "r");
	if (!fp) {
	    sprintf (msg, "%s: %s", fn , syserrstr());
	    return (-1);
	}

	/* reset moondb[] */
	lv_freedb (lv);
	ndb = 0;

	/* prep and read the data file */
	xp = newLilXML();
	root = readXMLFile (fp, xp, buf);
	fclose (fp);
	delLilXML (xp);
	if (!root) {
	    sprintf (msg, "%s:\n%.900s", fn, buf);
	    return (-1);
	}
	if (strcmp (tagXMLEle(root), "XEphemLunarDB")) {
	    sprintf (msg, "%s:\nNot XEphem Lunar database", fn);
	    delXMLEle (root);
	    return (-1);
	}

	/* read each feature and add each to list */
	for (ep = nextXMLEle (root, 1); ep != NULL; ep = nextXMLEle(root,0)) {
	    XMLEle *fe;
	    MoonDB *mp;
	    const char *type;
	    int x, y;
	    int i;

	    /* confirm feature tag */
	    if (strcmp (tagXMLEle(ep), "feature"))
		continue;

	    /* grow moondb if now filled */
	    if (nmoondb == ndb) {
		moondb = (MoonDB *) realloc ((char *)moondb,
					    (ndb+NDBCHUNKS)*sizeof(MoonDB));
		ndb += NDBCHUNKS;
	    }
	    mp = &moondb[nmoondb];
	    memset (mp, 0, sizeof(*mp));

	    /* build new entry at mp */

	    /* lat/long location, x/y gets set once we know the image scale */
	    mp->lt = degrad(atof(findXMLAttValu(ep, "lat")));
	    mp->lg = degrad(atof(findXMLAttValu(ep, "long")));
	    if (lv_ll2xy (lv, mp->lt, mp->lg, &x, &y) < 0)
		continue;	/* far side */

	    /* copy name */
	    mp->name = strdup (findXMLAttValu(ep, "name"));

	    /* copy type, but try to reuse */
	    type = findXMLAttValu(ep, "type");
	    for (i = 0; i < nmoondb; i++)
		if (strcmp (moondb[i].type, type) == 0) {
		    mp->type = moondb[i].type;
		    break;	/* reuse type string */
		}
	    if (i == nmoondb) {
		/* ok, first time we've seen this type */
		mp->type = strdup (type);
	    }

	    /* add each file basename */
	    for (fe = nextXMLEle (ep, 1); fe != NULL; fe = nextXMLEle(ep,0)) {
		if (strcmp(tagXMLEle(fe), "file"))
		    continue;
		mp->lofiles = (char **) realloc ((char *)mp->lofiles,
						(mp->nlofiles+1)*sizeof(char*));
		mp->lofiles[mp->nlofiles++] =
				    strdup (findXMLAttValu(fe, "base"));
	    }

	    /* initialy not persistent label */
	    mp->pl = 0;

	    /* all ok */
	    nmoondb++;
	}

	/* finished with xml */
	delXMLEle (root);

	/* warn if nothing found */
	if (nmoondb == 0) {
	    sprintf (msg, "%s:\nNo moon database entries found", fn);
	    return (1);
	}

	/* ok */
	return (0);
}

void
lv_freedb (LunarView &lv)
{
	int i, j;

	if (moondb == NULL)
	    return;

	for (i = 0; i < nmoondb; i++) {
	    MoonDB *mp = &moondb[i];

	    /* free name for sure -- each is unique */
	    free (mp->name);

	    /* free type once -- pointer might be reused */
	    if (mp->type) {
		free (mp->type);
		for (j = i+1; j < nmoondb; j++)
		    if (moondb[j].type == mp->type)
			moondb[j].type = NULL;
	    }

	    /* free lo images */
	    if (mp->lofiles) {
		for (j = 0; j < mp->nlofiles; j++)
		    free (mp->lofiles[j]);
		free ((char *)mp->lofiles);
	    }
	}

	/* now free the array itself */
	free ((char *)moondb);
	moondb = NULL;
	nmoondb = 0;
}

void
lv_dbloc (LunarView &lv)
{
	MoonDB *mp;

	for (mp = moondb; mp < &moondb[nmoondb]; mp++)
	    lv_ll2xy (lv, mp->lt, mp->lg, &mp->x, &mp->y);
}

MoonDB *
lv_closest (const LunarView &lv, int fliplr, int fliptb, int x, int y)
{
	MoonDB *mp, *smallp;
	double lt, lg;		/* location of [x,y] */
	double forsh;		/* foreshortening (cos of angle from center) */
	int minr2;

	/* allow for flipping */
	x = FX(x);
	y = FY(y);

	/* find forshortening */
	if (lv_xy2ll (lv, x, y, &lt, &lg) < 0)
	    return (NULL);
	solve_sphere (lg - CLNG, PI/2-CLAT, sin(lt), cos(lt), &forsh, NULL);

	minr2 = 100000000;
	smallp = NULL;
	for (mp = moondb; mp < &moondb[nmoondb]; mp++) {
	    int dx = mp->x - x;
	    int dy = mp->y - y;
	    int r2 = dx*dx + dy*dy;

	    if (r2 < minr2) {
		smallp = mp;
		minr2 = r2;
	    }
	}

	return (smallp);
}

/* ---- [patched] 24: the strokes over the image, from moonmenu.cpp ---- */

#define	BORD		LV_BORD
#define	LMFRAC		LV_LMFRAC
#define	LGAP		LV_LGAP

/* m_umbra: draw umbra and penumbra boundaries */
void
lv_umbra (const LunarView &lv, Now *np, const LVDrawIn &in, DrawList &dl)
{
	int fliplr = in.fliplr, fliptb = in.fliptb;
	Obj *mop = db_basic (MOON);
	Obj *sop = db_basic (SUN);
	double scale;		/* image scale, rads per pixel */
	double mrad;		/* moon radius, rads */
	double ara, adec;	/* anti-solar loc, equatorial coords, rads */
	double alat, alng;	/* anti-solar loc, ecliptic coords, rads */
	double mlat, mlng;	/* moon loc, ecliptic coords, rads */
	double dlat, dlng;	/* difference, rads */
	double cmlat;		/* cos moon's lat */
	double sed, med;	/* sun-earth and moon-earth dist, au */
	double u, p;		/* umbra and penumbra radius, m at moon dist*/
	double maxr;
	int dx, dy;
	int x, y, r;

	/* get basic info */
	db_update (mop);
	db_update (sop);
	mrad = degrad(mop->s_size/3600.0)/2.0;
	scale = mrad / moonrad;
	ara = sop->s_gaera + PI;
	adec = -sop->s_gaedec;
	eq_ecl (mjd, ara, adec, &alat, &alng);
	eq_ecl (mjd, mop->s_gaera, mop->s_gaedec, &mlat, &mlng);
	dlat = mlat - alat;
	dlng = mlng - alng;
	cmlat = cos (mlat);

	/* skip if obviously outside fov */
	maxr = 2*(sqrt((double)mnrows*mnrows + mncols*mncols) + BORD)*scale;
	if (fabs(dlat) > maxr || delra(dlng)*cmlat > maxr)
	    return;

	/* find center of circle */
	dx = (int)floor((dlng*cmlat)/scale + 0.5);	/* + right */
	dy = (int)floor(dlat/scale + 0.5);		/* + down */
	x = FX(dx+mncols/2) + BORD;
	y = FY(dy+mnrows/2) + BORD;

	/* compute diameters at moon (based on similar triangles) */
	med = mop->s_edist;
	sed = sop->s_edist;
	u = ERAD - med/sed*(SRAD-ERAD);
	r = (int)floor(u/MRAD*moonrad + 0.5);
	dl.arc (LV_FG, true, x-r, y-r, 2*r, 2*r, 0, 360*64);
	p = ERAD + med/sed*(SRAD-ERAD);
	r = (int)floor(p/MRAD*moonrad + 0.5);
	dl.hook (LVH_DASH);
	dl.arc (LV_FG, true, x-r, y-r, 2*r, 2*r, 0, 360*64);
	dl.hook (LVH_SOLID);

	/* tried to draw a line along path by computing ecl loc +- a few
	 * hours from now but doesn't work since the perspective changes.
	 */
}

/* m_sub: draw an X at the subearth and a circle at the subsolar spot using minfo */
void
lv_sub (const LunarView &lv, const LVDrawIn &in, DrawList &dl)
{
#define	SUBR	4
	int fliplr = in.fliplr, fliptb = in.fliptb;
	int x, y;

	/* subearth point */
	if (lv_ll2xy (lv, minfo.llat, minfo.llong, &x, &y) == 0) {
	    x = FX(x) + BORD;
	    y = FY(y) + BORD;
	    dl.line (LV_ANNOT, true, x-SUBR, y-SUBR, x+SUBR, y+SUBR);
	    dl.line (LV_ANNOT, true, x-SUBR, y+SUBR, x+SUBR, y-SUBR);
	}

	/* subsolar point -- open circle */
	if (lv_ll2xy (lv, minfo.sslat, minfo.srlng + PI/2, &x, &y) == 0) {
	    x = FX(x) + BORD;
	    y = FY(y) + BORD;
	    dl.arc (LV_ANNOT, true, x-SUBR/2, y-SUBR/2,SUBR,SUBR,0,360*64);
	}

	/* anti-subsolar point -- filled circle */
	if (lv_ll2xy (lv, -minfo.sslat, minfo.srlng - PI/2, &x, &y) == 0) {
	    x = FX(x) + BORD;
	    y = FY(y) + BORD;
	    dl.fillArc (LV_ANNOT, true, x-SUBR/2, y-SUBR/2,SUBR,SUBR,0,360*64);
	}
}

/* m_mark_libr: draw a marker to show the limb angle favored by libration */
void
lv_mark_libr (const LunarView &lv, const LVDrawIn &in, DrawList &dl)
{
	int fliplr = in.fliplr, fliptb = in.fliptb;
	int r;		/* radius of marker */
	int x, y;	/* center of marker */

	r = moonrad/LMFRAC;
	x = leftmarg + (int)(moonrad*(1 - sin(minfo.limb)));
	y = topmarg  + (int)(moonrad*(1 - cos(minfo.limb)));

	x = FX(x);
	y = FY(y);

	dl.fillArc (LV_ANNOT, true, BORD+x-r, BORD+y-r, 2*r, 2*r, 0, 360*64);
}

/* m_grid: draw a coordinate grid over the image moon */
void
lv_grid (const LunarView &lv, const LVDrawIn &in, DrawList &dl)
{
#define	GSP	degrad(15.0)	/* grid spacing */
#define	FSP	(GSP/4.)	/* fine spacing */
	int fliplr = in.fliplr, fliptb = in.fliptb;
	const int maxpts = (int)(PI/FSP)+1;
	double lt, lg;
	int x, y;

	/* lines of equal lat */
	for (lt = PI/2 - GSP; lt >= -PI/2 + GSP; lt -= GSP) {
	    std::vector<int> xpt;
	    int npts = 0;

	    for (lg = -PI/2; lg <= PI/2; lg += FSP) {
		if (lv_ll2xy(lv, lt, lg, &x, &y) < 0)
		    continue;
		if (npts >= maxpts) {
		    printf ("Moon lat grid overflow\n");
		    abort();
		}
		/* (XPoint holds shorts) */
		xpt.push_back ((short)(FX(x) + BORD));
		xpt.push_back ((short)(FY(y) + BORD));
		npts++;
	    }
	    dl.lines (LV_ANNOT, true, xpt, 0);
	}

	/* lines of equal longitude */
	for (lg = -PI/2; lg <= PI/2; lg += GSP) {
	    std::vector<int> xpt;
	    int npts = 0;

	    for (lt = -PI/2; lt <= PI/2; lt += FSP) {
		if (lv_ll2xy(lv, lt, lg, &x, &y) < 0)
		    continue;
		if (npts >= maxpts) {
		    printf ("Moon lng grid overflow\n");
		    abort();
		}
		xpt.push_back ((short)(FX(x) + BORD));
		xpt.push_back ((short)(FY(y) + BORD));
		npts++;
	    }
	    dl.lines (LV_ANNOT, true, xpt, 0);
	}
}

/* m_wantlabel: return 1 if we want to show mp's label now, else 0. */
int
lv_wantlabel (const MoonDB *mp, const LVDrawIn &in)
{
	/* always show if marked as persistent and labels are on */
	if (in.labels && mp->pl)
	    return (1);

	/* or if want spacecraft and it appears to be one and
	 * we are at full size or this is an Apollo site
	 */
	if (in.spacecraft && strstr (mp->type, "Landing")
		    && (in.shrink == 1 || strstr (mp->name, "Apollo")))
	    return (1);

	return (0);
}

/* m_labels: label the database entries marked for name display */
void
lv_labels (const LunarView &lv, const LVDrawIn &in, DrawList &dl)
{
	int fliplr = in.fliplr, fliptb = in.fliptb;
	MoonDB *mp;

	dl.hook (LVH_FONT);

	for (mp = moondb; mp < &moondb[nmoondb]; mp++)
	    if (lv_wantlabel(mp, in)) {
		char *n = mp->name;
		int l = (int)strlen (n);
		int x = FX(mp->x)+BORD;
		int y = FY(mp->y)+BORD;

		if (strstr (mp->type, "Landing")) {
		    dl.arc (LV_ANNOT, true, x-2, y-2, 5, 5, 0, 360*64);
		    dl.string (LV_ANNOT, true, x, y-5, n, l);
		} else 
		    dl.string (LV_ANNOT, true, x, y, n, l);
	    }
}

/* m_orientation: the N/S E/W labels on the four edges; we are showing lunar coords. */
void
lv_orientation (const LunarView &lv, const LVDrawIn &in, DrawList &dl)
{
	int fw = in.fw, fa = in.fa, fd = in.fd;

	dl.hook (LVH_FONT);
	dl.string (LV_ANNOT, true, BORD+(mncols-fw)/2, BORD-fd-LGAP,
					    in.fliptb ? "S" : "N", 1);
	dl.string (LV_ANNOT, true, BORD+(mncols-fw)/2,BORD+mnrows+fa+LGAP,
					    in.fliptb ? "N" : "S", 1);
	dl.string (LV_ANNOT, true, BORD-fw-LGAP, BORD+(mnrows+fa)/2,
					    in.fliplr ? "E" : "W", 1);
	dl.string (LV_ANNOT, true, BORD+mncols+LGAP, BORD+(mnrows+fa)/2,
					    in.fliplr ? "W" : "E", 1);
}
