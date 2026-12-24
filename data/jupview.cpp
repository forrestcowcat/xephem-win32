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
/* jupview.cpp: the Jupiter view (see moonview.h).  [patched] 14, requested by Forrest Cowcat: the drawing of
 * GUI/xephem/jupmenu.cpp (jm_draw_map, jm_fimage, jm_timage, j_calibline, jm_ano, jt_ano) moved here
 * line for line; what was an X call is now an entry in a DrawList, in the same order.
 */
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "moonview.h"
#include "xedata.h"

#define	MAXSCALE	20.0	/* max scale mag factor */
#define	NORM		27.0	/* max Callisto orbit radius */
#define	MAPSCALE(r)	((r)*((int)nx)/NORM/2*scale)
#define	XCORD(x)	((int)(((int)nx)/2.0 + ew*MAPSCALE(x) + 0.5))
#define	YCORD(y)	((int)(((int)ny)/2.0 - ns*MAPSCALE(y) + 0.5))
#define ZCORD(z)        ((int)(((int)ny)/2.0 +    MAPSCALE(z) + 0.5))

/* jm_fimage: front image of Jupiter at the given location, size and rotation.
 * factoids: default orientation is E on right, S on top. So, GRS moves from
 *   right to left. Spot is in S hemisphere. CML increases with time.
 */
static void
front_image (DrawList &dl, const MoonViewIn &in, Obj *jop, double pole_ra, double pole_dec,
int lx, int ty, int sz, double grs)
{
	Obj *sop = db_basic (SUN);
	const unsigned char *jmappix = in.mappix;
	int flip_tb = in.flip_tb, flip_lr = in.flip_lr;
	int x0, szr, szr2, x, y;
	double limb, climb;
	double tvc, pvc, theta, phi, sa, ca;

	if (!jmappix)
	    return;
	DLOp &op = dl.image (MV_FG, lx, ty, sz, sz);

	/* sky-plane rotation */
	tvc = PI/2.0 - jop->s_dec;
	pvc = jop->s_ra;
	theta = PI/2.0 - pole_dec;
	phi = pole_ra;
	sa = sin(tvc)*sin(theta)*(cos(pvc)*sin(phi) - sin(pvc)*cos(phi));
	ca = sqrt (1.0 - sa*sa);

	/* find angle subtended by earth-sun from planet */
	limb = asin (sin((double)(sop->s_hlong - jop->s_hlong))/jop->s_edist);
	climb = cos(limb);

	/* morph. include effects of sky plane rotation,
	 * x,y limb foreshortening and y latitude stretch.
	 */
	x0 = JUP_MAPGRSX + (int)(grs/(2*PI)*JUP_MAPW) + JUP_MAPW;
	szr = sz/2;
	szr2 = szr*szr;
	for (y = 0; y < sz; y++) {
	    int imy = flip_tb ? y - szr : szr - y;
	    for (x = 0; x < sz; x++) {
		int imx = flip_lr ? szr - x : x - szr;
		double imxp =  imx*ca + imy*sa;
		double imyp = -imx*sa + imy*ca;
		double imy2 = imyp*imyp;
		double imr2 = imxp*imxp + imy2;
		double xcut = sqrt(szr*szr-imyp*imyp)*climb;
		int p;

		if (imr2 >= szr2 || (limb<0&&imxp<-xcut) || (limb>0&&imxp>xcut))
		    p = -1;
		else {
		    double xmult = JUP_MAPW*szr/((2*PI)*sqrt((double)szr2 - imy2));
		    /* [patched] 14, BUGFIXES 16: % of a negative number is negative, which read
		     * before the map row (or before the map)
		     */
		    int xg = ((x0 - (int)(xmult*asin((double)imx/szr)))%JUP_MAPW + JUP_MAPW)%JUP_MAPW;
		    int yg = (3*JUP_MAPH/2 +
				(int)(JUP_MAPH*asin((double)imyp/szr)/PI))%JUP_MAPH;
		    p = (int)jmappix[yg*JUP_MAPW+xg];
		}
		op.img[(size_t)y*sz + x] = (short)p;
	    }
	}
}

/* jm_timage: top image of Jupiter at the given location, size and rotation. */
static void
top_image (DrawList &dl, const MoonViewIn &in, int lx, int ty, int sz, double grs)
{
	const unsigned char *jmappix = in.mappix;
	int flip_tb = in.flip_tb, flip_lr = in.flip_lr;
	int x0, szr, szr2, x, y;
	double xmult, ymult;

	if (!jmappix)
	    return;
	DLOp &op = dl.image (MV_FG, lx, ty, sz, sz);

	/* morph.  (the original also worked out the sky-plane rotation here and did not use it)
	 * TODO: limb darkening, tilt
	 */
	x0 = JUP_MAPGRSX + (int)(grs/(2*PI)*JUP_MAPW) + JUP_MAPW;
	szr = sz/2;
	szr2 = sz*sz/4;
	xmult = JUP_MAPW/(2*PI);
	ymult = (double)JUP_MAPH/sz;
	for (y = 0; y < sz; y++) {
	    double imy = szr - y;
	    double imy2 = imy*imy;
	    for (x = 0; x < sz; x++) {
		double imx = flip_lr ? szr - x : x - szr;
		double imr2 = imx*imx + imy2;
		int p;

		if (imr2 > szr2)
		    p = -1;
		else {
		    int xg = ((x0 - (int)(xmult*atan2(imx,-imy)))%JUP_MAPW + JUP_MAPW)%JUP_MAPW; /* 16 */
		    int yg = (int)(ymult*sqrt(imr2));
		    if (!flip_tb)
			yg = JUP_MAPH-1 - yg;
		    p = (int)jmappix[yg*JUP_MAPW+xg];
		}
		op.img[(size_t)y*sz + x] = (short)p;
	    }
	}
}

/* j_calibline: a calibration line l pixels long centered at [xc,yc] marked with tag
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

void
jup_describe (const MoonViewIn &in, Obj *jop, double jupsize, double cmlII, double pole_ra,
double pole_dec, MoonData md[J_NMOONS], DrawList &main, DrawList &top)
{
	double scale;
	int fmag = in.fmag;
	double grs;
	char c;
	int x, y;
	char buf[64];
	int l;
	unsigned int nx = in.nx, ny = in.ny;
	int ns = in.flip_tb ? -1 : 1;
	int ew = in.flip_lr ? -1 : 1;
	int j_cw = in.font.cw, j_ch = in.font.ch;
	int scale1;
	int i;

	/* first the main graphic */
	scale = pow(MAXSCALE, in.sv/100.0);

	/* erase */
	main.fillRect (MV_BG, false, 0, 0, nx, ny);
	scale1 = (int)floor(MAPSCALE(1)+0.5);

	/* prepare for a new list of things on the screen */
	main.pickReset (MV_SO_MAIN);
	main.pickReset (MV_SO_SHADOW);

	/* draw Jupiter in center with unit radius */
	grs = degrad(in.grsl)-cmlII;
	front_image (main, in, jop, pole_ra, pole_dec, nx/2-scale1, ny/2-scale1, 2*scale1-1, grs);
	main.hook (MV_HOOK_PSPIXMAP);
	main.pick (MV_SO_MAIN, jop, nx/2, ny/2);

	/* draw background objects, if desired.
	 * go out plenty wide to pick up moon during occultations.
	 */
	if (in.skybkg)
	    main.hook (MV_HOOK_SKYBKG, md[0].ra, md[0].dec, jupsize/MAPSCALE(2), degrad(.5));

	/* draw labels */
	c = in.flip_lr ? 'W' : 'E';
	main.string (MV_FG, true, nx-j_cw-1, ny/2-2, &c, 1);
	c = in.flip_tb ? 'N' : 'S';
	main.string (MV_FG, true, (nx-j_cw)/2-1, in.font.ascent, &c, 1);

	/* draw 1' calibration line */
	calibline (main, MV_FG, nx/2, 7*ny/8, "1'", j_cw*2, j_ch+4,
				(int)MAPSCALE(degrad(1.0/60.0)/(jupsize/2)));

	/* draw each moon and its shadow
	 */
	for (i = 1; i < J_NMOONS; i++) {
	    double mx = md[i].x;
	    double my = md[i].y;
	    double mag = md[i].mag;
	    int diam;
	    Obj o;

	    /* skip if behind or in shadow */
	    if (!md[i].evis || !md[i].svis)
		continue;

	    diam = magdiam (fmag, 1, jupsize/(2*scale1), mag, 0.0);
	    if (in.brmoons)
		diam += 3;
	    if (diam <= 0)
		continue;	/* too faint */

	    /* moon */
	    x = XCORD(mx);
	    y = YCORD(my);
	    if (diam == 1)
		main.point (MV_XOR, true, x, y);
	    else
		main.star (MV_XOR, true, x-diam/2, y-diam/2, diam);

	    /* add moon to list of screen objects drawn */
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
		main.string (MV_XOR, true, x-j_cw/2, y+2*j_ch, md[i].tag,
							(int)strlen(md[i].tag));
	}

	/* user annotation */
	main.hook (MV_HOOK_ANNOT);

	/* then the top view, if desired */

	if (!in.want_top)
	    return;

	/* erase */
	nx = in.tnx;
	ny = in.tny;
	top.fillRect (MV_BG, false, 0, 0, nx, ny);

	/* draw jupiter in center with unit radius, cover dark side */
	top_image (top, in, nx/2-scale1, ny/2-scale1, 2*scale1-1, grs);
	i = (int)(-ew*64*raddeg(asin(sin(degrad(jop->s_elong))/jop->s_sdist)));
	top.fillArc (MV_BG, false, nx/2-scale1-1, ny/2-scale1-1, 2*scale1+1, 2*scale1+1, i, 180*64);
	top.pickReset (MV_SO_TOP);
	top.pick (MV_SO_TOP, jop, nx/2, ny/2);

	/* draw each moon
	 */
	for (i = 1; i < J_NMOONS; i++) {
	    double mx = md[i].x;
	    double mz = md[i].z;
	    double mag = md[i].mag;
	    int diam;
	    Obj o;

	    /* skip if in shadow */
	    if (!md[i].svis)
		continue;

	    diam = magdiam (fmag, 1, jupsize/(2*scale1), mag, 0.0);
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

	    /* add moon to list of screen objects drawn */
	    memset (&o, 0, sizeof(o));
	    (void) strcpy (o.o_name, md[i].full);
	    set_smag (&o, mag);
	    o.s_ra = (float)md[i].ra;
	    o.s_dec = (float)md[i].dec;
	    top.pick (MV_SO_TOP, &o, x, y);

	    if (in.tags && md[i].tag)
		top.string (MV_XOR, false, x-j_cw/2, y+2*j_ch, md[i].tag,
							(int)strlen(md[i].tag));
	}

	/* draw labels */

	l = sprintf (buf, "%s Pole", in.flip_tb ? "North" : "South");
	top.string (MV_FG, false, (nx-j_cw*l)/2, j_ch, buf, l);
	top.string (MV_FG, false, nx/2, ny-j_ch, "to Earth", 8);
	top.lines (MV_FG, false, {(int)nx/2 - 15, (int)ny - 2*j_ch, 0, 3*j_ch/2, -3, -3*j_ch/4,
						6, 0, -3, 3*j_ch/4}, 1);

	/* user annotation */
	top.hook (MV_HOOK_ANNOT);
}
