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
/* imtools.cpp: see imtools.h.  [patched] 41, requested by Forrest Cowcat.
 * The function bodies are the originals; macros map the statics to the state structs and the
 * Motif calls on the gamma scale and the Reverse toggle to SIContrast fields.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "astro.h"
#include "ip.h"
#include "imtools.h"

char sic_lopixkw[] = "XELOGLUT";	/* our FITS hw for lopix */
char sic_hipixkw[] = "XEHIGLUT";	/* our FITS hw for hipix */
char sic_gammakw[] = "XEGAMMA";	/* our FITS hw for gamma */

#define	GAM_MAX		3.0	/* gamma ranges from 1/GAM_MAX .. GAM_MAX */
#define	DEFGAMMA	75	/* default gamma (in scale's range) */
#define	BORDER		8	/* edge to ignore looking for stars */

#define	SQR(x)	((x)*(x))		/* handy */

/* skyip.cpp statics */
#define	fim		(*fip_)
#define	lopixkw		sic_lopixkw
#define	hipixkw		sic_hipixkw
#define	gammakw		sic_gammakw
#define	lopix		C.lopix
#define	hipix		C.hipix
#define	histo		C.histo
#define	h_mini		C.h_mini
#define	h_maxi		C.h_maxi
#define	h_peaki		C.h_peaki
#define	colormap	C.colormap
#define	ngray		C.ngray
#define	want_inv	C.want_inv
#define	wims		C.wims
#define	XmScaleSetValue(w,v)	(C.gamma = (v), C.gamma_set = 1)
#define	XmScaleGetValue(w,p)	(*(p) = C.gamma)
#define	XmToggleButtonSetState(w,v,n)	(C.inv_set = 1)

/* the zoom: fmag and offsets live in an SVImage, as si_getplace() gives them */
#define	fmag		im.fmag
#define	fximoff		im.fximoff
#define	fyimoff		im.fyimoff
#define	si_win2im(x,y,w,h,a,b)	svv_win2im (im, x, y, w, h, a, b)

/* set global fmag/fximoff/fyimoff for given window and image portion */
void
sic_setMag (SVImage &im, int ww, int wh, double imx, double imy, double imw, double imh)
{
	/* set mag and offsets to display desired portion */
	fmag = wh/imh;
	if (fmag*imw < ww) {
	    /* full width, center in height */
	    fmag = ww/imw;
	    fximoff = imx - 0.5;
	    fyimoff = imy + (imh - wh/fmag)/2 - 0.5;
	} else {
	    /* full height, center in width */
	    fximoff = imx + (imw - ww/fmag)/2 - 0.5;
	    fyimoff = imy - 0.5;
	}
}

/* find a magnification and image offsets to center image such that we always
 * fill the screen, centering and cropping if necessary.
 * in order to establish zoom current context, go through all entries in order.
@param ww, wh;	 window w/h 
@param lr, tb;	 user's notion of what is flipped 
@param *zp;	 zoom info in screen coords, else NULL 
@param nz;		 n zoom entries 
 */
void
sic_chooseMag (SVImage &im, int ww, int wh, int lr, int tb, ZM_Undo * zp, int nz)
{
	double imx, imy;	/* corner of image to display, im pixels */
	double imw, imh;	/* size of image to display, im pixels */
	int fx, fy;		/* flipped coords */

	/* start with no zoom, then work through stack */
	imw = im.fip->sw;
	imh = im.fip->sh;
	imx = 0;
	imy = 0;
	sic_setMag (im, ww, wh, imx, imy, imw, imh);

	for (; nz--; zp++) {
	    /* display cropped portion */
	    double ix0, iy0;	/* one corner of image */
	    double ix1, iy1;	/* other corner of image */

	    fx = lr ? ww - 1 - zp->x0 : zp->x0;
	    fy = tb ? wh - 1 - zp->y0 : zp->y0;
	    si_win2im (fx, fy, ww, wh, &ix0, &iy0);
	    fx = lr ? ww - 1 - zp->x1 : zp->x1;
	    fy = tb ? wh - 1 - zp->y1 : zp->y1;
	    si_win2im (fx, fy, ww, wh, &ix1, &iy1);
	    imw = fabs(ix1-ix0);
	    imh = fabs(iy1-iy0);
	    imx = ix0 < ix1 ? ix0 : ix1;
	    imy = iy0 < iy1 ? iy0 : iy1;
	    sic_setMag (im, ww, wh, imx, imy, imw, imh);
	}
}

/* compute the histogram for fim and put it in histo[].
 */
void
sic_build_histo (SIContrast &C, FImage *fip_)
{
	FImage *fip = &fim;
	CamPix *ip = (CamPix *)fip->image;
	int npix = fip->sw*fip->sh;
	int i;

	/* insure memory */
	if (!histo) {
	    /* [patched] 41, BUGFIXES 29: NCAMPIX entries, a pixel may be MAXCAMPIX */
	    histo = (int *) malloc (NCAMPIX * sizeof(histo[0]));
	    if (!histo) {
		printf ("No memory for histogram\n");
		abort();
	    }
	}

	/* zero the histogram */
	memset ((void *)histo, 0, NCAMPIX*sizeof(histo[0]));

	/* compute histogram */
	for (i = 0; i < npix; i++)
	    histo[(int)(*ip++)]++;

	/* find boundary stats */
	for (h_mini = 0; histo[h_mini] == 0; h_mini++)
	    continue;
	for (h_maxi = NCAMPIX; histo[--h_maxi] == 0; )
	    continue;
	if (h_mini == h_maxi) {
	    if (h_mini > 0)
		h_mini -= 1;
	    else 
		h_maxi += 1;
	}
	h_peaki = 0;
	for (i = h_mini; i <= h_maxi; i++)
	    if (histo[i] > histo[h_peaki])
		h_peaki = i;
}

/* compute the colormap for fim and put in colormap, allowing for method
 * and lo/hi.
 * N.B. if we need the histogram, we assume it's already built.
 */
void
sic_build_colormap (SIContrast &C)
{
	int range = hipix - lopix;
	int g, i;

	/* insure memory */
	if (!colormap) {
	    /* [patched] 41, BUGFIXES 29: NCAMPIX entries, gray_pixel() looks up MAXCAMPIX too */
	    colormap = static_cast<char *>(malloc (NCAMPIX*sizeof(colormap[0])));
	    if (!colormap) {
		printf ("No memory for colormap\n");
		abort();
	    }
	}

	/* build ramp for current gamma setting */
	for (i = 0; i < lopix; i++)
	    colormap[i] = 0;
	XmScaleGetValue (gamma_w, &g);
	for (; i < hipix; i++)
	    colormap[i] = (int)(pow((double)(i-lopix)/range, g/100.0)*ngray);
	for (; i < NCAMPIX; i++)
	    colormap[i] = ngray-1;
}

/* pick a good initial contrast for the new fim.
 * use our keywords if present and reasonable.
 */
void
sic_defContrast (SIContrast &C, FImage *fip_)
{
	int lpix, hpix;
	double gamma;

	if (!getIntFITS (&fim, lopixkw, &lpix) && lpix >= h_mini &&
		!getIntFITS (&fim, hipixkw, &hpix) && hpix <= h_maxi &&
		!getRealFITS (&fim, gammakw, &gamma) && gamma >= 1./GAM_MAX
							&& gamma <= GAM_MAX) {
	    if (lpix > hpix) {
		/* implies inverse video */
		lopix = hpix;
		hipix = lpix;
		want_inv = 1;
	    } else {
		/* normal video */
		lopix = lpix;
		hipix = hpix;
		want_inv = 0;
	    }
	    XmToggleButtonSetState (inv_w, want_inv, False);

	    XmScaleSetValue (gamma_w, (int)(gamma*100));
	} else {
	    sic_wide (C);
	}
}

/* set up lopix and hipix and a resonable gamma for medium contrast setting */
void
sic_mcontrast (SIContrast &C)
{
	lopix = h_peaki - (h_peaki - h_mini)/2;
	hipix = h_peaki + (h_maxi - h_peaki)/2;
	XmScaleSetValue (gamma_w, DEFGAMMA);
}

/* increase contrast */
void
sic_sharper (SIContrast &C)
{
	lopix += (h_peaki-lopix)/3;
	hipix -= (hipix-h_peaki)/3;
}

/* decrease contrast */
void
sic_duller (SIContrast &C)
{
	lopix = (3*lopix - h_peaki)/(3-1);
	if (lopix < h_mini)
	    lopix = h_mini;

	hipix = (3*hipix - h_peaki)/(3-1);
	if (hipix > h_maxi)
	    hipix = h_maxi;

	if (lopix == h_mini && hipix == h_maxi) {
	    int g;
	    XmScaleGetValue (gamma_w, &g);
	    g -= 10;
	    if (g >= (int)(1./GAM_MAX*100))
		XmScaleSetValue (gamma_w, g);
	}
}

/* set to narrow statistical contrast */
void
sic_narrow (SIContrast &C)
{
	lopix = (int)(wims.mean - wims.std/3);
	if (lopix < h_mini)
	    lopix = h_mini;
	hipix = (int)(wims.mean + wims.std/3);
	if (hipix > h_maxi)
	    hipix = h_maxi;
	XmScaleSetValue (gamma_w, DEFGAMMA);
}

/* set to wide statistical contrast */
void
sic_wide (SIContrast &C)
{
	lopix = (int)(wims.mean - wims.std);
	if (lopix < h_mini)
	    lopix = h_mini;
	hipix = (int)(wims.mean + 2*wims.std);
	if (hipix > h_maxi)
	    hipix = h_maxi;
	XmScaleSetValue (gamma_w, DEFGAMMA);
}

/* set to full pixel contrast */
void
sic_full (SIContrast &C)
{
	lopix = h_mini;
	hipix = h_maxi;
	XmScaleSetValue (gamma_w, DEFGAMMA);
}

/* increase brightness */
void
sic_brighter (SIContrast &C)
{
	lopix = (3*lopix - h_peaki)/(3-1);
	if (lopix < h_mini)
	    lopix = h_mini;
	hipix -= (hipix-h_peaki)/3;
}

/* decrease brightness */
void
sic_darker (SIContrast &C)
{
	lopix += (h_peaki-lopix)/3;
	hipix = (3*hipix - h_peaki)/(3-1);
	if (hipix > h_maxi) {
	    int g;
	    hipix = h_maxi;
	    XmScaleGetValue (gamma_w, &g);
	    g += 10;
	    if (g < (int)(GAM_MAX*100))
		XmScaleSetValue (gamma_w, g);
	}
}

/* compute wims based on fim */
void
sic_wholeStats (SIContrast &C, const FImage *fip_)
{
	ImRegion imr;

	imr.im = (CamPix *) fim.image;
	imr.iw = fim.sw;
	imr.ih = fim.sh;
	imr.rx = BORDER;
	imr.ry = BORDER;
	imr.rw = fim.sw - 2*BORDER;
	imr.rh = fim.sh - 2*BORDER;
	regionStats (&imr, &wims);
}

#undef fim
#undef fmag
#undef fximoff
#undef fyimoff
#undef si_win2im

/* imregmenu.cpp */

/* find 2d linear transform of the form x' = Ax+By+C y' = Dx+Ey+F that
 *   transforms coordinate pairs s0 to s1.
 * these equations were derived from working through the matrix ops to:
 *   translate s0's x0 to the origin,
 *   rotate by the angle between s1 and s0,
 *   scale by the ratio of s1 to s0,
 *   translate by s1's x0 position.
 */
void
imr_find2dXform (StarPair *s0, StarPair *s1, XForm *xf)
{
	double Tx, Ty;
	double stheta, ctheta;
	double Txp, Typ;

	/* translate to origin */
	Tx = -s0->x0;
	Ty = -s0->y0;

	/* rotate */
	xf->theta = atan2 (s1->y1 - s1->y0, s1->x1 - s1->x0)
				    - atan2 (s0->y1 - s0->y0, s0->x1 - s0->x0);
	stheta = sin(xf->theta);
	ctheta = cos(xf->theta);

	/* scale */
	xf->scale = sqrt((SQR(s1->y1 - s1->y0) + SQR(s1->x1 - s1->x0)) /
				(SQR(s0->y1 - s0->y0) + SQR(s0->x1 - s0->x0)));

	/* translate to s1 */
	Txp = s1->x0;
	Typ = s1->y0;

	/* done */
	xf->A = xf->scale*ctheta;
	xf->B = -xf->scale*stheta;
	xf->C = xf->scale*(Tx*ctheta - Ty*stheta) + Txp;
	xf->D = xf->scale*stheta;
	xf->E = xf->scale*ctheta;
	xf->F = xf->scale*(Tx*stheta + Ty*ctheta) + Typ;
}

/* transform s to d, using xf.
 */
void
imr_imXform (FImage *s, FImage *d, XForm *xf)
{
	CamPix *sp = (CamPix *) s->image;
	CamPix *dp = (CamPix *) d->image;
	int x, y;

	memset (d->image, 0, d->sw*d->sh*sizeof(CamPix));
	for (y = 0; y < d->sh; y++) {
	    for (x = 0; x < d->sw; x++) {
		int xp = (int)floor(xf->A*x + xf->B*y + xf->C + 0.5);
		int yp = (int)floor(xf->D*x + xf->E*y + xf->F + 0.5);
		if (xp>=0 && xp<s->sw && yp>=0 && yp<s->sh)
		    *dp = sp[xp + yp*s->sw];
		else
		    *dp = 0;
		dp++;
	    }
	}
}

/* update WCS in im, if any, according to pixel shift from s0 to s1 via xf */
void
imr_wcsXform (FImage *im, StarPair *s0, StarPair *s1, XForm *xf)
{
	double r1, d1;

	/* find ra/dec of first star in s1 */
	if (xy2RADec (im, s1->x0, s1->y0, &r1, &d1) < 0)
	    return;

	/* new WCS, use s0 as new reference */
	im->xref = raddeg(r1);
	im->yref = raddeg(d1);
	im->xrefpix = s0->x0;
	im->yrefpix = s0->y0;
	im->xinc *= xf->scale;
	im->yinc *= xf->scale;
	im->rot -= raddeg(xf->theta);

	setRealFITS (im, "CRVAL1", im->xref, 10, "deg ra@ref");
	setRealFITS (im, "CRVAL2", im->yref, 10, "deg dec@ref");
	setRealFITS (im, "CRPIX1", im->xrefpix, 10, "ref pix x");
	setRealFITS (im, "CRPIX2", im->yrefpix, 10, "ref pix y");
	setRealFITS (im, "CDELT1", im->xinc, 10, "deg right/pix");
	setRealFITS (im, "CDELT2", im->yinc, 10, "deg up/pix");
	setRealFITS (im, "CROTA1", im->rot,  10, "deg rot");
	setRealFITS (im, "CROTA2", im->rot,  10, "deg rot");
}

/* skyfits.cpp */

/* poke around in the headers and try to find the mjd of the observation.
 * return 0 if think we found something, else -1
 */
int
imt_fitsObs (FImage *fip, double *mjdp)
{
	char buf[128];
	double x;

	if (!fip)
	    return (-1);

	if (getRealFITS (fip, "JD", &x) == 0) {
	    *mjdp = x - MJD0;
	    return (0);
	}

	if (getRealFITS (fip, "EPOCH", &x) == 0) {
	    year_mjd (x, mjdp);
	    return (0);
	}

	if (getStringFITS (fip, "DATE-OBS", buf) == 0) {
	    /* try ISO 8601 then a few guesses */
	    int a, b, c, d, e, f;
	    if (sscanf (buf, "%d-%d-%dT%d:%d:%d", &a, &b, &c, &d, &e, &f) == 6){
		double day = c + (d + ((e + f/60.0)/60.0))/24.0;
		cal_mjd (b, day, a, mjdp);
		return (0);
	    }
	    if (sscanf (buf, "%d%*[/-]%d%*[/-]%d", &a, &b, &c) == 3) {
		if (a > 1900) {
		    /* yyyy-mm-dd? */
		    cal_mjd (b, (double)c, a, mjdp);
		    return (0);
		} else if (a <= 12 && b <= 31 && c < 100) {
		    /* mm-dd-yy? */
		    c += (c < 50 ? 2000 : 1900);
		    cal_mjd (a, (double)b, c, mjdp);
		    return (0);
		}
	    }
	}
	
	return (-1);
}
