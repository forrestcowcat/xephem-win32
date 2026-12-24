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
/* moonview.cpp: the Uranus and Mars-moons views, and the annotation coordinates of all four (see
 * moonview.h).  [patched] 14, requested by Forrest Cowcat: um_draw_map / u_calibline (uranusmenu.cpp)
 * and marsm_draw_map / marsm_calibline (marsmmenu.cpp) were the same code but for the numbers below
 * and where the Mars view drew moon tags and the calibration line only on the screen.  Moved here line for line; what was an
 * X call is now an entry in a DrawList, in the same order.
 */
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "moonview.h"
#include "xedata.h"

#define	MAPSCALE(r)	((r)*((int)nx)/NORM/2*scale)
#define	XCORD(x)	((int)(((int)nx)/2.0 + ew*MAPSCALE(x) + 0.5))
#define	YCORD(y)	((int)(((int)ny)/2.0 - ns*MAPSCALE(y) + 0.5))
#define ZCORD(z)        ((int)(((int)ny)/2.0 +    MAPSCALE(z) + 0.5))

struct ViewSpec {
    double maxscale;		/* MAXSCALE: max scale mag factor */
    double norm;		/* NORM: max radius; used to normalize */
    int nmoons;			/* including the planet */
    bool tags_ps;		/* main view's moon tags and calibration line also into PostScript */
    bool topz_int;		/* top view's pixels to Z with (int)ny/2 (the others: /2.0) */
};

static const ViewSpec specs[] = {
    /* MV_JUPITER */ {20.0, 27.0, J_NMOONS, true, true},
    /* MV_SATURN */  {20.0, 27.0, S_NMOONS, true, true},
    /* MV_URANUS */  {10.0, 27.0, U_NMOONS, true, true},
    /* MV_MARS */    {10.0, 100.0, M_NMOONS, false, false},
};

/* u_calibline / marsm_calibline: a calibration line l pixels long centered at [xc,yc], with a tick
 * every sixth, marked with tag which is in a bounding box tw x th.
 */
static void
calibline (DrawList &dl, int c, bool ps, int xc, int yc, const char *tag, int tw, int th, int l)
{
	int lx = xc - l/2;
	int rx = lx + l;
	int i;

	dl.line (c, ps, lx, yc, rx, yc);

	for (i = 0; i <= 6; i++) {
	    int x = lx+i*l/6;
	    int dy = 3 + ((i%6)?0:3);

	    dl.line (c, ps, x, yc-dy, x, yc+dy);
	}

	dl.string (c, ps, xc-tw/2, yc+th, tag, (int)strlen(tag));
}

/* given the loc of the moons, draw a nifty little picture.
 * scale of the locations is in terms of planet radii == 1.
 * unflipped view is S up, E right.
 * planet itself is in md[0], moons in md[1..nmoons-1].
 *     +md[].x: East, planet radii
 *     +md[].y: South, planet radii
 *     +md[].z: in front, planet radii
 */
static void
describe (const ViewSpec &vs, const MoonViewIn &in, Obj *pop, double psize, MoonData md[],
DrawList &main, DrawList &top)
{
	const double MAXSCALE = vs.maxscale;
	const double NORM = vs.norm;
	double scale;
	int fmag = in.fmag;
	char c;
	int x, y;
	unsigned int nx = in.nx, ny = in.ny;
	int ns = in.flip_tb ? -1 : 1;
	int ew = in.flip_lr ? -1 : 1;
	int cw = in.font.cw, ch = in.font.ch;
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

	/* draw the planet in center with unit radius */
	main.fillArc (MV_FG, true, nx/2-scale1, ny/2-scale1, 2*scale1-1, 2*scale1-1, 0, 360*64);
	main.pick (MV_SO_MAIN, pop, nx/2, ny/2);

	/* draw background objects, if desired.
	 * go out plenty wide to pick up moon during occultations.
	 */
	if (in.skybkg)
	    main.hook (MV_HOOK_SKYBKG, md[0].ra, md[0].dec, psize/MAPSCALE(2), degrad(.5));

	/* draw labels */
	c = in.flip_lr ? 'W' : 'E';
	main.string (MV_FG, true, nx-cw-1, ny/2-2, &c, 1);
	c = in.flip_tb ? 'N' : 'S';
	main.string (MV_FG, true, (nx-cw)/2-1, in.font.ascent, &c, 1);

	/* draw 1' calibration line */
	if (in.tags)
	    calibline (main, MV_FG, vs.tags_ps, nx/2, 5*ny/6, "1'", cw*2, ch+4,
				(int)MAPSCALE(degrad(1.0/60.0)/(psize/2)));

	/* draw each moon and its shadow
	 */
	for (i = 1; i < vs.nmoons; i++) {
	    double mx = md[i].x;
	    double my = md[i].y;
	    double mag = md[i].mag;
	    int diam;
	    Obj o;

	    /* skip if behind or in shadow */
	    if (!md[i].evis || !md[i].svis)
		continue;

	    diam = magdiam (fmag, 1, psize/(2*scale1), mag, 0.0);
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

	    /* add moon to list of screen objects drawn.
	     * [patched] 14, BUGFIXES 17: the Mars view cleared sizeof(0) bytes, not sizeof(o)
	     */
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

	    if (in.tags && md[i].tag)
		main.string (MV_XOR, vs.tags_ps, x-cw/2, y+2*ch, md[i].tag,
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

	/* draw the planet in center with unit radius */
	i = (int)(ew*64*raddeg(asin(sin(degrad(pop->s_elong))/pop->s_sdist)));
	top.fillArc (MV_FG, true, nx/2-scale1, ny/2-scale1, 2*scale1-1, 2*scale1-1, -i, -180*64);
	top.pickReset (MV_SO_TOP);
	top.pick (MV_SO_TOP, pop, nx/2, ny/2);

	/* draw each moon
	 */
	for (i = 1; i < vs.nmoons; i++) {
	    double mx = md[i].x;
	    double mz = md[i].z;
	    double mag = md[i].mag;
	    int diam;
	    Obj o;

	    if (!md[i].svis)
		continue;

	    diam = magdiam (fmag, 1, psize/(2*scale1), mag, 0.0);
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

	    /* add object to list of screen objects drawn (17 here too) */
	    memset (&o, 0, sizeof(o));
	    (void) strcpy (o.o_name, md[i].full);
	    set_smag (&o, mag);
	    o.s_ra = (float)md[i].ra;
	    o.s_dec = (float)md[i].dec;
	    top.pick (MV_SO_TOP, &o, x, y);

	    if (in.tags && md[i].tag)
		top.string (MV_XOR, false, x-cw/2, y+2*ch, md[i].tag, (int)strlen(md[i].tag));
	}

	/* draw label towards earth */
	if (in.tags) {
	    top.string (MV_FG, false, nx/2, ny-ch, "Earth", 5);
	    top.lines (MV_FG, false, {(int)nx/2 - 15, (int)ny - 2*ch, 0, 3*ch/2, -5, -3*ch/4,
						10, 0, -5, 3*ch/4}, 1);
	}

	/* user annotation */
	top.hook (MV_HOOK_ANNOT);
}

void
uranus_describe (const MoonViewIn &in, Obj *uop, double usize, MoonData md[U_NMOONS],
DrawList &main, DrawList &top)
{
	describe (specs[MV_URANUS], in, uop, usize, md, main, top);
}

void
marsm_describe (const MoonViewIn &in, Obj *mop, double msize, MoonData md[M_NMOONS],
DrawList &main, DrawList &top)
{
	describe (specs[MV_MARS], in, mop, msize, md, main, top);
}

/* jm_ano, sm_ano, um_ano, marsm_ano: convert planet X/Y to/from X windows coords depending on w2x.
 * return whether visible.
 */
int
mv_main_xy (MoonViewKind k, unsigned nx, unsigned ny, int sv, int flip_tb, int flip_lr,
double *pX, double *pY, int *xp, int *yp, int w2x)
{
	const double NORM = specs[k].norm;
	int ns = flip_tb ? -1 : 1;
	int ew = flip_lr ? -1 : 1;
	double scale = pow(specs[k].maxscale, sv/100.0);

	if (w2x) {
	    *xp = XCORD(*pX);
	    *yp = YCORD(*pY);
	} else {
	    *pX = 2*NORM*(*xp-(int)nx/2.0)/(ew*(int)nx*scale);
	    *pY = 2*NORM*((int)ny/2.0-*yp)/(ns*(int)ny*scale);
	}

	return (*xp>=0 && *xp<(int)nx && *yp>=0 && *yp<(int)ny);
}

/* jt_ano, st_ano, ut_ano, mtm_ano: convert planet X/Z to/from X windows coords depending on w2x.
 * return whether visible.
 */
int
mv_top_xy (MoonViewKind k, unsigned nx, unsigned ny, int sv, int flip_lr, double *pX, double *pZ,
int *xp, int *yp, int w2x)
{
	const double NORM = specs[k].norm;
	int ew = flip_lr ? -1 : 1;
	double scale = pow(specs[k].maxscale, sv/100.0);

	if (w2x) {
	    *xp = XCORD(*pX);
	    *yp = ZCORD(*pZ);
	} else {
	    *pX = 2*NORM*(*xp-(int)nx/2.0)/(ew*(int)nx*scale);
	    if (specs[k].topz_int)
		*pZ = 2*NORM*(*yp-(int)ny/2)/((int)ny*scale);
	    else
		*pZ = 2*NORM*(*yp-(int)ny/2.0)/((int)ny*scale);
	}

	return (*xp>=0 && *xp<(int)nx && *yp>=0 && *yp<(int)ny);
}
