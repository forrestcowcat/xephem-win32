/* earthmenu2.cpp, part 2/3 of the original earthmenu.c:
 * interaction: callbacks, mouse, popup handling, printing
 */

#include "earthmenu_p.h"
#include "viewgrab.h"
#include "pscap.h"

/* callback when any of the stat buttons are activated. */
/* ARGSUSED */
void
e_stat_cb (Widget w, XtPointer client, XtPointer call)
{
	if (e_selecting) {
	    char *userD;

	    get_something (w, XmNuserData, (XtArgVal)&userD);
	    register_selection (userD);
	}
}

/* callback when the main form in popped down */
/* ARGSUSED */
void
e_popdown_cb (Widget w, XtPointer client, XtPointer call)
{
	XtPopdown(ectrl_w);

	if (e_pm) {
	    XFreePixmap (XtDisplay(w), e_pm);
	    e_pm = (Pixmap) 0;
	}

	/* leave e_wxpm since it can take a while to reload */

	/* stop movie that might be running */
	mm_movie (0.0);

	/* record we are now down */
	setXRes (e_viewupres(), "0");
}

/* callback for when the main Close button is activated */
/* ARGSUSED */
void
e_close_cb (Widget w, XtPointer client, XtPointer call)
{
	/* let popdown to the real work */
	XtPopdown (eshell_w);
}

/* callback for when the control dialog is closed */
/* ARGSUSED */
void
e_cclose_cb (Widget w, XtPointer client, XtPointer call)
{
	XtPopdown (ectrl_w);
}

/* callback to bring up web update window */
/* ARGSUSED */
void
e_webupdate_cb (Widget w, XtPointer client, XtPointer call)
{
	wdb_manage();
}

/* callback when a Track TB is changed.
 * client is index into eobjs[]
 */
/* ARGSUSED */
void
e_ontrack_cb (Widget w, XtPointer client, XtPointer call)
{
	EObj *eop = &eobjs[(intptr_t)client];

	/* do nothing if turning off */
	if (!TBISON(w))
	    return;

	/* insure shown as a friendly gesture */
	TBON(eop->show_w);
	eop->shownbefore = 1;
	    
	/* turn off others to simulate a radio box */
	for (eop = eobjs; eop < &eobjs[nfavs]; eop++)
	    if (w != eop->track_w && TBISON(eop->track_w))
		TBOFF (eop->track_w);

	/* turn off INERTIAL */
	if (wants[INERTIALF]) {
	    TBOFF (inertial_w);
	    wants[INERTIALF] = 0;
	}

	/* redraw to reorient */
	e_all(1);
}

/* callback when a Pick TB is changed.
 * client is index into eobjs[]
 */
/* ARGSUSED */
void
e_onpick_cb (Widget w, XtPointer client, XtPointer call)
{
	EObj *eop;

	/* if turning this one on, turn off others to simulate a radio box */
	if (TBISON(w))
	    for (eop = eobjs; eop < &eobjs[nfavs]; eop++)
		if (w != eop->pick_w)
		    TBOFF (eop->pick_w);
}

/* callback when a Show TB is changed.
 * client is index into eobjs[]
 * N.B. logic is duplicated in e_showtgl_cb
 */
/* ARGSUSED */
void
e_show_cb (Widget w, XtPointer client, XtPointer call)
{
	EObj *eop = &eobjs[(intptr_t)client];

	/* courtesies */
	if (TBISON(w)) {
	    if (!eop->shownbefore) {
		TBON(eop->wantfoot_w);
		TBON(eop->wantlbl_w);
		TBON(eop->wantorb_w);
		eop->shownbefore = 1;
	    }
	} else {
	    TBOFF (eop->track_w);
	    TBOFF (eop->pick_w);
	}

	e_all(0);
}

/* callback when a Label TB is changed.
 * client is index into eobjs[]
 * N.B. logic is duplicated in e_wantlbltgl_cb
 */
/* ARGSUSED */
void
e_wantlbl_cb (Widget w, XtPointer client, XtPointer call)
{
	/* if coming on, show as a courtesy */
	if (TBISON(w)) {
	    TBON (eobjs[(intptr_t)client].show_w);
	    eobjs[(intptr_t)client].shownbefore = 1;
	}

	e_all(0);
}

/* callback when a Footprint TB is changed.
 * client is index into eobjs[]
 * N.B. logic is duplicated in e_wantfoottgl_cb
 */
/* ARGSUSED */
void
e_wantfoot_cb (Widget w, XtPointer client, XtPointer call)
{
	/* if coming on, show as a courtesy */
	if (TBISON(w)) {
	    TBON (eobjs[(intptr_t)client].show_w);
	    eobjs[(intptr_t)client].shownbefore = 1;
	}

	e_all(0);
}

/* callback when an orbit TB is changed.
 * client is index into eobjs[]
 * N.B. logic is duplicated in e_wantorbtgl_cb
 */
/* ARGSUSED */
void
e_wantorb_cb (Widget w, XtPointer client, XtPointer call)
{
	/* if coming on, show as a courtesy */
	if (TBISON(w)) {
	    TBON (eobjs[(intptr_t)client].show_w);
	    eobjs[(intptr_t)client].shownbefore = 1;
	}

	e_all(0);
}

/* callback for when the Movie button is activated. */
/* ARGSUSED */
void
e_anim_cb (Widget w, XtPointer client, XtPointer call)
{
	mm_movie (MOVIE_SS);
}

/* callback to add scene to movie loop */
/* ARGSUSED */
void
e_mloop_cb (Widget w, XtPointer client, XtPointer call)
{
	ml_add (e_pm, e_dt_w);
}

/* go through all the buttons and set whether they
 * should appear to look like buttons or just flat labels.
@param whether;	whether setting up for plotting or for not plotting 
 */
void
e_set_buttons (int whether)
{
	int i;

	for (i = 0; i < neobjs; i++) {
	    EObj *eop = eobjs + i;
	    buttonAsButton (eop->slat_w, whether);
	    buttonAsButton (eop->slng_w, whether);
	    buttonAsButton (eop->el_w, whether);
	    buttonAsButton (eop->range_w, whether);
	    buttonAsButton (eop->rrate_w, whether);
	    buttonAsButton (eop->sun_w, whether);
	    buttonAsButton (eop->age_w, whether);
	}
}

/* callback from the main Help all button
 */
/* ARGSUSED */
void
e_mhelp_cb (Widget w, XtPointer client, XtPointer call)
{
	static const char *msg[] = {
"This is a simple schematic depiction of the Earth surface at the given time.",
"The view shows the sunlit portion and the location of any object.",
};

	hlp_dialog ("Earth", msg, XtNumber(msg));
}

/* callback from the Control Help all button
 */
/* ARGSUSED */
void
e_chelp_cb (Widget w, XtPointer client, XtPointer call)
{
	static const char *msg[] = {
"Controls which objects are displayed and their current stats"
};

	hlp_dialog ("Earth_control_dialog", msg, XtNumber(msg));
}

/* callback from a specific Help button.
 * client is a string to use with hlp_dialog().
 */
/* ARGSUSED */
void
e_helpon_cb (Widget w, XtPointer client, XtPointer call)
{
	hlp_dialog ((char *)client, NULL, 0);
}

/* callback from Print control.
 */
/* ARGSUSED */
void
e_print_cb (Widget w, XtPointer client, XtPointer call)
{
	XPSAsk ("Earth", e_print);
}

/* proceed to generate a postscript file.
 * call XPSClose() when finished.
 */
void
e_print ()
{
	Now *np = mm_get_now();
	int w, h, d, wb, hb;

	if (!e_ison()) {
	    xe_msg (1, "Earth must be open to save a file.");
	    XPSClose();
	    return;
	}

	watch_cursor(1);

	/* get size of the rendering area */
	e_getcircle (&w, &h, &d, &wb, &hb);

	/* draw in an area 6.5w x 6.5h centered 1in down from top */
	if (w >= h)
	    XPSXBegin (e_pm, 0, 0, w, h, 1*72, 10*72, (int)(6.5*72));
	else {
	    int pw = (int)(72*6.5*w/h+.5);	/* width on paper when 6.5 hi */
	    XPSXBegin (e_pm, 0, 0, w, h, (int)((8.5*72-pw)/2), 10*72, pw);
	}

	/* redraw */
	e_map (np);

	/* no more X captures */
	XPSXEnd();

	/* add some extra info */
	e_ps_annotate (np);

	/* finished */
	XPSClose();

	watch_cursor(0);
}

void
e_ps_annotate (Now * np)
{
	PSEarth e;

	e.view = projection == CYLG ? "Cylindrical graphic" : projection == CYLI ? "Cylindrical image" :
	    projection == SPHG ? "Spherical graphic" : projection == SPHI ? "Spherical image" : "Weather Map";
	e.lt = elat;
	e.lg = elng;
	e_subobject (np, db_basic(SUN), &e.sslat, &e.sslong);
	e.marker = wants[MAINMARKER];
	for (EObj *eop = eobjs; eop < &eobjs[nfavs]; eop++)
	    if (TBISON(eop->show_w))
		e.objs.push_back ({&eop->trail[0].t_obj, eop->trail[0].t_sublat, eop->trail[0].t_sublng});
	pscap_earth (XPSOut(), np, mm_getsite(), e);
}


/* called whenever the earth drawing area gets an expose.
 */
/* ARGSUSED */
void
e_exp_cb (Widget w, XtPointer client, XtPointer call)
{
	static unsigned last_wid, last_hei;
	XmDrawingAreaCallbackStruct *c = (XmDrawingAreaCallbackStruct *)call;
	Display *dsp = XtDisplay(w);
	Window win = XtWindow(w);
	Window root;
	int x, y;
	unsigned int bw, d;
	unsigned wid, hei;

	/* filter out a few oddball cases */
	switch (c->reason) {
	case XmCR_EXPOSE: {
	    /* turn off gravity so we get expose events for either shrink or
	     * expand.
	     */
	    static int before;
	    XExposeEvent *e = &c->event->xexpose;

	    if (!before) {
		XSetWindowAttributes swa;
                unsigned long mask = CWBitGravity | CWBackingStore;

		swa.bit_gravity = ForgetGravity;
		swa.backing_store = NotUseful;
		XChangeWindowAttributes (e->display, e->window, mask, &swa);
		before = 1;
	    }

	    /* wait for the last in the series */
	    if (e->count != 0)
		return;
	    break;
	    }
	default:
	    printf ("Unexpected eshell_w event. type=%d\n", c->reason);
	    abort();
	}

	XGetGeometry (dsp, win, &root, &x, &y, &wid, &hei, &bw, &d);


	/* if no pixmap or we're a new size then (re)build everything */
	if (!e_pm || wid != last_wid || hei != last_hei) {
	    if (e_pm)
		XFreePixmap (dsp, e_pm);

	    if (!e_gc)
		e_init_gcs();

	    e_pm = XCreatePixmap (dsp, win, wid, hei, d);
	    XSetForeground (dsp, e_gc, e_bg);
	    XFillRectangle (dsp, e_pm, e_gc, 0, 0, wid, hei);
	    last_wid = wid;
	    last_hei = hei;

	    e_all(1);
	} else {
	    /* nothing new so just copy from the pixmap */
	    e_copy_pm();
	}
}

/* called on receipt of a MotionNotify or ButtonPress or ButtonRelease event.
 * button 1 shows great circle from Main site.
 * button 2 causes rotation, if LIVEDRAG;
 * button 3 causes a popup.
 */
/* ARGSUSED */
void
e_motion_eh (Widget w, XtPointer client, XEvent * ev, Boolean * continue_to_dispatch)
{
	[[maybe_unused]] static int inwin;
	Display *dsp = XtDisplay(w);
	Window win = XtWindow(w);
	int evt = ev->type;
	int mo  = evt == MotionNotify;
	int bp  = evt == ButtonPress;
	int br  = evt == ButtonRelease;
	int en  = evt == EnterNotify;
	int lv  = evt == LeaveNotify;
	int b3p = bp && ev->xbutton.button == Button3;
	int b2p = bp && ev->xbutton.button == Button2;
	int b2r = br && ev->xbutton.button == Button2;
	int b1r = br && ev->xbutton.button == Button1;
	int m2  = mo && ev->xmotion.state   & Button2Mask;
	int m1  = mo && ev->xmotion.state   & Button1Mask;
	int wide, h, d, xb, yb;
	Window root, child;
	double lt, lg;
	int rx, ry, wx, wy;
	int overearth;
	unsigned mask;

	if (en) inwin = 1;
	if (lv) inwin = 0;

	XQueryPointer (dsp, win, &root, &child, &rx, &ry, &wx, &wy, &mask);
	e_getcircle (&wide, &h, &d, &xb, &yb);
	overearth = e_uncoord (projection, d, xb, yb, wx, wy, &lt, &lg);

	/* 59, requested by Forrest Cowcat: button 1 takes hold of the globe; with Shift it is the great circle
	 * from Main, as before */
	static HandDrag hand;
	if (bp && ev->xbutton.button == Button1 && !(ev->xbutton.state & ShiftMask) && projection != WXMAP) {
	    hand.press (wx, wy);
	    hand.held = overearth;
	    hand.la = lt;
	    hand.lo = lg;
	    hand_cursor (w, 1);
	} else if (hand.down && m1) {
	    int dx, dy;
	    if (hand.move (wx, wy, dx, dy)) {
		EVView v = e_view();
		double a = elat, b = elng;
		noTrack();
		vg_turn (hand, dx, dy, 2.0/d, -1, 1, [&] (double la, double lo, double *ap, double *bp) {
		    v.elat = la;
		    v.selat = sin(la);
		    v.celat = cos(la);
		    v.elng = lo;
		    return (ev_uncoord (v, projection, d, xb, yb, wx, wy, ap, bp));
		}, &a, &b);
		e_setelatlng (a, b);
		refsiteok = 0;		/* site code is certainly voided */
		e_all (0);
	    }
	    return;
	} else if (hand.down && b1r) {
	    hand_cursor (w, 0);
	    if (hand.release())
		return;
	}

	if (m1 && overearth)
	    e_plotGreatCircle (d, xb, yb, lt, lg);
	if (b1r)
	    e_map(mm_get_now());

	if (b3p)
	    e_popup (w, ev, d, xb, yb, wx, wy);
	
	if ((b2p || m2) && wants[LIVEDRAG] && projection != WXMAP) {
	    static int lastx, lasty;
	    double lt, lg;

	    /* if first time turn off any tracking and change cursor */
	    if (b2p) {
		noTrack();
		lastx = wx;
		lasty = wy;
		XDefineCursor (dsp, win, XCreateFontCursor (dsp, XC_fleur));
	    }

	    /* update based on motion */
	    lg = elng - PI*(wx - lastx)/d;
	    lt = elat - PI*(lasty - wy)/d;
	    if (lt > PI/2)
		lt = PI/2;
	    else if (lt < -PI/2)
		lt = -PI/2;
	    lastx = wx;
	    lasty = wy;
	    e_setelatlng (lt, lg);

	    /* site code is certainly voided */
	    refsiteok = 0;

	    /* redraw */
	    e_all (0);
	}
	
	if (b2r)
	    XUndefineCursor(dsp, win);

	if (overearth && !m2 && !b1r) 	/* flashes badly while dragging */
	    e_track_latlng (w, d, xb, yb, lt, lg);
	else if (e_pm)	/* under a pulldown we can get called after popdown */
	    e_copy_pm();
}

/* called when any of the option toggle buttons changes state.
 * client is one of the Wants enum.
 */
/* ARGSUSED */
void
e_tb_cb (Widget wid, XtPointer client, XtPointer call)
{
	int state = TBISON (wid);
	int want = (int)((intptr_t) client);
	int w, h, d, wb, hb;

	watch_cursor (1);

	/* set option to new value */
	wants[want] = state;

	/* prepare for graphics */
	e_getcircle (&w, &h, &d, &wb, &hb);

	/* generally we draw just what we need if turning on, everything if off.
	 * this is faster than e_all but can lead to a different overlay order.
	 */
	switch (want) {
	case GRID:
	    if (state) {
		e_drawgrid (d, wb, hb);
		e_copy_pm();
	    } else
		e_all (0);
	    break;

	case SITES:
	    if (state) {
		if (sites_get_list(NULL) < 0) {
		    wants[SITES] = 0;
		    TBOFF (sites_w);
		    xe_msg (1, "No Sites file found.");
		} else {
		    e_drawsites (d, wb, hb);
		    e_copy_pm();
		}
	    } else
		e_all (0);
	    break;

	case SUNLIGHT:
	    if (projection != WXMAP || e_setupwxpm(0, 1) == 0)
		e_all (0);

	case NITELITES:
	    if (projection != WXMAP || e_setupwxpm(0, 1) == 0)
		e_all (0);

	case LIVEDRAG:
	    break;	/* enough to just record it */

	case INERTIALF:
	    if (state) {
		/* capture current ra/dec overhead */
		ll2rd (elat, elng, &ira, &idec);
		/* turn off any tracking */
		noTrack();
	    }
	    break;

	case MAINMARKER:
	    if (state) {
		e_mainmenuloc (mm_get_now(), d, wb, hb);
		e_copy_pm();
	    } else
		e_all (0);
	    break;

	default:
	    printf ("e_tb_cb: bad client: %d\n", want);
	    abort();
	}

	watch_cursor (0);
}

/* called to open the object control window */
/* ARGSUSED */
void
e_copen_cb (Widget w, XtPointer client, XtPointer call)
{
	e_set_buttons(e_selecting);
	XtPopup (ectrl_w, XtGrabNone);
	set_something (ectrl_w, XmNiconic, (XtArgVal)False);

}

/* called when a Trail PB is activated.
 * client is eobjs[] index.
 */
/* ARGSUSED */
void
e_trail_cb (Widget w, XtPointer client, XtPointer call)
{
	EObj *eop = &eobjs[(intptr_t)client];

	if (TBISOFF(w)) {
	    /* erase, if anything to erase */
	    if (eop->ntrail > 1)
		e_all(0);	
	} else {
	    /* turning on trail.. insure shown too as a friendly gesture */
	    if (TBISOFF(eop->show_w)) {
		TBON(eop->show_w);
		eop->shownbefore = 1;
	    }

	    /* allow to define if none */
	    if (eop->ntrail <= 1)
		tr_setup ("xephem Earth Trail setup",
			eop->trail[0].t_obj.o_name, &eop->trstate, e_mktrail,
			(XtPointer)client);

	    /* show */
	    e_all(0);
	}
}

/* called to toggle all buttons in the Show column.
 */
/* ARGSUSED */
void
e_showtgl_cb (Widget w, XtPointer client, XtPointer call)
{
	int i;

	for (i = 0; i < neobjs; i++) {
	    EObj *eop = &eobjs[i];

	    if (TBISON(eop->show_w))
		TBOFF (eop->show_w);
	    else
		TBON (eop->show_w);

	    /* duplicate e_show_cb() but without e_all() */
	    if (TBISON(eop->show_w)) {
		if (!eop->shownbefore) {
		    TBON(eop->wantfoot_w);
		    TBON(eop->wantlbl_w);
		    eop->shownbefore = 1;
		}
	    } else {
		TBOFF (eop->track_w);
		TBOFF (eop->pick_w);
	    }
	}

	e_all(0);
}

/* called to toggle all buttons in the Label column.
 */
/* ARGSUSED */
void
e_wantlbltgl_cb (Widget w, XtPointer client, XtPointer call)
{
	int i;

	for (i = 0; i < neobjs; i++) {
	    EObj *eop = &eobjs[i];

	    if (TBISON(eop->wantlbl_w))
		TBOFF (eop->wantlbl_w);
	    else
		TBON (eop->wantlbl_w);

	    /* duplicate e_wantlbl_cb() but without e_all() */
	    if (TBISON(eop->wantlbl_w)) {
		TBON (eop->show_w);
		eop->shownbefore = 1;
	    }
	}

	e_all(0);
}

/* called to toggle all buttons in the Foot Print column.
 */
/* ARGSUSED */
void
e_wantfoottgl_cb (Widget w, XtPointer client, XtPointer call)
{
	int i;

	for (i = 0; i < neobjs; i++) {
	    EObj *eop = &eobjs[i];

	    if (TBISON(eop->wantfoot_w))
		TBOFF (eop->wantfoot_w);
	    else
		TBON (eop->wantfoot_w);

	    /* duplicate e_wantfoot_cb() but without e_all() */
	    if (TBISON(eop->wantfoot_w)) {
		TBON (eop->show_w);
		eop->shownbefore = 1;
	    }
	}

	e_all(0);
}

/* called to toggle all buttons in the Orbit column.
 */
/* ARGSUSED */
void
e_wantorbtgl_cb (Widget w, XtPointer client, XtPointer call)
{
	int i;

	for (i = 0; i < neobjs; i++) {
	    EObj *eop = &eobjs[i];

	    if (TBISON(eop->wantorb_w))
		TBOFF (eop->wantorb_w);
	    else
		TBON (eop->wantorb_w);

	    /* duplicate e_wantorb_cb() but without e_all() */
	    if (TBISON(eop->wantorb_w)) {
		TBON (eop->show_w);
		eop->shownbefore = 1;
	    }
	}

	e_all(0);
}

/* called when the Reload weather map PB is pressed.
 */
/* ARGSUSED */
void
e_wxreload_cb (Widget w, XtPointer client, XtPointer call)
{
	if (e_setupwxpm(1, 1) == 0)
	    e_all (0);
}

/* called when any projection button changes state.
 * client will be one of Proj.
 */
/* ARGSUSED */
void
e_proj_cb (Widget w, XtPointer client, XtPointer call)
{
	Proj newproj = (Proj)(intptr_t)client;

	switch (newproj) {
	case CYLG:
	    TBON  (cylg_w);
	    TBOFF (cyli_w);
	    TBOFF (sphg_w);
	    TBOFF (sphi_w);
	    TBOFF (wxm_w);
	    XtSetSensitive (lat_w, False);
	    XtSetSensitive (lat0_w, False);
	    XtSetSensitive (long_w, True);
	    XtSetSensitive (zoom_w, False);
	    XtUnmanageChild (wxreload_w);
	    projection = newproj;
	    break;

	case CYLI:
	    TBOFF (cylg_w);
	    TBON  (cyli_w);
	    TBOFF (sphg_w);
	    TBOFF (sphi_w);
	    TBOFF (wxm_w);
	    XtSetSensitive (lat_w, False);
	    XtSetSensitive (lat0_w, False);
	    XtSetSensitive (long_w, True);
	    XtSetSensitive (zoom_w, False);
	    XtUnmanageChild (wxreload_w);
	    projection = newproj;
	    break;

	case SPHG:
	    TBOFF (cylg_w);
	    TBOFF (cyli_w);
	    TBON  (sphg_w);
	    TBOFF (sphi_w);
	    TBOFF (wxm_w);
	    XtSetSensitive (lat_w, True);
	    XtSetSensitive (lat0_w, True);
	    XtSetSensitive (long_w, True);
	    XtSetSensitive (zoom_w, True);
	    XtUnmanageChild (wxreload_w);
	    projection = newproj;
	    break;

	case SPHI:
	    TBOFF (cylg_w);
	    TBOFF (cyli_w);
	    TBOFF (sphg_w);
	    TBON  (sphi_w);
	    TBOFF (wxm_w);
	    XtSetSensitive (lat_w, True);
	    XtSetSensitive (lat0_w, True);
	    XtSetSensitive (long_w, True);
	    XtSetSensitive (zoom_w, True);
	    XtUnmanageChild (wxreload_w);
	    projection = newproj;
	    break;

	case WXMAP:
	    if (e_setupwxpm(0, 0) == 0) {
		TBOFF (cylg_w);
		TBOFF (cyli_w);		/* [patched] 67: these two stayed on too (BUGFIXES 57) */
		TBOFF (sphg_w);
		TBOFF (sphi_w);
		TBON (wxm_w);
		XtSetSensitive (lat_w, False);
		XtSetSensitive (lat0_w, False);
		XtSetSensitive (long_w, False);
		XtSetSensitive (zoom_w, False);
		XtManageChild (wxreload_w);
		projection = newproj;
	    } else
		TBOFF (wxm_w);
	    break;
	}

	/* recompute the new size.
	 * if no change we call e_all() else leave it up to the expose.
	 */
	if (e_set_dasize() == 0)
	    e_all (0);
}

/* adjust the size of e_da_w for the current projection, if necessary.
 * return 1 if the size really does change, else 0.
 */
int
e_set_dasize()
{
	Dimension nwid = 0, nhei = 0;
	Dimension wid, hei;
	int maxw;
	Position x;
	Arg args[10];
	int n;

	/* get max width, beware huge virtual screen size */
	maxw = DisplayWidth(XtD, DefaultScreen(XtD));
	if (maxw > MAXDW)
	    maxw = MAXDW;
	maxw = 9*maxw/10;

	/* get drawing area size now */
	n = 0;
	XtSetArg (args[n], XmNwidth, (XtArgVal)&wid); n++;
	XtSetArg (args[n], XmNheight, (XtArgVal)&hei); n++;
	XtGetValues (e_da_w, args, n);

	/* get shell position */
	n = 0;
	XtSetArg (args[n], XmNx, (XtArgVal)&x); n++;
	XtGetValues (eshell_w, args, n);

	/* change set nwid/hei to achieve desired aspect ratio, but never
	 * wider than screen.
	 */
	switch (projection) {
	case SPHG:	/* FALLTHRU */
	case SPHI:
	    /* 1:1 */
	    nhei = nwid = hei;
	    break;

	case CYLG:	/* FALLTHRU */
	case CYLI:
	    /* CYLASPECT:1 */
	    nhei = hei;
	    nwid = (Dimension)(hei*CYLASPECT + 0.5);
	    if (nwid > maxw) {
		nwid = maxw;
		nhei = (Dimension)(nwid/CYLASPECT + 0.5);
	    }
	    break;

	case WXMAP:
	    /* force size to fit map */
	    nhei = WXM_H;
	    nwid = WXM_W;
	    break;
	}

	/* react if either changed */
	if (nwid != wid || nhei != hei) {
	    /* change both at once to disuade multiple exposures */
	    n = 0;
	    XtSetArg (args[n], XmNwidth, (XtArgVal)nwid); n++;
	    XtSetArg (args[n], XmNheight, (XtArgVal)nhei); n++;
	    XtSetValues (e_da_w, args, n);

	    /* reposition if necessary to fit on screen */
	    if (x + nwid > maxw) {
		x = maxw - nwid + 10;
		n = 0;
		XtSetArg (args[n], XmNx, x); n++;
		XtSetValues (eshell_w, args, n);
	    }

	    return (1);
	}

	return (0);
}

/* called when Set Main or Set from Main is activated.
 * client is set to SET_MAIN or SET_FROM_MAIN.
 */
/* ARGSUSED */
void
e_setmain_cb (Widget w, XtPointer client, XtPointer call)
{
	Now *np = mm_get_now();
	int which = (int)((intptr_t)client);

	switch (which) {
	case SET_MAIN:
	    if (refsiteok)
		mm_setsite (&refsite, 1);
	    else
		mm_setll (elat, elng, 1);
	    break;
	case SET_FROM_MAIN:
	    e_setelatlng (lat, lng);
	    noTrack();
	    e_all (0);
	    break;
	default:
	    printf ("e_setmain_cb: Bad client: %d\n", which);
	    abort();
	}
}

/* called when either the longitude or latitude scale moves.
 * doesn't matter which -- just update pointing direction and redraw.
 * as a convenience, also insure tracking is off now.
 * also forget any remembered refsites name.
 */
/* ARGSUSED */
void
e_latlong_cb (Widget w, XtPointer client, XtPointer call)
{
	XmScaleCallbackStruct *s = (XmScaleCallbackStruct *)call;

	if (wants[LIVEDRAG] || s->reason == XmCR_VALUE_CHANGED) {
	    int lt, lg;

	    XmScaleGetValue (lat_w, &lt);
	    XmScaleGetValue (long_w, &lg);
	    e_setelatlng (degrad(lt), degrad(-lg)); /*want +E but scale is +W */

	    /* manually sliding lat or long certainly voids a valid site code */
	    refsiteok = 0;

	    noTrack();

	    e_all (0);
	}
}

/* called to force latitude = 0.
 */
/* ARGSUSED */
void
e_lat0_cb (Widget w, XtPointer client, XtPointer call)
{
	int lg;

	XmScaleGetValue (long_w, &lg);
	e_setelatlng (0.0, degrad(-lg)); /*want +E but scale is +W */

	refsiteok = 0;

	noTrack();

	e_all (0);
}

/* called when the Point button is selected on the roaming popup.
 * get the details from pu_info.
 * center the point of view to point_lt/point_lg.
 * as a convenience, also turn off tracking.
 * save the site info, if there was one with this pick.
 */
/* ARGSUSED */
void
e_point_cb (Widget w, XtPointer client, XtPointer call)
{
	e_setelatlng (pu_info.pu_lt, pu_info.pu_lg);
	noTrack();
	if ((refsiteok = !!pu_info.pu_sp))		/* might be NULL */
	    refsite = *pu_info.pu_sp;
	e_all (0);
}

/* right button has been hit: find the closest thing to x/y and display what we
 * know about it. if nothing is very close, at least show the lat/long.
 * always give the choice to point to the spot.
 */
/* ARGSUSED */
void
e_popup (Widget wid, XEvent * ev, unsigned d, unsigned xb, unsigned yb, int x, int y)
{
	Now *np = mm_get_now();
	int mind = 10000000;		/* min pick dist so far */
	Site *minsip = NULL;		/* closest site so far */
	Trail *mintp = NULL;		/* closest trail or orbit so far */
	double lmt;			/* local mean time: UT - radhr(lng) */
	double gst, lst;		/* Greenich and local sidereal times */
	double lt, lg;
	Trail *tp;
	EObj *eop;
	char buf[128];
	Widget w;
	int i, nl;

	/* admit we might be busy for a while */
	watch_cursor (1);

	/* make the popup if this is our first time */
	if (!pu_info.pu_w)
	    e_create_popup();

	/* find the closest site in minsip, if sites are enabled */
	if (wants[SITES]) {
	    Site *sipa;
	    int nsa;

	    for (nsa = sites_get_list(&sipa); --nsa >= 0; ) {
		Site *sip = &sipa[nsa];
		short sx, sy;

		if (e_coord (d, xb, yb, sip->si_lat, sip->si_lng, &sx, &sy)) {
		    int md = abs(sx-x) + abs(sy-y);
		    if (md < mind) {
			minsip = sip;
			mind = md;
		    }
		}
	    }
	}

	/* now check object positions, including any trail markers and orbits,
	 *   for anything closer still. if so, put it in mintp.
	 * remember: the object in its current position is also on trail[].
	 */
	for (eop = eobjs; eop < &eobjs[nfavs]; eop++) {
	    if (TBISOFF(eop->show_w))
		continue;
	    for (tp = eop->trail; tp && tp < &eop->trail[eop->ntrail]; tp++) {
		if (tp->lvis) {
		    int md = abs(tp->lx-x) + abs(tp->ly-y);
		    if (md < mind) {
			mintp = tp;
			mind = md;
		    }
		}
	    }
	    if (eop->ovis) {
		int md = abs(eop->ox-x) + abs(eop->oy-y);
		if (md < mind) {
		    mintp = &eop->trail[0];
		    mind = md;
		}
	    }
	}

	/* build the popup */

	/* first unmanage all the labels -- we'll turn on what we want */
	for (i = 0; i < MAXPUL; i++)
	    XtUnmanageChild (pu_info.pu_labels[i]);
	nl = 0;

	/* assume no sites entry for now */
	pu_info.pu_sp = NULL;

	if (mind <= MAXPDIST) {
	    /* found something, question is: a trailed object or a site?
	     * check them in the opposite order than which they were searched.
	     */
	    if (mintp) {
		double tzo = pref_get(PREF_ZONE)==PREF_LOCALTZ ? -tz/24.0 : 0;
		Obj *op = &mintp->t_obj;

		/* a trail item was closest.
		 * put the name, time, lat and lng in the popup.
		 */
		w = pu_info.pu_labels[nl++];
		set_xmstring (w, XmNlabelString, mintp->t_obj.o_name);
		XtManageChild (w);

		w = pu_info.pu_labels[nl++];
		(void) sprintf (buf, "Date: ");
		fs_date (buf+strlen(buf), pref_get(PREF_DATE_FORMAT),
					    mjd_day(mintp->t_now.n_mjd+tzo));
		set_xmstring (w, XmNlabelString, buf);
		XtManageChild (w);

		w = pu_info.pu_labels[nl++];
		(void) sprintf (buf, "Time: ");
		fs_time (buf+strlen(buf), mjd_hr(mintp->t_now.n_mjd+tzo));
		set_xmstring (w, XmNlabelString, buf);
		XtManageChild (w);

		w = pu_info.pu_labels[nl++];
		if (pref_get (PREF_UNITS) == PREF_ENGLISH)
		    sprintf (buf, "Alt: %.0f mi", op->s_elev*FTPM/5280.);
		else
		    sprintf (buf, "Alt: %.0f km", op->s_elev/1000.);
		set_xmstring (w, XmNlabelString, buf);
		XtManageChild (w);

		w = pu_info.pu_labels[nl++];
		if (pref_get (PREF_UNITS) == PREF_ENGLISH)
		    sprintf (buf, "Range: %.0f mi", op->s_range*FTPM/5280.);
		else
		    sprintf (buf, "Range: %.0f km", op->s_range/1000.);
		set_xmstring (w, XmNlabelString, buf);
		XtManageChild (w);

		w = pu_info.pu_labels[nl++];
		(void) sprintf (buf, "Sub Lat: ");
		fs_dms_angle (buf+strlen(buf), mintp->t_sublat);
		set_xmstring (w, XmNlabelString, buf);
		XtManageChild (w);

		w = pu_info.pu_labels[nl++];
		(void) sprintf (buf, "Sub Long: ");
		fs_dms_angle (buf+strlen(buf), -mintp->t_sublng); /* want +W */
		set_xmstring (w, XmNlabelString, buf);
		XtManageChild (w);

		if (is_type(&mintp->t_obj,EARTHSATM)) {
		    w = pu_info.pu_labels[nl++];
		    (void) sprintf (buf, "Sunlit: %s",
					mintp->t_obj.s_eclipsed ? "No" : "Yes");
		    set_xmstring (w, XmNlabelString, buf);
		    XtManageChild (w);
		}

		/* save lat/long for Point and if want to display alt/az */
		pu_info.pu_lt = mintp->t_sublat;
		pu_info.pu_lg = mintp->t_sublng;
	    } else if (minsip) {
		/* a site entry was closest.
		 * put it's name, lat/long and alt/az in the popup.
		 */
		double dist, bear;

		w = pu_info.pu_labels[nl++];
		set_xmstring (w, XmNlabelString, minsip->si_name);
		XtManageChild (w);

		w = pu_info.pu_labels[nl++];
		(void) sprintf (buf, "LMT: ");
		lmt = mjd_hr(mjd) + radhr(minsip->si_lng);
		range (&lmt, 24.0);
		fs_time (buf+strlen(buf), lmt);
		set_xmstring (w, XmNlabelString, buf);
		XtManageChild (w);

		w = pu_info.pu_labels[nl++];
		(void) sprintf (buf, "LST: ");
		utc_gst (mjd_day(mjd), mjd_hr(mjd), &gst);
		lst = gst + radhr(minsip->si_lng);
		range (&lst, 24.0);
		fs_time (buf+strlen(buf), lst);
		set_xmstring (w, XmNlabelString, buf);
		XtManageChild (w);

		w = pu_info.pu_labels[nl++];
		(void) sprintf (buf, "Lat: ");
		fs_dms_angle (buf+strlen(buf), minsip->si_lat);
		set_xmstring (w, XmNlabelString, buf);
		XtManageChild (w);

		w = pu_info.pu_labels[nl++];
		(void) sprintf (buf, "Long: ");
		fs_dms_angle (buf+strlen(buf), -minsip->si_lng); /* want +W */
		set_xmstring (w, XmNlabelString, buf);
		XtManageChild (w);

		e_greatCircle (minsip->si_lat, minsip->si_lng, &dist, &bear);
		w = pu_info.pu_labels[nl++];
		if (pref_get (PREF_UNITS) == PREF_ENGLISH)
		    (void) sprintf (buf, "Dist: %.1f mi", dist*0.62137119e-3);
		else
		    (void) sprintf (buf, "Dist: %.1f km", dist*1e-3);
		set_xmstring (w, XmNlabelString, buf);
		XtManageChild (w);
		w = pu_info.pu_labels[nl++];
		(void) sprintf (buf, "Bearing: ");
		fs_dms_angle (buf+strlen(buf), bear);
		set_xmstring (w, XmNlabelString, buf);
		XtManageChild (w);

		/* save lat/long for Point and if want to display alt/az */
		pu_info.pu_lt = minsip->si_lat;
		pu_info.pu_lg = minsip->si_lng;

		/* now we have site info too */
		pu_info.pu_sp = minsip;
	    } else {
		printf ("e_popup: unknown closest! mind = %d\n", mind);
		abort();
	    }
	} else {
	    /* nothing was close enough.
	     * just put the lat/long and alt/az of the cursor loc in the popup.
	     * if not over the earth, forget it.
	     */
	    double dist, bear;

	    if (!e_uncoord (projection, d, xb, yb, x, y, &lt, &lg)) {
		watch_cursor(0);
		return;
	    }
	    w = pu_info.pu_labels[nl++];
	    (void) sprintf (buf, "LMT: ");
	    lmt = mjd_hr(mjd) + radhr(lg);
	    range (&lmt, 24.0);
	    fs_time (buf+strlen(buf), lmt);
	    set_xmstring (w, XmNlabelString, buf);
	    XtManageChild (w);

	    w = pu_info.pu_labels[nl++];
	    (void) sprintf (buf, "LST: ");
	    utc_gst (mjd_day(mjd), mjd_hr(mjd), &gst);
	    lst = gst + radhr(lg);
	    range (&lst, 24.0);
	    fs_time (buf+strlen(buf), lst);
	    set_xmstring (w, XmNlabelString, buf);
	    XtManageChild (w);

	    w = pu_info.pu_labels[nl++];
	    (void) sprintf (buf, "Lat: ");
	    fs_dms_angle (buf+strlen(buf), lt);
	    set_xmstring (w, XmNlabelString, buf);
	    XtManageChild (w);

	    w = pu_info.pu_labels[nl++];
	    (void) sprintf (buf, "Long: ");
	    fs_dms_angle (buf+strlen(buf), -lg);	/* want +W */
	    set_xmstring (w, XmNlabelString, buf);
	    XtManageChild (w);

	    e_greatCircle (lt, lg, &dist, &bear);
	    w = pu_info.pu_labels[nl++];
	    if (pref_get (PREF_UNITS) == PREF_ENGLISH)
		(void) sprintf (buf, "Dist: %.1f mi", dist*0.62137119e-3);
	    else
		(void) sprintf (buf, "Dist: %.1f km", dist*1e-3);
	    set_xmstring (w, XmNlabelString, buf);
	    XtManageChild (w);
	    w = pu_info.pu_labels[nl++];
	    (void) sprintf (buf, "Bearing: ");
	    fs_dms_angle (buf+strlen(buf), bear);
	    set_xmstring (w, XmNlabelString, buf);
	    XtManageChild (w);

	    /* save lat/long for Point and if want to display alt/az */
	    pu_info.pu_lt = lt;
	    pu_info.pu_lg = lg;

	    /* signal no trail found for pick_w work */
	    mintp = NULL;
	}

	/* unless we found a trail entry, show alt/az of pick_w object (if any)
	 */
	for (eop = eobjs; eop < &eobjs[nfavs]; eop++)
	    if (TBISON(eop->pick_w))
		break;
	if (!mintp && eop < &eobjs[nfavs]) {
	    Now now_here;			/* temp Now */
	    Obj obj_here;			/* temp Obj */

	    (void) memcpy ((void *)&now_here, (void *)&eop->trail[0].t_now,
	    							sizeof (Now));
	    now_here.n_lat = pu_info.pu_lt;
	    now_here.n_lng = pu_info.pu_lg;
	    (void) memcpy ((void *)&obj_here, (void *)&eop->trail[0].t_obj,
	    							sizeof (Obj));
	    (void) obj_cir (&now_here, &obj_here);

	    w = pu_info.pu_labels[nl++];
	    (void) sprintf (buf, "%s Alt: ", obj_here.o_name);
	    fs_pangle (buf+strlen(buf), obj_here.s_alt);
	    set_xmstring (w, XmNlabelString, buf);
	    XtManageChild (w);

	    w = pu_info.pu_labels[nl++];
	    (void) sprintf (buf, "%s Az: ", obj_here.o_name);
	    fs_pangle (buf+strlen(buf), obj_here.s_az);
	    set_xmstring (w, XmNlabelString, buf);
	    XtManageChild (w);
	}

	if (nl > MAXPUL) {
	    printf ("Too many earth popup labels: %d of %d\n", nl, MAXPUL);
	    abort();
	}

	XmMenuPosition (pu_info.pu_w, (XButtonPressedEvent *)ev);
	XtManageChild (pu_info.pu_w);

	watch_cursor(0);
}

/* given diameter and x/y border display info at the given lat/long
 */
void
e_track_latlng (Widget w, int d, int xb, int yb, double lt, double lg)
{
	static int last_lst_w, last_lmt_w, last_ll_w, last_db_w;
	int topy = projection == WXMAP ? WXM_TY : 0;
	int boty = projection == WXMAP ? WXM_BY : d + 2*yb;
	int wide = d + 2*xb;
	Now *np = mm_get_now();
	Window win = XtWindow(w);
	char lst_buf[64], lmt_buf[64], lng_buf[64], lat_buf[64];
	char dist_buf[64], bear_buf[64];
	Pixel fg, bg;
	XCharStruct all;
	double dist, bear;
	double lst, gst, lmt;
	int dir, asc, des;
	int len;

	/* great circle info */
	e_greatCircle (lt, lg, &dist, &bear);

	/* fill in the strings */
	(void) strcpy (bear_buf, "Bearing: ");
	fs_dms_angle (bear_buf+strlen(bear_buf), bear);
	if (pref_get (PREF_UNITS) == PREF_ENGLISH)
	    (void) sprintf (dist_buf, "Distance: %7.1f mi", dist*0.62137119e-3);
	else
	    (void) sprintf (dist_buf, "Distance: %7.1f km", dist*1e-3);
	(void) strcpy (lat_buf, " Lat: ");
	fs_dms_angle (lat_buf+strlen(lat_buf), lt);
	(void) strcpy (lng_buf, "Long: ");
	fs_dms_angle (lng_buf+strlen(lng_buf), -lg);	/* want +W */
	lmt = mjd_hr(mjd) + radhr(lg);
	range (&lmt, 24.0);
	(void) strcpy (lmt_buf, "LMT: ");
	fs_time (lmt_buf+strlen(lmt_buf), lmt);
	utc_gst (mjd_day(mjd), mjd_hr(mjd), &gst);
	lst = gst + radhr(lg);
	range (&lst, 24.0);
	(void) strcpy (lst_buf, "LST: ");
	fs_time (lst_buf+strlen(lst_buf), lst);

	/* set colors */
	fg = ecolors[SUNC].p;
	bg = e_bg;

	/* draw the strings, first erasing the previous */

	/* lat/long in upper left */
	len = (int)strlen (lat_buf);
	XTextExtents (e_f, lat_buf, len, &dir, &asc, &des, &all);
	if (all.width > last_ll_w)
	    last_ll_w = all.width;
	len = (int)strlen (lng_buf);
	XTextExtents (e_f, lng_buf, len, &dir, &asc, &des, &all);
	if (all.width > last_ll_w)
	    last_ll_w = all.width;
	XSetForeground (XtD, e_strgc, bg);
	XFillRectangle (XtD, win, e_strgc, 0, topy, last_ll_w, 2*(asc+des));
	XSetForeground (XtD, e_strgc, fg);
	XDrawString (XtD, win, e_strgc, 0, topy+asc, lat_buf, (int)strlen(lat_buf)); 
	XDrawString (XtD, win, e_strgc, 0, topy+2*asc+des, lng_buf, (int)strlen(lng_buf)); 

	/* dist/bear in upper right */
	len = (int)strlen (dist_buf);
	XTextExtents (e_f, dist_buf, len, &dir, &asc, &des, &all);
	if (all.width > last_db_w)
	    last_db_w = all.width;
	len = (int)strlen (bear_buf);
	XTextExtents (e_f, bear_buf, len, &dir, &asc, &des, &all);
	if (all.width > last_db_w)
	    last_db_w = all.width;
	XSetForeground (XtD, e_strgc, bg);
	XFillRectangle (XtD, win, e_strgc, wide-last_db_w, topy, last_db_w, 2*(asc+des));
	XSetForeground (XtD, e_strgc, fg);
	XDrawString (XtD, win, e_strgc, wide-last_db_w, topy+asc, dist_buf, (int)strlen(dist_buf)); 
	XDrawString (XtD, win, e_strgc, wide-last_db_w, topy+2*asc+des, bear_buf, (int)strlen(bear_buf)); 

	/* lmt in lower left */
	len = (int)strlen (lmt_buf);
	XTextExtents (e_f, lmt_buf, len, &dir, &asc, &des, &all);
	if (all.width > last_lmt_w)
	    last_lmt_w = all.width;
	XSetForeground (XtD, e_strgc, bg);
	XFillRectangle (XtD, win, e_strgc, 0, boty-(asc+des), last_lmt_w,
								asc+des);
	XSetForeground (XtD, e_strgc, fg);
	XDrawString (XtD, win, e_strgc, 0, boty-des, lmt_buf, len);

	/* lst in lower right */
	len = (int)strlen (lst_buf);
	XTextExtents (e_f, lst_buf, len, &dir, &asc, &des, &all);
	if (all.width > last_lst_w)
	    last_lst_w = all.width;
	XSetForeground (XtD, e_strgc, bg);
	XFillRectangle (XtD, win, e_strgc, wide-last_lst_w, boty-(asc+des),
						    last_lst_w, asc+des);
	XSetForeground (XtD, e_strgc, fg);
	XDrawString (XtD, win, e_strgc, wide-last_lst_w, boty-des,
							    lst_buf, len);
}

/* set the elat/selat/celat/elng values, taking care to put them into ranges
 * -PI/2 .. elat .. PI/2 and -PI .. elng .. PI.
 */
void
e_setelatlng (double lt, double lg)
{
	elat = lt;
	selat = sin(elat);
	celat = cos(elat);
	elng = lg;
	range (&elng, 2*PI);
	if (elng > PI)
	    elng -= 2*PI;

	/* capture new inertial frame if on */
	if (wants[INERTIALF])
	    ll2rd (elat, elng, &ira, &idec);
}

/* mark the mainmenu location */
void
e_mainmenuloc (Now * np, unsigned d, unsigned wb, unsigned hb)
{
	DrawList dl;

	/* [patched] 28: data/earthview.cpp */
	ev_mainmenuloc (e_view(), np, dl, d, wb, hb);
	e_render (dl);
}
