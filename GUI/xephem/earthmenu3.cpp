/* earthmenu3.cpp, part 3/3 of the original earthmenu.c:
 * map drawing, sunlit areas, satellite footprints and trails, weather map, projections
 */

#include "earthmenu_p.h"
#include "wxmap.h"

/* make all the GCs, define all the e_*pix pixels and set the XFontStruct e_f
 * we get the color names and save the pixels in the global ecolors[] arrary.
 */
void
e_init_gcs ()
{
	Display *dsp = XtDisplay (e_da_w);
	Window win = XtWindow (e_da_w);
	unsigned long gcm;
	XGCValues gcv;
	Pixel fg, p;
	int i;

	/* just in case we are not up yet */
	if (!win)
	    return;

	/* create the main gc. 
	 * it's GCForeground is set each time it's used.
	 */
	gcm = GCFunction;
	gcv.function = GXcopy;
	e_gc = XCreateGC (dsp, win, gcm, &gcv);

	/* get the foreground and background colors */
	get_something (e_da_w, XmNforeground, (XtArgVal)&fg);
	get_color_resource (e_da_w, "EarthBackground", &e_bg);

	/* collect all the Earth color resources */
	for (i = 0; i < (int)XtNumber(ecolors); i++) {
	    EColor *ecp = &ecolors[i];
	    (void) get_color_resource (e_da_w, ecp->name, &ecp->p);
	}

	/* make the overlay gc, e_olgc */
	/* got all the colors -- overlay can just be drawn directly */
	gcm = GCFunction;
	gcv.function = GXcopy;
	e_olgc = XCreateGC (dsp, win, gcm, &gcv);

	/* make the lat/long string gc and get's it's font */

	gcm = GCForeground | GCBackground | GCFont;
	get_something (e_dt_w, XmNforeground, (XtArgVal)&p);
	gcv.foreground = p;
	gcv.background = e_bg;
	get_tracking_font (dsp, &e_f);
	gcv.font = e_f->fid;
	e_strgc = XCreateGC (dsp, win, gcm, &gcv);
}

/* copy the pixmap e_pm to the window of e_da_w. */
void
e_copy_pm()
{
	Display *dsp = XtDisplay(e_da_w);
	Window win = XtWindow(e_da_w);
	int w, h, r, wb, hb;

	e_getcircle (&w, &h, &r, &wb, &hb);
	XCopyArea (dsp, e_pm, win, e_gc, 0, 0, w, h, 0, 0);
}

/* [patched] 25: the geometry is data/earthview.cpp's; this is the view it needs */
EVView
e_view ()
{
	EVView ev;

	ev.proj = projection;
	ev.elat = elat;
	ev.elng = elng;
	ev.selat = selat;
	ev.celat = celat;
	return (ev);
}

/* [patched] 27: the map's strokes are data/earthview.cpp's drawing lists; e_render plays one
 * back on e_pm.  Pens below EV_NCOLORS are ecolors[]; EV_NCOLORS is e_penpix (an object's). */
static Pixel e_penpix;

static void
e_draw_hook (const DLOp &op, Drawable win, void *arg)
{
	GC gc = (int)op.d[0] == EV_GC ? e_gc : e_olgc;
	int pen = (int)op.d[1];

	switch (op.hook) {
	case EVH_LINEW:
	    XSetLineAttributes (XtD, gc, (int)op.d[1], LINE_ST, CAP_ST, JOIN_ST);
	    break;
	case EVH_FG:
	    XSetForeground (XtD, gc, pen < EV_NCOLORS ? ecolors[pen].p : e_penpix);
	    break;
	case EVH_ORBNAME:	/* [patched] 28 */
	    e_draworbname ((EObj *)arg, (int)op.d[0], (int)op.d[1]);
	    break;
	case EVH_TRDRAW: {
	    EObj *eop = (EObj *)arg;
	    int i = (int)op.d[0];
	    Trail *tp = &eop->trail[i];
	    TrTS ts, lts, *ltsp;

	    /* establish a TrTS for tr_draw() */
	    ts.t = tp->t_now.n_mjd;
	    ts.lbl = tp->t_lbl;

	    /* and go back to pick up the first if this is the second tick*/
	    if (i == 2) {
		lts.t = eop->trail[1].t_now.n_mjd;
		lts.lbl = eop->trail[1].t_lbl;
		ltsp = &lts;
	    } else
		ltsp = NULL;
	    tr_draw (XtD, win, e_olgc, (int)op.d[1], TICKLN, &ts, ltsp, &eop->trstate,
			(int)op.d[2], (int)op.d[3], (int)op.d[4], (int)op.d[5]);
	    break;
	    }
	}
}

void
e_render (const DrawList &dl, EObj *eop)
{
	GC gcs[EV_NGCS] = {e_gc, e_olgc};
	DLXTarget t;

	t.dsp = XtD;
	t.win = e_pm;
	t.gcs = gcs;
	t.lists = NULL;
	t.depth_w = e_da_w;
	t.imgpix = NULL;
	t.imgbg = 0;
	t.hook = e_draw_hook;
	t.hookarg = eop;
	dl_render (dl, t);
}

/* return the lat/lng of the subobject point (lat/long of where the object
 * is directly overhead) at np.
 * both are in rads, lat is +N, long is +E.
 */
void
e_subobject(Now * np, Obj * op, double * latp, double * longp)
{
	ev_subobject (np, op, latp, longp);
}

/* find the rate of change of op->s_edist in m/s
 */
double
e_edist_rate (Now *np, Obj *op)
{
	return (ev_edist_rate (np, op));
}

/* show the stats for the object in the given trow in its current
 * position. if it's of type EARTHSAT then display its s_ fields; otherwise
 * turn off the display of these items.
 */
void
e_show_esat_stats (EObj * eop)
{
	Now *np = mm_get_now();
	Obj *op = &eop->trail[0].t_obj;
	int unitspref = pref_get (PREF_UNITS);
	int dok = dateOK (np, op) == 0;

	/* all objects show sublocation unless invalid date */
	if (dok) {
	    f_dms_angle (eop->slat_w, eop->trail[0].t_sublat);
	    f_dms_angle (eop->slng_w, -eop->trail[0].t_sublng);
	} else {
	    f_string (eop->slat_w, " ");
	    f_string (eop->slng_w, " ");
	}

	if (dok && op->o_type == EARTHSAT) {
	    if (unitspref == PREF_ENGLISH) {
		f_showit (altlbl_w, "Alt\nmiles");
		f_double (eop->el_w, "%7.5g", op->s_elev*FTPM/5280.0);
	    } else {
		f_showit (altlbl_w, "Alt\nkm");
		f_double (eop->el_w, "%7.5g", op->s_elev/1000.0);
	    }

	    if (unitspref == PREF_ENGLISH) {
		f_showit (rangelbl_w, "Range\nmiles");
		f_double (eop->range_w, "%7.5g", op->s_range*FTPM/5280.0);
	    } else {
		f_showit (rangelbl_w, "Range\nkm");
		f_double (eop->range_w, "%7.5g", op->s_range/1000.0);
	    }

	    if (unitspref == PREF_ENGLISH) {
		f_showit (rangerlbl_w, "Range'\nft/s");
		f_double (eop->rrate_w, "%7.5g", op->s_rangev*FTPM);
	    } else {
		f_showit (rangerlbl_w, "Range'\nm/s");
		f_double (eop->rrate_w, "%7.5g", op->s_rangev);
	    }

	    f_double (eop->sun_w, "%.0f", op->s_eclipsed ? 0.0 : 1.0);

	    f_double (eop->age_w, "%.2f", mjd - op->es_epoch);

	} else if (dok && is_type(op,ELLIPTICALM|HYPERBOLICM|PARABOLICM|PLANETM)) {
	    f_string (eop->el_w, " ");
	    f_string (eop->range_w, " ");

	    if (unitspref == PREF_ENGLISH) {
		f_showit (rangerlbl_w, "Range'\nft/s");
		f_double (eop->rrate_w, "%7.5g", e_edist_rate (np, op)*FTPM);
	    } else {
		f_showit (rangerlbl_w, "Range'\nm/s");
		f_double (eop->rrate_w, "%7.5g", e_edist_rate (np, op));
	    }

	    f_string (eop->sun_w, " ");
	    f_string (eop->age_w, " ");

	} else {
	    f_string (eop->el_w, " ");
	    f_string (eop->range_w, " ");
	    f_string (eop->rrate_w, " ");
	    f_string (eop->sun_w, " ");
	    f_string (eop->age_w, " ");
	}
}

/* given a lat/long now find ra/dec overhead */
void
ll2rd (double l, double L, double *rap, double *decp)
{
	ev_ll2rd (mm_get_now(), l, L, rap, decp);
}

/* given a ra/dec return lat/long where it is overhead */
void
rd2ll (double ra, double dec, double *lp, double *Lp)
{
	ev_rd2ll (mm_get_now(), ra, dec, lp, Lp);
}

/* given:
 *   the current viewpoint coords (from globals selat/celat/elng)
 *   diameter and borders of circle in current window
 *   latitude and longitude of a point p: pl, pL;
 *   projection
 * find:
 *   x and y coords of point on screen
 * always return the coordinates, but return 1 if the point is visible or 0 if
 *   it's over the limb.
@param d;		 diameter of drawing surface circle 
@param wb, hb;	 width/height borders between circle and edges 
@param pl, pL;		 point p lat, rads, +N; long, rads, +E 
@param *xp, *yp;		 projected location onto drawing surface 
 */   
int
e_coord (unsigned d, unsigned wb, unsigned hb, double pl, double pL, short * xp, short * yp)
{
	return (ev_coord (e_view(), d, wb, hb, pl, pL, xp, yp));
}

/* draw circles onto e_pm within circle of diameter d and width and height
 * borders wb and hb showing where the satellite is seen as being 0, 30 and 60
 * degrees altitude above horizon as well.
 * also draw a crosshair at the actual location.
 * return 1 if any part was visible, else 0.
@param *np;		 circumstances 
@param *eop;		 object info 
@param d, wb, hb;		 dia and width/height borders of circle to use 
@param slat, slng;	 satellite's lat and lng 
@param el;		satellite's elevation above surface, m 
 */
int
e_drawfootprint (Now * np, EObj * eop, int d, int wb, int hb, double slat, double slng, double el)
{
	DrawList dl;
	int isvis;

	e_penpix = eop->pix;
	isvis = ev_drawfootprint (e_view(), np, dl, EV_NCOLORS, d, wb, hb, slat, slng, el);
	e_render (dl, eop);
	return (isvis);
}

/* assuming the current vantage point of elat/elng, draw a circle around the
 *   given lat/long point of given angular radius.
 * all angles in rads.
 * we do it by sweeping an arc from the given location and collecting the end
 *   points. beware going over the horizon or wrapping around the edge.
 * return 1 if any part of the circle is visible, else 0.
@param pix;		rawing color 
@param d, wb, hb;	ia and width/height borders of circle to use 
@param slat, slng;	lat/long of object 
@param rad;		angular radius of circle to draw 
 */
int
e_drawcircle (Pixel pix, unsigned d, unsigned wb, unsigned hb, double slat, double slng, double rad)
{
	DrawList dl;
	int isvis;

	e_penpix = pix;
	isvis = ev_drawcircle (e_view(), dl, EV_NCOLORS, d, wb, hb, slat, slng, rad);
	e_render (dl);
	return (isvis);
}

/* draw a little crosshair or plussign at the given location with the e_olgc
 * return whether visible
@param d, wb, hb;	dia and width/height borders of circle to use 
@param lt, lg;		desired center location 
@param style;		CROSSH or PLUSS 
 */
int
e_drawcross (unsigned d, unsigned wb, unsigned hb, double lt, double lg, int style)
{
	DrawList dl;
	int vis;

	vis = ev_drawcross (e_view(), dl, d, wb, hb, lt, lg, style);
	e_render (dl);
	return (vis);
}

/* draw the lat/long grid lines 
@param d, wb, hb;	dia and width/height borders of circle to use 
*/
void
e_drawgrid (unsigned d, unsigned wb, unsigned hb)
{
	DrawList dl;

	ev_drawgrid (e_view(), dl, d, wb, hb);
	e_render (dl);
}

/* given projection, diam and size of window and X-coord x/y, return lat/long.
 * see e_getcircle() for meanings in each projection.
 * return 1 if inside the map, else 0.
@param proj;		which projection to use 
@param int d;		diameter of earth limb, pixels 
@param xb, yb;	borders around circle 
@param x, y;		-windows coords of loc 
@param *ltp, *lgp;	resulting lat/long, rads 
 */
int
e_uncoord (Proj proj, unsigned int d, unsigned xb, unsigned yb, int x, int y, double * ltp, double *lgp)
{
	return (ev_uncoord (e_view(), proj, d, xb, yb, x, y, ltp, lgp));
}

/* Turn off track_w in all eobjs */
void
noTrack()
{
	EObj *eop;

	for (eop = eobjs; eop < &eobjs[neobjs]; eop++)
	    TBOFF (eop->track_w);
}

/* draw everything: fields (always) and the picture (if managed).
 * if statstoo then redraw the info table too. making this explicit allows
 * for faster redraw when we know full well the stats have not changed.
 */
void
e_all (int statstoo)
{
	Now *np = mm_get_now();
	EObj *eop;

	watch_cursor(1);

	/* point at it if tracking is on */
	for (eop = eobjs; eop < &eobjs[nfavs]; eop++) {
	    if (TBISON (eop->track_w)) {
		e_setelatlng (eop->trail[0].t_sublat, eop->trail[0].t_sublng);
		break;	/* there can only be one On */
	    }
	}

	/* if want inertial frame, use it to set lat/long */
	if (wants[INERTIALF]) {
	    double l, L;
	    rd2ll (ira, idec, &l, &L);
	    e_setelatlng (l, L);
	}

	/* update the scale -- remember we want +W longitude, -180..+179 */
	XmScaleSetValue (lat_w, (int)floor(raddeg(elat)+0.5));
	XmScaleSetValue (long_w, (((int)floor(raddeg(-elng)+.5)+180)%360)-180);

	/* display the picture now if we are up for sure.
	 * N.B. don't just use whether eshell_w is up: if we are looping
	 * and get managed drawing occurs before the first expose makes the pm.
	 */
	if (e_pm) {
	    e_map (np);
	    e_copy_pm();
	}

	/* update stats.
	 * N.B. do after graphics to avoid flashing
	 */
	if (statstoo)
	    for (eop = eobjs; eop < &eobjs[nfavs]; eop++)
		e_show_esat_stats (eop);

	/* put up the current time */
	timestamp (np, e_dt_w);
	timestamp (np, e_cdt_w);

	watch_cursor(0);
}

/* find size and borders for drawing earth.
 * if spherical, center a circle of max size that completely fits.
 * if cylindrical, use entire rectangle.
 * if wxmap, assume correct (fixed) size, r is horizontal half-width.
@param *wp, *hp;			overall width and height 
@param *dp;			circle diameter 
@param *xbp, *ybp;			x and y border 
 */
void
e_getcircle (int * wp, int * hp, int * dp, int * xbp, int * ybp)
{
	Display *dsp = XtDisplay(e_da_w);
	Window win = XtWindow(e_da_w);
	Window root;
	unsigned int bw, d;
	int x, y;
	int z;

	if (projection == WXMAP) {
	    *wp = WXM_W;
	    *hp = WXM_H;
	    *dp = WXM_W - WXM_LX;
	    *xbp = WXM_LX;
	    *ybp = WXM_TY;
	    return;
	}

	XGetGeometry (dsp, win, &root, &x, &y, (unsigned int *)wp,
					    (unsigned int *)hp, &bw, &d);

	*dp = *wp > *hp ? *hp : *wp;	/* diameter is smaller dimension */
	XmScaleGetValue (zoom_w, &z);
	*dp = (int)(*dp * MINZOOM * pow(MAXZOOM/MINZOOM,(double)z/ZOOMSCALE));
	*xbp = (*wp - *dp)/2;		/* x border */
	*ybp = (*hp - *dp)/2;		/* y border */

}

/* draw everything centered at elat/elng onto e_pm.
 */
void
e_map (Now * np)
{
	Display *dsp = XtDisplay(e_da_w);
	int w, h, d, wb, hb;
	EObj *eop;

	/* get size of the rendering area */
	e_getcircle (&w, &h, &d, &wb, &hb);

	/* setup the background and night on screen, but don't print */
	switch (projection) {
	case CYLI:
	    if ((!deipix && loaddei() < 0) || (!neipix && loadnei() < 0))
		return;	/* bzzt */
	    drawei(w, h, d, wb, hb);
	    XSetForeground (dsp, e_gc, e_bg);
	    XPSPixmap (e_pm, w, h, xe_cm, e_gc, 0);
	    break;

	case CYLG:
	    XSetForeground (dsp, e_gc, e_bg);
	    XFillRectangle (dsp, e_pm, e_gc, 0, 0, w, h);
	    break;

	case SPHI:
	    if ((!deipix && loaddei() < 0) || (!neipix && loadnei() < 0))
		return;	/* bzzt */
	    drawei(w, h, d, wb, hb);
	    XSetForeground (dsp, e_gc, e_bg);
	    XPSPixmap (e_pm, w, h, xe_cm, e_gc, 0);
	    break;

	case SPHG:
	    XSetForeground (dsp, e_gc, e_bg);
	    XFillRectangle (dsp, e_pm, e_gc, 0, 0, w, h);
	    XFillArc (dsp, e_pm, e_gc, wb, hb, d, d, 0, 360*64);
	    break;

	case WXMAP:
	    if (e_setupwxpm(0, 0) < 0)
		return;
	    XCopyArea (dsp, e_wxpm, e_pm, e_gc, 0, 0, w, h, 0, 0);
	    XPSPixmap (e_pm, w, h, xe_cm, 0, 0);
	    break;
	}

	/* draw sunlit portion of earth */
	if (wants[SUNLIGHT])
	    e_sunlit (np, d, wb, hb);

	/* draw coord grid */
	if (wants[GRID])
	    e_drawgrid (d, wb, hb);

	/* draw each continent border -- just on night side sometimes */
	if (projection == CYLG || projection == SPHG || wants[SUNLIGHT])
	    e_drawcontinents (d, wb, hb);

	/* draw each site */
	if (wants[SITES])
	    e_drawsites (d, wb, hb);

	/* draw each shown object subject to date range and its trails if any */
	for (eop = eobjs; eop < &eobjs[nfavs]; eop++) {
	    if (dateOK(np, eop->op) == 0 && TBISON(eop->show_w)) {
		int dreworb = 0;
		if (is_type(eop->op, EARTHSATM) && TBISON(eop->wantorb_w)) {
		    e_draworbit (eop, d, wb, hb);  /*always draws name if want*/
		    dreworb = 1;
		} else
		    eop->ovis = 0;
		if (e_drawobject (np, eop, d, wb, hb) && !dreworb &&
							TBISON(eop->wantlbl_w))
		    e_drawname (eop, d, wb, hb);
		if (TBISON(eop->showtr_w))
		    e_drawtrail (eop, d, wb, hb);
	    }
	}

	/* mark the mainmenu location */
	if (wants[MAINMARKER])
	    e_mainmenuloc (np, d, wb, hb);

	/* mark any solar eclipse location */
	e_soleclipse (np, d, wb, hb);

	/* draw any annotation */
	ano_draw (e_da_w, e_pm, e_ano, 0);
}

/* convert world to/from X coords depending on w2x.
 * return whether visible.
 */
int
e_ano (double *latp, double *longp, int *xp, int *yp, int w2x, int arg)
{
	int w, h, d, wb, hb;
	int v;

	/* get size of the rendering area */
	e_getcircle (&w, &h, &d, &wb, &hb);

	if (w2x) {
	    short sx, sy;
	    v = e_coord (d, wb, hb, *latp, *longp, &sx, &sy);
	    *xp = sx;
	    *yp = sy;
	} else {
	    v = e_uncoord (projection, d, wb, hb, *xp, *yp, latp, longp);
	}

	return (v);
}

/* draw the portion of the earth lit by the sun 
@param *np;		 circumstances 
@param int d, wb, hb;	 circle dia, width and height borders in pixmap 
*/
void
e_sunlit (Now * np, unsigned int d, unsigned int wb, unsigned int hb)
{
	DrawList dl;

	ev_sunlit (e_view(), np, dl, d, wb, hb);
	e_render (dl);
}

/* draw each continent border */
void
e_drawcontinents (unsigned d, unsigned wb, unsigned hb)
{
	DrawList dl;

	ev_drawcontinents (e_view(), mm_get_now(), dl, d, wb, hb);
	e_render (dl);
}

/* draw each site */
void
e_drawsites (unsigned d, unsigned wb, unsigned hb)
{
	DrawList dl;
	std::vector<double> ll;
	Site *sipa;
	int nsa, ns;

	ns = sites_get_list(&sipa);
	for (nsa = 0; nsa < ns; nsa++) {
	    ll.push_back (sipa[nsa].si_lat);
	    ll.push_back (sipa[nsa].si_lng);
	}
	ev_drawsites (e_view(), dl, ll.data(), (int)ll.size()/2, d, wb, hb);
	e_render (dl);
}

/* draw all but the first object in the trails list onto e_pm relative to
 * elat/elng connected lines, with tickmarks and possible time stamps.
@param *eop;		info about object 
@param d;			 Earth circle diameter, pixels 
@param wb, hb;		 width and height borders, pixels 
 */
void
e_drawtrail (EObj * eop, int d, int wb,int  hb)
{
	DrawList dl;
	std::vector<EVTrailPt> tr (eop->ntrail);
	int i;

	for (i = 0; i < eop->ntrail; i++) {
	    Trail *tp = &eop->trail[i];
	    Obj *top = &tp->t_obj;
	    tr[i].sublat = tp->t_sublat;
	    tr[i].sublng = tp->t_sublng;
	    tr[i].eclipsed = (is_type(top,EARTHSATM) && top->s_eclipsed);
	    tr[i].lvis = tp->lvis;
	    tr[i].lx = tp->lx;
	    tr[i].ly = tp->ly;
	}
	e_penpix = eop->pix;
	ev_drawtrail (e_view(), dl, EV_NCOLORS, tr.data(), eop->ntrail, d, wb, hb);
	for (i = 1; i < eop->ntrail; i++) {
	    Trail *tp = &eop->trail[i];
	    tp->lvis = tr[i].lvis;
	    tp->lx = tr[i].lx;
	    tp->ly = tr[i].ly;
	}
	e_render (dl, eop);
}

/* draw the first object in the trails list onto e_pm relative to elat/elng
 * with a full bullseye.
 * return 1 if any part was visible, else 0.
@param *np;		circumstances 
@param *eop;		which object 
@param d;			Earth circle diameter, pixels 
@param wb, hb;		width and height borders, pixels 
 */
int
e_drawobject (Now * np, EObj * eop, int d, int wb, int hb)
{
	Trail *tp = eop->trail;
	DrawList dl;
	EVTrailPt t0;
	int isvis;

	t0.sublat = tp->t_sublat;
	t0.sublng = tp->t_sublng;
	t0.eclipsed = 0;
	t0.lvis = tp->lvis;
	t0.lx = tp->lx;
	t0.ly = tp->ly;
	e_penpix = eop->pix;
	isvis = ev_drawobject (e_view(), np, dl, EV_NCOLORS, TBISON(eop->wantfoot_w), d, wb, hb, t0,
			tp->t_obj.o_type == EARTHSAT ? tp->t_obj.s_elev : 1e9);
	tp->lvis = t0.lvis;
	tp->lx = t0.lx;
	tp->ly = t0.ly;
	e_render (dl, eop);

	return (isvis);
}

/* draw one orbit of the given Earth satellite object.
 * orbit begins over current ground location then proceeds in a sidereal
 * reference frame, ie, ignores rotation of the earth.
 * draw name if want.
@param *eop;		which object 
@param d;			Earth circle diameter, pixels 
@param wb, hb;		 width and height borders, pixels 
 */
void
e_draworbit (EObj * eop, int d, int wb, int hb)
{
	DrawList dl;
	EVOrbitOut o;

	o.ovis = eop->ovis;
	o.ox = eop->ox;
	o.oy = eop->oy;
	e_penpix = eop->pix;
	ev_draworbit (e_view(), mm_get_now(), eop->op, dl, EV_NCOLORS, TBISON(eop->wantlbl_w), d, wb, hb,
									    o);
	eop->ovis = o.ovis;
	eop->ox = o.ox;
	eop->oy = o.oy;
	e_render (dl, eop);
}

/* draw obj's name 
@param *eop;		 which object 
@param d;			Earth circle diameter, pixels 
@param wb, hb;		width and height borders, pixels 
*/
void
e_drawname (EObj * eop, int d, int wb, int hb)
{
	Trail *tp = &eop->trail[0];
	char *name = tp->t_obj.o_name;
	int nl = (int)strlen (name);
	XCharStruct all;
	int dir, asc, des;
	short x, y;

	XTextExtents (e_f, name, nl, &dir, &asc, &des, &all);
	XSetForeground (XtD, e_strgc, eop->pix);
	e_coord (d, wb, hb, tp->t_sublat, tp->t_sublng, &x, &y);
	XPSDrawString (XtD, e_pm, e_strgc, x-all.width/2, y-10-des, name, nl);
}

/* draw orbit's name */
void
e_draworbname (EObj *eop, int x, int y)
{
	Trail *tp = &eop->trail[0];
	char *name = tp->t_obj.o_name;
	int nl = (int)strlen (name);
	XCharStruct all;
	int dir, asc, des;

	XTextExtents (e_f, name, nl, &dir, &asc, &des, &all);
	XSetForeground (XtD, e_strgc, eop->pix);
	XPSDrawString (XtD, e_pm, e_strgc, x-all.width/2, y-10-des, name, nl);
}

/* mark the location of a solar eclipse, if any. */
void
e_soleclipse (Now * np, unsigned d, unsigned wb, unsigned hb)
{
	DrawList dl;

	ev_soleclipse (e_view(), np, dl, d, wb, hb);
	e_render (dl);
}

/* given a height above the earth, in meters, and an altitude above the
 * horizon, in rads, return the great-circle angular distance from the subpoint
 * to the point at which the given height appears at the given altitude, in
 * rads.
 * N.B. beware of negative heights (deorbited ;-))
@param *np;	refraction circumstances 
@param height;	satellite elevation, m above mean earth 
@param alt;	viewing altitude, rads above horizon 
@param *radp;	great-circle distance from subpoint to viewing circle, rads
 */
void
e_viewrad (Now * np, double height, double alt, double *radp)
{
	ev_viewrad (np, height, alt, radp);
}

/* make the first entry in the trail list, ie the current position of eop->op,
 * correct as of *np. then, if desired, discard any existing trail history.
 * return 0 if ok else -1 if no memory.
 */
void
e_resettrail(EObj * eop, Now * np, int discard)
{
	Obj *op = eop->op;
	Trail *tp = eop->trail;

	db_update (op);
	if (discard) {
	    if (eop->trail) {
		free ((char *)eop->trail);
		eop->trail = NULL;
	    }
	    eop->ntrail = 0;
	    tp = e_growtrail(eop);
	}

	/* first entry is for the current time, regardless of whether there
	 * are additional entries.
	 */
	tp = &eop->trail[0];

	tp->t_lbl = 0;
	tp->t_now = *np;
	tp->t_obj = *op;
	e_subobject (&tp->t_now, &tp->t_obj, &tp->t_sublat, &tp->t_sublng);
}

/* called from the trails facilty to build up a trail.
 * do it and refresh the view.
 * client is index into eobjs[].
 * return 0 if ok, else -1.
 */
/* ARGSUSED */
int
e_mktrail (TrTS ts[], TrState * statep, XtPointer client)
{
	EObj *eop = &eobjs[(intptr_t)client];
	Obj *op = eop->op;
	Now *np = mm_get_now();
	int wastrail = eop->ntrail > 1;
	int i;

	watch_cursor (1);

	/* erase all but the first entry (ie, leave current alone) */
	db_update (op);
	e_resettrail(eop, np, 1);

	for (i = 0; i < statep->nticks; i++, ts++) {
	    Trail *tp;
	    Now now;

	    /* check date range */
	    now = *np;
	    now.n_mjd = ts->t;
	    if (dateOK (&now, op) < 0)
		continue;

	    /* ok, add to trail */
	    tp = e_growtrail(eop);
	    if (!tp)
		return (-1);
	    tp->t_lbl = ts->lbl;
	    tp->t_now = now;
	    tp->t_obj = *op;
	    (void) obj_cir (&tp->t_now, &tp->t_obj);
	    e_subobject (&tp->t_now, &tp->t_obj, &tp->t_sublat, &tp->t_sublng);
	}

	/* save trail setup as next default */
	eop->trstate = *statep;

	/* update trail state resource */
	tr_setres (etrres, statep);

	/* draw the trail display if desired but beware getting called while
	 * not up.
	 */
	if (TBISON(eop->showtr_w) && TBISON(eop->show_w) && isUp(eshell_w)) {
	    if (wastrail)
		e_all(0);	/* erase old and draw new */
	    else if (TBISON(eop->show_w)) {
		/* just draw new */
		int w, h, d, wb, hb;

		e_getcircle (&w, &h, &d, &wb, &hb);
		e_drawtrail (eop, d, wb, hb);
		e_copy_pm();
	    }
	}

	watch_cursor (0);

	return (0);
}

/* grow the trails list by one and return the address of the new entry.
 */
Trail *
e_growtrail (EObj * eop)
{
	eop->trail = (Trail *) XtRealloc ((char *)eop->trail,
					    (eop->ntrail+1)*sizeof(Trail));
	return (&eop->trail[eop->ntrail++]);
}
/* fetch the weather map, and fill wxgifpix and wxxcols[]
 * return 0 if ok, else -1
 */
int
e_getwxgif()
{
	Display *dsp = XtDisplay(e_da_w);
	std::vector<unsigned char> rawgif;
	char buf[1024];
	int w, h;

	/* 67: data/wxmap.cpp */
	if (wx_getgif (rawgif) < 0)
	    return (-1);

	/* uncompress the gif into X terms */
	if (wxgifpix) {
	    free (wxgifpix);
	    wxgifpix = NULL;
	    freeXColors (dsp, xe_cm, wxxcols, 256);
	}
	if (gif2X (dsp,xe_cm,rawgif.data(),(int)rawgif.size(),&w,&h,&wxgifpix,wxxcols,buf)<0) {
	    xe_msg (1, "Gif: %s", buf);
	    return (-1);
	}
	if (w != WXM_W || h != WXM_H) {
	    xe_msg (1, "Expecting %dx%d but found %dx%d", WXM_W, WXM_H, w,h);
	    free (wxgifpix);
	    wxgifpix = NULL;
	    freeXColors (dsp, xe_cm, wxxcols, 256);
	    return (-1);
	}

	/* ok */
	return (0);
}

/* create an XImage of size wXh.
 * return XImage * if ok else NULL and xe_msg().
 */
XImage *
e_create_xim (int w, int h)
{
	Display *dsp = XtDisplay(e_da_w);
	XImage *xip;
	int mdepth;
	int mbpp;
	int nbytes;
	char *data;

	/* establish depth and bits per pixel */
	get_something (e_da_w, XmNdepth, (XtArgVal)&mdepth);
	if (mdepth < 8) {
	    xe_msg (1, "Require at least 8 bit pixel depth");
	    return (NULL);
	}
	mbpp = mdepth>=17 ? 32 : (mdepth >= 9 ? 16 : 8);
	nbytes = w*h*mbpp/8;

	/* get memory for image pixels.  */
	data = static_cast<char *>(malloc (nbytes));
	if (!data) {
	    xe_msg (1,"Can not get %d bytes for image pixels", nbytes);
	    return (NULL);
	}

	/* create the XImage */
	xip = XCreateImage (dsp, DefaultVisual (dsp, DefaultScreen(dsp)),
	    /* depth */         mdepth,
	    /* format */        ZPixmap,
	    /* offset */        0,
	    /* data */          data,
	    /* width */         w,
	    /* height */        h,
	    /* pad */           mbpp,
	    /* bpl */           0);
	if (!xip) {
	    xe_msg (1, "Can not create shadow XImage");
	    free ((void *)data);
	    return (NULL);
	}

        xip->bitmap_bit_order = LSBFirst;
	xip->byte_order = LSBFirst;

	/* ok */
	return (xip);
}

/* given a time and location, return 1 if location is in sunlight, else 0 */
int
e_issunlit (Now * np, double l, double L)
{
	return (ev_issunlit (np, l, L));
}

/* return 1 if the given wxgifpix is gray, else 0 */
int
e_wxisgray (int p)
{
	int r = (int)wxxcols[p].red >> 8;
	int g = (int)wxxcols[p].green >> 8;
	int b = (int)wxxcols[p].blue >> 8;
	int mean = (r+g+b)/3;
	int gray = abs(r-mean)<20 && abs(g-mean)<20 && abs(b-mean)<20;

	return (gray);
}

/* see that e_wxpm exists and is filled properly.
 * return 0 if ok, else -1
 */
int
e_newwxpm()
{
	Display *dsp = XtDisplay(e_da_w);
	Window win = RootWindow(dsp, DefaultScreen(dsp));
	unsigned long black = BlackPixel (dsp, DefaultScreen(dsp));
	Now *np = mm_get_now();
	XImage *xip;
	int x, y;

	/* required */
	if (!wxgifpix) {
	    printf ("newwxpm but no wxgifpix!\n");
	    abort();
	}

	/* create XImage */
	xip = e_create_xim (WXM_W, WXM_H);
	if (!xip)
	    return (-1);

	/* fill XImage with weather map */
	for (y = 0; y < WXM_H; y++) {
	    int yrow = y*WXM_W;
	    for (x = 0; x < WXM_W; x++) {
		int gp = (int)wxgifpix[x + yrow];
		unsigned long p;
		double l, L;

		p = !e_uncoord (WXMAP,0,0,0,x,y,&l,&L) || !wants[SUNLIGHT] ||
					e_issunlit (np,l,L) || e_wxisgray (gp)
					? wxxcols[gp].pixel : black;
		XPutPixel (xip, x, y, p);
	    }
	}

	/* create pixmap if necessary and fill with weather map */
	if (!e_wxpm)
	    e_wxpm = XCreatePixmap (dsp, win, WXM_W, WXM_H, xip->depth);
	XPutImage (dsp, e_wxpm, e_gc, xip, 0, 0, 0, 0, WXM_W, WXM_H);

	/* ok */
	free ((void *)xip->data);
	xip->data = NULL;
	XDestroyImage (xip);
	return (0);
}

/* see that e_wxpm is ready.
 * return 0 if ok, else -1.
 */
int
e_setupwxpm (int reload, int rebuild)
{
	static double last_mjd;
	Now *np = mm_get_now();
	int newpm;

	watch_cursor(1);

	/* insure we have the weather gif */
	newpm = reload || (e_wxpm == (Pixmap)0);
	if ((!wxgifpix || reload) && e_getwxgif() < 0) {
	    watch_cursor(0);
	    return (-1);
	}

	/* build the pixmap, as necessary */
	if (rebuild || newpm || (wants[SUNLIGHT] && mjd != last_mjd)) {
	    if (e_newwxpm() < 0) {
		watch_cursor(0);
		return (-1);
	    }
	    last_mjd = mjd;
	}

	/* e_wxpm is ready */
	watch_cursor(0);
	return (0);
}

/* convert lat/long to x/y on www.ssec.wisc.edu/data/comp/latest_cmoll.gif 
@param l, L;		 lat, long, rads, +N, +E 
@param *xp, *yp;		gif location 
*/
void
mollweide_llxy (double l, double L, short * xp, short * yp)
{
	ev_mollweide_llxy (l, L, xp, yp);
}

/* convert x/y to lat/long on www.ssec.wisc.edu/data/comp/latest_cmoll.gif.
 * return 1 if actually on the earth map, else 0.
@param x, y;		gif location 
@param *lp, *Lp;	lat, long, rads, +N, +E 
 */
int
mollweide_xyll (int x, int y, double * lp, double * Lp)
{
	return (ev_mollweide_xyll (x, y, lp, Lp));
}

/* load the daytime earth image file into deipix and colors in deixcols.
 * return 0 if ok, else write xe_msg and return -1.
 */
int
loaddei()
{
	struct stat s;
	char *rawgif;
	int nrawgif;
	char buf[1024];
	char fn[256];
	int n, fd;

	/* open map file */
	(void) sprintf (fn, "%s/auxil/dearth.gif",  getShareDir());
	fd = openh (fn, 0);
	if (fd < 0) {
	    xe_msg (1, "%s: %s", fn, syserrstr());
	    return (-1);
	}

	/* read in */
	fstat (fd, &s);
	n = (int)s.st_size;
	rawgif = static_cast<char *>(malloc (n));
	if (!rawgif) {
	    xe_msg (1, "%s: can not get %d to read", fn, n);
	    close (fd);
	    return (-1);
	}
	nrawgif = read (fd, rawgif, n);
	if (nrawgif < 0) {
	    xe_msg (1, "%s: %s", fn, syserrstr());
	    free (rawgif);
	    close (fd);
	    return (-1);
	}
	if (nrawgif == 0) {
	    xe_msg (1, "%s: contains 0 bytes", fn);
	    free (rawgif);
	    close (fd);
	    return (-1);
	}
	close (fd);

	/* crack open */
	if (gif2X (XtD, xe_cm, (unsigned char *)rawgif, nrawgif, &deiw, &deih,
						&deipix, deixcols, buf) < 0) {
	    xe_msg (1, "%s: %s", fn, buf);
	    free (rawgif);
	    return (-1);
	}

	/* ok */
	free (rawgif);
	return (0);
}

/* load the nighttime earth image file into neipix and colors in deixcols.
 * return 0 if ok, else write xe_msg and return -1.
 */
int
loadnei()
{
	struct stat s;
	char *rawgif;
	int nrawgif;
	char buf[1024];
	char fn[256];
	int n, fd;

	/* open map file */
	(void) sprintf (fn, "%s/auxil/nearth.gif",  getShareDir());
	fd = openh (fn, 0);
	if (fd < 0) {
	    xe_msg (1, "%s: %s", fn, syserrstr());
	    return (-1);
	}

	/* read in */
	fstat (fd, &s);
	n = (int)s.st_size;
	rawgif = static_cast<char *>(malloc (n));
	if (!rawgif) {
	    xe_msg (1, "%s: can not get %d to read", fn, n);
	    close (fd);
	    return (-1);
	}
	nrawgif = read (fd, rawgif, n);
	if (nrawgif < 0) {
	    xe_msg (1, "%s: %s", fn, syserrstr());
	    free (rawgif);
	    close (fd);
	    return (-1);
	}
	if (nrawgif == 0) {
	    xe_msg (1, "%s: contains 0 bytes", fn);
	    free (rawgif);
	    close (fd);
	    return (-1);
	}
	close (fd);

	/* crack open */
	if (gif2X (XtD, xe_cm, (unsigned char *)rawgif, nrawgif, &neiw, &neih,
						&neipix, neixcols, buf) < 0) {
	    xe_msg (1, "%s: %s", fn, buf);
	    free (rawgif);
	    return (-1);
	}

	/* ok */
	free (rawgif);
	return (0);
}

/* render deipix and neipix into e_pm */
void
drawei (unsigned int ww, unsigned int wh, unsigned int d, unsigned int xb, unsigned int yb)
{
	Now *np = mm_get_now();
	Display *dsp = XtD;
	unsigned long p;
	XImage *xip;
	double lt, lg;
	int wx, wy;

	/* required */
	if (!deipix) {
	    printf ("no deipix!\n");
	    abort();
	}
	if (!neipix) {
	    printf ("no neipix!\n");
	    abort();
	}

	/* create XImage */
	xip = e_create_xim (ww, wh);
	if (!xip)
	    return;

	/* fill XImage with earth image */
	for (wy = 0; wy < (int)wh; wy++) {
	    for (wx = 0; wx < (int)ww; wx++) {
		if (!e_uncoord (projection, d, xb, yb, wx, wy, &lt, &lg))
		    p = e_bg;
		else if (!wants[SUNLIGHT] || e_issunlit (np,lt,lg)) {
		    int eix = (int)(deiw*(lg+PI)/(2*PI));
		    int eiy = deiw*(int)(deih*(PI/2-lt)/PI);
		    int pi = (int)deipix[eix + eiy];
		    p = deixcols[pi].pixel;
		} else if (wants[NITELITES]) {
		    int eix = (int)(neiw*(lg+PI)/(2*PI));
		    int eiy = neiw*(int)(neih*(PI/2-lt)/PI);
		    int pi = (int)neipix[eix + eiy];
		    p = neixcols[pi].pixel;
		} else
		    p = e_bg;
		XPutPixel (xip, wx, wy, p);
	    }
	}

	/* fill e_pm with image */
	XPutImage (dsp, e_pm, e_gc, xip, 0, 0, 0, 0, ww, wh);

	/* ok */
	free ((void *)xip->data);
	xip->data = NULL;
	XDestroyImage (xip);
}

/* given lat long find Great cirle distance and bearing from Main site.
 * distance will be in m.
 */
void
e_greatCircle (double lt, double lg, double *dp, double *bp)
{
	ev_greatCircle (mm_get_now(), lt, lg, dp, bp);
}

/* given window info and a lat/lng, draw the great circle through it
 * and the Main site.
 */
void
e_plotGreatCircle (unsigned d, unsigned wb, unsigned hb, double lt, double lg)
{
	Now *np = mm_get_now();
	double dist, bear;
	double ca, a, B;

	/* draw fresh map */
	e_map (np);

	/* find bearing from Main to here */
	e_greatCircle (lt, lg, &dist, &bear);

	/* find point normal to plane define by center, here and Main loc */
	solve_sphere (bear+PI/2, PI/2, sin(lat), cos(lat), &ca, &B);
	a = acos(ca);

	/* draw circle with radius 90 degrees about said point */
	e_drawcircle (ecolors[GREATC].p, d, wb, hb, PI/2-a, lng+B, PI/2);

	e_copy_pm();
}
