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
/* satview.cpp: the Saturn view (see moonview.h).  [patched] 14, requested by Forrest Cowcat: the
 * drawing of GUI/xephem/satmenu.cpp (sm_draw_map, sm_fimage, sm_calibline, sm_closesttilt) moved here
 * line for line; what was an X call is now an entry in a DrawList, in the same order.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "moonview.h"
#include "xedata.h"

#define	MAXSCALE	20.0	/* max scale mag factor */
#define	NORM		27.0	/* max Callisto orbit radius */
#define	MAPSCALE(r)	((r)*((int)nx)/NORM/2*scale)
#define	XCORD(x)	((int)(((int)nx)/2.0 + ew*MAPSCALE(x) + 0.5))
#define	YCORD(y)	((int)(((int)ny)/2.0 - ns*MAPSCALE(y) + 0.5))
#define ZCORD(z)        ((int)(((int)ny)/2.0 +    MAPSCALE(z) + 0.5))

static int simtilts[] = {0, 4, 10, 16, 20, 24};	/* available image tilts */

/* given a tilt return suffix of closest image, sign same as tilt */
int
sat_closesttilt (double tilt)
{
	double minerr = 1e10;
	int mini = 0;
	int sign;
	int i;

	tilt = raddeg(tilt);
	if (tilt < 0) {
	    tilt = -tilt;
	    sign = -1;
	} else
	    sign = 1;

	for (i = 0; i < (int)(sizeof(simtilts)/sizeof(simtilts[0])); i++) {
	    double err = fabs(simtilts[i] - tilt);
	    if (err < minerr) {
		mini = i;
		minerr = err;
	    }
	}

	return (simtilts[mini] * sign);
}

/* sm_fimage: front image of Saturn. sz is pixels for 1 planet diameter.
 * lx and ly are position of upper left corner of square surrounding planet.
 * factoids: default orientation is E on right, S on top.
 */
static void
front_image (DrawList &dl, const MoonViewIn &in, Obj *sop, double pole_ra, double pole_dec,
int lx, int ty, int sz)
{
	const unsigned char *smappix = in.mappix;
	int flip_tb = in.flip_tb, flip_lr = in.flip_lr;
	int imsz;
	int imx, imy;
	double scale;
	double tvc, pvc, theta, phi, sa, ca;

	/* assume gif height is exactly one planet diameter, and width just
	 * contains rings. create image that is square with width equal to
	 * gif width at same scale.
	 */
	scale = (double)SAT_MAPH/sz;
	imsz = sz*SAT_MAPW/SAT_MAPH;

	DLOp &op = dl.image (MV_FG, lx-(imsz-sz)/2, ty-(imsz-sz)/2, imsz, imsz);

	/* use background color wherever gif pixels match one in its corner,
	 * assumed to be gif's background color
	 */
	op.bgidx = smappix[0];

	/* sky-plane rotation */
	tvc = PI/2.0 - sop->s_dec;
	pvc = sop->s_ra;
	theta = PI/2.0 - pole_dec;
	phi = pole_ra;
	sa = sin(tvc)*sin(theta)*(cos(pvc)*sin(phi) - sin(pvc)*cos(phi));
	ca = sqrt (1.0 - sa*sa);

	/* fill xip, include effects of sky plane rotation about center */
	for (imy = 0; imy < imsz; imy++) {
	    int imycf = (flip_tb ? imsz - imy - 1 : imy) - imsz/2;
	    for (imx = 0; imx < imsz; imx++) {
		int imxcf = (flip_lr ? imsz - imx - 1 : imx) - imsz/2;
		int gx= (int)floor((imxcf*ca - imycf*sa)*scale + SAT_MAPW/2 + .5);
		int gy= (int)floor((imxcf*sa + imycf*ca)*scale + SAT_MAPH/2 + .5);
		int p;

		if (gx < 0 || gx >= SAT_MAPW || gy < 0 || gy >= SAT_MAPH)
		    p = -1;
		else
		    p = (int)smappix[gy*SAT_MAPW+gx];
		op.img[(size_t)imy*imsz + imx] = (short)p;
	    }
	}
}

/* sm_calibline: a calibration line l pixels long centered at [xc,yc] marked with tag
 * which is in a bounding box tw x th.
 */
static void
calibline (DrawList &dl, int c, int xc, int yc, const char *tag, int tw, int th, int l)
{
	int lx = xc - l/2;
	int rx = lx + l;

	dl.line (c, true, lx, yc, rx, yc);
	dl.line (c, true, lx, yc-3, lx, yc+3);
	dl.line (c, true, rx, yc-3, rx, yc+3);
	dl.string (c, true, xc-tw/2, yc+th, tag, (int)strlen(tag));
}

/* given the loc of the moons, draw a nifty little picture.
 * scale of the locations is in terms of saturn radii == 1.
 * unflipped view is S up, E right.
 * positive tilt means the front rings are tilted southward, in rads.
 * planet itself is in md[0], moons in md[1..S_NMOONS-1].
 *     +md[].x: East, sat radii
 *     +md[].y: South, sat radii
 *     +md[].z: in front, sat radii
 * without a picture (in.mappix NULL) the planet and rings are drawn as lines.
 */
void
sat_describe (const MoonViewIn &in, Obj *sop, double etilt, double satsize, double pole_ra,
double pole_dec, MoonData md[S_NMOONS], DrawList &main, DrawList &top)
{
#define RLW     3       /* ring line width, pixels */
#define	IRR	1.528	/* inner edge of ring system */
#define	ORR	2.267	/* outter edge of A ring */

	double scale;
	int fmag = in.fmag;
	char c;
	int x, y;
	int irw, orw, irx, iry, orx, ory;
	unsigned int nx = in.nx, ny = in.ny;
	int ns = in.flip_tb ? -1 : 1;
	int ew = in.flip_lr ? -1 : 1;
	int s_cw = in.font.cw, s_ch = in.font.ch;
	int scale1;
	int i, b;

	/* first the main graphic */
	scale = pow(MAXSCALE, in.sv/100.0);

	/* erase */
	main.fillRect (MV_BG, false, 0, 0, nx, ny);
	scale1 = (int)floor(MAPSCALE(1)+0.5);

	/* prepare for a new list of things on the screen */
	main.pickReset (MV_SO_MAIN);
	main.pickReset (MV_SO_SHADOW);

	/* draw saturn in center with unit radius */
	if (!in.mappix) {
	    /* can't load image so draw graphically.
	     * rings of radius IRR and ORR.
	     * draw rings in front of planet using xor.
	     * positive tilt means the front rings are tilted southward.
	     * always draw the solid s_fgc last in case we are near the ring
	     * plane.
	     */
	    int irh = (int)(MAPSCALE(2*IRR*fabs(sin(etilt))));
	    int orh = (int)(MAPSCALE(2*ORR*fabs(sin(etilt))));
	    irw = (int)(MAPSCALE(2*IRR));
	    orw = (int)MAPSCALE(2*ORR);
	    irx = (int)(nx/2 - MAPSCALE(IRR));
	    iry = (int)(ny/2 - MAPSCALE(IRR*fabs(sin(etilt))));
	    orx = (int)(nx/2 - MAPSCALE(ORR));
	    ory = (int)(ny/2 - MAPSCALE(ORR*fabs(sin(etilt))));
	    main.fillArc (MV_FG, true, nx/2-scale1, ny/2-scale1, 2*scale1-1, 2*scale1-1, 0, 360*64);
	    if (irh < RLW || orh < RLW) {
		/* too near the ring plane to draw a fill ellipse */
		main.line (MV_FG, true, orx, ny/2, nx-orx, ny/2);
	    } else {
		/* near rings are up if tilt is positive and we are not
		 * flipping n/s or if tilt is negative and we are flipping n/s.
		 */
		int nearup = ((etilt>0.0) == !in.flip_tb);

		main.arc (MV_XOR, true, irx, iry, irw, irh, nearup ? 0 : 180*64, 180*64-1);
		main.arc (MV_XOR, true, orx, ory, orw, orh, nearup ? 0 : 180*64, 180*64-1);
		main.arc (MV_FG, true, irx, iry, irw, irh, nearup ? 180*64 : 0, 180*64-1);
		main.arc (MV_FG, true, orx, ory, orw, orh, nearup ? 180*64 : 0, 180*64-1);
	    }
	} else {
	    front_image (main, in, sop, pole_ra, pole_dec, nx/2-scale1, ny/2-scale1, 2*scale1-1);
	    main.hook (MV_HOOK_PSPIXMAP);
	}
	main.pick (MV_SO_MAIN, sop, nx/2, ny/2);

	/* draw background objects, if desired.
	 * go out plenty wide to pick up moon during occultations.
	 */
	if (in.skybkg)
	    main.hook (MV_HOOK_SKYBKG, md[0].ra, md[0].dec, satsize/MAPSCALE(2), degrad(.5));

	/* draw labels */
	c = in.flip_lr ? 'W' : 'E';
	main.string (MV_FG, true, nx-s_cw-1, ny/2-2, &c, 1);
	c = in.flip_tb ? 'N' : 'S';
	main.string (MV_FG, true, (nx-s_cw)/2-1, in.font.ascent, &c, 1);

	/* draw 1' calibration line */
	if (in.tags)
	    calibline (main, MV_FG, nx/2, 5*ny/6, "1'", s_cw*2, s_ch+4,
				(int)MAPSCALE(degrad(1.0/60.0)/(satsize/2)));

	/* draw each moon
	 */
	for (i = 1; i < S_NMOONS; i++) {
	    double mx = md[i].x;
	    double my = md[i].y;
	    double mag = md[i].mag;
	    int diam;
	    Obj o;

	    /* skip if behind or in shadow */
	    if (!md[i].evis || !md[i].svis)
		continue;

	    diam = magdiam (fmag, 1, satsize/(2*scale1), mag, 0.0);
	    if (in.brmoons)
		diam += 3;
	    if (diam <= 0)
		continue;	/* too faint */

	    x = XCORD(mx);
	    y = YCORD(my);
	    if (diam == 1)
		main.point (MV_XOR, true, x, y);
	    else
		main.star (MV_XOR, true, x-diam/2, y-diam/2, diam);

	    /* add object to list of screen objects drawn */
	    memset (&o, 0, sizeof(o));
	    (void) strcpy (o.o_name, md[i].full);
	    set_smag (&o, mag);
	    o.s_ra = (float)md[i].ra;
	    o.s_dec = (float)md[i].dec;
	    main.pick (MV_SO_MAIN, &o, x, y);

	    /* shadow, if in front */
	    if (md[i].pshad) {
		int scx = XCORD(md[i].sx);
		int scy = YCORD(md[i].sy);

		main.star (MV_BG, true, scx-diam/2, scy-diam/2, diam);
		sprintf (o.o_name, "%s shadow",  md[i].full);
		main.pick (MV_SO_SHADOW, &o, scx, scy);
	    }

	    /* labels last to cover all */
	    if (in.tags && md[i].tag)
		main.string (MV_XOR, true, x-s_cw/2, y+2*s_ch, md[i].tag,
							(int)strlen(md[i].tag));
	}

	main.hook (MV_HOOK_ANNOT);

	/* then the top view, if desired */

	if (!in.want_top)
	    return;

	/* erase */
	nx = in.tnx;
	ny = in.tny;
	top.fillRect (MV_BG, false, 0, 0, nx, ny);

	/* draw saturn in center with unit radius */
	i = (int)(ew*64*raddeg(asin(sin(degrad(sop->s_elong))/sop->s_sdist)));
	top.fillArc (MV_FG, true, nx/2-scale1, ny/2-scale1, 2*scale1-1, 2*scale1-1, -i, -180*64);
	top.pickReset (MV_SO_TOP);
	top.pick (MV_SO_TOP, sop, nx/2, ny/2);

	/* rings of radius IRR and ORR... simple arcs from up here */
	irw = (int)(MAPSCALE(2*IRR));
	orw = (int)(MAPSCALE(2*ORR));
	irx = (int)(nx/2 - MAPSCALE(IRR));
	iry = (int)(ny/2 - MAPSCALE(IRR));
	orx = (int)(nx/2 - MAPSCALE(ORR));
	ory = (int)(ny/2 - MAPSCALE(ORR));
	b = (int)(64*raddeg(acos(1./IRR)));
	top.arc (MV_XOR, false, irx, iry, irw, irw, b-i, -(180*64+2*b));
	b = (int)(64*raddeg(acos(1./ORR)));
	top.arc (MV_XOR, false, orx, ory, orw, orw, b-i, -(180*64+2*b));

	/* draw each moon
	 */
	for (i = 1; i < S_NMOONS; i++) {
	    double mx = md[i].x;
	    double mz = md[i].z;
	    double mag = md[i].mag;
	    int diam;
	    Obj o;

	    if (!md[i].svis)
		continue;

	    diam = magdiam (fmag, 1, satsize/(2*scale1), mag, 0.0);
	    if (in.brmoons)
		diam += 3;
	    if (diam <= 0)
		continue;	/* too faint */

	    x = XCORD(mx);
	    y = ZCORD(mz);
	    if (diam == 1)
		top.point (MV_XOR, false, x, y);
	    else
		top.fillArc (MV_XOR, false, x-diam/2, y-diam/2, diam, diam, 0, 360*64);

	    /* add object to list of screen objects drawn */
	    memset (&o, 0, sizeof(o));
	    (void) strcpy (o.o_name, md[i].full);
	    set_smag (&o, mag);
	    o.s_ra = (float)md[i].ra;
	    o.s_dec = (float)md[i].dec;
	    top.pick (MV_SO_TOP, &o, x, y);

	    if (in.tags && md[i].tag)
		top.string (MV_XOR, false, x-s_cw/2, y+2*s_ch, md[i].tag,
							(int)strlen(md[i].tag));
	}

	/* draw label towards earth */
	if (in.tags) {
	    top.string (MV_FG, false, nx/2, ny-s_ch, "Earth", 5);
	    top.lines (MV_FG, false, {(int)nx/2 - 15, (int)ny - 2*s_ch, 0, 3*s_ch/2, -5, -3*s_ch/4,
						10, 0, -5, 3*s_ch/4}, 1);
	}

	top.hook (MV_HOOK_ANNOT);
#undef RLW
#undef IRR
#undef ORR
}
