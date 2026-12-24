/* skyviewmenu3.cpp, part 3/5 of the original skyviewmenu.c:
 * interaction: callbacks, mouse, popup handling, scales, zoom/undo, telescope marks, printing
 */

#include <iterator>
#include "skyviewmenu_p.h"
#include "viewgrab.h"
#include "pscap.h"

/* callback from selecting the Close PB in the Options control. */
/* ARGSUSED */
void
sv_closeopdialog_cb (Widget w, XtPointer client, XtPointer call)
{
	XtUnmanageChild (svops_w);
}

/* callback from selecting the Options control. */
/* ARGSUSED */
void
sv_opdialog_cb (Widget w, XtPointer client, XtPointer call)
{
	if (!XtIsManaged(svops_w))
	    XtManageChild (svops_w);
}

/* callback from the main Close button */
/* ARGSUSED */
void
sv_close_cb (Widget w, XtPointer client, XtPointer call)
{
	/* let popdown do all the work */
	XtPopdown (svshell_w);
}

/* callback from closing the main skyview shell.
 * N.B. do not try to reclaim memory so that we can run FITS Watch while down.
 */
/* ARGSUSED */
void
sv_popdown_cb (Widget w, XtPointer client, XtPointer call)
{
	XtUnmanageChild (svops_w);
	sl_unmanage ();
	svf_unmanage();
	sf_unmanage ();
	si_unmanage ();
	sc_unmanage ();
	hzn_unmanage ();
	siwcs_unmanage ();
	se_unmanage ();
	svh_unmanage();
	sfifo_closein();

	if (fs_to != 0) {
	    XtRemoveTimeOut (fs_to);
	    fs_to = 0;
	}

	setXRes (sv_viewupres(), "0");
}

/* callback from the overall Help button.
 */
/* ARGSUSED */
void
sv_help_cb (Widget w, XtPointer client, XtPointer call)
{
	static const char *msg[] = {
"This displays all database objects currently in memory onto the sky. The view",
"may be Alt/Az or RA/Dec. The three sliders adjust the field of fov, the",
"azimuth (or RA), and the altitude (or Dec). Objects may be filtered out by",
"type and magnitude."
};

	hlp_dialog ("SkyView", msg, sizeof(msg)/sizeof(msg[0]));
}

/* callback from a specific Help button.
 * client is a string to use with hlp_dialog().
 */
/* ARGSUSED */
void
sv_helpon_cb (Widget w, XtPointer client, XtPointer call)
{
	hlp_dialog ((char *)client, NULL, 0);
}

/* callback when either the Cylindrical or Spherical projection TB changes.
 * distinguish by comparing w to sph_w or cyl_w.
 */
/* ARGSUSED */
void
sv_cyl_cb (Widget w, XtPointer client, XtPointer call)
{
	XmToggleButtonCallbackStruct *sp = (XmToggleButtonCallbackStruct *)call;
	int cyl = (w == cyl_w);
	Now *np = mm_get_now();

	/* set new state */
	cyl_proj = (cyl == sp->set);
	svtb_updateCyl (cyl_proj);

	/* implement radio box */
	if (cyl)
	    XmToggleButtonSetState (sph_w, !cyl_proj, False);
	else
	    XmToggleButtonSetState (cyl_w, cyl_proj, False);

	/* deactivate any FITS image */
	si_off();

	/* discard zoom history */
	zm_noundo();

	/* redraw */
	sv_all(np);
}

/* callback when either the alt/az or ra/dec button changes state.
 * distinguish by comparing w to aa_w or rad_w.
 */
/* ARGSUSED */
void
sv_aa_cb (Widget w, XtPointer client, XtPointer call)
{
#define	POLEERR		degrad(90 - 1.0/3600.0)	/* polar ambiguous area */
	XmToggleButtonCallbackStruct *sp = (XmToggleButtonCallbackStruct *)call;
	static double last_az_polar_angle = 0.0;
	static double last_ra_polar_angle = 0.0;
	int aaw = (w == aa_w);
	int wantaa = (aaw == sp->set);
	Now *np = mm_get_now();
	double alt, az, ra, dec;

	/* save the ambiguous polar angle if at the pole for later restore */
	if (fabs(sv_altdec) > POLEERR) {
	    if (aa_mode)
		last_az_polar_angle = sv_azra;
	    else
		last_ra_polar_angle = sv_azra;
	}

	/* prepare for current coords in opposite coord system */
	sv_fullwhere (np, sv_altdec, sv_azra, aa_mode, &alt, &az, &ra, &dec);

	/* engage */
	if (wantaa) {
	    /* change from ra/dec to alt/az mode */
	    sv_altdec = alt;
	    sv_azra = az;
	    aa_mode = 1;
	} else {
	    /* change from alt/az to ra/dec mode */
	    sv_azra = ra;
	    sv_altdec = dec;
	    aa_mode = 0;
	}

	/* restore the ambiguous polar angle if came back */
	if (fabs(sv_altdec) > POLEERR) {
	    if (aa_mode)
		sv_azra = last_az_polar_angle;
	    else
		sv_azra = last_ra_polar_angle;
	}

	/* simulate radiobox pair.
	 * N.B. only change the _other_ TB
	 */
	if (aaw)
	    XmToggleButtonSetState (rad_w, !aa_mode, False);
	else
	    XmToggleButtonSetState (aa_w, aa_mode, False);

	si_off();
	zm_noundo();
	sv_set_scale(ALTDEC_S, 0);
	sv_set_scale(AZRA_S, 0);

	/* redraw */
	if (track_op) {
	    if (sv_mark (track_op, 1, 1, 1, 1, 0, 0.0) < 0)
		sv_all(np);	/* still need it even if mark failed */
	} else 
	    sv_all(np);
}

/* callback from the filter button.
 * just bring up the filter dialog.
 */
/* ARGSUSED */
void
sv_filter_cb (Widget w, XtPointer client, XtPointer call)
{
	svf_manage();
}

/* callback from the FITS dialog button.
 * just bring up the FITS dialog.
 */
/* ARGSUSED */
void
sv_fits_cb (Widget w, XtPointer client, XtPointer call)
{
	sf_manage();
}

/* callback from the image dialog button.
 * just bring up the image dialog.
 */
/* ARGSUSED */
void
sv_image_cb (Widget w, XtPointer client, XtPointer call)
{
	si_manage();
}

/* bring up the image reg dialog.
 */
/* ARGSUSED */
void
sv_registration_cb (Widget w, XtPointer client, XtPointer call)
{
	ir_manage();
}

/* callback from the wcs dialog button.
 * just bring up the wcs dialog.
 */
/* ARGSUSED */
void
sv_wcs_cb (Widget w, XtPointer client, XtPointer call)
{
	siwcs_manage();
}

/* callback to add the current scene to a movie loop.
 */
/* ARGSUSED */
void
sv_addframe_cb (Widget w, XtPointer client, XtPointer call)
{
	ml_add (sv_pm, dt_w);
}

/* callback from the List control.
 * just bring up the list dialog.
 */
/* ARGSUSED */
void
sv_list_cb (Widget w, XtPointer client, XtPointer call)
{
	sl_manage();
}

/* callback from the two fake radio buttons in the grid control.
 * client is the paired widget to toggle.
 */
/* ARGSUSED */
void
sv_gt_cb (Widget w, XtPointer client, XtPointer call)
{
	Widget pw = (Widget)client;

	XmToggleButtonSetState (pw, !XmToggleButtonGetState(w), True);
}

/* callback from any of the grid control buttons.
 * client is pointer to want_* flag effected.
 * redrawing all keeps the overlays in good order.
 */
/* ARGSUSED */
void
sv_grid_cb (Widget w, XtPointer client, XtPointer call)
{
	int state = XmToggleButtonGetState(w);
	int *wantp = (int *)client;

	/* update state flag and inform toolbar */
	*wantp = state;
	svtb_updateGrid(want_grid);

	/* implement the fake radio box */
	if (w == aagrid_w)
	    XmToggleButtonSetState (naagrid_w, !state, False);

	/* no need to actually redraw if already off or just turning off auto */
	if (wantp != &want_grid && !want_grid)
	    return;
	if (wantp == &want_autogrid && !want_autogrid)
	    return;

	sv_all(mm_get_now());
}

/* callback from any of the N Brightest scale.
 */
/* ARGSUSED */
void
sv_brs_cb (Widget w, XtPointer client, XtPointer call)
{
	sv_all(mm_get_now());
}

/* callback from RETURN in either grid size TF */
/* ARGSUSED */
void
sv_gridtf_cb (Widget w, XtPointer client, XtPointer call)
{
	/* turns off Auto as a side effect */
	XmToggleButtonSetState (autogrid_w, want_autogrid = False, True);

	if (want_grid)
	    sv_all(mm_get_now());
}

/* callback from the manual coordinates PB
 */
/* ARGSUSED */
void
sv_mancoord_cb (Widget w, XtPointer client, XtPointer call)
{
	cc_manage();
}

/* callback from the Print control.
 */
/* ARGSUSED */
void
sv_print_cb (Widget w, XtPointer client, XtPointer call)
{
	XPSAsk ("Sky View", sv_print);
}

/* proceed to generate a postscript file.
 * call XPSClose() when finished.
 */
void
sv_print ()
{
	Now *np = mm_get_now();

	if (!sv_ison()) {
	    xe_msg (1, "Sky View must be open to print.");
	    XPSClose();
	    return;
	}

	watch_cursor(1);

	/* fit view in square across the top and prepare to capture X calls*/
	if (sv_w > sv_h)
	    XPSXBegin (sv_pm, 0, 0, sv_w, sv_h, 1*72, 10*72, (int)(6.5*72));
	else {
	    int pw = (int)(72*6.5*sv_w/sv_h+.5);  /* width on paper as 6.5 hi */
	    XPSXBegin (sv_pm, 0, 0, sv_w, sv_h, (int)((8.5*72-pw)/2), 10*72,pw);
	}

	/* redraw */
	sv_all (np);

	/* no more X captures */
	XPSXEnd();

	/* add some extra info */
	sv_ps_annotate (np);

	/* finished */
	XPSClose();

	watch_cursor(0);
}

void
sv_ps_annotate (Now * np)
{
	PSSky s;
	int aamode;

	sv_getcenter (&aamode, &s.fov, &s.alt, &s.az, &s.ra, &s.dec);
	if ((s.image = si_ison()) != false) {
	    char fn[1024], buf[256];
	    sf_getName (fn, buf);
	    s.imgfile = fn;
	    s.imgobj = buf;
	}
	s.aa = aa_mode;
	s.trails = anytrails;
	s.compass = want_compass;
	s.altdec = sv_altdec;
	s.vfov = sv_vfov;
	s.fliptb = flip_tb;
	s.fliplr = flip_lr;
	if ((s.grid = want_grid) != false) {
	    char *hval = XmTextFieldGetString (hgrid_w), *vval = XmTextFieldGetString (vgrid_w);
	    s.aagrid = want_aagrid;
	    s.hgrid = hval;
	    s.vgrid = vval;
	    XtFree (hval);
	    XtFree (vval);
	}
	if (want_eyep && largeyepr) {
	    s.neyep = neyepr > 1 ? neyepr : 1;
	    s.eyepw = largeyepr->eyepw;
	    s.eyeph = largeyepr->eyeph;
	}
	pscap_sky (XPSOut(), np, mm_getsite(), s);
}

/* callback when the Control->tracking tb is toggled.
 * N.B. also triggered to implement turning tracking off from the popup too.
 */
/* ARGSUSED */
void
sv_track_cb (Widget w, XtPointer client, XtPointer call)
{
	if (!XmToggleButtonGetState (w)) {
	    track_op = (Obj *)0;
	    XtSetSensitive (w, False);
	    sv_all (mm_get_now());	/* erase the mark */
	}
}

/* set one of the scales and its labels from the current real values.
 * also possibly reset any unzoom records.
 */
void
sv_set_scale(int which, int cutzoom)
{
	Arg args[20];
	char buf[128];
	int a, n;

	switch (which) {
	case ALTDEC_S:
	    a = (int)floor(raddeg(sv_altdec)*(60./FOV_STEP) + 0.5);
	    XmScaleSetValue (altdec_w, a);

	    (void) strcpy (buf, aa_mode ? "Alt: " : "Dec: ");
	    fs_dm_angle (buf+5, sv_altdec);
	    set_xmstring (altdecl_w, XmNlabelString, buf);
	    break;

	case AZRA_S:
	    a = (int)floor(raddeg(sv_azra)*(60./FOV_STEP) + 0.5);
	    if (a >= 4320)	/* beware of round-up */
		a -= 4320;

	    n = 0;
	    XtSetArg (args[n], XmNvalue, a); n++;
	    XtSetArg (args[n], XmNprocessingDirection,
				aa_mode ? XmMAX_ON_RIGHT : XmMAX_ON_LEFT); n++;
	    XtSetValues (azra_w, args, n);

	    if (aa_mode) {
		(void) strcpy (buf, "Az: ");
		fs_sexa (buf+4, raddeg(sv_azra), 3, 60);
	    } else {
		(void) strcpy (buf, "RA: ");
		fs_sexa (buf+4, radhr(sv_azra), 2, 3600);
	    }
	    set_xmstring (azral_w, XmNlabelString, buf);
	    break;

	case FOV_S: {
	    char vbuf[32], hbuf[32];

	    a = (int)floor(raddeg(sv_vfov)*(60./FOV_STEP)+0.5);
	    if (a < 1)
		a = 1;
	    if (a > 180*(60/FOV_STEP))
		a = 180*(60/FOV_STEP);
	    XmScaleSetValue (fov_w, a);

	    fs_dm_angle (vbuf, sv_vfov);
	    fs_dm_angle (hbuf, sv_hfov);
	    if (strcmp (vbuf, hbuf))
		snprintf (buf, std::size(buf), "FOV: %sW x %sH", hbuf, vbuf);
	    else
		sprintf (buf, "FOV: %s", hbuf);
	    set_xmstring (fovl_w, XmNlabelString, buf);

	    /* turn on automag when changing FOV unless user turned it off */
	    if (!user_automagoff) {
		XmToggleButtonSetState (wantamag_w, want_automag = 1, False);
		svtb_updateAutoMag (1);
		svf_automag(sv_vfov);
	    }
	    }

	    break;

	default:
	    printf ("sv_set_scale Bug! bogus which: %d\n", which);
	    abort();
	}

	/* check for desired resets */
	if (cutzoom) {
	    zm_cutundo();
	    svtb_zoomok(0);
	}
}

/* given a new vertical fov set sv_vfov, sv_hfov and sv_dfov.
 * N.B. might be called before first expose when we don't yet know sv_h
 */
void
sv_set_fov(double vfov)
{
	if (vfov > degrad(180.))
	    vfov = degrad(180.);
	sv_vfov = vfov;
	sv_hfov = sv_h ? sv_vfov*sv_w/sv_h : 0;
	sv_dfov = sqrt((double)(sv_hfov*sv_hfov + sv_vfov*sv_vfov));
}

/* expose event of sky view drawing area.
 * if same size just copy from pixmap, else recompute all (it's resized).
 * N.B. we set bit_gravity to ForgetGravity so we can just use Expose events.
 * N.B. we turn off backing store since we effectively do it in the pixmap.
 */
/* ARGSUSED */
void
sv_da_exp_cb (Widget w, XtPointer client, XtPointer call)
{
	XmDrawingAreaCallbackStruct *c = (XmDrawingAreaCallbackStruct *)call;
	Display *dsp = XtDisplay(svda_w);
	Window win = XtWindow(svda_w);
	Window root;
	int x, y;
	unsigned int bw, d;
	unsigned int wid, hei;
	static int histup;

	switch (c->reason) {
	case XmCR_EXPOSE: {
	    static int before;
	    XExposeEvent *e = &c->event->xexpose;

	    if (!before) {
		XSetWindowAttributes swa;
		unsigned long mask = CWBitGravity | CWBackingStore;

		swa.bit_gravity = ForgetGravity;
		swa.backing_store = NotUseful; /* we use a pixmap */
		XChangeWindowAttributes (dsp, win, mask, &swa);

		before = 1;
	    }

	    /* wait for the last in the series */
	    if (e->count != 0)
		return;
	    break;
	    }
	default:
	    printf ("Unexpected svda_w event. type=%d\n", c->reason);
	    abort();
	}

	XGetGeometry (dsp, win, &root, &x, &y, &wid, &hei, &bw, &d);

	if (!sv_pm || (int)wid != sv_w || (int)hei != sv_h) {
	    if (sv_pm) {
		/* user resized, else from within */
		XFreePixmap (dsp, sv_pm);
		sv_pm = (Pixmap) 0;
	    }

	    sv_pm = XCreatePixmap (dsp, win, wid, hei, d);
	    XSetForeground (dsp, sv_gc, bg_p);
	    XFillRectangle (dsp, sv_pm, sv_gc, 0, 0, wid, hei);
	    sv_w = wid;
	    sv_h = hei;
	    zm_noundo();		/* coords no longer valid if unzoom */

	    /* update FOV */
	    if (si_ison()) {
		si_newPixmap (sv_w, sv_h, flip_lr, flip_tb, NULL, 0);
		setImFOVScales (si_getFImage());
	    } else {
		sv_set_fov(sv_vfov);	/* update angular dimensions */
		sv_set_scale(FOV_S, 1);
	    }

	    /* start the history with these settings if it is empty.
	     * N.B. only now is the size known that goes with them.
	     */
	    if (!histup) {
		histup = 1;
		if (svh_nhist() == 0)
		    svh_add_current();
	    }

	    sv_all(mm_get_now());
	} else {
	    /* same size; just copy from the pixmap */
	    sv_copy_sky();
	}
}

/* resize to [neww, newh].
 * try to keep all on screen too.
 */
void
sv_resize (int neww, int newh)
{
	Display *dsp = XtDisplay(svda_w);
	int dspw = DisplayWidth(dsp, DefaultScreen(dsp)) - 100;	 /* fudge */
	int dsph = DisplayHeight(dsp, DefaultScreen(dsp)) - 100; /* fudge */
	Position shx, shy;
	Arg args[10];
	int n;

	/* removing the shadow pixmap tells exp_cb() this resize is internal */
	if (sv_pm) {
	    XFreePixmap (dsp, sv_pm);
	    sv_pm = (Pixmap) 0;
	}

	/* setting new size will cause expose IF size really changes.
	 * we tell by looking for a new sv_pm.
	 */
	n = 0;
	XtSetArg (args[n], XmNwidth, neww); n++;
	XtSetArg (args[n], XmNheight, newh); n++;
	XtSetValues (svda_w, args, n);
	XmUpdateDisplay (svda_w);

	if (!sv_pm) {
	    /* no expose so force */
	    Window win = XtWindow(svda_w);
	    XExposeEvent e;

	    e.type = Expose;
	    e.display = dsp;
	    e.window = win;
	    e.x = e.y = 0;
	    e.width = neww;
	    e.height = newh;
	    e.count = 0;

	    XSendEvent (dsp, win, False, ExposureMask, (XEvent *)&e);
	    XmUpdateDisplay (svda_w);
	}

	/* toolbars impose min sizes, so grow again if still not right */
	if (sv_h > newh && sv_h > sv_w*newh/neww) {
	    /* height was forced larger by toolbar, so make wider too */
	    sv_resize (sv_h*neww/newh, sv_h);
	} else if (sv_w > neww && sv_w > sv_h*neww/newh) {
	    /* width was forced larger by toolbar, so make taller too */
	    sv_resize (sv_w, sv_w*newh/neww);
	}

	/* see if should move left or up to keep on screen */
	n = 0;
	XtSetArg (args[n], XmNx, &shx); n++;
	XtSetArg (args[n], XmNy, &shy); n++;
	XtGetValues (svshell_w, args, n);
	n = 0;
	if (shx + sv_w > dspw) {
	    XtSetArg (args[n], XmNx, 0); n++;
	}
	if (shy + sv_h > dsph) {
	    XtSetArg (args[n], XmNy, 0); n++;
	}
	XtSetValues (svshell_w, args, n);
}

/* draw the magnitude scale, based on the near-sky setting */
void
sv_magscale (Display * dsp, Window win)
{
	int cw, ch;		/* w and h of typical digit */
	int x0, y0;		/* ul corner of box */
	int boxw, boxh;		/* overall box size */
	int stmag, ssmag, dsmag, magstp;
	int faintest;
	char buf[16];
	int dir, asc, dsc;
	XCharStruct all;
	GC gc;
	Obj o;
	int i;

	/* get size of a typical digit -- none have descenders */
	buf[0] = '3';	/* a typical wide digit :-) */
	XTextExtents (sv_pf, buf, 1, &dir, &asc, &dsc, &all);
	cw = all.width;
	ch = asc;	/* just numbers so no descenders */

	/* establish box height.
	 * use 3/2 vertical char spacing per symbol + 1 gap after each plus
	 * another half at the bottom for balance.
	 */
	boxh = (ch*3/2+1)*MAGBOXN + ch/2;

	/* set box width based on longest string to be displayed then add
	 * 1 cw for the dot, 1 for a gap, + 1/2 on each end 
	 */
	svf_getmaglimits (&stmag, &ssmag, &dsmag, &magstp);
	faintest = stmag;
	boxw = 0;
	for (i = 0; i < MAGBOXN; i++) {
	    int sw;

	    (void) sprintf (buf, "%d", faintest - i*magstp);
	    sw = (int)(strlen(buf)*cw);
	    if (sw > boxw)
		boxw = sw;
	}
	boxw += 3*cw;

	/* position in lower left corner with a small gap for fun */
	x0 = 5;
	y0 = sv_h - boxh - 5;

	/* draw a solid sky box with a bg border.
	 * TODO: fix printing kludge
	 */
	if (si_ison())
	    XPSPaperColor (bg_p);
	XSetForeground (dsp, sv_gc, sky_p);
	XPSFillRectangle (dsp, win, sv_gc, x0, y0, boxw, boxh);
	if (si_ison())
	    XPSPaperColor (sky_p);
	XSetForeground (dsp, sv_gc, bg_p);
	XPSDrawRectangle (dsp, win, sv_gc, x0, y0, boxw-1, boxh-1);

	/* ok, draw the scale */
	memset (&o, 0, sizeof(o));
	o.o_type = FIXED;
	o.f_class = 'S';
	o.f_spect[0] = 'G';
	o.s_size = 0;
	for (i = 0; i < MAGBOXN; i++) {
	    int d, y;

	    set_smag (&o, faintest - i*magstp);
	    d = objdiam(&o);
	    objGC (&o, d, &gc);
	    y = y0 + (ch*3/2 + 1)*(i+1);
	    sv_draw_obj (dsp, win, gc, &o, x0 + cw, y - ch/2, d, 1);
	    (void) sprintf (buf, "%g", get_mag(&o));
	    XPSDrawString (dsp, win, gc, x0 + 5*cw/2, y, buf, (int)strlen(buf));
	}
	sv_draw_obj (dsp, win, (GC)0, NULL, 0, 0, 0, 0);	/* flush */
}

/* copy the pixmap to the drawing area and add zoom box if on.
 */
void
sv_copy_sky()
{
	Display *dsp = XtDisplay (svda_w);
	Window win = XtWindow (svda_w);

	if (sv_pm) {
	    XCopyArea (dsp, sv_pm, win, sv_gc, 0, 0, sv_w, sv_h, 0, 0);
	    if (svtb_iszoomok())
		zm_draw();
	    sv_tmon = 0;
	}
}

/* called when there is mouse activity over the drawing area */
/* ARGSUSED */
void
sv_da_ptr_eh (Widget w, XtPointer client, XEvent *ev, Boolean * continue_to_dispatch)
{
	Now *np = mm_get_now();
	Display *dsp = XtDisplay(w);
	Window win = XtWindow(w);
	double altdec, azra;
	Window root, child;
	int rx, ry, wx, wy;
	unsigned mask;
	int evt = ev->type;
	int mo, bp, br, en, lv;
	int m1, b1p, b1r;
	int m2, b2p, b2r;
	int     b3p, b3r;
	int     sup, sdn;
	int inwin, inside;

	/* what happened? */
	en  = evt == EnterNotify;
	lv  = evt == LeaveNotify;
	mo  = evt == MotionNotify;
	bp  = evt == ButtonPress;
	br  = evt == ButtonRelease;
	m1  = mo && ev->xmotion.state & Button1Mask;
	m2  = mo && ev->xmotion.state & Button2Mask;
	b1p = bp && ev->xbutton.button == Button1;
	b1r = br && ev->xbutton.button == Button1;
	b2p = bp && ev->xbutton.button == Button2;
	b2r = br && ev->xbutton.button == Button2;
	b3p = bp && ev->xbutton.button == Button3;
	b3r = br && ev->xbutton.button == Button3;
	sdn = bp && ev->xbutton.button == Button4;
	sup = bp && ev->xbutton.button == Button5;

	if (sdn) {  /* scroll wheel down: zoom in */
	    sv_set_fov(sv_vfov / SCROLL_WHEEL_ZOOM);
	    sv_set_scale(FOV_S, 0);
	    sv_all(np);
	    return;
	}
	if (sup) {  /* scroll wheel up: zoom out */
	    sv_set_fov(sv_vfov * SCROLL_WHEEL_ZOOM);
	    sv_set_scale(FOV_S, 0);
	    sv_all(np);
	    return;
	}

	/* where are we?
	 * N.B. can't depend on en/lv for inwin if moving fast
	 */
	XQueryPointer (dsp, win, &root, &child, &rx, &ry, &wx, &wy, &mask);
	inwin = wx>=0 && wx<sv_w && wy>=0 && wy<sv_h;
	inside = inwin && sv_unloc (wx, wy, &altdec, &azra);

	/* what happened? */
	if (b3p) {
	    sv_pick (ev, wx, wy);
	} else if (b3r) {
	    return;
	} else if ((b2p || m2 || b2r) && !si_ison()) {
	    /* handle cursor-based dragging */

	    if (inside) {
		static int lastx, lasty;
		static Cursor hc;

		if (!hc)
		    hc = XCreateFontCursor (dsp, XC_fleur);

		if (b2p) {
		    lastx = wx;
		    lasty = wy;
		    XDefineCursor (dsp, win, hc);
		}

		/* don't draw on b2r if live dragging -- tends to lurch */
		if ((!want_livedrag && b2r) || (want_livedrag && m2)) {
		    /* compute new center */
		    double dar;

		    sv_altdec -= sv_vfov*(lasty - wy)/sv_h*(flip_tb?-1:1);
		    if (sv_altdec > PI/2)
			sv_altdec = PI/2;
		    if (sv_altdec < -PI/2)
			sv_altdec = -PI/2;

		    dar = sv_vfov*(wx - lastx)/sv_h*(flip_lr?-1:1);
		    if (fabs(altdec) < PI/2)
			dar /= cos(altdec);
		    sv_azra -= aa_mode ? dar : -dar;
		    range (&sv_azra, 2*PI);

		    lastx = wx;
		    lasty = wy;

		    /* update scales, redraw */
		    sv_set_scale (ALTDEC_S, 1);
		    sv_set_scale (AZRA_S, 1);
		    sv_all(np);

		    /* turn off following remote inputs when dragging */
		    XmToggleButtonSetState (keeptelvis_w, False, 1);
		}
	    }

	    if (b2r)
		XUndefineCursor (dsp, win);
	} else {
	    int sx, sy;

	    if (b1p && inwin && ir_setting()) {
		double ix, iy;
		sv_win2im (wx, wy, &ix, &iy);
		ir_setstar (ix, iy);
		return;
	    }

	    if (hznDrawing() && inside && (b1p || m1 || b1r)) {
		/* drawing new horizon -- temp suppress other mouse actions */
		double alt = altdec, az = azra;
		if (!aa_mode)
		    sv_other (altdec, azra, 0, &alt, &az);
		if (b1p) {
		    XSetFunction (dsp, sv_gc, GXxor);
		    hznRawProfile(1);
		}
		draw_hznProfile (dsp, win, sv_gc);
		hznAdd (b1p, alt, az);
		sv_draw_report_coords (b1p, 0, wx, wy, altdec, azra);
		draw_hznProfile (dsp, win, sv_gc);
		if (b1r) {
		    XSetFunction (dsp, sv_gc, GXcopy);
		    hznRawProfile(0);
		    sv_all(NULL);
		}
		return;
	    }

	    /* 59, requested by Forrest Cowcat: button 1 takes hold of the sky, unless it draws a box or there is
	     * an image (or, with Shift, measures from where it was pressed, as before) */
	    static HandDrag hand;
	    int hdx, hdy;
	    if (b1p && inwin && !svtb_ROIIsOn() && !si_ison() && !(ev->xbutton.state & ShiftMask)) {
		hand.press (wx, wy);
		hand.held = inside;
		hand.la = altdec;
		hand.lo = azra;
		hand_cursor (w, 1);
	    } else if (hand.down && b1r) {
		hand.release();
		hand_cursor (w, 0);
	    }
	    if (m1 && hand.down) {
		if (!hand.move (wx, wy, hdx, hdy))
		    return;
		SVView v = sv_view();
		int f = flip_lr ? -1 : 1;
		vg_turn (hand, hdx, hdy, sv_vfov/sv_h, aa_mode ? -f : f, flip_tb ? -1 : 1,
		    [&] (double a, double z, double *ap, double *zp) {
			v.altdec = a;
			v.azra = z;
			return (svv_unloc (v, wx, wy, ap, zp));
		    }, &sv_altdec, &sv_azra);
		sv_set_scale (ALTDEC_S, 1);
		sv_set_scale (AZRA_S, 1);
		sv_all(np);
		/* turn off following remote inputs when dragging */
		XmToggleButtonSetState (keeptelvis_w, False, 1);
		if (svtb_reportIsOn() && sv_unloc (wx, wy, &altdec, &azra))
		    sv_draw_report_coords (0, 0, wx, wy, altdec, azra);
		return;
	    }

	    /* modify cursor pos to closest object if snap is on */
	    if (inwin && svtb_snapIsOn())
		si_findSnap (sv_w, sv_h, wx, wy, flip_lr, flip_tb, &sx,&sy);
	    else {
		sx = wx;
		sy = wy;
	    }

	    /* region of interest.
	     * erase before glass, if any
	     */
	    if (inwin && svtb_ROIIsOn()) {
		if (b1p) {
		    /* erase current, if any */
		    if (svtb_iszoomok())
			zm_draw();

		    /* discard subsequent undos, init new location, show hope */
		    zm_cutundo();
		    wzm.x0 = wzm.x1 = sx;
		    wzm.y0 = wzm.y1 = sy;
		    svtb_zoomok(1);
		} else if (m1) {
		    /* erase old */
		    zm_draw();
		}
	    }

	    /* show coords if on or dragging */
	    if (inside && (svtb_reportIsOn() || (b1p||m1)))
		sv_draw_report_coords (b1p, (b1p||m1) && svtb_ROIIsOn(),
							wx, wy, altdec, azra);

	    /* maybe glass, slice and photom */
	    if (inwin && si_ison()) {
		    
		/* area-based glass between erase/draw of line-oriented ops */
		if (svtb_sliceIsOn()) {
		    if (en && (mask & Button1Mask))
			si_doSlice (dsp, win, 2, sv_w, sv_h, sx, sy,
							    flip_lr, flip_tb);
		    else if (m1)
			si_doSlice (dsp, win, 0, sv_w, sv_h, sx, sy,
							    flip_lr, flip_tb);
		}
		if (svtb_glassIsOn() && (b1p || m1)) {
		    si_doGlass (dsp, win, b1p, m1, sv_w, sv_h, wx, wy, sx, sy,
							    flip_lr, flip_tb);
		    XDefineCursor (XtD, XtWindow(svda_w), magglass_cursor);
		}
		if (svtb_sliceIsOn() && (b1p || m1))
		    si_doSlice (dsp, win, b1p?-1:1, sv_w, sv_h, sx, sy,
							    flip_lr, flip_tb);

		if (svtb_gaussIsOn() && (b1p || m1))
		    si_doGauss (dsp, sv_w, sv_h, sx, sy, flip_lr,flip_tb);
	    }

	    /* clean stuff off when finished or leave */
	    if (b1r || lv) {
		if (svtb_glassIsOn() || svtb_sliceIsOn()) {
		    sv_copy_sky();
		    XUndefineCursor(XtD, XtWindow(svda_w));
		} else if (lv || !svtb_reportIsOn())
		    sv_erase_report_coords ();
	    } else if (!inwin)
		sv_erase_report_coords ();

	    /* draw ROI after glass, if any */
	    if (svtb_ROIIsOn()) {
		if (inwin && m1) {
		    /* draw new */
		    wzm.x1 = sx;
		    wzm.y1 = sy;
		    zm_draw();
		    if (si_ison())
			si_doROI (dsp, sv_w, sv_h, flip_lr, flip_tb, &wzm);
		}

		if (b1r) {
		    /* no area no box */
		    svtb_zoomok (wzm.x0 != wzm.x1 && wzm.y0 != wzm.y1);
		}
	    }
	}
}

/* erase the tracking coords by copying back from sv_pm */
void
sv_erase_report_coords ()
{
	Display *dsp = XtDisplay(svda_w);
	Window win = XtWindow(svda_w);
	int x, y;

	/* beware being called after sv_pm is freed during closing */
	if (!sv_pm)
	    return;

	x = TBORD;
	y = TBORD;
	XCopyArea (dsp,sv_pm,win,sv_gc,x,y,trk_w,trk_h,x,y);

	x = sv_w-TBORD-trk_w;
	y = TBORD;
	XCopyArea (dsp,sv_pm,win,sv_gc,x,y,trk_w,trk_h,x,y);
}

/* a dot has been picked:
 * find what it is and report stuff about it in a popup.
 */
/* ARGSUSED */
void
sv_pick (XEvent *ev, int wx, int wy)
{
#define	PICKRANGE	10	/* dist allowed from pointer */
	double csep, maxcsep;	/* cos(separation) and max so far */
	double altdec, azra;	/* cursor location */
	double saltdec, caltdec;/* sin/cos altdec */
	double ad, ar;		/* candidate location */
	TSky *mintsp = NULL;	/* set to a TSky if find one close */
	Obj *minop = NULL;	/* set to an Obj if find one closer */
	DBScan dbs;
	TrailObj *top;
	int x, y;
	Obj *op;
	int i;

	/* find world coord of cursor -- don't proceed if outside the svda_w */
	if (!sv_unloc (wx, wy, &altdec, &azra))
	    return;

	/* ok, own up to some work in progress */
	watch_cursor(1);

	/* find object with largest cos from current pos */
	caltdec = cos(altdec);
	saltdec = sin(altdec);
	maxcsep = 0.0;

	/* search the trailed stuff first */
	for (top = trailobj; top; top = top->ntop) {
	    if (!top->on)
		continue;
	    for (i = 0; i < top->nsky; i++) {
		op = &top->sky[i].o;
		ad = aa_mode ? op->s_alt : op->s_dec;
		ar = aa_mode ? op->s_az  : op->s_ra;
		csep = saltdec*sin(ad) + caltdec*cos(ad)*cos(azra-ar);
		if (csep > maxcsep) {
		    mintsp = &top->sky[i];
		    maxcsep = csep;
		}
	    }
	}

	/* search the database too -- might be something closer */
	for (db_scaninit(&dbs, ALLM, want_fs ? fldstars : NULL, nfldstars);
					    (op = db_scan (&dbs)) != NULL; ) {
	    if (!(op->o_flags & OBJF_ONSCREEN))
		continue;
	    ad = aa_mode ? op->s_alt : op->s_dec;
	    ar = aa_mode ? op->s_az  : op->s_ra;
	    csep = saltdec*sin(ad) + caltdec*cos(ad)*cos(azra-ar);
	    if (csep > maxcsep) {
		minop = op;
		maxcsep = csep;
	    }
	}

	/* show info about closest object, if any near, else generic */
	if (minop || mintsp) {
	    op = minop ? minop : &mintsp->o;
	    ad = aa_mode ? op->s_alt : op->s_dec;
	    ar = aa_mode ? op->s_az : op->s_ra;
	    if (sv_loc (ad, ar, &x, &y) && abs(x-wx) <= PICKRANGE
						    && abs(y-wy) <= PICKRANGE)
		sv_popup (ev, minop, minop ? NULL : mintsp);
	    else
		sv_popup (ev, NULL, NULL);
	} else
	    sv_popup (ev, NULL, NULL);

	watch_cursor(0);
}

/* callback when any of the scales change value.
 * client is a SCALES enum to tell us which.
 */
/* ARGSUSED */
void
sv_scale_cb (Widget w, XtPointer client, XtPointer call)
{
	XmScaleCallbackStruct *s = (XmScaleCallbackStruct *)call;
	int which = (int)((intptr_t) client);

	/* finish up then avoid runaway auto repeat */
	XmUpdateDisplay (svda_w);
	XSync (XtD, True);

	/* disables any image display */
	si_off();

	/* read the widget to set the new value */
	sv_read_scale (which);
	sv_set_scale (which, 1);

	/* only do the map work if this is the final value or want live drag */
	if (want_livedrag || s->reason == XmCR_VALUE_CHANGED) {
	    /* update the map */
	    sv_all(mm_get_now());

	    /* turn off following remote inputs when told explicitly to point */
	    XmToggleButtonSetState (keeptelvis_w, False, 1);
	}
}

/* callback to load a new constellation figure file.
 * file basename is in label of this widget
 */
void
sv_loadcnsfigs_cb (Widget w, XtPointer client, XtPointer call)
{
	char msg[1024];
	char *fn;
	FILE *fp;

	get_xmstring (w, XmNlabelString, &fn);
	fp = fopend (fn, "auxil", "r");		/* calls xe_msg() if fails */
	if (fp) {
	    if (cns_loadfigs (fp, msg) < 0)
		xe_msg (1, "%s:\n%s", fn, msg);
	    else {
		setXRes (cns_ffres, fn);
		if (want_conf)
		    sv_all(mm_get_now());
	    }
	    fclose (fp);
	}
	XtFree (fn);
}

/* callback when any of the Name label TB's change state.
 * client points to a state variable that should track the new state.
 */
/* ARGSUSED */
void
sv_lbln_cb (Widget w, XtPointer client, XtPointer call)
{
	int *lp = (int *)client;

	/* update flag */
	if (XmToggleButtonGetState(w))
	    *lp |= OBJF_NLABEL;
	else
	    *lp &= ~OBJF_NLABEL;

	/* update tollbar */
	svtb_updateNames (lbl_lst || lbl_lfs || lbl_lss || lbl_lds);

	/* redraw everything to pick up the new option state */
	sv_all(mm_get_now());
}

/* callback when any of the Magnitude label TB's change state.
 * client points to a state variable that should track the new state.
 */
/* ARGSUSED */
void
sv_lblm_cb (Widget w, XtPointer client, XtPointer call)
{
	int *lp = (int *)client;

	if (XmToggleButtonGetState(w))
	    *lp |= OBJF_MLABEL;
	else
	    *lp &= ~OBJF_MLABEL;

	/* update tollbar */
	svtb_updateNames (lbl_lst || lbl_lfs || lbl_lss || lbl_lds);

	/* redraw everything to pick up the new option state */
	sv_all(mm_get_now());
}

/* callback when any of the options toggle buttons change state that just
 *   causes a redraw.
 * client points to a state variable that should track the new state.
 */
/* ARGSUSED */
void
sv_option_cb (Widget w, XtPointer client, XtPointer call)
{
	int *p = (int *)client;

	/* update the flag for sure */
	*p = XmToggleButtonGetState (w);

	/* load fstars immediately, rather than wait for timer */
	if (p == &want_fs && want_fs)
	    sv_loadfs(0);

	/* update any corresponding toolbar */
	svtb_sync();

	/* insure horizon editing off if hzn being turn off */
	if (p == &want_hznmap && !want_hznmap)
	    hznEditingOff();

	/* capture manual user desire about automag.
	 * also, no need to redraw if just turning it off.
	 */
	if (p == &want_automag) {
	    user_automagoff = !want_automag;
	    if (want_automag)
		svf_automag(sv_vfov);
	    else
		return;
	}

	/* no need to do anything if changing live-dragging option */
	if (p == &want_livedrag)
	    return;

	/* special consideration for turning on eyepieces when there aren't
	 * any now
	 */
	if (p == &want_eyep && want_eyep) {
	    if (se_getlist (NULL) == 0)
		return;
	}

	/* special consideration for making constellation buttons work like
	 * a radio pair but ok if both off
	 */
	if (p == &want_cona && *p && want_conn) {
	    XmToggleButtonSetState (conn_w, False, True);	/* draws */
	    return;
	}
	if (p == &want_conn && *p && want_cona) {
	    XmToggleButtonSetState (cona_w, False, True);	/* draws */
	    return;
	}

	/* if flipping, update undoes and tell FITS to make a new pixmap */
	if (p == &flip_lr || p == &flip_tb) {
	    zm_flip (p == &flip_lr);
	    if (si_ison())
		si_newPixmap (sv_w, sv_h, flip_lr, flip_tb, zm_undo, zm_cundo);
	}

	/* redraw everything to pick up the new option state */
	sv_all(mm_get_now());
}

/* called to bring up the eyepiece control dialog */
/* ARGSUSED */
void
sv_eyep_cb (Widget w, XtPointer client, XtPointer call)
{
	se_manage();
}

/* called to bring up the binary star orbit map */
/* ARGSUSED */
void
sv_bsmap_cb (Widget w, XtPointer client, XtPointer call)
{
	svbs_manage(pu.op);
}

/* callback just before the "Favorite" menu comes up.
 * fill with the current loaded Favorites
 * w is the pulldown menu.
 */
/* ARGSUSED */
void
sv_faving_cb (Widget w, XtPointer client, XtPointer call)
{
	Obj **favs;
	int nfavs = fav_get_loaded (&favs);
	Cardinal npb;
	WidgetList pbl;
	int i;

	/* get current set of push buttons */
	get_something (w, XmNnumChildren, (XtArgVal)&npb);
	get_something (w, XmNchildren, (XtArgVal)&pbl);

	/* make sure there are at least nfavs buttons */
	for (i = 0; i < nfavs; i++) {
	    Widget pbw;
	    if (i < (int)npb)
		pbw = pbl[i];
	    else {
		pbw = XmCreatePushButton (w, motif_str("FPB"), NULL, 0);
		XtAddCallback (pbw, XmNactivateCallback,sv_fav_cb,(XtPointer)(intptr_t)i);
	    }
	    set_xmstring (pbw, XmNlabelString, favs[i]->o_name);
	    XtManageChild (pbw);
	}

	/* unmanage any extra */
	for (; i < (int)npb; i++)
	    XtUnmanageChild (pbl[i]);
}

/* callback when one of the favorites cascade buttons changes state.
 * client is index into favs list.
 */
/* ARGSUSED */
void
sv_fav_cb (Widget w, XtPointer client, XtPointer call)
{
	XEvent *ev = ((XmAnyCallbackStruct*)call)->event;
	Obj **favs, *op;
	int nfavs = fav_get_loaded (&favs);
	int i = (int)((intptr_t)client);
	int dax, day;
	double altdec, azra;
	Window cw;

	if (i < 0 || i >= nfavs) {
	    printf ("SV bogus favorite %d of %d\n", i, nfavs);
	    abort();
	}

	/* turn off following remote inputs when told explicitly to point */
	XmToggleButtonSetState (keeptelvis_w, False, 1);

	/* put up the same popup as if user right-clicked on the favorite */
	op = favs[i];
	db_update (op);
	sv_mark (op, 0, 1, 1, 0, 0, 0.0);
	altdec = aa_mode ? op->s_alt : op->s_dec;
	azra   = aa_mode ? op->s_az  : op->s_ra;
	sv_loc (altdec, azra, &dax, &day);
	XTranslateCoordinates (XtD,
	    XtWindow(svda_w), 
	    RootWindow (XtD, DefaultScreen(XtD)),
	    dax, day, 
	    &ev->xbutton.x_root, &ev->xbutton.y_root,
	    &cw);
	sv_popup ((XEvent *)ev, op, NULL);
}

/* given one of the SCALES enums, read it and compute the corresponding 
 * real value.
 */
void
sv_read_scale (int which)
{
	int i;

	switch (which) {
	case FOV_S:
	    XmScaleGetValue (fov_w, &i);
	    sv_set_fov(degrad(i/(60./FOV_STEP)));
	    break;
	case ALTDEC_S:
	    XmScaleGetValue (altdec_w, &i);
	    sv_altdec = degrad(i/(60./FOV_STEP));
	    break;
	case AZRA_S:
	    XmScaleGetValue (azra_w, &i);
	    sv_azra = degrad(i/(60./FOV_STEP));
	    break;
	default:
	    printf ("sv_read_scale Bug! bad which: %d\n", which);
	    abort();
	}
}

/* load fresh set of field stars if new circumstances and yet stable. 
 * base mag limit on value of near-sky mag limit.
 * we are called every FSTO to monitor for change and steady state.
 * set force to disregard tests for stable conditions.
 */
void
sv_loadfs(int force)
{
	static double lcfov, lcazra, lcaltdec;		/* last call */
	static double lsmjd, lsfov, lsra, lsdec;	/* last shown */
	static int lsmag;
	Now *np = mm_get_now();
	double alt, az, ra, dec;
	int chging;
	int stmag, ssmag, dsmag, magstp;
	double epsfov;

	/* check some basic conditions */
	if (!sv_ison())
	    return;

	/* wait until things are not changing and meet basic requirements */
	chging = lcazra!=sv_azra || lcaltdec!=sv_altdec || lcfov!=sv_dfov;
	lcazra = sv_azra;
	lcaltdec = sv_altdec;
	lcfov = sv_dfov;
	if ((!force && chging) || !want_fs)
	    return;

	/* get current display values */
	sv_fullwhere (np, sv_altdec, sv_azra, aa_mode, &alt, &az, &ra, &dec);
	svf_getmaglimits (&stmag, &ssmag, &dsmag, &magstp);

	/* skip unless forced if nearly the same as last time displayed */
	epsfov = sv_dfov/10.;				/* "small" fov change */
	if (!force  && fabs(lsdec-dec) < epsfov		/* small dec move */
		    && delra(lsra-ra)*cos(dec) < epsfov /* small ra move */
		    && fabs(lsfov-sv_dfov) < epsfov	/* small zoom */
		    && lsmag >= stmag			/* brighter limit */
		    && (!fs_pmon() || fabs(lsmjd-mjd)<MAXPMOK)) /*small propmo*/
	    return;

	/* remove any existing stars */
	if (fldstars) {
	    free ((void *)fldstars);
	    fldstars = NULL;
	    nfldstars = 0;
	    tobj_newdb();	/* in case a FS was tracked or trailed */
	}

	/* no reload if fov now too large */
	if (sv_dfov > degrad(MAXFSFOV))
	    return;

	/* ok, now we can go */

	watch_cursor(1);
	nfldstars = fs_fetch (np, ra, dec, sv_dfov, (double)stmag, &fldstars);
	lsra = ra;
	lsdec = dec;
	lsfov = sv_dfov;
	lsmag = stmag;
	lsmjd = mjd;

	/* update the state and its PB */
	if (nfldstars < 0) {
	    /* fs_fetch() has already put up the error message */
	    XmToggleButtonSetState (wantfs_w, False, False);
	    want_fs = 0;
	    svtb_updateFStars (want_fs);
	    nfldstars = 0;
	} else if (nfldstars > 0) {
	    char rastr[32], decstr[32];
	    fs_sexa (rastr, radhr(ra), 2, 36000);
	    fs_sexa (decstr, raddeg(dec), 3, 3600);
	    xe_msg (0, "Loaded %5d field stars to mag %2d @ %s %s diam %g deg",
			    nfldstars, stmag, rastr, decstr, raddeg(sv_dfov));
	    XmToggleButtonSetState (wantfs_w, True, False);
	    want_fs = 1;
	    svtb_updateFStars (want_fs);
	}

	/* show */
	sv_all (np);
	watch_cursor(0);
}

/* make sure trk_pm is at least minw x minh */
void
sv_track_pm (Display * dsp, Window win, int minw, int minh)
{
	Window root;
	unsigned int bw, d;
	unsigned int wid, hei;
	int x, y;

	if (trk_pm) {
	    if ((int)trk_w >= minw && (int)trk_h >= minh)
		return;
	    XFreePixmap (dsp, trk_pm);
	}

	trk_w = (unsigned int) minw;
	trk_h = (unsigned int) minh;
	XGetGeometry (dsp, win, &root, &x, &y, &wid, &hei, &bw, &d);
	trk_pm = XCreatePixmap (dsp, win, trk_w, trk_h, d);
}

/* draw all the stuff in the coord tracking areas in the corners of the drawing
 *   area.
 * if new, reset the angular reference.
 * if sep, show separations from angular reference, else absolute coords.
 * N.B. draw coords directly to svda_w, *NOT* sv_pm, so it can be erased by
 *   just copying sv_pm to svda_w again.
 */
void
sv_draw_report_coords (int new_, int sep, int winx, int winy, double altdec, double azra)
{
#define	NTLAB		12			/* /even/ number of labels */
	static double start_altdec, start_azra;	/* angular reference */
	static double start_gl, start_gL;	/*   " galactic */
	static double start_pa;			/* parallactic angle */
	static int maxrw;			/* right width, never shrinks */
	Now *np = mm_get_now();
	Window win = XtWindow(svda_w);
	Display *dsp = XtDisplay(svda_w);
	double alt, az, asra, ra, ha, asdec, dec, e, gl, gL, pa;
	char alt_buf[64], zen_buf[64], az_buf[64];
	char ra_buf[64], ha_buf[64], dec_buf[64];
	char gl_buf[64], gL_buf[64];
	char sep_buf[64];
	char fits_buf[64];
	char pa_buf[64];
	const char *cns;
	const char *strp[NTLAB];
	int maxlw, maxh;
	double ca;
	int asc;
	int i;

	/* alt/az and ra/dec regardless of current display mode */
	sv_fullwhere (np, altdec, azra, aa_mode, &alt, &az, &ra, &dec);

	/* gal coords */
	asra = ra;
	asdec = dec;
	e = epoch == EOD ? mjd : epoch;
	if (epoch == EOD)
	    ap_as (np, mjd, &asra, &asdec);
	eq_gal (e, asra, asdec, &gl, &gL);

	/* HA and Parallactic angle */
	radec2ha (np, ra, dec, &ha);
	pa = parallacticLHD (lat, ha, dec);

	/* save if new reference */
	if (new_) {
	    start_altdec = altdec;
	    start_azra = azra;
	    start_gl = gl;
	    start_gL = gL;
	    start_pa = pa;
	}

	/* fill in each string.
	 * N.B. later we assume the left set is always wider than the right
	 */
	if (sep) {
	    double salt, saz, sra, sdec, dx;
	    sv_fullwhere (np, start_altdec, start_azra, aa_mode,
						    &salt, &saz, &sra, &sdec);
	    (void) strcpy (alt_buf, "dAlt:");
	    dx = raddeg(alt-salt);
	    if (pref_get(PREF_DPYPREC) == PREF_LOPREC)
		fs_sexa (alt_buf+5, dx, 5, 60);
	    else
		fs_sexa (alt_buf+5, dx, 5, 3600);

	    (void) strcpy (zen_buf, "dZD: ");
	    dx = raddeg(salt-alt);
	    if (pref_get(PREF_DPYPREC) == PREF_LOPREC)
		fs_sexa (zen_buf+5, dx, 5, 60);
	    else
		fs_sexa (zen_buf+5, dx, 5, 3600);

	    (void) strcpy (az_buf,  "dAz: ");
	    dx = raddeg(az-saz)+180.;
	    range (&dx, 360.0);
	    dx -= 180.;
	    if (pref_get(PREF_DPYPREC) == PREF_LOPREC)
		fs_sexa (az_buf+5, dx, 5, 60);
	    else
		fs_sexa (az_buf+5, dx, 5, 3600);

	    (void) strcpy (gl_buf,  "dGLat:");
	    dx = raddeg(gl-start_gl)+180;
	    range (&dx, 360.0);
	    dx -= 180.;
	    if (pref_get(PREF_DPYPREC) == PREF_LOPREC)
		fs_sexa (gl_buf+6, dx, 4, 60);
	    else
		fs_sexa (gl_buf+6, dx, 4, 3600);

	    (void) strcpy (gL_buf, "dGLng:");
	    dx = raddeg(gL-start_gL);
	    if (pref_get(PREF_DPYPREC) == PREF_LOPREC)
		fs_sexa (gL_buf+6, dx, 4, 60);
	    else
		fs_sexa (gL_buf+6, dx, 4, 3600);

	    (void) strcpy (ra_buf,  "dRA:");
	    dx = radhr(ra-sra)+12.;
	    range (&dx, 24.0);
	    dx -= 12.;
	    if (pref_get(PREF_DPYPREC) == PREF_LOPREC)
		fs_sexa (ra_buf+4, dx, 6, 600);
	    else
		fs_sexa (ra_buf+4, dx, 6, 360000);

	    (void) strcpy (ha_buf,  "dHA:");
	    dx = radhr(sra-ra)+12.;
	    range (&dx, 24.0);
	    dx -= 12.;
	    if (pref_get(PREF_DPYPREC) == PREF_LOPREC)
		fs_sexa (ha_buf+4, dx, 6, 600);
	    else
		fs_sexa (ha_buf+4, dx, 6, 360000);

	    (void) strcpy (dec_buf, "dDec:");
	    dx = raddeg(dec-sdec);
	    if (pref_get(PREF_DPYPREC) == PREF_LOPREC)
		fs_sexa (dec_buf+5, dx, 5, 600);
	    else
		fs_sexa (dec_buf+5, dx, 5, 36000);

	    (void) strcpy (pa_buf,  "dPA:  ");
	    dx = raddeg(pa - start_pa);
	    if (pref_get(PREF_DPYPREC) == PREF_LOPREC)
		fs_sexa (pa_buf+4, dx, 6, 60);
	    else
		fs_sexa (pa_buf+4, dx, 6, 3600);

	} else {
	    (void) strcpy (alt_buf, "Alt:   ");
	    fs_pangle (alt_buf+7, alt);
	    (void) strcpy (zen_buf, "ZD:    ");
	    fs_pangle (zen_buf+7, PI/2 - alt);
	    (void) strcpy (az_buf,  "Az:    ");
	    fs_pangle (az_buf+7, az);
	    (void) strcpy (ra_buf,  "RA:     ");
	    fs_ra (ra_buf+7, ra);
	    (void) strcpy (ha_buf,  "HA:    ");
	    if (pref_get(PREF_DPYPREC) == PREF_LOPREC)
		fs_sexa (ha_buf+6, radhr(ha), 3, 600);
	    else
		fs_sexa (ha_buf+6, radhr(ha), 3, 360000);
	    (void) strcpy (dec_buf, "Dec:   ");
	    fs_prdec (dec_buf+6, dec);

	    gl = raddeg(gl);
	    gL = raddeg(gL);
	    if (pref_get(PREF_DPYPREC) == PREF_LOPREC) {
		fs_sexa(gl_buf+strlen(strcpy(gl_buf, "GLat:  ")),gl,3,60);
		fs_sexa(gL_buf+strlen(strcpy(gL_buf, "GLong: ")),gL,3,60);
	    } else {
		fs_sexa(gl_buf+strlen(strcpy(gl_buf, "GLat:  ")),gl,3,3600);
		fs_sexa(gL_buf+strlen(strcpy(gL_buf, "GLong: ")),gL,3,3600);
	    }

	    (void) strcpy (pa_buf,  "PA:    ");
	    if (pref_get(PREF_DPYPREC) == PREF_LOPREC)
		fs_sexa (pa_buf+6, raddeg(pa), 4, 60);
	    else
		fs_sexa (pa_buf+6, raddeg(pa), 4, 3600);
	}
	cns = cns_name(cns_pick (ra, dec, epoch==EOD ? mjd : epoch));
	cns += 5;	/* skip the abbreviation */
	solve_sphere (azra - start_azra, PI/2-start_altdec, sin(altdec),
						    cos(altdec), &ca, &pa);
	(void) strcpy (sep_buf, "Sep:  ");
	fs_pangle (sep_buf+6, acos(ca));
	sprintf (sep_buf+strlen(sep_buf), "@%.2f",
			fmod(540-raddeg(pa),360.0));

	fits_buf[0] = '\0';
	if (si_ison()) {
	    FImage *fip = si_getFImage();
	    double ix, iy;
	    int p;
	    sv_win2im (winx, winy, &ix, &iy);
	    p = ((CamPix *)fip->image)[(int)(fip->sw*(int)(iy + .5) + ix + .5)];
	    sprintf (fits_buf, "%5d @ %6.1f %6.1f", p, ix, iy);
	}

	/* use the tracking font */
	XSetFont (dsp, sv_strgc, sv_tf->fid);

	/* assign strings, down left side then down right */
	strp[0] = ra_buf;
	strp[1] = ha_buf;
	strp[2] = dec_buf;
	strp[3] = sep_buf;
	strp[4] = cns;
	strp[5] = fits_buf;

	strp[6] = alt_buf;
	strp[7] = zen_buf;
	strp[8] = az_buf;
	strp[9] = gl_buf;
	strp[10] = gL_buf;
	strp[11] = pa_buf;

	/* find largest string in each side */
	maxlw = maxh = 0;
	for (i = 0; i < NTLAB; i++) {
	    const char *sp = strp[i];
	    int l = (int)strlen (sp);
	    XCharStruct all;
	    int dir, des;

	    XTextExtents (sv_tf, sp, l, &dir, &asc, &des, &all);
	    if (i < NTLAB/2) {
		if (all.width > maxlw)
		    maxlw = all.width;
	    } else {
		if (all.width > maxrw)
		    maxrw = all.width;
	    }
	    if (asc + des > maxh)
		maxh = asc + des;
	}

	/* insure trk_pm is large enough, (re)creating if necessary.
	 * N.B. we assume the left half is always widest, right highest
	 */
	sv_track_pm (dsp, win, maxlw, ((NTLAB+1)/2)*maxh);

	/* erase and draw left side */
	XSetForeground (dsp, sv_strgc, sky_p);
	XFillRectangle (dsp, trk_pm, sv_strgc, 0, 0, trk_w, trk_h);
	XSetForeground (dsp, sv_strgc, annot_p);
	for (i = 0; i < NTLAB/2; i++) {
	    const char *sp = strp[i];
	    int l = (int)strlen (sp);
	    int y = asc + i*maxh;
	    XDrawString (dsp, trk_pm, sv_strgc, 0, y, sp, l); 
	}
	XCopyArea (dsp,trk_pm,win,sv_strgc,0,0,trk_w,trk_h,TBORD,TBORD);

	/* erase and draw right side */
	XSetForeground (dsp, sv_strgc, sky_p);
	XFillRectangle (dsp, trk_pm, sv_strgc, 0, 0, trk_w, trk_h);
	XSetForeground (dsp, sv_strgc, annot_p);
	for (i = NTLAB/2; i < NTLAB; i++) {
	    const char *sp = strp[i];
	    int l = (int)strlen (sp);
	    int y = asc + (i-NTLAB/2)*maxh;
	    XDrawString (dsp, trk_pm, sv_strgc, 0, y, sp, l); 
	}
	XCopyArea (dsp, trk_pm, win, sv_strgc, 0, 0, maxrw, trk_h,
						    sv_w-TBORD-maxrw, TBORD);

#undef NTLAB
}

/* we are called when the right mouse button is pressed because the user wants
 * to identify and possibly control an object in some way. we fill in the popup
 * with goodies and manage it.
 * three cases:
 *   1) we are called with op set and tsp == 0. this means we were called with
 *      a real db object so just use *op;
 *   2) we are called with op == 0 and tsp set. this means we were called with
 *      a trailed object and so use *tsp->op;
 *   3) we are called with neither op nor tsp set. this means we were called
 *      far from any object; compute the location and display it. also set
 *      pu.op to a static FIXED object with basic info set for possible
 *      pointing.
 * position the popup as indicated by ev and display it.
 * it goes down by itself.
 */
void
sv_popup (XEvent * ev, Obj * op, TSky * tsp)
{
	Now *np = mm_get_now();
	char buf[32], buf2[64];
	int noobj;
	int newfav = op && fav_already(op->o_name) < 0;
	int llabel = 0, rlabel = 0;
	int hastrail = 0, trailon = 0;
	int track = 0;
	double jd;

	/* create popup first time */
	if (!pu.pu_w)
	    sv_create_popup();

	/* save cursor coords at moment of popup */
	pu.wx = ev->xbutton.x;
	pu.wy = ev->xbutton.y;

	/* set op */
	if (tsp) {
	    /* we were given a trailed Obj.
	     * pu.op is the top object, pu.tsp is tsp.
	     */
	    TrailObj *top;

	    op = &tsp->o;
	    top = tobj_find (op);
	    jd = tsp->trts.t;
	    llabel = !!(tsp->flags & OBJF_LLABEL);
	    rlabel = !!(tsp->flags & OBJF_RLABEL);
	    track = top->op == track_op;
	    hastrail = 1;
	    trailon = 1;
	    pu.op = top->op;
	    pu.tsp = tsp;
	    noobj = 0;
	} else if (op) {
	    /* not called with tsp trail -- just op.
	     * pu.op is op, pu.tsp is NULL.
	     */
	    TrailObj *top = tobj_find(op);

	    jd = mjd;
	    llabel = !!(op->o_flags & OBJF_LLABEL);
	    rlabel = !!(op->o_flags & OBJF_RLABEL);
	    noobj = 0;
	    track = op == track_op;
	    hastrail = top ? 1 : 0;
	    trailon = hastrail && top->on;
	    pu.op = op;
	    pu.tsp = NULL;
	} else {
	    /* nothing -- compute from ev and use svobj
	     * pu.op and op are &svobj, pu.tsp is NULL.
	     */
	    double altdec, azra, alt, az, ra, dec;

	    if (!sv_unloc (pu.wx, pu.wy, &altdec, &azra))
		return;	/* outside the window */
	    sv_fullwhere (np, altdec, azra, aa_mode, &alt, &az, &ra, &dec);
	    jd = mjd;
	    /* some will need current state, some will need definition */
	    memset (&svobj, 0, sizeof(svobj));
	    svobj.o_type = FIXED;
	    (void) strcpy (svobj.o_name, telAnon);
	    svobj.f_RA = (float)ra;
	    svobj.f_dec = (float)dec;
	    svobj.f_epoch = (float)(epoch == EOD ? mjd : epoch);
	    svobj.s_ra = (float)ra;
	    svobj.s_dec = (float)dec;
	    svobj.s_az = (float)az;
	    svobj.s_alt = (float)alt;
	    pu.op = op = &svobj;
	    pu.tsp = NULL;
	    noobj = 1;
	}

	/* set up popup */

	/* prep info for BINARY */
	if (!noobj && is_type (op,BINARYSTARM)) {
	    op->b_2compute = 1;
	    obj_cir (np, op);
	}

	if (noobj) {
	    XtUnmanageChild (pu.name_w);
	    XtUnmanageChild (pu.altnm_w);
	    XtUnmanageChild (pu.desc_w);
	    XtUnmanageChild (pu.nmsep_w);
	    XtUnmanageChild (pu.infocb_w);
	} else {
	    /* display name(s) */
	    sv_punames(op);

	    /* display description */
	    set_xmstring (pu.desc_w, XmNlabelString, obj_description(op));
	    XtManageChild (pu.desc_w);
	    XtManageChild (pu.nmsep_w);
	    XtManageChild (pu.infocb_w);
	}

	if (!noobj && is_type(op, FIXEDM|BINARYSTARM) && op->f_spect[0]) {
	    const char *label = "Spect";
	    int l;

	    if (is_type (op, FIXEDM)) {
		switch (op->f_class) {
		case 'T': case 'B': case 'D': case 'M': case 'S': case 'V':
		    break;
		default:
		    label = "Type";
		    break;
		}
	    }

	    l = sprintf (buf2, "%*s: %.*s", 6, label,
					(int)sizeof(op->f_spect), op->f_spect);
	    if (is_type(op, BINARYSTARM) && op->b_2spect[0])
		sprintf (buf2+l, ", %.*s", (int)sizeof(op->b_2spect),
								op->b_2spect);
	    set_xmstring (pu.spect_w, XmNlabelString, buf2);
	    XtManageChild (pu.spect_w);
	} else
	    XtUnmanageChild (pu.spect_w);

	if (!noobj && ((is_type(op,BINARYSTARM) && op->b_nbp == 0) ||
		((is_type(op,FIXEDM)||is_type(op,PLANETM)) && op->s_size>0))) {
	    const char *szstr= is_type(op,BINARYSTARM) ? "Sep" : "Size";
	    double szv = is_type(op,BINARYSTARM) ? op->b_bo.bo_sep : op->s_size;
	    if (szv < 60)
		(void) sprintf (buf2, "%*s: %.1f\"", 6, szstr, szv);
	    else if (szv < 3600)
		(void) sprintf (buf2, "%*s: %.1f'", 6, szstr, szv/60.0);
	    else
		(void) sprintf (buf2, "%*s: %.2f\260", 6, szstr, szv/3600.0);
	    set_xmstring (pu.size_w, XmNlabelString, buf2);
	    XtManageChild (pu.size_w);
	} else
	    XtUnmanageChild (pu.size_w);

	if (!noobj && is_type(op,EARTHSATM)) {
	    sprintf (buf, "Sunlit: %*s", 6, op->s_eclipsed ? "No" : "Yes");
	    set_xmstring (pu.eclipsed_w, XmNlabelString, buf);
	    XtManageChild (pu.eclipsed_w);
	} else
	    XtUnmanageChild (pu.eclipsed_w);

	if (!noobj && ((is_type(op,BINARYSTARM) && op->b_nbp == 0) ||
				    (is_type(op,FIXEDM) && op->f_pa>0) )) {
	    double pa = is_type(op,BINARYSTARM) ? op->b_bo.bo_pa : get_pa(op);
	    sprintf (buf, "%*s: %.0f\260 EofN", 6, "PA", raddeg(pa));
	    set_xmstring (pu.pa_w, XmNlabelString, buf);
	    XtManageChild (pu.pa_w);
	} else
	    XtUnmanageChild (pu.pa_w);

	if (ol_isUp() && !noobj && !tsp)
	    XtManageChild (pu.obslog_w);
	else
	    XtUnmanageChild (pu.obslog_w);

	if (noobj) {
	    XtUnmanageChild (pu.ud_w);
	    XtUnmanageChild (pu.ut_w);
	} else {
	    /* show in preferred zone to match rise/set */
	    double tzjd = pref_get(PREF_ZONE)==PREF_UTCTZ ? jd : jd-tz/24;

	    fs_date (buf, pref_get(PREF_DATE_FORMAT), mjd_day(tzjd));
	    (void) sprintf (buf2, "%*s:  %s", 5, "Date", buf);
	    set_xmstring (pu.ud_w, XmNlabelString, buf2);
	    XtManageChild (pu.ud_w);

	    fs_time (buf, mjd_hr(tzjd));
	    (void) sprintf (buf2, "%*s:  %s", 5, "Time", buf);
	    set_xmstring (pu.ut_w, XmNlabelString, buf2);
	    XtManageChild (pu.ut_w);
	}

	fs_ra (buf, op->s_ra);
	(void) sprintf (buf2, "%*s:  %s", 5, "RA", buf);
	set_xmstring (pu.ra_w, XmNlabelString, buf2);

	fs_prdec (buf, op->s_dec);
	(void) sprintf (buf2, "%*s: %s", 5, "Dec", buf);
	set_xmstring (pu.dec_w, XmNlabelString, buf2);

	fs_pangle (buf, op->s_alt);
	(void) sprintf (buf2, "%*s: %s", 6, "Alt", buf);
	set_xmstring (pu.alt_w, XmNlabelString, buf2);

	fs_pangle (buf, op->s_az);
	(void) sprintf (buf2, "%*s: %s", 6, "Az", buf);
	set_xmstring (pu.az_w, XmNlabelString, buf2);

	if (noobj) {
	    XtUnmanageChild (pu.mag_w);
	    XtUnmanageChild (pu.refmag_w);
	} else {
	    int l = sprintf (buf2, "%*s: %6.2f", 5, "Mag", get_mag(op));
	    if (is_type(op,BINARYSTARM))
		sprintf (buf2+l, ",%.2f", op->b_2mag/MAGSCALE);
	    set_xmstring (pu.mag_w, XmNlabelString, buf2);
	    XtManageChild (pu.mag_w);
	    if (si_ison() && si_isup() && svtb_gaussIsOn())
		XtManageChild (pu.refmag_w);
	    else
		XtUnmanageChild (pu.refmag_w);
	}

	if (tsp) {
	    Now n = *np;
	    n.n_mjd = jd;
	    sv_riset (&n, op);
	} else {
	    sv_riset (np, op);
	}

	if (telIsOn())
	    XtManageChild (pu.goto_w);
	else
	    XtUnmanageChild (pu.goto_w);

	if (noobj) {
	    XtUnmanageChild (pu.label_w);
	    XtUnmanageChild (pu.fav_w);
	    XtUnmanageChild (pu.track_w);
	    XtUnmanageChild (pu.trail_w);
	    XtUnmanageChild (pu.newtrail_w);
	} else {
	    XtManageChild (pu.label_w);
	    XmToggleButtonSetState (pu.llabel_w, llabel, False);
	    XmToggleButtonSetState (pu.rlabel_w, rlabel, False);
	    if (newfav)
		XtManageChild (pu.fav_w);
	    else
		XtUnmanageChild (pu.fav_w);  /* fs and trails not in real db */
	    XtManageChild (pu.track_w);
	    XmToggleButtonSetState (pu.track_w, track, False);
	    if (hastrail) {
		XtManageChild (pu.trail_w);
		XmToggleButtonSetState (pu.trail_w, trailon, False);
		set_xmstring (pu.newtrail_w, XmNlabelString, "Change Trail...");
	    } else {
		XtUnmanageChild (pu.trail_w);
		set_xmstring (pu.newtrail_w, XmNlabelString, "Create Trail...");
	    }
	    XtManageChild (pu.newtrail_w);
	}

	if ((aa_mode && se_isOneHere (1, op->s_az, op->s_alt))
			|| (!aa_mode && se_isOneHere (0, op->s_ra, op->s_dec)))
	    XtManageChild (pu.deleyep_w);
	else
	    XtUnmanageChild (pu.deleyep_w);

	if (noobj || gal_opfind (op) < 0)
	    XtUnmanageChild (pu.gal_w);
	else
	    XtManageChild (pu.gal_w);
	    
	if (!noobj && is_type (pu.op, BINARYSTARM))
	    XtManageChild (pu.bsmap_w);
	else
	    XtUnmanageChild (pu.bsmap_w);

	if (!noobj && is_planet (pu.op, SUN) && egg_available())
	    XtManageChild (pu.egg_w);
	else
	    XtUnmanageChild (pu.egg_w);

	XmMenuPosition (pu.pu_w, (XButtonPressedEvent *)ev);
	XtManageChild (pu.pu_w);
}

/* if there are no dupnames for op, put it in the pu.name_w label, else
 * put the original name in the pu.altnm_w cascade button and put the rest in a
 * pullright menu.
 */
void
sv_punames (Obj *op)
{
	DupName *dnp;
	int i, nn, ndn = db_dups (&dnp);

	/* count number of names */
	for (i = nn = 0; i < ndn; i++)
	    if (dnp[i].op == op)
		nn++;

	if (nn > 1) {
	    /* put primary in CB, build pullright with alternates */
	    Widget pd;
	    Arg args[20];
	    int n;

	    /* first name in CB itself */
	    set_xmstring (pu.altnm_w, XmNlabelString, op->o_name);
	    XtManageChild (pu.altnm_w);
	    XtUnmanageChild (pu.name_w);

	    /* remaining in new pullright */
	    get_something (pu.altnm_w, XmNsubMenuId, (XtArgVal)&pd);
	    if (pd)
		XtDestroyWidget(pd);
	    n = 0;
	    pd = XmCreatePulldownMenu (pu.pu_w, motif_str("ALTPD"), args, n);
	    set_something (pu.altnm_w, XmNsubMenuId, (XtArgVal)pd);

	    for (i = 0; i < ndn; i++) {
		if (dnp[i].op == op && strcmp (dnp[i].nm, op->o_name)) {
		    Widget lbl = XmCreateLabel (pd, motif_str("AL"), args, 0);
		    set_xmstring (lbl, XmNlabelString, dnp[i].nm);
		    XtManageChild (lbl);
		}
	    }
	} else {
	    /* put only name in label */
	    XtUnmanageChild (pu.altnm_w);
	    set_xmstring (pu.name_w, XmNlabelString, op->o_name);
	    XtManageChild (pu.name_w);
	}
}

/* fill in the pu.rise/trans/set_w widgets from op at np.
 * we are never called for trailed objects so the time is always just Now.
 */
void
sv_riset (Now *np, Obj *op)
{
	char buf1[64], buf2[128];
	RiseSet rs;

	dm_riset (np, op, &rs);

	dm_colFormat (np, op, &rs, RSTIME_ID, buf1);
	(void) snprintf (buf2, std::size(buf2), "%*s:  %s", PUTW, "Rise at", buf1);
	set_xmstring (pu.rise_w, XmNlabelString, buf2);

	dm_colFormat (np, op, &rs, TRTIME_ID, buf1);
	(void) snprintf (buf2, std::size(buf2), "%*s:  %s", PUTW, "Trans at", buf1);
	set_xmstring (pu.trans_w, XmNlabelString, buf2);

	dm_colFormat (np, op, &rs, TRALT_ID, buf1);
	(void) snprintf (buf2, std::size(buf2), "%*s: %s", PUTW, "Trans alt", buf1);
	set_xmstring (pu.transalt_w, XmNlabelString, buf2);

	dm_colFormat (np, op, &rs, TRAZ_ID, buf1);
	(void) snprintf (buf2, std::size(buf2), "%*s: %s", PUTW, "Trans az", buf1);
	set_xmstring (pu.transaz_w, XmNlabelString, buf2);

	dm_colFormat (np, op, &rs, SETTIME_ID, buf1);
	(void) snprintf (buf2, std::size(buf2), "%*s:  %s", PUTW, "Set at", buf1);
	set_xmstring (pu.set_w, XmNlabelString, buf2);
}

/* called when any of the popup's pushbuttons are activated.
 * (the zoom cascade is not done here though).
 * client is a code to indicate which.
 * obtain current state from pu. The current object is at pu.op. If it is on
 *   a trail that specific entry is at pu.tsp->o.
 */
/* ARGSUSED */
void
sv_pu_activate_cb (Widget w, XtPointer client, XtPointer call)
{
	int code = (int)((intptr_t)client);
	Obj *op = pu.tsp ? &pu.tsp->o : pu.op;

	switch (code) {
	case AIM:
	    /* turn off following remote inputs when told explicitly to point */
	    XmToggleButtonSetState (keeptelvis_w, False, 1);
	    (void) sv_mark (op, 1, 1, 0, 1, 0, 0.0);
	    break;

	case SETPHOTOMREF: {
	    double ix, iy;
	    sv_win2im (pu.wx, pu.wy, &ix, &iy);
	    si_setPhotomRef (ix, iy, get_mag(op));
	    }
	    break;

	case PEYEPIECE:
	    if (aa_mode)
		se_add (1, op->s_az, op->s_alt);
	    else
		se_add (0, op->s_ra, op->s_dec);
	    XmToggleButtonSetState (wanteyep_w, True, False);
	    want_eyep = 1;
	    sv_all (mm_get_now());
	    break;

	case DEYEPIECE:
	    if (aa_mode)
		se_del (1, op->s_az, op->s_alt);
	    else
		se_del (0, op->s_ra, op->s_dec);
	    sv_all (mm_get_now());
	    break;

	case TGOTO:
	    /* send the current object to the telecope. */
	    (void) telGoto (op);

	    /* add to Telescope pulldown */
	    sv_addtelpd (op);
	    break;

	case OBSLOG:
	    ol_setObj (op);
	    break;

	case LOADAV:
	    av_load (op);
	    break;

	case ADD2FAV:
	    /* N.B. we assume we won't get here unless op is in real db */
	    fav_add (op);
	    break;

	case GALLERY:
	    gal_opscroll (op);
	    break;

	case PLAYSUN:
	    egg_play ();
	    break;

	case NEWTRAIL: {
	    TrailObj *top;
	    TrState *sp;

	    sp= pu.tsp && (top = tobj_find (&pu.tsp->o)) != 0
							? &top->trs : &trstate;
	    tr_setup ("xephem Sky Trail setup", pu.op->o_name, sp, sv_mktrail,
							    (XtPointer)pu.op);

	    }
	    break;

	default:
	    printf ("sv_pu_activate_db Bug! code=%d\n", code);
	    abort();
	    break;
	}
}

/* called when any of the zoom cascade buttons is activated.
 * client is the zoom-in factor numerator -- the denominator is 10.
 */
/* ARGSUSED */
void
sv_pu_zoom_cb (Widget w, XtPointer client, XtPointer call)
{
	int factor = (int)((intptr_t)client);
	double newfov = sv_vfov*10.0/factor;
	Obj *op = pu.tsp ? &pu.tsp->o : pu.op;

	/* turn off following remote inputs when told explicitly to point */
	XmToggleButtonSetState (keeptelvis_w, False, 1);

	(void) sv_mark (op, 1, 1, 0, 1, 0, newfov);
}

/* called when the Trail popup toggle button changes.
 * when called, pu.op will point to the base object (which is known to have a
 *   trail, but may not be on)
 */
/* ARGSUSED */
void
sv_pu_trail_cb (Widget wid, XtPointer client, XtPointer call)
{
	TrailObj *top = tobj_find (pu.op);

	if (!top) {
	    printf ("sv_pu_trail_cb() Bug! no trail!\n");
	    abort();
	}

	if (XmToggleButtonGetState(wid)) {
	    /* trail is being turned on. just display it */
	    top->on = 1;
	    tobj_display_all();
	    sv_copy_sky();
	} else {
	    /* trailing is being turned off. mark it as being off.
	     * it will get discarded at the next update if it's still off.
	     * redraw sky so it disappears.
	     */
	    top->on = 0;
	    sv_all (mm_get_now());
	}
}

/* called when the Label popup toggle button changes.
 * client is one of OBJF_{L,R}LABEL.
 * we get all other context from the pu structure.
 */
/* ARGSUSED */
void
sv_pu_label_cb (Widget wid, XtPointer client, XtPointer call)
{
	int set = ((XmToggleButtonCallbackStruct *)call)->set;
	int side = (int)((intptr_t)client);
	int oside = (side & OBJF_LLABEL) ? OBJF_RLABEL : OBJF_LLABEL;
	unsigned char *flagsp;

	/* if this is a trailed item then its TSky will be in pu.tsp
	 * otherwise it is a plain db object so use pu.op.
	 */
	flagsp = pu.tsp ? &pu.tsp->flags : &pu.op->o_flags;
	if (set) {
	    *flagsp |= (side|OBJF_PERSLB);
	    *flagsp &= ~oside;
	} else
	    *flagsp &= ~(side|OBJF_PERSLB);

	sv_all (mm_get_now());
}

/* called when the Track popup toggle button changes.
 * we get all context from the pu structure.
 */
/* ARGSUSED */
void
sv_pu_track_cb (Widget w, XtPointer client, XtPointer call)
{
	if (XmToggleButtonGetState (w)) {
	    track_op = pu.op;
	    XtSetSensitive (tracktb_w, True);
	    XmToggleButtonSetState (tracktb_w, True, True);
	    (void) sv_mark (track_op, 0, 0, 1, 1, 0, 0.0);
	} else
	    XmToggleButtonSetState (tracktb_w, False, True);
}

/* action routine to implement some keyboard shortcuts.
 * SVScut(a,x) where a selects what and x is a factor.
 */
void
sv_shortcuts (Widget w, XEvent * e, String * p, Cardinal *n)
{
	int what;
	double factor;
	double lower_alt, upper_alt, fattest_alt;

	if (!(n && *n == 2)) {
	    printf ("Bad sv_shortcuts: %p %d %p\n", n, n?*n:0, p);
	    abort();
	}

	/* disable any image display */
	si_off();

	/* perform the action */
	what = atoi(p[0]);
	factor = atof(p[1]);

	switch (what) {
	case 0:			/* pan horizontal */
	    /* Q: How can we keep panning speed stable, when the lines
	       of azimuth draw so close together at the zenith compared
	       to the horizon, making steps of a given azimuth so much
	       smaller?

	       A: We figure out where on the view the "fattest" azimuth
	       lines are, whether at the top, or the bottom, or in the
	       middle (if the horizon or equator is currently in view).
	       Then, we increase our rotation angle speed to give decent
	       velocity at that "fattest" circle of altitude. */

	    lower_alt = sv_altdec - sv_vfov / 2.0; /* at bottom of view */
	    upper_alt = sv_altdec + sv_vfov / 2.0; /* at top of view */

	    if (upper_alt < 0.0)
		fattest_alt = upper_alt; /* entire view below horizon */
	    else if (lower_alt > 0.0)
		fattest_alt = lower_alt; /* entire view above horizon */
	    else
		fattest_alt = 0.0; /* the view straddles the horizon */

	    factor /= cos(fattest_alt);
	    sv_azra += factor * sv_dfov * ((aa_mode ^ flip_lr) ? 1 : -1);
	    range (&sv_azra, 2*PI);
	    sv_set_scale(AZRA_S, 0);
	    break;
	case 1:			/* pan vertical */
	    /* account for flipping */
	    sv_altdec += factor*sv_vfov*(flip_tb ? -1 : 1);
	    if (sv_altdec < -PI/2) sv_altdec = -PI/2;
	    if (sv_altdec >  PI/2) sv_altdec =  PI/2;
	    sv_set_scale(ALTDEC_S, 0);
	    break;
	case 2:			/* zoom */
	    sv_vfov *= factor;
	    sv_set_fov (sv_vfov);
	    sv_set_scale(FOV_S, 0);
	}

	/* draw then abandon auto repeats */
	sv_all(NULL);
	XmUpdateDisplay (svda_w);
	XSync (XtD, True);
}

/* flip the given region, left/right else top/bottom */
void
zm_flip0 (int lr, ZM_Undo * zp)
{
	if (lr) {
	    zp->x0 = sv_w - zp->x0;
	    zp->x1 = sv_w - zp->x1;
	} else {
	    zp->y0 = sv_h - zp->y0;
	    zp->y1 = sv_h - zp->y1;
	}
}

/* user has flipped image .. update zoom regions to match */
void
zm_flip (int lr)
{
	int i;

	/* flip working zoom and all on stack */
	zm_flip0 (lr, &wzm);
	for (i = 0; i < zm_nundo; i++)
	    zm_flip0 (lr, &zm_undo[i]);

}

/* add the current settings in a new zoom undo entry and install.
 * if successful all deeper entries are discarded.
 * return -1 with no change if zoom box center is not in map, else 0.
 */
int
zm_addundo()
{
	ZM_Undo *zp;
	double ad, ar;
	double dx, dy;
	double ratio;
	double newfov;

	/* assert */
	if (zm_cundo < 0) {
	    printf ("addundo Bug! zm_cundo=%d zm_nundo=%d\n",zm_cundo,zm_nundo);
	    abort();
	}

	/* always add to end of list */
	zm_cutundo();

	/* compute new center.
	 * beware off image
	 * just use x/y if image has no WCS
	 */
	if (!sv_unloc ((wzm.x0+wzm.x1)/2, (wzm.y0+wzm.y1)/2, &ad, &ar)) {
	    if (si_ison()) {
		ad = sv_altdec;
		ar = sv_azra;
	    } else {
		xe_msg (1, "Center of zoom box must be inside window");
		return (-1);
	    }
	}

	/* make room for 1 new undo entry */
	zm_undo = (ZM_Undo *) XtRealloc (static_cast<char *>((void *)zm_undo),
					    (++zm_nundo)*sizeof(ZM_Undo));
	zp = &zm_undo[zm_cundo++];

	/* save current settings in new entry */
	zp->ad = sv_altdec;
	zp->ar = sv_azra;
	zp->fov = sv_vfov;
	zp->x0 = wzm.x0;
	zp->y0 = wzm.y0;
	zp->x1 = wzm.x1;
	zp->y1 = wzm.y1;

	/* compute new fov */
	dx = abs(wzm.x0 - wzm.x1);
	dy = abs(wzm.y0 - wzm.y1);
	ratio = (dx>dy?dx:dy)/sv_h;
	newfov = ratio*sv_vfov;

	/* install */
	sv_altdec = ad;
	sv_set_scale(ALTDEC_S, 0);
	sv_azra = ar;
	sv_set_scale(AZRA_S, 0);
	sv_set_fov (newfov);
	sv_set_scale(FOV_S, 0);

	return (0);
}

/* install the zm_cundo entry of the zoom undo stack */
void
zm_installundo()
{
	ZM_Undo *zp = &zm_undo[zm_cundo];

	/* set new center and fov */
	sv_altdec = zp->ad;
	sv_set_scale(ALTDEC_S, 0);
	sv_azra = zp->ar;
	sv_set_scale(AZRA_S, 0);
	sv_set_fov (zp->fov);
	sv_set_scale(FOV_S, 0);

	/* set to new aoi box */
	wzm.x0 = zp->x0;
	wzm.y0 = zp->y0;
	wzm.x1 = zp->x1;
	wzm.y1 = zp->y1;
}

/* discard zoom undo stack deeper than current setting */
void
zm_cutundo()
{
	zm_nundo = zm_cundo;
}

/* disable and forget all unzooms */
void
zm_noundo()
{
	/* disable for later sv_all's */
	svtb_zoomok(0);

	if (zm_undo) {
	    XtFree (static_cast<char *>((void *)zm_undo));
	    zm_undo = NULL;
	    zm_nundo = zm_cundo = 0;
	    svtb_unzoomok(0);
	}
}

/* draw rectangle defined by zm_[xy][01] using XOR.
 * this is used both to draw and erase.
 */
void
zm_draw()
{
	Display *dsp = XtDisplay(svda_w);
	Window win = XtWindow(svda_w);
	XPoint xp[5];

	/* TODO: leaves bit turd if have 0 thickness */
	xp[0].x = wzm.x0; xp[0].y = wzm.y0;
	xp[1].x = wzm.x1; xp[1].y = wzm.y0;
	xp[2].x = wzm.x1; xp[2].y = wzm.y1;
	xp[3].x = wzm.x0; xp[3].y = wzm.y1;
	xp[4].x = wzm.x0; xp[4].y = wzm.y0;
	XPSDrawLines (dsp, win, zm_xorgc, xp, 5, CoordModeOrigin);
}

/* respond to fov shortcut PB.
 * client is secret code.. see various XtAdds
 */
void
sv_fovsc_cb (Widget w, XtPointer client, XtPointer call)
{
	int code = (int)((intptr_t)client);

	switch (code) {
	case 0:		/* 90:00 FOV */
	    si_off();
	    sv_set_fov (degrad(90));
	    sv_set_scale (FOV_S, 1);
	    sv_all (mm_get_now());
	    break;

	case 1:		/* 1:1 */
	    sv_resize (sv_h, sv_h);
	    break;

	case 2:		/* 2:1 */
	    sv_resize (sv_h & ~1, sv_h/2);	/* insure exact */
	    break;

	case 3:
	    if (si_ison()) {
		FImage *fip = si_getFImage();
		int neww = sv_h * fip->sw / fip->sh;
		int newh = sv_w * fip->sh / fip->sw;
		if (neww > sv_w)
		    sv_resize (neww, sv_h);
		else if (newh > sv_h)
		    sv_resize (sv_w, newh);
	    }
	    break;

	default:
	    printf ("Bug! Bogus fovsc code: %d\n", code);
	    abort();
	}
}

/* respond to an altdec shortcut PB.
 * client is desired position, in degrees.
 */
void
sv_altdecsc_cb (Widget w, XtPointer client, XtPointer call)
{
	si_off();
	sv_altdec = degrad((intptr_t)client);
	sv_set_scale (ALTDEC_S, 1);
	sv_all (mm_get_now());
}

/* bring up telescope configure window */
/* ARGSUSED */
void
sv_tcp_cb (Widget w, XtPointer client, XtPointer call)
{
	sc_manage();
}

/* bring up INDI operations panel window */
/* ARGSUSED */
void
sv_indi_cb (Widget w, XtPointer client, XtPointer call)
{
	indi_manage();
}

/* callback when a Telescope history item is destroyed */
/* ARGSUSED */
void
sv_dtelpd_cb (Widget w, XtPointer client, XtPointer call)
{
	XtPointer ud;

	get_something (w, XmNuserData, (XtArgVal)&ud);
	if (ud)
	    XtFree ((char *)ud);
}

/* callback to erase all telescope history */
/* ARGSUSED */
void
sv_etelpd_cb (Widget w, XtPointer client, XtPointer call)
{
	sv_erasetelpd();
}

/* callback when a Telescope history item is activated.
 * userData is a pointer to a malloced copy of the Obj to which we are to point.
 */
/* ARGSUSED */
void
sv_telpd_cb (Widget w, XtPointer client, XtPointer call)
{
	Obj *op;

	get_something (w, XmNuserData, (XtArgVal)&op);
	telGoto (op);
}

/* add op to the Telescope pulldown as a history entry.
 * we add a new PB and store a copy of op in its userData.
 */
void
sv_addtelpd (Obj * op)
{
	char label[64];
	XtPointer ud;
	Widget w;
	Arg args[20];
	int n;
	WidgetList ch;
	Cardinal nch;
	int i;

	/* create the label for the button */
	if (strcmp (op->o_name, telAnon))
	    strcpy (label, op->o_name);
	else {
	    char rastr[32], decstr[32];
	    fs_ra (rastr, op->f_RA);
	    fs_prdec (decstr, op->f_dec);
	    sprintf (label, "%s %s", rastr, decstr);
	}

	/* check for already in list */
	get_something (telpd_w, XmNchildren, (XtArgVal)&ch);
	get_something (telpd_w, XmNnumChildren, (XtArgVal)&nch);
	for (i = 0; i < (int)nch; i++) {
	    char *chlabel;
	    int found;

	    if (!XmIsPushButton(ch[i]))
		continue;
	    get_xmstring (ch[i], XmNlabelString, &chlabel);
	    found = !strcmp (chlabel, label);
	    XtFree (chlabel);
	    if (found)
		return;
	}

	n = 0;
	XtSetArg (args[n], XmNalignment, XmALIGNMENT_BEGINNING); n++;
	w = XmCreatePushButton (telpd_w, motif_str("TELH"), args, n);
	XtAddCallback (w, XmNactivateCallback, sv_telpd_cb, NULL);
	XtAddCallback (w, XmNdestroyCallback, sv_dtelpd_cb, NULL);
	set_xmstring (w, XmNlabelString, label);
	ud = (XtPointer) XtMalloc (sizeof(Obj));
	memcpy ((void *)ud, (void *)op, sizeof(Obj));
	set_something (w, XmNuserData, (XtArgVal)ud);
	XtManageChild (w);
}

/* erase the entire telescope goto history.
 * N.B. relies on fact they are the only children of telpd_w using userData.
 */
/* ARGSUSED */
void
sv_erasetelpd ()
{
	WidgetList ch;
	Cardinal nch;
	int i;

	get_something (telpd_w, XmNchildren, (XtArgVal)&ch);
	get_something (telpd_w, XmNnumChildren, (XtArgVal)&nch);
	for (i = 0; i < (int)nch; i++) {
	    XtPointer ud;
	    get_something (ch[i], XmNuserData, (XtArgVal)&ud);
	    if (ud)
		XtDestroyWidget (ch[i]);
	}
}

/* called periodically to decide whether to reload field stars.
 */
void
chkFS_to (XtPointer client, XtIntervalId * id)
{
	sv_loadfs(0);
	fs_to = XtAppAddTimeOut (xe_app, FSTO, chkFS_to, 0);
}
