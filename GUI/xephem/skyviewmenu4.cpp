/* skyviewmenu4.cpp, part 4/5 of the original skyviewmenu.c:
 * objects: drawing, comets, binaries, trails, tobj list, sky/screen coordinates, labels side
 */

#include "skyviewmenu_p.h"

/* compute the angle ccw from 3 o'clock at which we should draw the galaxy
 * ellipse
 */
/* [patched] 31: the view as data/skyview.cpp wants it */
SVView
sv_view (void)
{
	SVView v;

	v.aa_mode = aa_mode;
	v.cyl_proj = cyl_proj;
	v.flip_lr = flip_lr;
	v.flip_tb = flip_tb;
	v.altdec = sv_altdec;
	v.azra = sv_azra;
	v.vfov = sv_vfov;
	v.hfov = sv_hfov;
	v.dfov = sv_dfov;
	v.w = sv_w;
	v.h = sv_h;
	v.imon = si_ison();
	si_getplace (&v.im);
	return (v);
}

double
x_angle (double ra, double dec, double pa)
{
	/* [patched] 31: data/skyview.cpp */
	return (svv_x_angle (sv_view(), mm_get_now(), ra, dec, pa));
}

/* draw the given object so it has a nominal diameter of diam pixels.
 * we maintain a static cache of common X drawing objects for efficiency.
 * (mallocing seemed to keep the memory arena too fragmented).
 * to force a flush of this cache, call with op == NULL.
 * N.B. X's DrawRect function is actually w+1 wide and h+1 high.
 */
void
sv_draw_obj (Display *dsp, Drawable win, GC gc, Obj *op, int x, int y,
int diam, int dotsonly)
{
	/* [patched] 35: data/skydraw.cpp (svd_draw_obj); the symbol cache is sv_objcache */
	DrawList dl;
	SVDraw D;

	/* might be called to draw on other screens before us */
	if (!svshell_w)
	    sv_create_svshell();

	sv_drawinit (D, dl);
	svd_draw_obj (sv_objcache, sv_view(), mm_get_now(), D, sv_gcnum (gc), op, x, y, diam,
								dotsonly);
	sv_render_objs (dl, win);
}

/* wrapper for calling sv_draw_obj from outside skyviewmenu.c*/
void
sv_draw_obj_x (Display *dsp, Drawable win, GC gc, Obj *op, int x, int y,
int diam, int dotsonly, int flip_tb_x, int flip_lr_x, int aa_mode_x, int cyl_proj_x,
double altdec_x, double azra_x, double vfov_x, double hfov_x, int w_x, int h_x)
{
	/* [patched] 35: the view with these instead of the Sky View's own (as the original, which
	 * swapped the globals around sv_draw_obj) */
	DrawList dl;
	SVDraw D;

	/* might be called to draw on other screens before us */
	if (!svshell_w)
	    sv_create_svshell();

	SVView v = sv_view();
	v.flip_tb = flip_tb_x;
	v.flip_lr = flip_lr_x;
	v.aa_mode = aa_mode_x;
	v.cyl_proj = cyl_proj_x;
	v.altdec = altdec_x;
	v.azra = azra_x;
	v.vfov = vfov_x;
	v.hfov = hfov_x;
	v.w = w_x;
	v.h = h_x;

	sv_drawinit (D, dl);
	svd_draw_obj (sv_objcache, v, mm_get_now(), D, sv_gcnum (gc), op, x, y, diam, dotsonly);
	sv_render_objs (dl, win);
}

/* called by trails.c to create a new trail for pu.op.
 * client is the Obj* to which a trail will be added.
 * return 0 if ok else -1.
 */
int
sv_mktrail (TrTS ts[], TrState * statep, XtPointer client)
{
	Obj *trop = (Obj *)client;
	TrailObj *top;
	Now *np, now;
	int i;

	/* set trop to object getting new trail.
	 * started out as popup object but if that has changed we search the
	 * db to make sure it is still valid. if not, well it's gone.
	 */
	if (trop != pu.op) {
	    DBScan dbs;
	    Obj *op;

	    for (db_scaninit(&dbs,ALLM, want_fs ? fldstars : NULL, nfldstars);
					    (op = db_scan (&dbs)) != NULL; )
		if (trop == op && !strcmp (trop->o_name, op->o_name))
		    break;
	    if (!op) {
		xe_msg (1, "Object has disappeared -- no trail created");
		return (-1);
	    }
	}

	/* turn on watch cursor for really slow systems */
	watch_cursor (1);

	/* discard any preexisting trails for this object. */
	tobj_rmobj (trop);	/* silently does nothing if op not on list */

	/* allocate a new trailobj for this trail */
	top = tobj_addobj (trop, statep->nticks);

	/* work with a copy of Now because we modify n_mjd */
	np = mm_get_now();
	now = *np;

	/* make each entry */
	for (i = 0; i < statep->nticks; i++) {
	    TSky *tsp = &top->sky[i];
	    TrTS *tp = &ts[i];

	    /* save the timestamp info time */
	    tsp->trts = *tp;

	    /* compute circumstances */
	    tsp->o = *trop;
	    now.n_mjd = tp->t;
	    (void) obj_cir (&now, &tsp->o);
	}

	/* save the other setup details for this trail */
	top->trs = *statep;

	/* retain setup state as default for next time */
	trstate = *statep;

	/* update trail state resource */
	tr_setres (svtrres, &trstate);

	/* redraw everything with the new trail, if we are up */
	if (isUp(svshell_w))
	    sv_all (mm_get_now());

	watch_cursor (0);

	return (0);
}

/* draw the transient window marker at [x,y] using sv_tmgc */
void
sv_drawtm (Display * dsp, Window win, int x, int y)
{
	/* [patched] 39: data/skydraw.cpp */
	DrawList dl;
	SVDraw D;

	sv_drawinit (D, dl);
	svd_drawtm (D, sv_gcnum (sv_tmgc), x, y);
	sv_render_objs (dl, win);
}

/* draw the stickier pixmap marker at [x,y] using sv_gc */
void
sv_drawm (Display * dsp, Pixmap pm, int x, int y)
{
	/* [patched] 39: data/skydraw.cpp */
	DrawList dl;
	SVDraw D;

	sv_drawinit (D, dl);
	svd_drawm (D, x, y);
	sv_render (dl, pm, sv_gc);
}

/* mark the given object, possibly reaiming depending on the center flags.
 * then if newfov is not 0, change to new fov, silently enforcing limits.
 * return 0 if did all that was asked else generate a message using xe_msg(*,1)
 *   and return -1.
 * N.B. we do *not* update the s_ fields of op.
@param in_center;	 whether to center an object already within the fov 
@param out_center;	 whether to center an object not already within the fov 
@param mark;	whether to mark the object if it ends up visible 
@param xemsg;	whether to issue an xe_msg if object is out of view 
@param use_window;	 write directly to the window, not the pixmap (for speed) 
@param newfov;	 new fov if other conditions met. leave unchanged if == 0 
 */
int
sv_mark (Obj * op, int in_center, int out_center, int mark, int xemsg, int use_window, double newfov)
{
	Display *dsp = XtDisplay (svda_w);
	Window win = XtWindow (svda_w);
	double altdec, azra;
	int onscrn;
	int x, y;

	/* see if it's within the current fov.
	 * maybe complain if it's not and we have no permission to recenter.
	 */
	altdec = aa_mode ? op->s_alt : op->s_dec;
	azra   = aa_mode ? op->s_az  : op->s_ra;
	onscrn = sv_loc (altdec, azra, &x, &y);
	if (!onscrn && !out_center) {
	    if (xemsg) {
		xe_msg (1, "`%.*s' is outside the field of view.\n",
							    MAXNM, op->o_name);
	    }
	    if (sv_tmon) {
		sv_drawtm (dsp, win, sv_tmx, sv_tmy);	/* erase */
		sv_tmon = 0;
	    }
	    return (-1);
	}

	/* recenter if we can/may */
	if ((onscrn && in_center) || (!onscrn && out_center)) {
	    si_off();
	    if (newfov != 0.0) {
		sv_set_fov (newfov);
		sv_set_scale(FOV_S, 1);
	    }
	    sv_altdec = altdec;
	    sv_set_scale (ALTDEC_S, 1);
	    sv_azra = azra;
	    sv_set_scale (AZRA_S, 1);
	    sv_all(mm_get_now());

	    /* get window loc at new view */
	    if (sv_loc (altdec, azra, &x, &y) < 0) {
		printf ("sv_mark bug! object disappeared from view?!\n");
		abort();
	    } 
	}

	/* and mark if asked to.
	 * by now we are certainly visible.
	 */
	if (mark) {
	    if (use_window) {
		/* transient marker drawn/erased; sv_copy_sky looks bad */
		if (sv_tmon)
		    sv_drawtm (dsp, win, sv_tmx, sv_tmy);	/* erase */
		sv_drawtm (dsp, win, x, y);
		sv_tmx = x;
		sv_tmy = y;
		sv_tmon = 1;
	    } else {
		/* transient marker drawn on pixmap to be stickier */
		sv_drawm (dsp, sv_pm, x, y);
		/* update */
		sv_copy_sky();
	    }

	    /* if want it, no buttons and off-screen then show marker coords */
	    if (svtb_reportIsOn()) {
		Window root, child;
		int rx, ry, wx, wy;
		unsigned mask;

		XQueryPointer (dsp,win,&root,&child,&rx,&ry,&wx,&wy,&mask);
		if (!mask) {
		    double caltdec, cazra;
		    if (!sv_unloc (wx, wy, &caltdec, &cazra))
			sv_draw_report_coords(0, 0, wx, wy, altdec, azra);
		}
	    }
	}

	return (0);
}


/* remove trails which are no longer turned on. */
void
tobj_rmoff()
{
	TrailObj **topp;	/* address to be changed if we decide to 
				 * remove *topp
				 */
	TrailObj *top;		/* handy *topp */

	for (topp = &trailobj; (top = *topp) != NULL; ) {
	    if (top->on) {
		topp = &top->ntop;
	    } else {
		*topp = top->ntop;
		XtFree ((char *)top);
	    }
	}
}

/* remove the trailobj list that contains the given pointer.
 * we have to search each trail list to find the one with this pointer.
 * it might be the one on TrailObj itself or one of the older ones on
 *    the TSky list.
 * it's no big deal if op isn't really on any trail list.
 */
void
tobj_rmobj (Obj * op)
{
	TrailObj **topp;	/* address to be changed if we decide to 
				 * remove *topp
				 */
	TrailObj *top;		/* handy *topp */

	for (topp = &trailobj; (top = *topp) != NULL; ) {
	    int i;
	    if (top->op == op)
		goto out;
	    for (i = 0; i < top->nsky; i++)
		if (&top->sky[i].o == op)
		    goto out;
	    topp = &top->ntop;
	}

    out:

	if (!top)
	    return;	/* oh well */

	*topp = top->ntop;
	XtFree ((char *)top);
}

/* add a new TrailObj entry to the trailobj list for db object op.
 * make enough room in the sky array for nsky entries.
 * return a pointer to the new TrailObj.
 * (we never return if there's no memory)
 */
TrailObj *
tobj_addobj (Obj * op, int nsky)
{
	TrailObj *top;
	int nbytes;

	/* don't forget there is inherently room for one TSky in a TrailObj */
	nbytes = sizeof(TrailObj) + (nsky-1)*sizeof(TSky);
	top = (TrailObj *) XtMalloc (nbytes);
	zero_mem ((void *)top, nbytes);
	top->nsky = nsky;	  /* though none are in use now */
	top->op = op;
	top->on = 1;

	/* link directly off trailobj -- order is unimportant */
	top->ntop = trailobj;
	trailobj = top;

	return (top);
}

/* remove each trail that refers to a db object, including field stars, no
 * longer around. also reset the tracked object if it is gone.
 * this is done after the db has been reduced.
 */
void
tobj_newdb()
{
	TrailObj *top;
	DBScan dbs;
	Obj *op;

	for (top = trailobj; top; ) {
	    for (db_scaninit (&dbs, ALLM, fldstars, nfldstars);
	    					(op = db_scan (&dbs)) != NULL; )
		if (top->op == op)
		    break;
	    if (op == NULL) {
		/* trailed object is gone -- remove trail and restart */
		tobj_rmobj (top->op);
		top = trailobj;
	    } else
		top = top->ntop;
	}


	if (track_op) {
	    for (db_scaninit (&dbs, ALLM, fldstars, nfldstars);
	    					(op = db_scan (&dbs)) != NULL; )
		if (track_op == op)
		    break;
	    if (op == NULL) {
		/* tracked object is gone */
		XmToggleButtonSetState (tracktb_w, False, False);
		XtSetSensitive (tracktb_w, False);
		track_op = NULL;
	    }
	}
}

/* find the TrailObj that contains op.
 * return NULL if don't find it.
 */
TrailObj *
tobj_find (Obj * op)
{
	TrailObj *top;

	for (top = trailobj; top; top = top->ntop) {
	    int i;
	    if (top->op == op)
		return (top);
	    for (i = 0; i < top->nsky; i++)
		if (&top->sky[i].o == op)
		    return (top);
	}

	return (NULL);
}

/* display everything in the trailobj list that is marked on onto sv_pm
 * clipped to the current window.
 */
void
tobj_display_all()
{
	static int aatrailwarn;
	Display *dsp = XtDisplay(svda_w);
	TrailObj *top;

	/* reset trail counter -- increment if actually print any trails.
	 * this is just used when printing to know whether to include a message.
	 */
	anytrails = 0;

	for (top = trailobj; top; top = top->ntop) {
	    int d;
	    GC gc;

	    if (!top->on)
		continue;

	    d = objdiam (top->op);
	    objGC (top->op, d, &gc);

	    /* warn about aa trails and topo ra/dec first time only */
	    if (!aatrailwarn && aa_mode && top->nsky > 1) {
		aatwarn_msg();
		aatrailwarn = 1;
	    }

	    /* [patched] 39: data/skydraw.cpp */
	    {
		DrawList dl;
		SVDraw D;
		int lblflags[SVL_N];

		lblflags[SVL_FS] = lbl_lfs;
		lblflags[SVL_DS] = lbl_lds;
		lblflags[SVL_ST] = lbl_lst;
		lblflags[SVL_SS] = lbl_lss;
		sv_drawinit (D, dl);
		svd_trail (sv_view(), D, sv_gcnum (gc), d, top->sky, top->nsky, lblflags, &anytrails);
		sv_trtop = top;
		sv_render_objs (dl, sv_pm);
	    }

	}

	sv_draw_obj (dsp, sv_pm, (GC)0, NULL, 0, 0, 0, 0);	/* flush */
}

void
aatwarn_msg ()
{
	xe_msg (1, 
"\n\
Please be aware that due to diurnal motion Alt/Az trails can be\n\
very misleading when viewed against the fixed background of stars.\n\
\n\
              This message will only appear one time");
}

/* determine if the given object is visible and within sv_w/sv_h.
 * if so, return 1 and compute the size and location, else return 0.
 * N.B. only call this for bona fide db objects -- *not* for objects in the
 *   TrailObj lists -- it will destroy their history.
 */
int
sv_dbobjloc (Obj *op, int *xp, int *yp, int *dp)
{
	/* [patched] 39: data/skydraw.cpp */
	DrawList dl;
	SVDraw D;

	sv_drawinit (D, dl);
	return (svd_dbobjloc (sv_view(), mm_get_now(), D, svf_get(), op, xp, yp, dp));
}

/* given a TSky find its location on a window of size sv_w/sv_h.
 * return 1 if the resulting x/y is in fact within the window, else 0 if it is
 *   outside or otherwise should not be shown now (but return the x/y anyway).
 * N.B. we take care to not change the tsp->o in any way.
 */
int
sv_trailobjloc (TSky * tsp, int * xp, int * yp)
{
	/* [patched] 39: data/skydraw.cpp */
	DrawList dl;
	SVDraw D;

	sv_drawinit (D, dl);
	return (svd_trailobjloc (sv_view(), D, tsp, xp, yp));
}

/* do as much as possible to pre-check whether op should be on screen now
 * WITHOUT computing it's actual coordinates. put another way, we are not to
 * use any s_* fields in these tests.
 * return 0 if we know it's definitely not on screen, or 1 if it might be.
 */
int
sv_precheck (Obj * op)
{
	/* [patched] 39: data/skydraw.cpp */
	DrawList dl;
	SVDraw D;

	sv_drawinit (D, dl);
	return (svd_precheck (sv_view(), mm_get_now(), D, svf_get(), op));
}

/* return 1 if the object can potentially be on screen, else 0.
 * N.B. this is meant to be cheap - we only do fixed objects and we don't
 *      precess. most specifically, !! we don't use any s_* fields. !!
 */
int
sv_onscrn (Now *np, Obj *op)
{
	/* [patched] 31: data/skyview.cpp */
	return (svv_onscrn (sv_view(), np, op));
}

/* compute x/y loc of a point at azra/altdec as viewed from sv_azra/sv_altdec.
 * if we are displaying a FITS image, use it directly.
 * always set *x/yp, but return value is whether it is really on screen now.
@param altdec;	 angle up from spherical equator, such as alt or dec; rads 
@param azra;	 angle around spherical pole, such as az or ra; rads 
@param *xp, *yp;	 return X coords within sv_w/h window *
 */
int
sv_loc (double altdec, double azra, int * xp, int * yp)
{
	/* [patched] 31: data/skyview.cpp */
	return (svv_loc (sv_view(), altdec, azra, xp, yp));
}

/* compute azra/altdec loc of a point at x/y as viewed from sv_azra/sv_altdec.
 * if displaying a FITS image, use it directly.
 * return true if x/y is valid, else 0.
@param x, y;	 X coords within window 
@param *altdecp; angle up from spherical equator, such as alt or dec; rad 
@param *azrap;	 angle around spherical pole, such as az or ra; rad 
 */
int
sv_unloc (int x, int y, double * altdecp, double * azrap)
{
	/* [patched] 31: data/skyview.cpp */
	return (svv_unloc (sv_view(), x, y, altdecp, azrap));
}

/* if aa
 *    altdec/azra are alt/az and return dec/ra
 * else
 *    altdec/azra are dec/ra and return alt/az
 */
void
sv_other (double altdec, double azra, int aa, double *altdecp, double *azrap)
{
	/* [patched] 31: data/skyview.cpp */
	svv_other (mm_get_now(), altdec, azra, aa, altdecp, azrap);
}

/* given an altdec/azra pair (decided by aa), find all coords for our current
 * location. all values will be topocentric if we are currently in Alt/Az
 * display mode, else all values will be geocentric.
 */
void
sv_fullwhere (Now * np, double altdec, double azra, int aa, double *altp, double *azp, double *rap, double *decp)
{
	/* [patched] 31: data/skyview.cpp */
	svv_fullwhere (np, altdec, azra, aa, altp, azp, rap, decp);
}

/* [patched] 37: what svd_allobjs asks: where an object is, its GC, and X regions for the labels */
static int
sv_allobjs_loc (void *, Obj *op, int *xp, int *yp, int *dp)
{
	return (sv_dbobjloc (op, xp, yp, dp));
}

static int
sv_allobjs_gc (void *, Obj *op, int d)
{
	GC gc;

	objGC (op, d, &gc);
	return (sv_gcnum (gc));
}

static void *
sv_rcreate (void *)
{
	return ((void *)XCreateRegion());
}

static int
sv_rrectin (void *, void *r, int x, int y, unsigned w, unsigned h)
{
	return (XRectInRegion ((Region)r, x, y, w, h));	/* RectangleOut is 0 */
}

static void
sv_runion (void *, const SVXRect *xr, void *src, void *dst)
{
	XRectangle r;

	r.x = xr->x;
	r.y = xr->y;
	r.width = xr->width;
	r.height = xr->height;
	XUnionRectWithRegion (&r, (Region)src, (Region)dst);
}

static void
sv_rdestroy (void *, void *r)
{
	XDestroyRegion ((Region)r);
}

/* draw all visible objects */
void
draw_allobjs (Display * dsp, Drawable win)
{
	/* [patched] 37: data/skydraw.cpp (svd_allobjs) */
	DrawList dl;
	SVDraw D;
	SVAllObjs A;

	sv_drawinit (D, dl);
	A.fldstars = fldstars;
	A.nfldstars = nfldstars;
	A.want_fs = want_fs;
	A.justdots = justdots;
	XmScaleGetValue (lbl_bst_w, &A.nwant[SVL_ST]);
	XmScaleGetValue (lbl_bds_w, &A.nwant[SVL_DS]);
	XmScaleGetValue (lbl_bfs_w, &A.nwant[SVL_FS]);
	XmScaleGetValue (lbl_bss_w, &A.nwant[SVL_SS]);
	A.lblflags[SVL_ST] = lbl_lst;
	A.lblflags[SVL_DS] = lbl_lds;
	A.lblflags[SVL_FS] = lbl_lfs;
	A.lblflags[SVL_SS] = lbl_lss;
	A.arg = NULL;
	A.objloc = sv_allobjs_loc;
	A.objgc = sv_allobjs_gc;
	A.rcreate = sv_rcreate;
	A.rrectin = sv_rrectin;
	A.runion = sv_runion;
	A.rdestroy = sv_rdestroy;
	svd_allobjs (sv_objcache, sv_view(), mm_get_now(), D, A);
	sv_render_objs (dl, win);
}

/* given an object return its desired diameter, in pixels.
 * the size is the larger of the actual size at the current window scale or
 *   a size designed to be proportional to the objects visual magnitude.
 *   but we also force deep sky objects to be at least MIND.
 * N.B. we assume we already know op is at least as bright as dsmag or fsmag
 *   (depending on is_deepsky(), respectively).
 */
int
objdiam(Obj *op)
{
	/* [patched] 31: data/skyview.cpp */
	int stmag, ssmag, dsmag, magstp;

	svf_getmaglimits (&stmag, &ssmag, &dsmag, &magstp);
	return (svv_objdiam (sv_view(), op, stmag, ssmag, dsmag, magstp));
}

/* given an object and its diameter return its desired gc.
 */
void
objGC(Obj *op, int d, GC *gcp)
{
	if (d <= 1)
	    *gcp = dimgc;
	else
	    obj_pickgc (op, svda_w, gcp);
}

/* convert the given X windows coords to image coords.
 * N.B. we assume an image is indeed being displayed
 */
void
sv_win2im (int wx, int wy, double * ix, double * iy)
{
	/* [patched] 31: data/skyview.cpp */
	svv_win2im (sv_view(), wx, wy, ix, iy);
}
