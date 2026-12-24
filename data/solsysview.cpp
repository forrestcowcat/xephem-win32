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
/* solsysview.cpp: see solsysview.h.  [patched] 18, requested by Forrest Cowcat.
 * ss_loc, ss_allobj and the bodies of ss_redraw / st_redraw / hloc_add of
 * GUI/xephem/solsysmenu.cpp, with each X call recorded instead of made.
 */
#include <stdio.h>
#include <string.h>
#include <math.h>

#include "xedata.h"
#include "solsysview.h"

#define	GAP		4	/* from object to its name, pixels */
#define	NECLPT		10	/* approx number of circles in ecliptic grid */
#define	NECLSEG		31	/* segments in each stereo ecliptic line */
#define	BLOBW		2	/* size of dot dot drawn for objects, pixels */
#define	ASCHSZ		50	/* "all objects" are drawn this many to a call */

static const char earthname[] = "Earth";		/* local "Moon" alias */

void
ss_eye (SolSysEye &e, int dist_sv, int hlat_sv, int hlng_sv, int parallax)
{
	double elt, elg;

	e.scale = SS_MINMAG * pow (SS_MAXMAG/SS_MINMAG, dist_sv/100.);
	elt = degrad(hlat_sv);
	e.selt = sin(elt);
	e.celt = cos(elt);
	elg = degrad(hlng_sv+90.0);
	e.selg = sin(elg);
	e.celg = cos(elg);
	e.parallax = parallax;
}

/* compute location of HLoc in window of size [nx,ny].
 * N.B. others assume we only use hp->{x,y,z} and set lp->{sx,sy,sty}
 */
void
ss_loc (HLoc *hp, const SolSysEye &e, unsigned nx, unsigned ny)
{
	double x, y, z;	/* progressive transform values... */
	double xp, yp, zp;
	double xpp, ypp, zpp;
	double back;

	/* initial loc of points[i] */
	x = hp->x;
	y = hp->y;
	z = hp->z;

	/* rotate by -elg about z axis to get to xz plane.
	 * once we rotate up about x to the z axis (next step) that will put
	 * +x to the right and +y up.
	 */
	xp =  x*e.celg + y*e.selg;
	yp = -x*e.selg + y*e.celg;
	zp = z;

	/* rotate by -(PI/2-elt) about x axis to get to z axis.
	 * +x right, +y up, +z towards, all in AU.
	 */
	xpp = xp;
	ypp =  yp*e.selt + zp*e.celt;
	zpp = -yp*e.celt + zp*e.selt;

	/* now, straight ortho projection */
	hp->sx = (int)(nx/2 + xpp*e.scale);
	hp->sy = (int)(ny/2 - ypp*e.scale);

	/* back is y coord, in AU, behind which there is no parallax.
	 * parallax is the offset of the sun (at a=0), in pixels.
	 */
	back = (nx > ny ? nx : ny)/-2.0/e.scale;  /* based on screen size */
	if (zpp < back)
	    hp->stx = hp->sx;
	else
	    hp->stx = hp->sx + (int)(e.parallax*(back-zpp)/back);
}

/* the circumstances of favorite op at np, as hloc_add.
 * N.B. we tag earth's data (from SUN object) as object MOON.
 */
void
ss_hloc (HLoc *hp, Obj *op, Now *np, int lbl)
{
	double sd;

	/* compute the circumstances at np and save in hp->o.
	 * we get earth info from SUN then tag it as MOON.
	 */
	if (op == db_basic(MOON)) {
	    /* really want earth info here; get it from SUN */
	    op = db_basic (SUN);
	    hp->o = *op;
	    op = &hp->o;
	    (void) obj_cir (np, op);
	    sd = op->s_edist;
	    op->pl_code = MOON;
	} else {
	    hp->o = *op;
	    op = &hp->o;
	    (void) obj_cir (np, op);
	    sd = op->s_sdist;
	}

	/* don't inherit SS_WANTLBL */
	op->o_flags &= ~SS_WANTLBL;

	/* compute cartesian coords */
	hp->x = sd*cos((double)op->s_hlat)*cos((double)op->s_hlong);
	hp->y = sd*cos((double)op->s_hlat)*sin((double)op->s_hlong);
	hp->z = sd*sin((double)op->s_hlat);

	/* save the trail info */
	hp->trts.t = mjd;
	hp->trts.lbl = lbl;
}

/* draw all the comets and asteroids in the db, as ss_allobj.
 * the main view also lists them in out.allp.
 */
static void
allobj (DrawList &dl, SolSysIn &in, SolSysOut &out)
{
	Now *np = in.np;
	std::vector<int> xps, xls, xas;		/* points, segments, arcs: ASCHSZ at most */
	int dbmask = ELLIPTICALM | HYPERBOLICM | PARABOLICM;
	int stview = in.stview;
	Obj *op;
	DBScan dbs;

	for (db_scaninit(&dbs, dbmask, NULL, 0); (op = db_scan(&dbs))!=NULL; ) {
	    double sd;
	    HLoc hl;

	    if ((*in.dateok) (np, op) < 0)
		continue;

	    db_update (op);
	    if (!out.allop)
		out.allop = op;		/* use first asteriod for gc */

	    sd = op->s_sdist;
	    hl.x = sd*cos((double)op->s_hlat)*cos((double)op->s_hlong);
	    hl.y = sd*cos((double)op->s_hlat)*sin((double)op->s_hlong);
	    hl.z = sd*sin((double)op->s_hlat);

	    ss_loc (&hl, in.eye, in.nx, in.ny);

	    if (!stview)
		out.allp.push_back (AllP{op, (short)hl.sx, (short)hl.stx, (short)hl.sy});

	    /* draw object, possibly with a leg to the ecliptic.
	     * draw as a blob if want legs, else just a point
	     */
	    if (in.legs) {
		HLoc leghl;

		/* the blob */
		xas.push_back ((short)((stview ? hl.stx : hl.sx) - BLOBW/2));
		xas.push_back ((short)hl.sy);
		xas.push_back (BLOBW);
		xas.push_back (BLOBW);
		xas.push_back (0);
		xas.push_back (360*64);
		if (xas.size() == 6*ASCHSZ) {
		    dl.arcs (SS_ALL, true, xas);
		    xas.clear();
		}

		/* the leg */
		leghl = hl;
		leghl.z = 0;
		ss_loc (&leghl, in.eye, in.nx, in.ny);
		xls.push_back (stview ? (short)hl.stx : (short)hl.sx);
		xls.push_back ((short)hl.sy);
		xls.push_back (stview ? (short)leghl.stx : (short)leghl.sx);
		xls.push_back ((short)leghl.sy);
		if (xls.size() == 4*ASCHSZ) {
		    dl.segments (SS_ALL, true, xls);
		    xls.clear();
		}
	    } else {
		xps.push_back (stview ? (short)hl.stx : (short)hl.sx);
		xps.push_back ((short)hl.sy);
		if (xps.size() == 2*ASCHSZ) {
		    dl.points (SS_ALL, true, xps, 0);
		    xps.clear();
		}
	    }

	    /* draw label if persistent */
	    if (op->o_flags & SS_WANTLBL)
		dl.string (SS_ALL, true, stview ? hl.stx+GAP : hl.sx+GAP, hl.sy, op->o_name,
							    (int)strlen(op->o_name));
	}

	/* clean up any partial items */
	if (!xps.empty())
	    dl.points (SS_ALL, true, xps, 0);
	if (!xls.empty())
	    dl.segments (SS_ALL, true, xls);
	if (!xas.empty())
	    dl.arcs (SS_ALL, true, xas);
}

void
ss_describe (DrawList &dl, SolSysIn &in, SolSysOut &out)
{
	const SolSysEye &e = in.eye;
	int st = in.stview;
	unsigned nx = in.nx, ny = in.ny;
	int i;

	out.allop = NULL;
	out.anytrails = 0;
	out.allp.clear();

	/* clear */
	dl.fillRect (SS_BG, false, 0, 0, (int)nx, (int)ny);

	/* draw the ecliptic plane, if desired */
	if (in.ecliptic) {
	    double minau, maxau;
	    double aus[NECLPT+2];
	    char spacing[64];
	    int nau;

	    dl.hook (SS_HOOK_EFONT);

	    minau = 0;
	    maxau = nx > ny ? nx/2.0/e.scale : ny/2.0/e.scale;
	    nau = tickmarks (minau, maxau, NECLPT, aus);

	    /* draw tick mark spacing message in upper left corner */
	    (void) snprintf (spacing, sizeof(spacing), "%g AU", aus[1] - aus[0]);
	    dl.string (SS_ECL, !st, 1, 15, spacing, (int)strlen(spacing));

	    /* draw each grid line.
	     * the main view uses simple elipses, the stereo view polylines drawn in world
	     * coords.
	     */
	    for (i = 0; i < nau; i++) {
		double au = aus[i];

		if (au <= 0.0)
		    continue;

		if (!st) {
		    int arcx, arcy, arcw, arch;
		    HLoc hhl, whl;		/* width and height */

		    whl.x = au*e.celg;		/* a point to the right */
		    whl.y = au*e.selg;
		    whl.z = 0.0;
		    ss_loc (&whl, e, nx, ny);
		    hhl.x = -au*e.selg;	/* a point up */
		    hhl.y = au*e.celg;
		    hhl.z = 0.0;
		    ss_loc (&hhl, e, nx, ny);
		    if (e.selt < 0.0)
			hhl.sy = (int)ny - hhl.sy;

		    arcx = (int)nx - whl.sx;
		    arcy = hhl.sy;
		    arcw = 2*whl.sx - (int)nx - 1;
		    arch = (int)ny - 2*hhl.sy - 1;
		    if (arch <= 0)
			arch = 1;	/* avoid pushing our luck with XDrawArc */
		    if (arcw <= 0)
			arcw = 1;	/* avoid pushing our luck with XDrawArc */
		    dl.arc (SS_ECL, true, arcx, arcy, arcw, arch, 0, 360*64);
		} else {
		    std::vector<int> xps;	/* NECLSEG+1 to close */
		    int s;

		    for (s = 0; s < NECLSEG; s++) {
			double hlng = s*2*PI/NECLSEG;
			HLoc hloc;

			hloc.x = au*cos(hlng);
			hloc.y = au*sin(hlng);
			hloc.z = 0.0;
			ss_loc (&hloc, e, nx, ny);
			xps.push_back ((short) hloc.stx);
			xps.push_back ((short) hloc.sy);
		    }
		    xps.push_back (xps[0]);	/* close */
		    xps.push_back (xps[1]);
		    dl.lines (SS_ECL, false, xps, 0);
		}
	    }
	}

	/* now draw the "all" objects, if interested */
	if (in.dbtoo)
	    allobj (dl, in, out);

	/* overlay each favorite and any additional points as trails. */
	for (i = 0; i < in.nfavs; i++) {
	    int np = in.npoints[i];
	    Obj *op = in.favs[i];
	    int c = SS_FAV + i;

	    if (!is_ssobj(op))
		continue;

	    if (np > 0) {
		int j;

		for (j = 0; j < np; j++) {
		    HLoc *hp = &in.points[i][j];
		    HLoc leghl; /* for projection of planet on ecliptic plane */

		    if (!in.trails && j > 0)
			break;

		    /* compute screen location */
		    ss_loc (hp, e, nx, ny);
		    int hx = st ? hp->stx : hp->sx;

		    /* draw leg down to ecliptic if desired */
		    if (in.legs) {
			leghl = *hp;
			leghl.z = 0;
			ss_loc (&leghl, e, nx, ny);
			dl.line (c, true, hx, hp->sy, st ? leghl.stx : leghl.sx, leghl.sy);
		    }

		    /* draw a blob for the object */
		    dl.arc (c, true, hx-1, hp->sy-1, BLOBW, BLOBW, 0, 64*360);

		    /* connect and draw time stamp if more than one trail point.
		     * (first point is current pos; 2nd is first of trail set)
		     * we do our own tick marks.
		     */
		    if (j > 1) {
			HLoc *pp = &in.points[i][j-1];	/* prior trail point */

			dl.hook (SS_HOOK_TRAIL, i, j, st ? pp->stx : pp->sx, pp->sy, hx, hp->sy);
			dl.ops.back().color = c;
			out.anytrails++;
		    }

		    /* draw the SUN as a circle at the center */
		    if (op == db_basic(SUN))
			dl.arc (c, true, hx-3, hp->sy-3, 7, 7, 0, 64*360);

		    /* draw the object name if desired.
		     * first item on list uses real object's flags.
		     */
		    if (j > 0)
			op = &hp->o;
		    if ((op->o_flags & SS_WANTLBL) || (j == 0 && in.nametags)) {
			const char *name = op->pl_code==MOON ? earthname : op->o_name;
			dl.string (c, true, hx+GAP, hp->sy, name, (int)strlen(name));
		    }
		}
	    }
	}

	/* user annotation */
	dl.hook (SS_HOOK_ANNOT);
}
