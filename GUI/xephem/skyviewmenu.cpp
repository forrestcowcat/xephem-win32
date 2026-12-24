/* skyviewmenu.cpp, part 1/5 of the original skyviewmenu.c:
 * shared declarations, public interface, toolbar callbacks, GC setup
 */

#include "skyviewmenu_p.h"

Widget svshell_w;
char skycategory[] = "Sky View";

/* bring up Sky view shell, creating if first time */
void
sv_manage ()
{
	if (!svshell_w) {
	    sv_create_svshell();
	    indi_createShell();
	}

	sfifo_openin();
        XtPopup (svshell_w, XtGrabNone);
	set_something (svshell_w, XmNiconic, (XtArgVal)False);
	if (fs_to != 0) {
	    XtRemoveTimeOut (fs_to);
	    fs_to = 0;
	}
	fs_to = XtAppAddTimeOut (xe_app, FSTO, chkFS_to, 0);
	/* rely on expose to cause a fresh update */

	setXRes (sv_viewupres(), "1");
}

/* called when basic resources change.
 * rebuild and redraw.
 */
void
sv_newres()
{
	if (!svshell_w)
	    return;
	sv_mk_gcs();
	svtb_newpm(ttbar_w);
	sv_update (mm_get_now(), 1);
}

/* return true if sky view is up now and ok to draw to, else 0 */
int
sv_ison()
{
	return(isUp(svshell_w) && sv_pm);
}

/* called when we are to update our view.
 * don't bother if we are not managed or if fields are off.
 * discard any trails that have been turned off.
 * reaim if we are tracking an object.
 */
/* ARGSUSED */
void
sv_update (Now * np, int how_much)
{
        if (!svshell_w || !sv_pm)
	    return;
	if (!sv_ison() && !how_much)
	    return;

	/* remove trails not on now */
	tobj_rmoff();

	if (track_op) {
	    db_update (track_op);
	    if (sv_mark (track_op, 1, 1, 0, 1, 0, 0.0) < 0)
		sv_all(np);	/* still need it even if mark failed */
	} else 
	    sv_all(np);
}

/* mark a new scope location.
 * if inview, move sky view if necessary to keep it visible.
 */
void
sv_scopeMark (Obj *op)
{
	if (sv_ison())
	    sv_mark (op, 0, XmToggleButtonGetState(keeptelvis_w), 1, 0, 1, 0.0);
}

/* called when the db beyond the builtin objects has changed.
 * if it was appended to we can just redraw else it was reduced and we need to
 * discard any trails we are keeping for objects that no longer exist and
 * make sure no pending trail creations can come in and do something.
 */
void
sv_newdb(int appended)
{
	if (!appended) {
	    tobj_newdb();
	    pu.op = NULL;	/* effectively disables sv_mktrail() */
	}

	sv_update (mm_get_now(), 1);
}

/* display a new FITS image */
void
sv_newFITS ()
{
	double ra, dec;
	FImage *fip;

	watch_cursor(1);

	/* fetch the FITS descriptor */
	fip = si_getFImage();
	if (!fip) {
	    printf ("newfits Bug! FITS file disappeared in newfits()!\n");
	    abort();
	}

	/* set loc and size .. if have WCS fields */
	if (xy2RADec (fip, fip->sw/2.0, fip->sh/2.0, &ra, &dec) == 0) {

	    /* !aa_mode and sph_proj.
	     * N.B. do this before calling sv_set_scale().
	     */
	    if (aa_mode) {
		aa_mode = 0;
		XmToggleButtonSetState (aa_w, aa_mode, False);
		XmToggleButtonSetState (rad_w, !aa_mode, False);
	    }
	    if (cyl_proj) {
		cyl_proj = 0;
		XmToggleButtonSetState (cyl_w, cyl_proj, False);
		XmToggleButtonSetState (sph_w, !cyl_proj, False);
		svtb_updateCyl (cyl_proj);
	    }

	    /* set aim scales */
	    sv_altdec = dec;
	    sv_set_scale(ALTDEC_S, 1);
	    sv_azra = ra;
	    sv_set_scale(AZRA_S, 1);

	    /* FOV */
	    setImFOVScales (fip);
	}

	/* discard zooms */
	zm_noundo();

	/* let's have a look! */
	sv_dspFITS();
	watch_cursor(0);
}

/* called to display a FITS image whose aim and scale have already been set. */
void
sv_dspFITS ()
{
	/* build a pixmap to match our current size and orientation */
	si_newPixmap (sv_w, sv_h, flip_lr, flip_tb, zm_undo, zm_cundo);

	/* display */
	sv_all(NULL);
}

/* called to turn on the horizon. */
void
sv_hznOn()
{
	if (!want_hznmap)
	    XmToggleButtonSetState (hznmap_w, True, True);
}

/* whether to show TB that sets whether to keep telescope marker visible */
void
sv_showkeeptelvis (int on)
{
	if (on)
	    XtManageChild (keeptelvis_w);
	else
	    XtUnmanageChild (keeptelvis_w);
}

/* return the name of the resource containing whether this view is up */
const char *
sv_viewupres()
{
	return ("SkyViewUp");
}

/* set FOV scales to current /image/ display.
 * mimic si_newPixmap's cropping behavior.
 */
void
setImFOVScales (FImage * fip)
{
	double ra1, dec1, ra2, dec2, cvfov, vfov;

	/* use image height -- not critical to be exact */
	if (fip && xy2RADec (fip, fip->sw/2.0, 0.0, &ra1, &dec1) == 0) {
	    (void) xy2RADec (fip, fip->sw/2.0, fip->sh-1, &ra2, &dec2);
	    solve_sphere (ra2-ra1, PI/2-dec1, sin(dec2), cos(dec2), &cvfov, 0);
	    vfov = acos (cvfov);
	    if (sv_h*fip->sw < sv_w*fip->sh)
		vfov *= (double)sv_h/sv_w;
	    sv_set_fov (vfov);
	    sv_set_scale(FOV_S, 1);
	}
}

/* draw a circle of radius rad on screen over image coords ix/iy.
 * color has no meaning, but different values may result in different colors.
 * this is not for heavy use, just a simple means for files that otherwise have
 *   no need for X stuff to draw a little on the sky view window.
 */
void
sv_drawimdot (double ix, double iy, int rad, int color)
{
	static Pixel *colrs[] = {&eq_p, &cnsfig_p, &grid_p};
	Display *dsp = XtDisplay (svda_w);
	Window win = XtWindow (svda_w);
	int wx, wy;

	if (!si_ison() || !win)
	    return;
	si_im2win (ix, iy, sv_w, sv_h, &wx, &wy);
	if (flip_lr)
	    wx = sv_w - 1 - wx;
	if (flip_tb)
	    wy = sv_h - 1 - wy;
	XSetForeground (dsp, sv_gc, *colrs[color%XtNumber(colrs)]);
	if (rad < 1) rad = 1;	/* friendly clamp */
	XDrawArc (dsp, win, sv_gc, wx-rad, wy-rad, 2*rad, 2*rad, 0, 360*64);
	XSync (dsp, False);
}

/* called to reinstate a SvHistory */
void
svh_goto (SvHistory *hp)
{
	/* don't even try to get back a FITS image */
	si_off();

	/* restore aa_mode.
	 * N.B. do this before calling sv_set_scale().
	 */
	if (hp->aa_mode != aa_mode) {
	    aa_mode = hp->aa_mode;
	    XmToggleButtonSetState (aa_w, aa_mode, False);
	    XmToggleButtonSetState (rad_w, !aa_mode, False);
	}

	/* restore aim scales */
	sv_altdec = hp->altdec;
	sv_set_scale (ALTDEC_S, 1);
	sv_azra = hp->azra;
	sv_set_scale (AZRA_S, 1);

	/* restore fov scale */
	sv_set_fov (hp->fov);
	sv_set_scale(FOV_S, 1);

	/* restore flip orientation */
	XmToggleButtonSetState (fliplr_w, flip_lr = hp->flip_lr, False);
	XmToggleButtonSetState (fliptb_w, flip_tb = hp->flip_tb, False);

	/* restore mag limits and filter settings */
	svf_setmaglimits (hp->stmag, hp->ssmag, hp->dsmag, hp->magstp);
	svf_settables (hp->type_table, hp->fclass_table);

	/* restore the grid options */
	XmToggleButtonSetState (grid_w, want_grid = hp->grid, False);
	XmToggleButtonSetState (autogrid_w, want_autogrid = hp->autogrid,False);
	XmToggleButtonSetState (aagrid_w, want_aagrid = hp->aagrid, False);
	XmToggleButtonSetState (naagrid_w, !want_aagrid, False);
	XmToggleButtonSetState (gridlbl_w, want_gridlbl = hp->gridlbl, False);
	XmTextFieldSetString (vgrid_w, hp->vgrid);
	XmTextFieldSetString (hgrid_w, hp->hgrid);
	gridStepLabel();

	/* restore labeling options */
	lbl_lst = hp->lbl_lst;
	XmToggleButtonSetState(lbl_nst_w, !!(lbl_lst & OBJF_NLABEL), False);
	XmToggleButtonSetState(lbl_mst_w, !!(lbl_lst & OBJF_MLABEL), False);
	lbl_lfs = hp->lbl_lfs;
	XmToggleButtonSetState(lbl_nfs_w, !!(lbl_lfs & OBJF_NLABEL), False);
	XmToggleButtonSetState(lbl_mfs_w, !!(lbl_lfs & OBJF_MLABEL), False);
	lbl_lss = hp->lbl_lss;
	XmToggleButtonSetState(lbl_nss_w, !!(lbl_lss & OBJF_NLABEL), False);
	XmToggleButtonSetState(lbl_mss_w, !!(lbl_lss & OBJF_MLABEL), False);
	lbl_lds = hp->lbl_lds;
	XmToggleButtonSetState(lbl_nds_w, !!(lbl_lds & OBJF_NLABEL), False);
	XmToggleButtonSetState(lbl_mds_w, !!(lbl_lds & OBJF_MLABEL), False);
	XmScaleSetValue (lbl_bst_w, hp->lbl_bst);
	XmScaleSetValue (lbl_bfs_w, hp->lbl_bfs);
	XmScaleSetValue (lbl_bss_w, hp->lbl_bss);
	XmScaleSetValue (lbl_bds_w, hp->lbl_bds);

	/* restore other misc options */
	XmToggleButtonSetState (justd_w, justdots = hp->justd, False);
	XmToggleButtonSetState (eclip_w, want_ec = hp->eclip, False);
	XmToggleButtonSetState (eq_w, want_eq = hp->eq, False);
	XmToggleButtonSetState (galac_w, want_ga = hp->galac, False);
	XmToggleButtonSetState (hznmap_w, want_hznmap = hp->hznmap, False);
	XmToggleButtonSetState (conb_w, want_conb = hp->conb, False);
	XmToggleButtonSetState (conf_w, want_conf = hp->conf, False);
	XmToggleButtonSetState (conn_w, want_conn = hp->conn, False);
	XmToggleButtonSetState (cona_w, want_cona = hp->cona, False);
	XmToggleButtonSetState (wanteyep_w, want_eyep = hp->eyep, False);
	XmToggleButtonSetState (wantmag_w, want_magscale = hp->magscale, False);
	XmToggleButtonSetState (wantamag_w, want_automag = hp->automag, False);
	XmToggleButtonSetState (cyl_w, cyl_proj = hp->cyl_proj, False);
	XmToggleButtonSetState (sph_w, !hp->cyl_proj, False);

	/* set to prevent automag from coming on and wiping out restored mags */
	if (!want_automag)
	    user_automagoff = 1;

	/* sync the toolbar to match */
	svtb_sync();

	/* resize will do it all */
	sv_resize (hp->winw, hp->winh);
}

/* called by the history mechanism when it needs to know the current settings.
 */
void
svh_get (SvHistory *hp)
{
	Dimension w, h;
	char *str;
	Arg args[10];
	int n;

	hp->fov = sv_vfov;
	hp->altdec = sv_altdec;
	hp->azra = sv_azra;
	hp->aa_mode = aa_mode;
	hp->flip_lr = flip_lr;
	hp->flip_tb = flip_tb;
	svf_getmaglimits (&hp->stmag, &hp->ssmag, &hp->dsmag, &hp->magstp);
	hp->justd = justdots;
	hp->eclip = want_ec;
	hp->eq = want_eq;
	hp->galac = want_ga;
	hp->hznmap = want_hznmap;
	hp->conb = want_conb;
	hp->conf = want_conf;
	hp->conn = want_conn;
	hp->cona = want_cona;
	hp->eyep = want_eyep;
	hp->magscale = want_magscale;
	hp->automag = want_automag;
	hp->cyl_proj = cyl_proj;

	hp->grid = want_grid;
	hp->autogrid = want_autogrid;
	hp->aagrid = want_aagrid;
	hp->gridlbl = want_gridlbl;
	str = XmTextFieldGetString (vgrid_w);
	(void) strcpy (hp->vgrid, str);
	XtFree (str);
	str = XmTextFieldGetString (hgrid_w);
	(void) strcpy (hp->hgrid, str);
	XtFree (str);

	hp->lbl_lst = lbl_lst;
	hp->lbl_lfs = lbl_lfs;
	hp->lbl_lss = lbl_lss;
	hp->lbl_lds = lbl_lds;
	XmScaleGetValue (lbl_bst_w, &hp->lbl_bst);
	XmScaleGetValue (lbl_bfs_w, &hp->lbl_bfs);
	XmScaleGetValue (lbl_bss_w, &hp->lbl_bss);
	XmScaleGetValue (lbl_bds_w, &hp->lbl_bds);
	svf_gettables (hp->type_table, hp->fclass_table);

	n = 0;
	XtSetArg (args[n], XmNwidth, (XtArgVal)&w); n++;
	XtSetArg (args[n], XmNheight, (XtArgVal)&h); n++;
	XtGetValues (svda_w, args, n);
	hp->winw = w;
	hp->winh = h;
}

/* turn off auto mag for an internal logic reason.
 * N.B. do not use this to implement user turning off manually, that would
 *   interfere with user_automagoff.
 */
void
sv_amagoff ()
{
	want_automag = 0;
	XmToggleButtonSetState (wantamag_w, False, False);
	svtb_updateAutoMag (0);
}

/* called when the toolbar "brighter" PB is hit */
void
svtb_brighter_cb (Widget w, XtPointer client, XtPointer call)
{
	int stmag, ssmag, dsmag, magstp;

	svf_getmaglimits (&stmag, &ssmag, &dsmag, &magstp);
	stmag += 1;
	ssmag += 1;
	dsmag += 1;
	sv_amagoff ();
	svf_setmaglimits (stmag, ssmag, dsmag, magstp);
	sv_all(mm_get_now());
}

/* called when either toolbar "flip" PB is hit.
 * client is 0 for l/r, else 1 for t/b
 */
void
svtb_flip_cb (Widget w, XtPointer client, XtPointer call)
{
	int tb = (int)((intptr_t)client);

	if (tb)
	    XmToggleButtonSetState (fliptb_w, flip_tb ^= 1, True);
	else
	    XmToggleButtonSetState (fliplr_w, flip_lr ^= 1, True);
}

/* called when the toolbar "constel" TB changes */
void
svtb_constel_cb (Widget w, XtPointer client, XtPointer call)
{
	static int want_conb_atoff = -1;	/* flag as uninitialized */
	static int want_conf_atoff;
	static int want_conn_atoff;
	static int want_cona_atoff;

	int set = XmToggleButtonGetState(w);

	if (set) {
	    if (want_conb_atoff < 0) {
		want_conb_atoff = want_conb;
		want_conf_atoff = want_conf;
		want_conn_atoff = want_conn;
		want_cona_atoff = want_cona;
	    }

	    if (!want_conb_atoff && !want_conf_atoff && !want_conn_atoff
							&& !want_cona_atoff)
		want_conf_atoff = 1;

	    /* restore settings when last turned off */
	    XmToggleButtonSetState (conf_w, want_conf=want_conf_atoff, False);
	    XmToggleButtonSetState (cona_w, want_cona=want_cona_atoff, False);
	    XmToggleButtonSetState (conn_w, want_conn=want_conn_atoff, False);
	    XmToggleButtonSetState (conb_w, want_conb=want_conb_atoff, False);
	} else {
	    /* save current settings then turn all off */
	    want_conb_atoff = want_conb;
	    want_conf_atoff = want_conf;
	    want_conn_atoff = want_conn;
	    want_cona_atoff = want_cona;
	    XmToggleButtonSetState (conf_w, want_conf=False, False);
	    XmToggleButtonSetState (cona_w, want_cona=False, False);
	    XmToggleButtonSetState (conn_w, want_conn=False, False);
	    XmToggleButtonSetState (conb_w, want_conb=False, False);
	}

	sv_all(mm_get_now());
}

/* called when the toolbar "dimmer" PB is hit */
void
svtb_dimmer_cb (Widget w, XtPointer client, XtPointer call)
{
	int stmag, ssmag, dsmag, magstp;

	svf_getmaglimits (&stmag, &ssmag, &dsmag, &magstp);
	stmag -= 1;
	ssmag -= 1;
	dsmag -= 1;
	sv_amagoff ();
	svf_setmaglimits (stmag, ssmag, dsmag, magstp);
	sv_all(mm_get_now());
}

/* called when the toolbar "grid" TB changes */
void
svtb_grid_cb (Widget w, XtPointer client, XtPointer call)
{
	int onnow = XmToggleButtonGetState(grid_w);

	/* rely on redraw in callback */
	if (onnow) {
	    XmToggleButtonSetState (grid_w, False, True);
	} else {
	    /* match grid coord to display mode */
	    want_aagrid = aa_mode;
	    XmToggleButtonSetState (aagrid_w, want_aagrid, False);
	    XmToggleButtonSetState (naagrid_w, !want_aagrid, False);
	    XmToggleButtonSetState (grid_w, True, True);
	}
}

/* called when the toolbar "automag" TB changes */
void
svtb_automag_cb (Widget w, XtPointer client, XtPointer call)
{
	XmToggleButtonSetState (wantamag_w,
				    !XmToggleButtonGetState(wantamag_w), True);
}

/* called when the toolbar "horizon" TB changes */
void
svtb_hzn_cb (Widget w, XtPointer client, XtPointer call)
{
	XmToggleButtonSetState (hznmap_w, !XmToggleButtonGetState(hznmap_w), 1);
}

/* called when the toolbar "live report" TB changes */
void
svtb_report_cb(Widget w, XtPointer client, XtPointer call)
{
	want_report = XmToggleButtonGetState(w);
	XmToggleButtonSetState (wantreport_w, want_report, 1);
}


/* called when the toolbar "field stars" TB is hit */
void
svtb_fstars_cb (Widget w, XtPointer client, XtPointer call)
{
	XmToggleButtonSetState (wantfs_w, !XmToggleButtonGetState(wantfs_w), 1);
}

/* called when the toolbar "names" TB changes */
void
svtb_names_cb (Widget w, XtPointer client, XtPointer call)
{
	static int lbl_lst_atoff = -1;		/* flag as uninitialized */
	static int lbl_lfs_atoff;
	static int lbl_lss_atoff;
	static int lbl_lds_atoff;

	int set = XmToggleButtonGetState (w);

	if (set) {
	    if (lbl_lst_atoff < 0) {
		lbl_lst_atoff = lbl_lst;
		lbl_lfs_atoff = lbl_lfs;
		lbl_lss_atoff = lbl_lss;
		lbl_lds_atoff = lbl_lds;
	    }

	    if (!lbl_lst_atoff && !lbl_lss_atoff & !lbl_lds_atoff)
		lbl_lst_atoff = lbl_lss_atoff = lbl_lds_atoff = OBJF_NLABEL;

	    lbl_lst = lbl_lst_atoff;
	    XmToggleButtonSetState(lbl_nst_w, !!(lbl_lst & OBJF_NLABEL), False);
	    XmToggleButtonSetState(lbl_mst_w, !!(lbl_lst & OBJF_MLABEL), False);
	    lbl_lfs = lbl_lfs_atoff;
	    XmToggleButtonSetState(lbl_nfs_w, !!(lbl_lfs & OBJF_NLABEL), False);
	    XmToggleButtonSetState(lbl_mfs_w, !!(lbl_lfs & OBJF_MLABEL), False);
	    lbl_lss = lbl_lss_atoff;
	    XmToggleButtonSetState(lbl_nss_w, !!(lbl_lss & OBJF_NLABEL), False);
	    XmToggleButtonSetState(lbl_mss_w, !!(lbl_lss & OBJF_MLABEL), False);
	    lbl_lds = lbl_lds_atoff;
	    XmToggleButtonSetState(lbl_nds_w, !!(lbl_lds & OBJF_NLABEL), False);
	    XmToggleButtonSetState(lbl_mds_w, !!(lbl_lds & OBJF_MLABEL), False);
	} else {
	    XmToggleButtonSetState (lbl_nst_w, False, False);
	    XmToggleButtonSetState (lbl_mst_w, False, False);
	    lbl_lst_atoff = lbl_lst;
	    lbl_lst = 0;
	    XmToggleButtonSetState (lbl_nfs_w, False, False);
	    XmToggleButtonSetState (lbl_mfs_w, False, False);
	    lbl_lfs_atoff = lbl_lfs;
	    lbl_lfs = 0;
	    XmToggleButtonSetState (lbl_nss_w, False, False);
	    XmToggleButtonSetState (lbl_mss_w, False, False);
	    lbl_lss_atoff = lbl_lss;
	    lbl_lss = 0;
	    XmToggleButtonSetState (lbl_nds_w, False, False);
	    XmToggleButtonSetState (lbl_mds_w, False, False);
	    lbl_lds_atoff = lbl_lds;
	    lbl_lds = 0;
	}

	sv_all(mm_get_now());
}

/* whether roaming report */
int
svtb_reportIsOn()
{
	return (want_report);
}


/* called when the toolbar "planes" TB changes */
void
svtb_planes_cb (Widget w, XtPointer client, XtPointer call)
{
	static int want_eq_atoff = -1;		/* flag as uninitialized */
	static int want_ga_atoff;
	static int want_ec_atoff;

	int set = XmToggleButtonGetState (w);

	if (set) {
	    if (want_eq_atoff < 0) {
		want_eq_atoff = want_eq;
		want_ga_atoff = want_ga;
		want_ec_atoff = want_ec;
	    }

	    if (!want_eq_atoff && !want_ga_atoff && !want_ec_atoff)
		want_eq_atoff = want_ga_atoff = want_ec_atoff = 1;

	    XmToggleButtonSetState (eclip_w, want_ec = want_ec_atoff, False);
	    XmToggleButtonSetState (galac_w, want_ga = want_ga_atoff, False);
	    XmToggleButtonSetState (eq_w,    want_eq = want_eq_atoff, False);
	} else {
	    XmToggleButtonSetState (eclip_w, False, False);
	    want_ec_atoff = want_ec;
	    want_ec = 0;
	    XmToggleButtonSetState (galac_w, False, False);
	    want_ga_atoff = want_ga;
	    want_ga = 0;
	    XmToggleButtonSetState (eq_w, False, False);
	    want_eq_atoff = want_eq;
	    want_eq = 0;
	}

	sv_all(mm_get_now());
}

/* called when the toolbar "magscale" TB changes */
void
svtb_magscale_cb (Widget w, XtPointer client, XtPointer call)
{
	XmToggleButtonSetState (wantmag_w, XmToggleButtonGetState(w), True);
}

/* called when the toolbar "orient" TB changes */
void
svtb_orient_cb (Widget w, XtPointer client, XtPointer call)
{
	if (aa_mode)
	    XmToggleButtonSetState (rad_w, True, True);
	else
	    XmToggleButtonSetState (aa_w, True, True);
}

/* called when the toolbar "cylindrical projection" TB is hit */
void
svtb_proj_cb (Widget w, XtPointer client, XtPointer call)
{
	XmToggleButtonSetState (sph_w, !XmToggleButtonGetState(w), True);
}

/* called when the toolbar "print" PB is hit */
void
svtb_print_cb (Widget w, XtPointer client, XtPointer call)
{
	XPSAsk ("Sky View", sv_print);
}

/* called when the toolbar "zoom in" PB is hit */
void
svtb_zoomin_cb (Widget w, XtPointer client, XtPointer call)
{
	/* asserts */
	if (zm_cundo < 0) {
	    printf ("zoom Bug! zm_cundo=%d\n", zm_cundo);
	    abort();
	}

	/* use undo list if in the middle somewhere else create new */
	if (zm_nundo - zm_cundo >= 2) {
	    /* install next from undo stack */
	    zm_cundo++;
	    zm_installundo ();
	    svtb_zoomok(1);
	    svtb_unzoomok(1);
	    if (si_ison())
		sv_dspFITS();
	    else
		sv_all(NULL);
	} else {
	    /* save new */
	    if (zm_addundo() == 0) {
		svtb_zoomok(0);
		if (si_ison())
		    sv_dspFITS();
		else
		    sv_all(NULL);
		svtb_unzoomok(1);
	    }
	    /* else error already reported */
	}
}

/* called when the toolbar "unzoom" PB is hit */
void
svtb_unzoom_cb (Widget w, XtPointer client, XtPointer call)
{
	/* asserts */
	if (!zm_undo || zm_cundo <= 0) {
	    printf ("unzoom Bug! zm_undo=%d zm_cundo=%d\n", !!zm_undo,zm_cundo);
	    abort();
	}

	/* show previous undo; disable PB if hit the top */
	--zm_cundo;
	zm_installundo();
	svtb_zoomok(1);
	if (si_ison())
	    sv_dspFITS();
	else
	    sv_all(NULL);
	svtb_unzoomok (zm_cundo != 0);	/* no more unzooms? */
}

/* sync the toolbar to match the options */
void
svtb_sync()
{
	char tt[NOBJTYPES];
	char ct[NCLASSES];

	svtb_updateCyl (cyl_proj);
	svtb_updateGrid (want_grid);
	svtb_updateLRFlip (flip_lr);
	svtb_updateTBFlip (flip_tb);
	svtb_updateAutoMag (want_automag);
	svtb_updateNames (lbl_lst || lbl_lfs || lbl_lss || lbl_lds);
	svtb_updateHorizon (want_hznmap);
	svtb_updateFStars (want_fs);
	svtb_updateCns (want_conb||want_conf||want_conn||want_cona);
	svtb_updatePlanes (want_eq || want_ec || want_ga);
	svtb_updateMagScale (want_magscale);
	svtb_updateReport (want_report);

	svf_gettables (tt, ct);
	svtb_updateCTTT (ct, tt);
}

/* mark the given object, centering if outside current fov.
 * N.B. we do *not* update the s_ fields of op.
 */
void
sv_point (Obj * op)
{
	if (!sv_ison() || !op || op->o_type == UNDEFOBJ)
	    return;

	/* turn off following remote inputs when told explicitly to point */
	XmToggleButtonSetState (keeptelvis_w, False, 1);

	(void) sv_mark (op, 0, 1, 1, 1, 0, 0.0);
}

/* show a marker at the location of the given object *if* it's in fov now.
 * N.B. we do *not* update the s_ fields of op.
 */
void
sv_id (Obj * op)
{
	if (!sv_ison() || !op || op->o_type == UNDEFOBJ)
	    return;

	(void) sv_mark (op, 0, 0, 1, 1, 0, 0.0);
}

/* called to put up or remove the watch cursor.  */
void
sv_cursor (Cursor c)
{
	Window win;

	if (svshell_w && (win = XtWindow(svshell_w)) != 0) {
	    Display *dsp = XtDisplay(svshell_w);
	    if (c)
		XDefineCursor (dsp, win, c);
	    else
		XUndefineCursor (dsp, win);
	}

	if (svops_w && (win = XtWindow(svops_w)) != 0) {
	    Display *dsp = XtDisplay(svops_w);
	    if (c)
		XDefineCursor (dsp, win, c);
	    else
		XUndefineCursor (dsp, win);
	}
}

/* draw everything subject to any filtering.
 */
void
sv_all(Now * np)
{
	Display *dsp = XtDisplay(svda_w);
	/* N.B. don't cache sv_pm, it can change if resized vis XmUpdate */

	/* busy */
	watch_cursor(1);

	/* print "sky" as paper */
	XPSPaperColor (sky_p);

	/* use current time if none provided */
	if (!np)
	    np = mm_get_now();

	/* put up the timestamp */
	timestamp (np, dt_w);

	/* rebuild a clean sky */
	if (si_ison()) {
	    Pixmap fpm = si_getPixmap();
	    FImage *fip = si_getFImage();
	    double ra, dec;
	    if (!fpm) {
		printf ("sv_all Bug! FITS pixmap disappeared!\n");
		abort();
	    }
	    if (!fip) {
		printf ("sv_all Bug! FITS FImage disappeared!\n");
		abort();
	    }
	    XCopyArea (dsp, fpm, sv_pm, sv_gc, 0, 0, sv_w, sv_h, 0, 0);
	    if (XPSDrawing())
		si_ps ();
	    svtb_imMode (1);
	    XtManageChild (fovimg_w);
	    if (xy2RADec (fip, 0.0, 0.0, &ra, &dec) < 0) {
		/* no WCS coords, so can't draw anything else */
		sv_copy_sky();
		watch_cursor(0);
		return;
	    }
	} else if (!cyl_proj && sv_dfov > PI) {
	    /* full horizon will show */
	    int w = (int)(PI*sv_h/sv_vfov);
	    int x = (sv_w - w)/2;
	    int y = (sv_h - w)/2;

	    XSetForeground (dsp, sv_gc, sky_p);
	    XPSFillRectangle (dsp, sv_pm, sv_gc, 0, 0, sv_w, sv_h);
	    XSetForeground (dsp, sv_gc, bg_p);
	    XPSDrawArc (dsp, sv_pm, sv_gc, x, y, w, w, 0, 360*64);

	    /* N.B. we assume no FITS file could ever be displayed this large */
	    svtb_imMode (0);
	    XtUnmanageChild (fovimg_w);
	} else {
	    /* solid sky bkq, just border on paper */
	    XSetForeground (dsp, sv_gc, sky_p);
	    XPSFillRectangle (dsp, sv_pm, sv_gc, 0, 0, sv_w, sv_h);
	    XSetForeground (dsp, sv_gc, bg_p);
	    XPSDrawRectangle (dsp, sv_pm, sv_gc, 0, 0, sv_w-1, sv_h-1);
	    svtb_imMode (0);
	    XtUnmanageChild (fovimg_w);
	}

	/* draw eyepieces next so everything is on top of them */
	if (want_eyep)
	    draw_eyep (dsp, sv_pm, sv_gc);

	/* draw the coord grid if desired */
	if (want_grid) {
	    XSetForeground (dsp, sv_gc, grid_p);
	    draw_grid(dsp, sv_pm, sv_gc);
	}

	/* draw the equator if desired */
	if (want_eq) {
	    XSetForeground (dsp, sv_gc, eq_p);
	    draw_equator (np, dsp, sv_pm, sv_gc);
	}

	/* draw the galactic isophote, poles and eq if desired */
	if (want_ga) {
	    XSetForeground (dsp, sv_gc, eq_p);
	    draw_galactic (np, dsp, sv_pm, sv_gc);
	    XSetForeground (dsp, sv_gc, mw_p);
	    draw_milkyway (np, dsp, sv_pm, sv_gc);
	}

	/* draw the ecliptic */
	if (want_ec) {
	    XSetForeground (dsp, sv_gc, eq_p);
	    draw_ecliptic (np, dsp, sv_pm, sv_gc);
	}

	/* draw constellation boundaries if desired */
	if (want_conb)
	    draw_cnsbounds (np, dsp, sv_pm);

	/* draw constellation figures and/or names if desired */
	if (want_conf || want_conn || want_cona)
	    draw_cns (np, dsp, sv_pm);

	/* go through the trailobj list and display that stuff too. */
	tobj_display_all();

	/* draw umbra (late, so shows over moon) */
	if (want_ec) {
	    XSetForeground (dsp, sv_gc, eq_p);
	    draw_umbra (np, dsp, sv_pm, sv_gc);
	}

	/* draw horizon map if desired, late so skyline can do clipping */
	if (want_hznmap)
	    draw_hznmap (np, dsp, sv_pm, sv_gc);

	/* draw all the objects -- they do their own clipping so
	 * this way their names are not clipped
	 */
	draw_allobjs (dsp, sv_pm);

	/* draw the magnitude scale last so it always covers everything else */
	if (want_magscale)
	    sv_magscale (dsp, sv_pm);

	/* user annotation */
	ano_draw (svda_w, sv_pm, sv_ano, aa_mode);

	/* compass rose */
	if (want_compass)
	    draw_compass (dsp, sv_pm);

	/* and we're done */
	sv_copy_sky();

	watch_cursor(0);

}

/* convert world to/from X coords depending on w2x.
 * if arg then a/b are alt/az else dec/ra
 * return whether visible.
 */
int
sv_ano (double *ap, double *bp, int *xp, int *yp, int w2x, int arg)
{
	/* [patched] 31: data/skyview.cpp */
	return (svv_ano (sv_view(), mm_get_now(), ap, bp, xp, yp, w2x, arg));
}

/* called by outsiders to get the current pointing info */
void
sv_getcenter (int *aamodep, double *fovp, double *altp, double *azp,
double *rap, double *decp)
{
	sv_fullwhere (mm_get_now(), sv_altdec, sv_azra, aa_mode, altp, azp,
								rap, decp);

	*aamodep = aa_mode;
	*fovp = (sv_vfov > sv_hfov) ? sv_vfov : sv_hfov;
}

/* return to the caller our current field star list.
 * if !want_fs we return NULL even if there is a pending list.
 */
void
sv_getfldstars (ObjF **fspp, int *nfsp)
{
	if (want_fs) {
	    *fspp = fldstars;
	    *nfsp = nfldstars;
	} else {
	    *fspp = NULL;
	    *nfsp = 0;
	}
}

/* make the GCs, load the fonts and gather the colors.
 * TODO: clean up previous stuff if called more than once.
 */
void
sv_mk_gcs()
{
	Display *dsp = XtDisplay(toplevel_w);
	Window win = XtWindow(toplevel_w);
	unsigned long gcm;
	XGCValues gcv;
	Pixel p;

	get_something (svda_w, XmNbackground, (XtArgVal)&bg_p);

	(void) get_color_resource (svda_w, "SkyAnnotColor", &annot_p);
	(void) get_color_resource (svda_w, "SkyColor", &sky_p);
	(void) get_color_resource (svda_w, "HorizonColor", &hzn_p);
	(void) get_color_resource (svda_w, "SkyCnsFigColor", &cnsfig_p);
	(void) get_color_resource (svda_w, "SkyCnsBndColor", &cnsbnd_p);
	(void) get_color_resource (svda_w, "SkyCnsNamColor", &cnsnam_p);
	(void) get_color_resource (svda_w, "SkyGridColor", &grid_p);
	(void) get_color_resource (svda_w, "SkyEqColor", &eq_p);
	(void) get_color_resource (svda_w, "SkyMWColor", &mw_p);
	(void) get_color_resource (svda_w, "SkyEyePColor", &eyep_p);

	sv_rf = getXResFont ("SkyGridFont");
	gcm = GCFont;
	gcv.font = sv_rf->fid;
	sv_gc = XCreateGC (dsp, win, gcm, &gcv);

	gcm = 0L;
	sv_cnsgc = XCreateGC (dsp, win, gcm, &gcv);

	gcm = 0L;
	sv_strgc = XCreateGC (dsp, win, gcm, &gcv);

	/* load the tracking and constellation fonts */
	get_tracking_font (dsp, &sv_tf);
	sv_cf = getXResFont ("CnsFont");

	/* load the greek font */
	loadGreek (dsp, win, &sv_ggc, &sv_gf);

	/* get font used by all gcs from obj_pickgc() */
	get_views_font (dsp, &sv_pf);

	/* build gc for dim stars */
	(void) get_color_resource (svda_w, "DimStarColor", &p);
	gcm = GCForeground | GCFont;
	gcv.foreground = p;
	gcv.font = sv_pf->fid;
	dimgc = XCreateGC (dsp, win, gcm, &gcv);

	/* zoom box gc */
	gcm = GCForeground | GCFunction;
	gcv.foreground = sky_p ^ WhitePixel (dsp, DefaultScreen (dsp));
	gcv.function = GXxor;
	zm_xorgc = XCreateGC (dsp, win, gcm, &gcv);

	/* transient window marker gc */
	gcm = GCForeground | GCFunction;
	gcv.foreground = sky_p ^ annot_p;
	gcv.function = GXxor;
	sv_tmgc = XCreateGC (dsp, win, gcm, &gcv);
}

/* set line_style of sv_cnsgc to LineSolid if dashed==0 else to LineOnOffDash.
 * keep a cache so we don't mess with it any more than necessary.
 */
void
sv_set_dashed_cnsgc (Display * dsp, int dashed)
{
	static int last_dashed = -1243;	/* anything bogus */
	XGCValues xgcv;
	unsigned long mask;

	if (last_dashed == dashed)
	    return;
	last_dashed = dashed;

	mask = GCLineStyle;
	xgcv.line_style = dashed ? LineOnOffDash : LineSolid;
	XChangeGC (dsp, sv_cnsgc, mask, &xgcv);
}
