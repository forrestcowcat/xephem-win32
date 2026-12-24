/* earthmenu.cpp, part 1/3 of the original earthmenu.c:
 * shared declarations, public interface, building the UI
 */

#include "earthmenu_p.h"



void
e_manage()
{
	if (!eshell_w) {
	    /* first call: create and init view to main menu's loc.
	     * rely on an expose to do the drawing.
	     */
	    Now *np = mm_get_now();

	    e_create_shell();
	    e_create_ctrl();
	    e_buildfavs();
	    e_setelatlng (lat, lng);
	}

	XtPopup (eshell_w, XtGrabNone);
	set_something (eshell_w, XmNiconic, (XtArgVal)False);

	setXRes (e_viewupres(), "1");
}

/* update the earth details.
 * remove all trail history if any.
 */
void
e_update(Now * np, int force)
{
	EObj *eop;

	/* don't bother if we've never been created */
	if (!eshell_w)
	    return;

	/* put np in trail list as current (first) entry.
	 * discard trail info if not being shown.
	 */
	for (eop = eobjs; eop < &eobjs[nfavs]; eop++)
	    e_resettrail(eop, np, !TBISON(eop->showtr_w));

	/* don't bother with map if we're not up now.
	 * still do stats though if anyone cares about our values.
	 */
	if (!isUp(eshell_w) && !force) {
	    if (any_ison())
		for (eop = eobjs; eop < &eobjs[nfavs]; eop++)
		    e_show_esat_stats (eop);
	    return;
	}

	e_all (1);
}

/* called when basic resources change.
 * rebuild and redraw.
 */
void
e_newres()
{
	if (!eshell_w)
	    return;
	e_init_gcs();
	e_update (mm_get_now(), 1);
}

int
e_ison()
{
	return (isUp(eshell_w));
}

/* called whenever the favorites list changes */
void
e_newfavs()
{
	if (!eshell_w)
	    return;

	/* rebuld rows */
	e_buildfavs();
}

/* called whenever the db beyond the builtin objects has changed.
 * if we've never been up or it was appended we don't have to do anything.
 * if it shrunk, that means some of the fav pointers might be different
 * so we rebuild the favorites list.
 */
void
e_newdb (int appended)
{
	if (!eshell_w)
	    return;

	/* rebuild rows */
	e_buildfavs();
}

/* called by other menus as they want to hear from our buttons or not.
 * the ons and offs stack.
 */
void
e_selection_mode (int whether)
{
	if (whether)
	    e_selecting++;
	else if (e_selecting > 0)
	    --e_selecting;

	if (eshell_w)
	    if ((whether && e_selecting == 1)	  /* first one to want on */
		|| (!whether && e_selecting == 0) /* first one to want off */)
		e_set_buttons (whether);
}

void
e_cursor(Cursor c)
{
	Window win;

	if (eshell_w && (win = XtWindow(eshell_w)) != 0) {
	    Display *dsp = XtDisplay(eshell_w);
	    if (c)
		XDefineCursor(dsp, win, c);
	    else
		XUndefineCursor(dsp, win);
	}

	if (ectrl_w && (win = XtWindow(ectrl_w)) != 0) {
	    Display *dsp = XtDisplay(ectrl_w);
	    if (c)
		XDefineCursor(dsp, win, c);
	    else
		XUndefineCursor(dsp, win);
	}
}

/* return the name of the resource containing whether this view is up */
const char *
e_viewupres()
{
	return ("EarthViewUp");
}

/* create the main form.
 * the earth stats form is created separately.
 */
void
e_create_shell()
{
	typedef struct {
	    const char *label;	/* what goes on the help label */
	    const char *key;		/* string to call hlp_dialog() */
	} HelpOn;
	static HelpOn helpon[] = {
	    {"Intro...",	"Earth"},
	    {"on Mouse...",	"Earth_mouse"},
	    {"on Control...",	"Earth_control"},
	    {"on View...",	"Earth_view"},
	};
	typedef struct {
	    const char *name;
	    const char *label;
	    void (*cb)(Widget w, XtPointer client, XtPointer call);
	    int client;
	    Widget *wp;
	    const char *tip;
	} BtnInfo;
	static BtnInfo ctl[] = {
	    {"EPrint",  "Print...",      e_print_cb,   0, NULL,
		"Print the current Earth map"},
	    {"ECtrl", "Objects...",      e_copen_cb,   0, NULL,
		"Open window to define and overlay target Objects"},
	    {"EAnno", "User annotation...",      ano_cb,   0, NULL,
		"Open window to create and manage your own annotation"},
	    {"EMloop", "Add to movie...", e_mloop_cb,   0, NULL,
		"Add scene to movie loop"},
	    {"Sep0"},
	    {"SetMain", "Set Main",      e_setmain_cb, SET_MAIN, NULL,
		"Set location in Main menu to the current center location"},
	    {"SetFrom", "Set from Main", e_setmain_cb, SET_FROM_MAIN, NULL,
		"Set current center location to that of the Main menu"},
	    {"Animation",   "Animation demo",    e_anim_cb,   0, NULL,
		"Start/Stop a fun time-lapse animation"},
	    {"Sep1"},
	    {"Close",   "Close",         e_close_cb,   0, NULL,
		"Close this and all supporting dialogs"},
	};
	static BtnInfo view[] = {
	    {"grid",     "Grid",        e_tb_cb,  GRID, NULL,
	    	"Overlay map with Lat and Long grid spaced every 15 degrees"},
	    {"sites",    "Sites",       e_tb_cb,  SITES, &sites_w,
	    	"Mark each location in the Sites list on the map"},
	    {"sunlight", "Sunlight",    e_tb_cb,  SUNLIGHT, NULL,
	    	"Draw the area currently in sunlight in a different color"},
	    {"mainmarker", "Main marker",    e_tb_cb,  MAINMARKER, NULL,
	    	"Mark the location currently defined in the Main window"},
	    {"nightlights", "Nightside lights",    e_tb_cb,  NITELITES, NULL,
	    	"Show NASA image of lights at night seen from space"},
	    {"livedrag", "Live dragging",e_tb_cb,  LIVEDRAG, NULL,
		"Update scene while dragging scales, not just when release"},
	    {"inertial", "Inertial frame", e_tb_cb,  INERTIALF, &inertial_w,
		"Maintain current inertial reference frame"},
	};
	Widget pd_w, cas_w, mb_w;
	EventMask mask;
	Widget fr_w, eform_w;
	XmString str;
	Widget w;
	Arg args[20];
	int n;
	int i;

	/* create shell and form */

	n = 0;
	XtSetArg (args[n], XmNallowShellResize, True); n++;
	XtSetArg (args[n], XmNtitle, "xephem Earth view"); n++;
	XtSetArg (args[n], XmNcolormap, xe_cm); n++;
	XtSetArg (args[n], XmNiconName, "Earth"); n++;
	XtSetArg (args[n], XmNdeleteResponse, XmUNMAP); n++;
	eshell_w = XtCreatePopupShell ("Earth", topLevelShellWidgetClass,
							toplevel_w, args, n);

	setup_icon (eshell_w);
	set_something (eshell_w, XmNcolormap, (XtArgVal)xe_cm);
	XtAddCallback (eshell_w, XmNpopdownCallback, e_popdown_cb, 0);
	sr_reg (eshell_w, "XEphem*Earth.width", earthcategory, 0);
	sr_reg (eshell_w, "XEphem*Earth.height", earthcategory, 0);
	sr_reg (eshell_w, "XEphem*Earth.x", earthcategory, 0);
	sr_reg (eshell_w, "XEphem*Earth.y", earthcategory, 0);
	sr_reg (NULL, e_viewupres(), earthcategory, 0);

	n = 0;
	XtSetArg (args[n], XmNverticalSpacing, 2); n++;
	XtSetArg (args[n], XmNhorizontalSpacing, 2); n++;
	eform_w = XmCreateForm (eshell_w, motif_str("EarthForm"), args, n);
	XtAddCallback (eform_w, XmNhelpCallback, e_mhelp_cb, 0);
	XtManageChild (eform_w);

	/* make the menu bar and all its pulldowns */

	n = 0;
	XtSetArg (args[n], XmNtopAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNrightAttachment, XmATTACH_FORM); n++;
	mb_w = XmCreateMenuBar (eform_w, motif_str("MB"), args, n);
	XtManageChild (mb_w);

	/* make the Control pulldown */

	n = 0;
	pd_w = XmCreatePulldownMenu (mb_w, motif_str("ControlPD"), args, n);

	    n = 0;
	    XtSetArg (args[n], XmNsubMenuId, pd_w);  n++;
	    XtSetArg (args[n], XmNmnemonic, 'C'); n++;
	    cas_w = XmCreateCascadeButton (mb_w, motif_str("ControlCB"), args, n);
	    set_xmstring (cas_w, XmNlabelString, "Control");
	    XtManageChild (cas_w);

	    for (i = 0; i < (int)XtNumber(ctl); i++) {
		BtnInfo *bip = &ctl[i];

		n = 0;
		if (!bip->label)
		    w = XmCreateSeparator (pd_w, motif_str(bip->name), args, n);
		else {
		    if (bip->cb == e_mloop_cb)
			n += ml_addacc (args, n);
		    w = XmCreatePushButton (pd_w, motif_str(bip->name), args, n);
		    set_xmstring (w, XmNlabelString, bip->label);
		    XtAddCallback (w, XmNactivateCallback, bip->cb,
						    (XtPointer)(intptr_t)bip->client);
		}
		if (bip->wp)
		    *bip->wp = w;
		if (bip->tip)
		    wtip (w, bip->tip);
		XtManageChild (w);
	    }

	/* make the View pulldown */

	n = 0;
	pd_w = XmCreatePulldownMenu (mb_w, motif_str("ViewPD"), args, n);

	    n = 0;
	    XtSetArg (args[n], XmNsubMenuId, pd_w);  n++;
	    XtSetArg (args[n], XmNmnemonic, 'V'); n++;
	    cas_w = XmCreateCascadeButton (mb_w, motif_str("ViewCB"), args, n);
	    set_xmstring (cas_w, XmNlabelString, "View");
	    XtManageChild (cas_w);

	    /* simulate a radio box for the projection selections */

	    n = 0;
	    XtSetArg (args[n], XmNvisibleWhenOff, True); n++;
	    XtSetArg (args[n], XmNmarginHeight, 0); n++;
	    XtSetArg (args[n], XmNindicatorType, XmONE_OF_MANY); n++;
	    cylg_w = XmCreateToggleButton (pd_w, motif_str("cylGraphic"), args, n);
	    set_xmstring (cylg_w, XmNlabelString, "Cyl graphic");
	    XtAddCallback (cylg_w, XmNvalueChangedCallback, e_proj_cb,
							    (XtPointer)(intptr_t)CYLG);
	    wtip (cylg_w, "Display graphical map with cylindrical projection");
	    XtManageChild (cylg_w);

	    n = 0;
	    XtSetArg (args[n], XmNvisibleWhenOff, True); n++;
	    XtSetArg (args[n], XmNmarginHeight, 0); n++;
	    XtSetArg (args[n], XmNindicatorType, XmONE_OF_MANY); n++;
	    cyli_w = XmCreateToggleButton (pd_w, motif_str("cylImage"), args, n);
	    set_xmstring (cyli_w, XmNlabelString, "Cyl image");
	    XtAddCallback (cyli_w, XmNvalueChangedCallback, e_proj_cb,
							    (XtPointer)(intptr_t)CYLI);
	    wtip (cyli_w, "Display image map with cylindrical projection");
	    XtManageChild (cyli_w);

	    n = 0;
	    XtSetArg (args[n], XmNvisibleWhenOff, True); n++;
	    XtSetArg (args[n], XmNmarginHeight, 0); n++;
	    XtSetArg (args[n], XmNindicatorType, XmONE_OF_MANY); n++;
	    sphg_w = XmCreateToggleButton (pd_w, motif_str("sphGraphic"), args, n);
	    set_xmstring (sphg_w, XmNlabelString, "Sph graphic");
	    XtAddCallback (sphg_w, XmNvalueChangedCallback, e_proj_cb,
							    (XtPointer)(intptr_t)SPHG);
	    wtip (sphg_w, "Display graphical with using spherical projection");
	    XtManageChild (sphg_w);

	    n = 0;
	    XtSetArg (args[n], XmNvisibleWhenOff, True); n++;
	    XtSetArg (args[n], XmNmarginHeight, 0); n++;
	    XtSetArg (args[n], XmNindicatorType, XmONE_OF_MANY); n++;
	    sphi_w = XmCreateToggleButton (pd_w, motif_str("sphImage"), args, n);
	    set_xmstring (sphi_w, XmNlabelString, "Sph image");
	    XtAddCallback (sphi_w, XmNvalueChangedCallback, e_proj_cb,
							    (XtPointer)(intptr_t)SPHI);
	    wtip (sphi_w, "Display image map with spherical projection");
	    XtManageChild (sphi_w);

	    n = 0;
	    XtSetArg (args[n], XmNvisibleWhenOff, True); n++;
	    XtSetArg (args[n], XmNmarginHeight, 0); n++;
	    XtSetArg (args[n], XmNindicatorType, XmONE_OF_MANY); n++;
	    wxm_w = XmCreateToggleButton (pd_w, motif_str("wxmap"), args, n);
	    set_xmstring (wxm_w, XmNlabelString, "Weather map");
	    XtAddCallback (wxm_w, XmNvalueChangedCallback, e_proj_cb,
							    (XtPointer)(intptr_t)WXMAP);
	    wtip (wxm_w, "Display graphics over a live weather map");
	    XtManageChild (wxm_w);

	    n = 0;
	    wxreload_w = XmCreatePushButton (pd_w, motif_str("wxmap"), args, n);
	    set_xmstring (wxreload_w, XmNlabelString, "Reload map");
	    XtAddCallback (wxreload_w, XmNactivateCallback, e_wxreload_cb, 0);
	    wtip (wxreload_w, "Force reloading weather map gif file");
	    /* N.B. defer managing */

	    sr_reg (cyli_w, NULL, earthcategory, 1);
	    sr_reg (cylg_w, NULL, earthcategory, 1);
	    sr_reg (sphi_w, NULL, earthcategory, 1);
	    sr_reg (sphg_w, NULL, earthcategory, 1);
	    sr_reg (wxm_w, NULL, earthcategory, 1);

	    n = 0;
	    w = XmCreateSeparator (pd_w, motif_str("Sep"), args, n);
	    XtManageChild (w);

	    for (i = 0; i < (int)XtNumber(view); i++) {
		BtnInfo *bip = &view[i];

		n = 0;
		if (!bip->label)
		    w = XmCreateSeparator (pd_w, motif_str(bip->name), args, n);
		else {
		    XtSetArg (args[n], XmNvisibleWhenOff, True); n++;
		    XtSetArg (args[n], XmNmarginHeight, 0); n++;
		    w = XmCreateToggleButton (pd_w, motif_str(bip->name), args, n);
		    wants[bip->client] = TBISON(w);
		    set_xmstring (w, XmNlabelString, bip->label);
		    XtAddCallback (w, XmNvalueChangedCallback, bip->cb,
						    (XtPointer)(intptr_t)bip->client);
		    sr_reg (w, NULL, earthcategory, 1);
		}

		if (bip->wp)
		    *bip->wp = w;
		if (bip->tip)
		    wtip (w, bip->tip);

		XtManageChild (w);
	    }

	    /* confirm ok for Sites to be on */
	    if (wants[SITES] && sites_get_list(NULL) < 0) {
		wants[SITES] = 0;
		TBOFF (sites_w);
		xe_msg (0, "No Sites File found.");
	    }

	/* make the help pulldown */

	n = 0;
	pd_w = XmCreatePulldownMenu (mb_w, motif_str("HelpPD"), args, n);

	    n = 0;
	    XtSetArg (args[n], XmNsubMenuId, pd_w);  n++;
	    XtSetArg (args[n], XmNmnemonic, 'H'); n++;
	    cas_w = XmCreateCascadeButton (mb_w, motif_str("HelpCB"), args, n);
	    set_xmstring (cas_w, XmNlabelString, "Help");
	    XtManageChild (cas_w);
	    set_something (mb_w, XmNmenuHelpWidget, (XtArgVal)cas_w);

	    for (i = 0; i < (int)XtNumber(helpon); i++) {
		HelpOn *hp = &helpon[i];

		str = XmStringCreate (motif_str(hp->label), XmSTRING_DEFAULT_CHARSET);
		n = 0;
		XtSetArg (args[n], XmNlabelString, str); n++;
		XtSetArg (args[n], XmNmarginHeight, 0); n++;
		w = XmCreatePushButton (pd_w, motif_str("Help"), args, n);
		XtAddCallback (w, XmNactivateCallback, e_helpon_cb,
							(XtPointer)(hp->key));
		XtManageChild (w);
		XmStringFree(str);
	    }

	/* 0 lat PB */

	n = 0;
	XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNrightAttachment, XmATTACH_FORM); n++;
	lat0_w = XmCreatePushButton (eform_w, motif_str("Lat0"), args, n);
	set_xmstring (lat0_w, XmNlabelString, "0:00");
	XtAddCallback (lat0_w, XmNactivateCallback, e_lat0_cb, NULL);
	wtip (lat0_w,"Set latitude to 0 (only active in Spherical projection)");
	XtManageChild (lat0_w);

	/* make the date/time indicator label */

	n = 0;
	XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNrightAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNrightWidget, lat0_w); n++;
	XtSetArg (args[n], XmNalignment, XmALIGNMENT_CENTER); n++;
	XtSetArg (args[n], XmNrecomputeSize, False); n++;
	e_dt_w = XmCreateLabel (eform_w, motif_str("DTstamp"), args, n);
	wtip (e_dt_w, "Date and Time for which map is computed");
	XtManageChild (e_dt_w);

	/* make the zoom, long and lat scales */

	n = 0;
	XtSetArg (args[n], XmNbottomAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNbottomWidget, lat0_w); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNrightAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNminimum, -180); n++;
	XtSetArg (args[n], XmNmaximum, 179); n++;
	XtSetArg (args[n], XmNprocessingDirection, XmMAX_ON_LEFT); n++;
	XtSetArg (args[n], XmNscaleMultiple, 1); n++;
	XtSetArg (args[n], XmNorientation, XmHORIZONTAL); n++;
	XtSetArg (args[n], XmNshowValue, True); n++;
	long_w = XmCreateScale (eform_w, motif_str("LongScale"), args, n);
	wtip (long_w, "Longitude control");
	XtAddCallback (long_w, XmNvalueChangedCallback, e_latlong_cb, NULL);
	XtAddCallback (long_w, XmNdragCallback, e_latlong_cb, NULL);
	XtManageChild (long_w);

	n = 0;
	XtSetArg (args[n], XmNtopAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNtopWidget, mb_w); n++;
	XtSetArg (args[n], XmNbottomAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNbottomWidget, long_w); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNminimum, 0); n++;
	XtSetArg (args[n], XmNmaximum, ZOOMSCALE); n++;
	XtSetArg (args[n], XmNprocessingDirection, XmMAX_ON_TOP); n++;
	XtSetArg (args[n], XmNscaleMultiple, 1); n++;
	XtSetArg (args[n], XmNorientation, XmVERTICAL); n++;
	XtSetArg (args[n], XmNshowValue, False); n++;
	zoom_w = XmCreateScale (eform_w, motif_str("ZoomScale"), args, n);
	wtip (zoom_w, "Zoom control");
	sr_reg (zoom_w, NULL, earthcategory, 0);
	XtAddCallback (zoom_w, XmNvalueChangedCallback, e_latlong_cb, NULL);
	XtAddCallback (zoom_w, XmNdragCallback, e_latlong_cb, NULL);
	XtManageChild (zoom_w);

	n = 0;
	XtSetArg (args[n], XmNtopAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNtopWidget, mb_w); n++;
	XtSetArg (args[n], XmNbottomAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNbottomWidget, long_w); n++;
	XtSetArg (args[n], XmNrightAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNminimum, -90); n++;
	XtSetArg (args[n], XmNmaximum, 90); n++;
	XtSetArg (args[n], XmNprocessingDirection, XmMAX_ON_TOP); n++;
	XtSetArg (args[n], XmNscaleMultiple, 1); n++;
	XtSetArg (args[n], XmNorientation, XmVERTICAL); n++;
	XtSetArg (args[n], XmNshowValue, True); n++;
	lat_w = XmCreateScale (eform_w, motif_str("LatScale"), args, n);
	wtip (lat_w, "Latitude control (only active in Spherical projection)");
	XtAddCallback (lat_w, XmNvalueChangedCallback, e_latlong_cb, NULL);
	XtAddCallback (lat_w, XmNdragCallback, e_latlong_cb, NULL);
	XtManageChild (lat_w);

	/* make a drawing area on top */

	n = 0;
	XtSetArg (args[n], XmNtopAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNtopWidget, mb_w); n++;
	XtSetArg (args[n], XmNbottomAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNbottomWidget, long_w); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNleftWidget, zoom_w); n++;
	XtSetArg (args[n], XmNrightAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNrightWidget, lat_w); n++;
	fr_w = XmCreateFrame (eform_w, motif_str("MFr"), args, n);
	XtManageChild (fr_w);

	    n = 0;
	    e_da_w = XmCreateDrawingArea (fr_w, "EarthMap", args, n);
	    gfx_view (e_da_w, 0);		/* [patched] 58 */
	    XtAddCallback (e_da_w, XmNexposeCallback, e_exp_cb, NULL);
	    mask = PointerMotionMask | ButtonPressMask | ButtonReleaseMask
				     | EnterWindowMask | LeaveWindowMask;
	    XtAddEventHandler (e_da_w, mask, False, e_motion_eh, 0);
	    XtManageChild (e_da_w);

	/* init da's size */
	(void) e_set_dasize();

	/* register trail resource and init setup */
	sr_reg (NULL, etrres, earthcategory, 0);
	tr_getres (etrres, &defts);

	/* if projection not unique, set default to spherical view */
	i = 0;
	i += TBISON(cylg_w) ? 1 : 0;
	i += TBISON(cyli_w) ? 1 : 0;
	i += TBISON(sphg_w) ? 1 : 0;
	i += TBISON(sphi_w) ? 1 : 0;
	i += TBISON(wxm_w)  ? 1 : 0;
	if (i != 1) {
	    xe_msg (0, "Earth projection conflict -- forcing Sph graphic");
	    TBOFF (cylg_w);
	    TBOFF (cyli_w);
	    TBON (sphg_w);
	    TBOFF (sphi_w);
	    TBOFF (wxm_w);
	}

	/* init projection info */
	if (TBISON(cylg_w)) {
	    projection = CYLG;
	    XtSetSensitive (lat_w, False);
	    XtSetSensitive (lat0_w, False);
	    XtSetSensitive (long_w, True);
	    XtSetSensitive (zoom_w, False);
	    XtUnmanageChild (wxreload_w);
	} else if (TBISON(cyli_w)) {
	    projection = CYLI;
	    XtSetSensitive (lat_w, False);
	    XtSetSensitive (lat0_w, False);
	    XtSetSensitive (long_w, True);
	    XtSetSensitive (zoom_w, False);
	    XtUnmanageChild (wxreload_w);
	} else if (TBISON(sphg_w)) {
	    projection = SPHG;
	    XtSetSensitive (lat_w, True);
	    XtSetSensitive (lat0_w, True);
	    XtSetSensitive (long_w, True);
	    XtSetSensitive (zoom_w, True);
	    XtUnmanageChild (wxreload_w);
	} else if (TBISON(sphi_w)) {
	    projection = SPHI;
	    XtSetSensitive (lat_w, True);
	    XtSetSensitive (lat0_w, True);
	    XtSetSensitive (long_w, True);
	    XtSetSensitive (zoom_w, True);
	    XtUnmanageChild (wxreload_w);
	} else {
	    projection = WXMAP;
	    XtSetSensitive (lat_w, False);
	    XtSetSensitive (lat0_w, False);
	    XtSetSensitive (long_w, False);
	    XtSetSensitive (zoom_w, False);
	    XtManageChild (wxreload_w);
	}

	/* build the popup now: Motif only keeps it up after a quick click if it
	 * knew the menu before the button went down, so a menu built by the first
	 * right-click vanished at once. requested by Forrest Cowcat.
	 */
	if (!pu_info.pu_w)
	    e_create_popup();
}

/* make the object control dialog -- real work is in e_buildfavs() */
void
e_create_ctrl()
{
	Arg args[20];
	Widget sep_w;
	Widget eform_w;
	Widget w;
	int n;
	int i;

	/* create shell and form */

	n = 0;
	XtSetArg (args[n], XmNallowShellResize, True); n++;
	XtSetArg (args[n], XmNcolormap, xe_cm); n++;
	XtSetArg (args[n], XmNtitle, "xephem Earth objects"); n++;
	XtSetArg (args[n], XmNiconName, "EObjs"); n++;
	XtSetArg (args[n], XmNdeleteResponse, XmUNMAP); n++;
	ectrl_w = XtCreatePopupShell ("EarthObjs", topLevelShellWidgetClass,
							toplevel_w, args, n);
	setup_icon (ectrl_w);
	set_something (ectrl_w, XmNcolormap, (XtArgVal)xe_cm);
	sr_reg (ectrl_w, "XEphem*EarthObjs.x", earthcategory, 0);
	sr_reg (ectrl_w, "XEphem*EarthObjs.y", earthcategory, 0);

	n = 0;
	XtSetArg (args[n], XmNmarginHeight, 5); n++;
	XtSetArg (args[n], XmNmarginWidth, 5); n++;
	XtSetArg (args[n], XmNhorizontalSpacing, 5); n++;
	XtSetArg (args[n], XmNverticalSpacing, 5); n++;
	XtSetArg (args[n], XmNautoUnmanage, False); n++;
	eform_w = XmCreateForm (ectrl_w, motif_str("EOForm"), args, n);
	XtAddCallback (eform_w, XmNhelpCallback, e_chelp_cb, 0);
	XtManageChild (eform_w);

	/* make one big hor RC table to hold each column */

	n = 0;
	XtSetArg (args[n], XmNtopAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNrightAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNpacking, XmPACK_TIGHT); n++;
	XtSetArg (args[n], XmNorientation, XmHORIZONTAL); n++;
	XtSetArg (args[n], XmNisAligned, False); n++;
	XtSetArg (args[n], XmNadjustMargin, False); n++;
	objrc_w = XmCreateRowColumn (eform_w, motif_str("EMH"), args, n);
	XtManageChild(objrc_w);

	    /* one RC for each column, first entry is heading label */

	    for (i = 0; i < (int)XtNumber(rhd); i++) {
		n = 0;
		XtSetArg (args[n], XmNpacking, XmPACK_TIGHT); n++;
		XtSetArg (args[n], XmNorientation, XmVERTICAL); n++;
		XtSetArg (args[n], XmNisAligned, False); n++;
		XtSetArg (args[n], XmNadjustMargin, False); n++;
		w = XmCreateRowColumn (objrc_w, motif_str("EVC"), args, n);
		XtManageChild (w);
		rhd[i].col_w = w;

		n = 0;
		XtSetArg (args[n], XmNalignment, XmALIGNMENT_CENTER); n++;
		w = XmCreatePushButton (rhd[i].col_w, motif_str("ECBL"), args, n);
		set_xmstring (w, XmNlabelString, rhd[i].label);
		wtip (w, rhd[i].tip);
		if (rhd[i].cb) {
		    XtAddCallback (w, XmNactivateCallback, rhd[i].cb, NULL);
		    buttonAsButton (w, 1);
		} else
		    buttonAsButton (w, 0);
		XtManageChild (w);

		/* save the labels for the headers that change */
		if (rhd[i].l_wp)
		    *rhd[i].l_wp = w;
	    }

	/* add a separator at bottom */

	n = 0;
	XtSetArg (args[n], XmNtopAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNtopWidget, objrc_w); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNrightAttachment, XmATTACH_FORM); n++;
	sep_w = XmCreateSeparator (eform_w, motif_str("Sep"), args, n);
	XtManageChild (sep_w);

	/* add a label for the current date/time stamp */

	n = 0;
	XtSetArg (args[n], XmNtopAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNtopWidget, sep_w); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNrightAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNalignment, XmALIGNMENT_CENTER); n++;
	XtSetArg (args[n], XmNrecomputeSize, False); n++;
	e_cdt_w = XmCreateLabel (eform_w, motif_str("SDTstamp"), args, n);
	wtip (e_cdt_w, "Date and Time for which data are computed");
	XtManageChild (e_cdt_w);

	/* add a close button */

	n = 0;
	XtSetArg (args[n], XmNtopAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNtopWidget, e_cdt_w); n++;
	XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_POSITION); n++;
	XtSetArg (args[n], XmNleftPosition, 10); n++;
	XtSetArg (args[n], XmNrightAttachment, XmATTACH_POSITION); n++;
	XtSetArg (args[n], XmNrightPosition, 30); n++;
	w = XmCreatePushButton (eform_w, motif_str("Close"), args, n);
	wtip (w, "Close this window");
	XtAddCallback (w, XmNactivateCallback, e_cclose_cb, 0);
	XtManageChild (w);

	/* add web update button */

	n = 0;
	XtSetArg (args[n], XmNtopAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNtopWidget, e_cdt_w); n++;
	XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_POSITION); n++;
	XtSetArg (args[n], XmNleftPosition, 40); n++;
	XtSetArg (args[n], XmNrightAttachment, XmATTACH_POSITION); n++;
	XtSetArg (args[n], XmNrightPosition, 60); n++;
	w = XmCreatePushButton (eform_w, motif_str("Close"), args, n);
	set_xmstring (w, XmNlabelString, "Web update ...");
	wtip (w, "Update Earth satellites from web");
	XtAddCallback (w, XmNactivateCallback, e_webupdate_cb, 0);
	XtManageChild (w);

	/* add a Help button */

	n = 0;
	XtSetArg (args[n], XmNtopAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNtopWidget, e_cdt_w); n++;
	XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_POSITION); n++;
	XtSetArg (args[n], XmNleftPosition, 70); n++;
	XtSetArg (args[n], XmNrightAttachment, XmATTACH_POSITION); n++;
	XtSetArg (args[n], XmNrightPosition, 90); n++;
	w = XmCreatePushButton (eform_w, motif_str("Help"), args, n);
	wtip (w, "Get more info about this window");
	XtAddCallback (w, XmNactivateCallback, e_chelp_cb, 0);
	XtManageChild (w);
}

/* return a unique number between 0 and 1 for every non-neg value of i.
 * arrange for them to move along ever finer binary steps.
 */
double
binsplit (int i)
{
	/* 1-based */
	double oneb = i + 1;

	/* divide into base power of two parts */
	double ndiv = pow (2.0, floor(log(oneb)/log(2.0)));

	/* add remainder, divide last evenly on both ends */
	return ((0.5 + oneb - ndiv)/ndiv);
}

/* set up one "row" in objrc for each favorite..
 * this means one row in each column.
 * remember the first row is just the col headers so leave it alone.
 * preserve existing entries based on same name.
 */
void
e_buildfavs()
{
	Arg args[20];
	Widget w;
	EObj *eop;
	int i, n;
	char *rowname;

	/* get current set of favorites and columns */
	nfavs = fav_get_loaded (&favs);

	/* insure one row for each fav in each col and one EObj to match */
	for (i = 0; i < nfavs; i++) {
	    if (i >= neobjs) {
		/* create another row and its EObj */

		double r, g, b;
		XColor xc;

		eobjs = (EObj*) XtRealloc((char*)eobjs,(neobjs+1)*sizeof(EObj));
		eop = &eobjs[neobjs++];
		memset (eop, 0, sizeof(*eop));

		/* init mem for selecting names */

		eop->slat_pn = XtCalloc (PNL, 1);
		eop->slng_pn = XtCalloc (PNL, 1);
		eop->el_pn = XtCalloc (PNL, 1);
		eop->range_pn = XtCalloc (PNL, 1);
		eop->rrate_pn = XtCalloc (PNL, 1);
		eop->sun_pn = XtCalloc (PNL, 1);
		eop->age_pn = XtCalloc (PNL, 1);

		/* init trail options */

		eop->trstate = defts;

		/* pick a color */

		toRGB (1-binsplit (i), 1.0, 1.0, &r, &g, &b);
		xc.red = (int)(r*65535);
		xc.green = (int)(g*65535);
		xc.blue = (int)(b*65535);
		if (XAllocColor (XtD, xe_cm, &xc))
		    eop->pix = xc.pixel;
		else
		    eop->pix = WhitePixel (XtD, DefaultScreen(XtD));

		/* label for row name (really a PB just to match size) */

		n = 0;
		XtSetArg (args[n], XmNalignment, XmALIGNMENT_BEGINNING); n++;
		eop->name_w = XmCreatePushButton (rhd[0].col_w, motif_str("EN"), args, n);
		buttonAsButton (eop->name_w, 0);
		XtManageChild (eop->name_w);

		/* whether to display object at all */

		n = 0;
		XtSetArg (args[n], XmNshadowThickness, 0); n++;
		XtSetArg (args[n], XmNmarginHeight, 0); n++;
		XtSetArg (args[n], XmNselectColor, (XtArgVal)eop->pix); n++;
		XtSetArg (args[n], XmNfillOnSelect, (XtArgVal)True); n++;
		XtSetArg (args[n], XmNindicatorType, XmN_OF_MANY); n++;
		w = XmCreateToggleButton (rhd[1].col_w, motif_str("OTB"), args, n);
		XtAddCallback (w, XmNvalueChangedCallback, e_show_cb,
								(XtPointer)(intptr_t)i);
		set_xmstring (w, XmNlabelString, " ");
		XtManageChild (w);
		eop->show_w = w;

		/* whether to show Label */

		n = 0;
		XtSetArg (args[n], XmNshadowThickness, 0); n++;
		XtSetArg (args[n], XmNmarginHeight, 0); n++;
		XtSetArg (args[n], XmNindicatorType, XmN_OF_MANY); n++;
		w = XmCreateToggleButton (rhd[2].col_w, motif_str("LblTB"), args, n);
		XtAddCallback (w, XmNvalueChangedCallback, e_wantlbl_cb,
								(XtPointer)(intptr_t)i);
		set_xmstring (w, XmNlabelString, " ");
		XtManageChild (w);
		eop->wantlbl_w = w;

		/* whether to show footprint */

		n = 0;
		XtSetArg (args[n], XmNshadowThickness, 0); n++;
		XtSetArg (args[n], XmNmarginHeight, 0); n++;
		XtSetArg (args[n], XmNindicatorType, XmN_OF_MANY); n++;
		w = XmCreateToggleButton (rhd[3].col_w, motif_str("FootTB"), args, n);
		XtAddCallback (w, XmNvalueChangedCallback, e_wantfoot_cb,
								(XtPointer)(intptr_t)i);
		set_xmstring (w, XmNlabelString, " ");
		XtManageChild (w);
		eop->wantfoot_w = w;

		/* whether to show orbit ... */

		n = 0;
		XtSetArg (args[n], XmNshadowThickness, 0); n++;
		XtSetArg (args[n], XmNmarginHeight, 0); n++;
		XtSetArg (args[n], XmNindicatorType, XmN_OF_MANY); n++;
		w = XmCreateToggleButton (rhd[4].col_w, motif_str("OrbitTB"), args, n);
		XtAddCallback (w, XmNvalueChangedCallback, e_wantorb_cb,
								(XtPointer)(intptr_t)i);
		set_xmstring (w, XmNlabelString, " ");
		eop->wantorb_w = w;

		/* .. or spacer when not appropriate */

		n = 0;
		w = XmCreatePushButton (rhd[4].col_w, motif_str("OrbitLbl"), args, n);
		buttonAsButton (w, 0);
		set_xmstring (w, XmNlabelString, " ");
		eop->wantnoorb_w = w;

		/* whether to show Trail */

		n = 0;
		XtSetArg (args[n], XmNshadowThickness, 0); n++;
		XtSetArg (args[n], XmNmarginHeight, 0); n++;
		XtSetArg (args[n], XmNindicatorType, XmN_OF_MANY); n++;
		w = XmCreateToggleButton (rhd[5].col_w, motif_str("TrailTB"), args, n);
		XtAddCallback (w, XmNvalueChangedCallback, e_trail_cb,
								(XtPointer)(intptr_t)i);
		set_xmstring (w, XmNlabelString, " ");
		XtManageChild (w);
		eop->showtr_w = w;

		/* whether to Track */

		n = 0;
		XtSetArg (args[n], XmNshadowThickness, 0); n++;
		XtSetArg (args[n], XmNmarginHeight, 0); n++;
		XtSetArg (args[n], XmNindicatorType, XmONE_OF_MANY); n++;
		w = XmCreateToggleButton (rhd[6].col_w, motif_str("TrackTB"), args, n);
		XtAddCallback (w, XmNvalueChangedCallback, e_ontrack_cb,
								(XtPointer)(intptr_t)i);
		set_xmstring (w, XmNlabelString, " ");
		XtManageChild (w);
		eop->track_w = w;

		/* whether to use as popup reference */

		n = 0;
		XtSetArg (args[n], XmNshadowThickness, 0); n++;
		XtSetArg (args[n], XmNmarginHeight, 0); n++;
		XtSetArg (args[n], XmNindicatorType, XmONE_OF_MANY); n++;
		w = XmCreateToggleButton (rhd[7].col_w, motif_str("MTB"), args, n);
		XtAddCallback (w, XmNvalueChangedCallback, e_onpick_cb,
								(XtPointer)(intptr_t)i);
		set_xmstring (w, XmNlabelString, " ");
		XtManageChild (w);
		eop->pick_w = w;

		/* label to show SubLat */

		n = 0;
		XtSetArg (args[n], XmNalignment, XmALIGNMENT_END); n++;
		w = XmCreatePushButton (rhd[8].col_w, motif_str("LatTB"), args, n);
		set_something (w, XmNuserData, (XtArgVal)eop->slat_pn);
		XtAddCallback (w, XmNactivateCallback, e_stat_cb, (XtPointer)(intptr_t)i);
		XtManageChild (w);
		eop->slat_w = w;

		/* lable to show SubLong */

		n = 0;
		XtSetArg (args[n], XmNalignment, XmALIGNMENT_END); n++;
		w = XmCreatePushButton (rhd[9].col_w, motif_str("LngTB"), args, n);
		set_something (w, XmNuserData, (XtArgVal)eop->slng_pn);
		XtAddCallback (w, XmNactivateCallback, e_stat_cb, (XtPointer)(intptr_t)i);
		XtManageChild (w);
		eop->slng_w = w;

		/* label to show Alt */

		n = 0;
		XtSetArg (args[n], XmNalignment, XmALIGNMENT_END); n++;
		w = XmCreatePushButton (rhd[10].col_w, motif_str("AltTB"), args, n);
		set_something (w, XmNuserData, (XtArgVal)eop->el_pn);
		XtAddCallback (w, XmNactivateCallback, e_stat_cb, (XtPointer)(intptr_t)i);
		XtManageChild (w);
		eop->el_w = w;

		/* label to show Range */

		n = 0;
		XtSetArg (args[n], XmNalignment, XmALIGNMENT_END); n++;
		w = XmCreatePushButton (rhd[11].col_w, motif_str("RanTB"), args, n);
		XtAddCallback (w, XmNactivateCallback, e_stat_cb, (XtPointer)(intptr_t)i);
		set_something(w, XmNuserData, (XtArgVal)eop->range_pn);
		XtManageChild (w);
		eop->range_w = w;

		/* label to show Range Rate */

		n = 0;
		XtSetArg (args[n], XmNalignment, XmALIGNMENT_END); n++;
		w = XmCreatePushButton (rhd[12].col_w, motif_str("RRTB"), args, n);
		XtAddCallback (w, XmNactivateCallback, e_stat_cb, (XtPointer)(intptr_t)i);
		set_something(w, XmNuserData, (XtArgVal)eop->rrate_pn);
		XtManageChild (w);
		eop->rrate_w = w;

		/* label to show whether in Sun light */

		n = 0;
		XtSetArg (args[n], XmNalignment, XmALIGNMENT_END); n++;
		w = XmCreatePushButton (rhd[13].col_w, motif_str("SunTB"), args, n);
		XtAddCallback (w, XmNactivateCallback, e_stat_cb, (XtPointer)(intptr_t)i);
		set_something (w, XmNuserData, (XtArgVal)eop->sun_pn);
		XtManageChild (w);
		eop->sun_w = w;

		/* label to show elements Age */

		n = 0;
		XtSetArg (args[n], XmNalignment, XmALIGNMENT_END); n++;
		w = XmCreatePushButton (rhd[14].col_w, motif_str("AgeTB"), args, n);
		XtAddCallback (w, XmNactivateCallback, e_stat_cb, (XtPointer)(intptr_t)i);
		set_something (w, XmNuserData, (XtArgVal)eop->age_pn);
		XtManageChild (w);
		eop->age_w = w;

		/* probably not look like buttons yet */

		e_set_buttons(e_selecting);
	    }

	    /* build row, preserve controls if same name */

	    eop = &eobjs[i];
	    eop->op = favs[i];

	    get_xmstring (eop->name_w, XmNlabelString, &rowname);
	    if (strcmp (rowname, favs[i]->o_name)) {
		set_xmstring (eop->name_w, XmNlabelString, favs[i]->o_name);
		TBOFF (eop->show_w);
		TBOFF (eop->wantlbl_w);
		TBOFF (eop->wantfoot_w);
		TBOFF (eop->wantorb_w);
		TBOFF (eop->showtr_w);
		TBOFF (eop->track_w);
		TBOFF (eop->pick_w);
	    }
	    XtFree (rowname);

	    XtManageChild (eop->name_w);

	    XtManageChild (eop->show_w);

	    XtManageChild (eop->wantlbl_w);

	    XtManageChild (eop->wantfoot_w);

	    if (is_type (eop->op, EARTHSATM)) {
		XtManageChild (eop->wantorb_w);
		XtUnmanageChild (eop->wantnoorb_w);
	    } else {
		XtUnmanageChild (eop->wantorb_w);
		XtManageChild (eop->wantnoorb_w);
	    }

	    XtManageChild (eop->showtr_w);

	    XtManageChild (eop->track_w);

	    XtManageChild (eop->pick_w);

	    sprintf (eop->slat_pn, "%s.SatSubLat", favs[i]->o_name);
	    XtManageChild (eop->slat_w);

	    sprintf (eop->slng_pn, "%s.SatSubLong", favs[i]->o_name);
	    XtManageChild (eop->slng_w);

	    sprintf (eop->el_pn, "%s.SatAlt", favs[i]->o_name);
	    XtManageChild (eop->el_w);

	    sprintf (eop->range_pn, "%s.SatRange", favs[i]->o_name);
	    XtManageChild (eop->range_w);

	    sprintf (eop->rrate_pn, "%s.SatRangeR", favs[i]->o_name);
	    XtManageChild (eop->rrate_w);

	    sprintf (eop->sun_pn, "%s.SatSunlit", favs[i]->o_name);
	    XtManageChild (eop->sun_w);

	    sprintf (eop->age_pn, "%s.SatAge", favs[i]->o_name);
	    XtManageChild (eop->age_w);
	}

	/* turn off any remaining rows */
	for ( ; i < neobjs; i++) {
	    eop = &eobjs[i];
	    eop->op = NULL;
	    XtUnmanageChild (eop->name_w);
	    XtUnmanageChild (eop->show_w);
	    XtUnmanageChild (eop->wantlbl_w);
	    XtUnmanageChild (eop->wantfoot_w);
	    XtUnmanageChild (eop->wantorb_w);
	    XtUnmanageChild (eop->wantnoorb_w);
	    XtUnmanageChild (eop->showtr_w);
	    XtUnmanageChild (eop->track_w);
	    XtUnmanageChild (eop->pick_w);
	    XtUnmanageChild (eop->slat_w);
	    XtUnmanageChild (eop->slng_w);
	    XtUnmanageChild (eop->el_w);
	    XtUnmanageChild (eop->range_w);
	    XtUnmanageChild (eop->rrate_w);
	    XtUnmanageChild (eop->sun_w);
	    XtUnmanageChild (eop->age_w);
	}

	/* fill in current values */
	e_update (mm_get_now(), 1);
}

/* create the popup
 * save all its widgets in the pu_info struct.
 */
void
e_create_popup()
{
	Widget w;
	Arg args[20];
	int n;
	int i;

	/* make the popup shell which includes a handy row/column */
	n = 0;
	XtSetArg (args[n], XmNisAligned, True); n++;
	XtSetArg (args[n], XmNentryAlignment, XmALIGNMENT_CENTER); n++;
	pu_info.pu_w = XmCreatePopupMenu (e_da_w, motif_str("EPopup"), args, n);

	/* add the max labels we'll ever need -- all unmanaged for now. */
	for (i = 0; i < MAXPUL; i++) {
	    n = 0;
	    pu_info.pu_labels[i] = XmCreateLabel (pu_info.pu_w, motif_str("EPUL"),args,n);
	}

	/* and add the separator and the "Point" button.
	 * we always wants these so manage them now.
	 */
	w = XmCreateSeparator (pu_info.pu_w, motif_str("PUSep"), args, 0);
	XtManageChild (w);
	w = XmCreatePushButton (pu_info.pu_w, motif_str("Point"), args, 0);
	XtAddCallback (w, XmNactivateCallback, e_point_cb, 0);
	XtManageChild (w);
}
