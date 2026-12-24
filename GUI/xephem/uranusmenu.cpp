/* code to manage the stuff on the "uranus" menu.
 */

#include <iterator>
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <math.h>

#include <Xm/Xm.h>
#include <Xm/Form.h>
#include <Xm/Frame.h>
#include <Xm/Label.h>
#include <Xm/PushB.h>
#include <Xm/CascadeB.h>
#include <Xm/Separator.h>
#include <Xm/Scale.h>
#include <Xm/RowColumn.h>
#include <Xm/DrawingA.h>
#include <Xm/ToggleB.h>
#include <Xm/TextF.h>

#include "xephem.h"
#include "drawlist_x.h"
#include "moonview.h"
#include "pscap.h"

#define	MINR	10	/* min distance for picking, pixels */

/* what is now on screen, for picking with the mouse.
 * [patched] 14: the lists are filled while data/moonview.cpp's drawing is played back.
 */
typedef PickObj ScreenObj;
typedef enum {
    SO_MAIN = MV_SO_MAIN, SO_SHADOW = MV_SO_SHADOW, SO_TOP = MV_SO_TOP, SO_N = MV_SO_N
} SOIdx;
static PickList screenobj[SO_N];

static void um_create_shell_w (void);
static void um_create_usform_w (void);
static void um_create_tvform_w (void);
static void um_set_buttons (int whether);
static void um_sstats_close_cb (Widget w, XtPointer client, XtPointer call);
static void um_sstats_cb (Widget w, XtPointer client, XtPointer call);
static void um_option_cb (Widget w, XtPointer client, XtPointer call);
static void um_cpdmapping_cb (Widget w, XtPointer client, XtPointer call);
static void um_scale_cb (Widget w, XtPointer client, XtPointer call);
static void um_activate_cb (Widget w, XtPointer client, XtPointer call);
static int um_ano (double *latp, double *longp, int *xp, int *yp, int w2x,
    int arg);
static void ut_unmap_cb (Widget w, XtPointer client, XtPointer call);
static void ut_map_cb (Widget w, XtPointer client, XtPointer call);
static void ut_track_size (void);
static void ut_da_exp_cb (Widget w, XtPointer client, XtPointer call);
static int ut_ano (double *latp, double *longp, int *xp, int *yp, int w2x,
    int arg);
static void um_popdown_cb (Widget w, XtPointer client, XtPointer call);
static void um_close_cb (Widget w, XtPointer client, XtPointer call);
static void um_mloop_cb (Widget w, XtPointer client, XtPointer call);
static void um_anim_cb (Widget w, XtPointer client, XtPointer call);
static void um_da_exp_cb (Widget w, XtPointer client, XtPointer call);
static void um_da_input_cb (Widget w, XtPointer client, XtPointer call);
static void um_create_popup (void);
static void um_fill_popup (ScreenObj *sop);
static void um_help_cb (Widget w, XtPointer client, XtPointer call);
static void um_helpon_cb (Widget w, XtPointer client, XtPointer call);
static void um_goto_cb (Widget w, XtPointer client, XtPointer call);
static void um_print_cb (Widget w, XtPointer client, XtPointer call);
static void um_print (void);
static void um_ps_annotate (Now *np);
static void make_gcs (void);
static void um_draw_map (Widget w, Obj *uop, double usize,MoonData md[U_NMOONS]);

static ScreenObj *close_screenobj (SOIdx, int x, int y);

static void sky_background (Drawable win, unsigned w, unsigned h, int fmag,
    double ra0, double dec0, double scale, double rad, int fliptb, int fliplr);

static Widget ushell_w;		/* main shell */
static Widget usform_w;		/* statistics form */
static Widget umframe_w;	/* main frame */
static Widget utform_w;		/* top-view form */
static Widget utframe_w;	/* top-view frame */
static Widget uda_w;		/* main drawing area */
static Widget utda_w;		/* top-view drawing area */
static Widget scale_w;		/* size scale */
static Widget limmag_w;		/* limiting magnitude scale */
static Widget dt_w;		/* main date/time stamp widget */
static Widget sdt_w;		/* statistics date/time stamp widget */
static Widget skybkg_w;		/* toggle for controlling sky background */
static Widget topview_w;	/* toggle for controlling top view */
static Widget tel_w;		/* PB to send position to telescope */
static Pixmap um_pm;		/* main pixmap */
static Pixmap ut_pm;		/* top-view pixmap */
static GC u_fgc, u_bgc, u_xgc;	/* various colors and operators */
static XFontStruct *u_fs;	/* font for labels */
static int u_cw, u_ch;		/* size of label font */
static int um_selecting;	/* set while our fields are being selected */
static int brmoons;		/* whether we want to brightten the moons */
static int tags;		/* whether we want tags on the drawing */
static int flip_tb;		/* whether we want to flip top/bottom */
static int flip_lr;		/* whether we want to flip left/right */
static int skybkg;		/* whether we want sky background */
static int topview;		/* whether we want the top view */

static Widget umpu_w;		/* main popup */
static Widget umpu_name_w;	/* popup name label */
static Widget umpu_ra_w;	/* popup RA label */
static Widget umpu_dec_w;	/* popup Dec label */
static Widget umpu_mag_w;	/* popup Mag label */

#define	MOVIE_STEPSZ	0.25	/* movie step size, hours */

/* field star support */
static ObjF *fstars;		/* malloced list of field stars, or NULL */
static int nfstars;		/* number of entries in fstars[] */
static double fsdec, fsra;	/* location when field stars were loaded */
#define	FSFOV	degrad(1.0)	/* size of FOV to fetch, rads */
#define	FSMAG	20.0		/* limiting mag for fetch */
#define	FSMOVE	degrad(.1)	/* reload when u has moved this far, rads */
static void um_loadfs (double ra, double dec);

enum {CEV, CSV, CPS, CTR, CX, CY, CZ, CRA, CDEC, CMAG, CNum};  /* u_w col idx */
static Widget u_w[U_NMOONS][CNum];/* the data display widgets */

static char ucategory[] = "Uranus";		/* Save category */

static double pole_ra, pole_dec;

/* called when the uranus menu is activated via the main menu pulldown.
 * if never called before, create and manage all the widgets as a child of a
 * form. otherwise, just get out there and do it!
 */
void
um_manage ()
{
	if (!ushell_w) {
	    um_create_shell_w();
	    um_create_usform_w();
	    um_create_tvform_w();
	    make_gcs();
	}
	
	XtPopup (ushell_w, XtGrabNone);
	set_something (ushell_w, XmNiconic, (XtArgVal)False);
	um_set_buttons(um_selecting);

	/* register we are now up */
	setXRes (um_viewupres(), "1");
}

/* called to recompute and fill in values for the Uranus menu.
 * don't bother if it doesn't exist or is unmanaged now or no one is logging.
 */
void
um_update (Now * np, int how_much)
{
	static char fmt[] = "%7.3f";
	Obj *eop = db_basic (SUN);
	Obj *uop = db_basic (URANUS);
	char *dir, buf[1024];
	MoonData md[U_NMOONS];
	int wantstats;
	double usize;
	int i;

	/* see if we should bother */
	if (!ushell_w)
	    return;
	wantstats = XtIsManaged(usform_w) || any_ison() || how_much;
	if (!isUp(ushell_w) && !wantstats)
	    return;

	watch_cursor (1);

        /* compute md[0].x/y/z/mag/ra/dec and md[1..NM-1].x/y/z/mag info */
	sprintf (buf, "%s/auxil", getShareDir());
	dir = expand_home (buf);
        uranus_data(mjd, dir, eop, uop, &usize, &pole_ra, &pole_dec, md);

	if (wantstats) {
	    for (i = 0; i < U_NMOONS; i++) {
		if (i > 0) {
		    f_double (u_w[i][CEV], "%1.0f", (double)md[i].evis);
		    f_double (u_w[i][CSV], "%1.0f", (double)md[i].svis);
		    f_double (u_w[i][CPS], "%1.0f", (double)md[i].pshad);
		    f_double (u_w[i][CTR], "%1.0f", (double)md[i].trans);
		    f_double (u_w[i][CX], fmt, md[i].x);
		    f_double (u_w[i][CY], fmt, md[i].y);
		    f_double (u_w[i][CZ], fmt, md[i].z);
		}
		f_double (u_w[i][CMAG], "%4.1f", md[i].mag);
		f_ra (u_w[i][CRA], md[i].ra);
		f_prdec (u_w[i][CDEC], md[i].dec);
	    }

	    timestamp (np, sdt_w);
	}

	if (isUp(ushell_w)) {
	    um_draw_map (uda_w, uop, usize, md);
	    timestamp (np, dt_w);
	}

	watch_cursor (0);
}

/* called when basic resources change.
 * rebuild and redraw.
 */
void
um_newres()
{
	if (!ushell_w)
	    return;
	make_gcs ();
	um_update (mm_get_now(), 1);
}

/* called when the database has changed.
 * if we are drawing background, we'd best redraw everything.
 */
/* ARGSUSED */
void
um_newdb (int appended)
{
	if (skybkg)
	    um_update (mm_get_now(), 1);
}

int
um_ison()
{
	return (isUp(ushell_w));
}

/* called by other menus as they want to hear from our buttons or not.
 * the "on"s and "off"s stack - only really redo the buttons if it's the
 * first on or the last off.
@param whether;	 whether setting up for plotting or for not plotting 
 */
void
um_selection_mode (int whether)
{
	if (whether)
	    um_selecting++;
	else if (um_selecting > 0)
	    --um_selecting;

	if (ushell_w)
	    if ((whether && um_selecting == 1)     /* first one to want on */
		|| (!whether && um_selecting == 0) /* last one to want off */)
		um_set_buttons (whether);
}

/* called to put up or remove the watch cursor.  */
void
um_cursor (Cursor c)
{
	Window win;

	if (ushell_w && (win = XtWindow(ushell_w)) != 0) {
	    Display *dsp = XtDisplay(ushell_w);
	    if (c)
		XDefineCursor (dsp, win, c);
	    else
		XUndefineCursor (dsp, win);
	}

	if (usform_w && (win = XtWindow(usform_w)) != 0) {
	    Display *dsp = XtDisplay(usform_w);
	    if (c)
		XDefineCursor (dsp, win, c);
	    else
		XUndefineCursor (dsp, win);
	}

	if (utform_w && (win = XtWindow(utform_w)) != 0) {
	    Display *dsp = XtDisplay(utform_w);
	    if (c)
		XDefineCursor (dsp, win, c);
	    else
		XUndefineCursor (dsp, win);
	}
}

/* return the name of the resource containing whether this view is up */
const char *
um_viewupres()
{
	return ("UranusViewUp");
}

/* create the main shell */
static void
um_create_shell_w()
{
	typedef struct {
	    const char *name;		/* toggle button instance name, or NULL */
	    const char *label;	/* label */
	    int *flagp;		/* pointer to global flag, or NULL if none */
	    Widget *wp;		/* widget to save, or NULL */
	    const char *tip;		/* widget tip */
	} Option;
	static Option options[] = {
	    {NULL,	   "Top view",		&topview, &topview_w,
	    	"When on, show view looking from high above N pole"},
	    {"SkyBkg",	   "Sky background",	&skybkg,  &skybkg_w,
	    	"When on, sky will include database objects and Field Stars"},
	    {"BrightMoons","Bright moons",	&brmoons, NULL,
		"Display moons disproportionately bright, even if below limit"},
	    {"Tags",	   "Tags",		&tags,    NULL,
		"Label each moon with its Roman Numeral sequence number"},
	    {"FlipTB",	   "Flip T/B",		&flip_tb, NULL,
		"Flip the display top-to-bottom"},
	    {"FlipLR",	   "Flip L/R",		&flip_lr, NULL,
		"Flip the display left-to-right"},
	};
	typedef struct {
	    const char *label;	/* what goes on the help label */
	    const char *key;		/* string to call hlp_dialog() */
	} HelpOn;
	static HelpOn helpon[] = {
	    {"Intro...",	"Uranus"},
	    {"on Mouse...",	"Uranus_mouse"},
	    {"on Control...",	"Uranus_control"},
	    {"on View...",	"Uranus_view"},
	};
	Widget w;
	Widget mb_w, pd_w, cb_w;
	Widget uform_w;
	XmString str;
	Arg args[20];
	int n;
	int i;

	/* create shell and form */

	n = 0;
	XtSetArg (args[n], XmNtitle, "xephem Uranus view"); n++;
	XtSetArg (args[n], XmNcolormap, xe_cm); n++;
	XtSetArg (args[n], XmNiconName, "Uranus"); n++;
	XtSetArg (args[n], XmNdeleteResponse, XmUNMAP); n++;
	ushell_w = XtCreatePopupShell ("Uranus", topLevelShellWidgetClass,
							toplevel_w, args, n);
	setup_icon (ushell_w);
	set_something (ushell_w, XmNcolormap, (XtArgVal)xe_cm);
	XtAddCallback (ushell_w, XmNpopdownCallback, um_popdown_cb, 0);
	sr_reg (ushell_w, "XEphem*Uranus.width", ucategory, 0);
	sr_reg (ushell_w, "XEphem*Uranus.height", ucategory, 0);
	sr_reg (ushell_w, "XEphem*Uranus.x", ucategory, 0);
	sr_reg (ushell_w, "XEphem*Uranus.y", ucategory, 0);
	sr_reg (NULL, um_viewupres(), ucategory, 0);

	n = 0;
	uform_w = XmCreateForm (ushell_w, motif_str("UranusF"), args, n);
	XtAddCallback (uform_w, XmNhelpCallback, um_help_cb, 0);
	XtManageChild (uform_w);

	/* create the menu bar across the top */

	n = 0;
	XtSetArg (args[n], XmNtopAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNrightAttachment, XmATTACH_FORM); n++;
	mb_w = XmCreateMenuBar (uform_w, motif_str("MB"), args, n);
	XtManageChild (mb_w);

	/* make the Control pulldown */

	n = 0;
	pd_w = XmCreatePulldownMenu (mb_w, motif_str("ControlPD"), args, n);
	XtAddCallback (pd_w, XmNmapCallback, um_cpdmapping_cb, NULL);

	    n = 0;
	    XtSetArg (args[n], XmNsubMenuId, pd_w);  n++;
	    XtSetArg (args[n], XmNmnemonic, 'C'); n++;
	    cb_w = XmCreateCascadeButton (mb_w, motif_str("ControlCB"), args, n);
	    set_xmstring (cb_w, XmNlabelString, "Control");
	    XtManageChild (cb_w);

	    /* add the "Print... " push button */

	    n = 0;
	    w = XmCreatePushButton (pd_w, motif_str("P"), args, n);
	    set_xmstring (w, XmNlabelString, "Print...");
	    XtAddCallback (w, XmNactivateCallback, um_print_cb, 0);
	    wtip (w, "Print front view and detail table");
	    XtManageChild (w);

	    /* add the "Annot... " push button */

	    n = 0;
	    w = XmCreatePushButton (pd_w, motif_str("A"), args, n);
	    set_xmstring (w, XmNlabelString, "User annotation...");
	    XtAddCallback (w, XmNactivateCallback, ano_cb, 0);
	    wtip (w, "Open window to create and manage your own annotation");
	    XtManageChild (w);

	    /* add the "Field stars" push button */

	    n = 0;
	    w = XmCreatePushButton (pd_w, motif_str("FS"), args, n);
	    set_xmstring (w, XmNlabelString, "Field Stars...");
	    XtAddCallback (w, XmNactivateCallback, (XtCallbackProc)fs_manage,0);
	    wtip (w, "Define where GSC and PPM catalogs are to be found");
	    XtManageChild (w);

	    /* add the "GOTO" push button */

	    n = 0;
	    tel_w = XmCreatePushButton (pd_w, motif_str("GOTO"), args, n);
	    set_xmstring (tel_w, XmNlabelString, "Telescope GoTo");
	    XtAddCallback (tel_w, XmNactivateCallback, um_goto_cb, 0);
	    wtip (tel_w, "Send position to external application");
	    XtManageChild (tel_w);

	    /* add the "movie" push button */

	    n = 0;
	    w = XmCreatePushButton (pd_w, motif_str("Anim"), args, n);
	    set_xmstring (w, XmNlabelString, "Animation demo");
	    XtAddCallback (w, XmNactivateCallback, um_anim_cb, 0);
	    wtip (w, "Start/Stop a fun time-lapse animation");
	    XtManageChild (w);

	    /* add the "Movie loop... " push button */

	    n = 0;
	    n += ml_addacc (args, n);
	    w = XmCreatePushButton (pd_w, motif_str("ML"), args, n);
	    set_xmstring (w, XmNlabelString, "Add to movie...");
	    XtAddCallback (w, XmNactivateCallback, um_mloop_cb, 0);
	    wtip (w, "Add this scene to the movie loop");
	    XtManageChild (w);

	    /* add the "close" push button beneath a separator */

	    n = 0;
	    w = XmCreateSeparator (pd_w, motif_str("Sep"), args, n);
	    XtManageChild (w);

	    n = 0;
	    w = XmCreatePushButton (pd_w, motif_str("Close"), args, n);
	    XtAddCallback (w, XmNactivateCallback, um_close_cb, 0);
	    wtip (w, "Close this and all supporting dialogs");
	    XtManageChild (w);

	/* make the View pulldown */

	n = 0;
	pd_w = XmCreatePulldownMenu (mb_w, motif_str("ViewPD"), args, n);

	    n = 0;
	    XtSetArg (args[n], XmNsubMenuId, pd_w);  n++;
	    XtSetArg (args[n], XmNmnemonic, 'V'); n++;
	    cb_w = XmCreateCascadeButton (mb_w, motif_str("ViewCB"), args, n);
	    set_xmstring (cb_w, XmNlabelString, "View");
	    XtManageChild (cb_w);

	    for (i = 0; i < (int)XtNumber(options); i++) {
		Option *op = &options[i];

		n = 0;
		XtSetArg (args[n], XmNvisibleWhenOff, True); n++;
		XtSetArg (args[n], XmNmarginHeight, 0); n++;
		XtSetArg (args[n], XmNindicatorType, XmN_OF_MANY); n++;
		w = XmCreateToggleButton (pd_w, motif_str(op->name ? op->name : "UMTB"),
								    args, n);
		XtAddCallback (w, XmNvalueChangedCallback, um_option_cb, 
						    (XtPointer)(op->flagp));
		set_xmstring (w, XmNlabelString, op->label);
		if (op->flagp)
		    *(op->flagp) = XmToggleButtonGetState(w);
		if (op->wp)
		    *op->wp = w;
		if (op->tip)
		    wtip (w, op->tip);
		XtManageChild (w);
		if (op->name)
		    sr_reg (w, NULL, ucategory, 1);
	    }

	    /* add a separator */

	    n = 0;
	    w = XmCreateSeparator (pd_w, motif_str("Sep"), args, n);
	    XtManageChild (w);

	    /* add the More Info control */

	    n = 0;
	    w = XmCreatePushButton (pd_w, motif_str("Stats"), args, n);
	    set_xmstring (w, XmNlabelString, "More info...");
	    XtAddCallback (w, XmNactivateCallback, um_sstats_cb, NULL);
	    wtip (w, "Display additional details");
	    XtManageChild (w);

	/* make the help pulldown */

	n = 0;
	pd_w = XmCreatePulldownMenu (mb_w, motif_str("HelpPD"), args, n);

	    n = 0;
	    XtSetArg (args[n], XmNsubMenuId, pd_w);  n++;
	    XtSetArg (args[n], XmNmnemonic, 'H'); n++;
	    cb_w = XmCreateCascadeButton (mb_w, motif_str("HelpCB"), args, n);
	    set_xmstring (cb_w, XmNlabelString, "Help");
	    XtManageChild (cb_w);
	    set_something (mb_w, XmNmenuHelpWidget, (XtArgVal)cb_w);

	    for (i = 0; i < (int)XtNumber(helpon); i++) {
		HelpOn *hp = &helpon[i];

		str = XmStringCreate (motif_str(hp->label), XmSTRING_DEFAULT_CHARSET);
		n = 0;
		XtSetArg (args[n], XmNlabelString, str); n++;
		XtSetArg (args[n], XmNmarginHeight, 0); n++;
		w = XmCreatePushButton (pd_w, motif_str("Help"), args, n);
		XtAddCallback (w, XmNactivateCallback, um_helpon_cb,
							(XtPointer)(hp->key));
		XtManageChild (w);
		XmStringFree(str);
	    }

	/* make the date/time stamp label */

	n = 0;
	XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNrightAttachment, XmATTACH_FORM); n++;
	dt_w = XmCreateLabel (uform_w, motif_str("DateStamp"), args, n);
	timestamp (mm_get_now(), dt_w);	/* establishes size */
	wtip (dt_w, "Date and Time for which map is computed");
	XtManageChild (dt_w);

	/* make the scale widget.
	 * attach both top and bottom so it's the one to follow resizing.
	 */

	n = 0;
	XtSetArg (args[n], XmNtopAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNtopWidget, mb_w); n++;
	XtSetArg (args[n], XmNbottomAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNbottomWidget, dt_w); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNmaximum, 100); n++;
	XtSetArg (args[n], XmNminimum, 0); n++;
	XtSetArg (args[n], XmNscaleMultiple, 10); n++;
	XtSetArg (args[n], XmNorientation, XmVERTICAL); n++;
	XtSetArg (args[n], XmNprocessingDirection, XmMAX_ON_TOP); n++;
	scale_w = XmCreateScale (uform_w, motif_str("Scale"), args, n);
	XtAddCallback (scale_w, XmNdragCallback, um_scale_cb, 0);
	XtAddCallback (scale_w, XmNvalueChangedCallback, um_scale_cb, 0);
	wtip (scale_w, "Zoom in and out");
	XtManageChild (scale_w);
	sr_reg (scale_w, NULL, ucategory, 0);

	/* make the limiting mag scale widget.
	 * attach both top and bottom so it's the one to follow resizing.
	 */

	n = 0;
	XtSetArg (args[n], XmNtopAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNtopWidget, mb_w); n++;
	XtSetArg (args[n], XmNbottomAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNbottomWidget, dt_w); n++;
	XtSetArg (args[n], XmNrightAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNmaximum, 20); n++;
	XtSetArg (args[n], XmNminimum, 0); n++;
	XtSetArg (args[n], XmNscaleMultiple, 1); n++;
	XtSetArg (args[n], XmNorientation, XmVERTICAL); n++;
	XtSetArg (args[n], XmNprocessingDirection, XmMAX_ON_TOP); n++;
	XtSetArg (args[n], XmNshowValue, True); n++;
	limmag_w = XmCreateScale (uform_w, motif_str("LimMag"), args, n);
	XtAddCallback (limmag_w, XmNdragCallback, um_scale_cb, 0);
	XtAddCallback (limmag_w, XmNvalueChangedCallback, um_scale_cb, 0);
	wtip (limmag_w, "Adjust the brightness and limiting magnitude");
	XtManageChild (limmag_w);
	sr_reg (limmag_w, NULL, ucategory, 0);

	/* make a frame for the drawing area.
	 * attach both top and bottom so it's the one to follow resizing.
	 */

	n = 0;
	XtSetArg (args[n], XmNtopAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNtopWidget, mb_w); n++;
	XtSetArg (args[n], XmNbottomAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNbottomWidget, dt_w); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNleftWidget, scale_w); n++;
	XtSetArg (args[n], XmNrightAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNrightWidget, limmag_w); n++;
	XtSetArg (args[n], XmNshadowType, XmSHADOW_ETCHED_OUT); n++;
	umframe_w = XmCreateFrame (uform_w, motif_str("UFrame"), args, n);
	XtManageChild (umframe_w);

	    /* make a drawing area for drawing the little map */

	    n = 0;
	    uda_w = XmCreateDrawingArea (umframe_w, "Uranus", args, n);
	    gfx_view (uda_w, 0);		/* [patched] 58 */
	    XtAddCallback (uda_w, XmNexposeCallback, um_da_exp_cb, 0);
	    XtAddCallback (uda_w, XmNinputCallback, um_da_input_cb, 
	    						(XtPointer)(intptr_t)SO_MAIN);
	    XtManageChild (uda_w);

	/* build the popup now: Motif only keeps it up after a quick click if it
	 * knew the menu before the button went down, so a menu built by the first
	 * right-click vanished at once. requested by Forrest Cowcat.
	 */
	if (!umpu_w)
	    um_create_popup();
}

/* make the statistics form dialog */
static void
um_create_usform_w()
{
	typedef struct {
	    int col;		/* C* column code */
	    int moononly;	/* applies to moons only */
	    const char *collabel;	/* column label */
	    const char *suffix;	/* suffix for plot/list/search name */
	    const char *tip;		/* widget tip */
	} MoonColumn;
	static MoonColumn mc[] = {
	    {CEV,   1,   "E",     "EVis",
		"Whether geometrically visible from Earth"},
	    {CSV,   1,   "S",     "SVis",
		"Whether in Sun light"},
	    {CPS,   1,   "P",     "PShad",
		"Whether shadow falls on planet"},
	    {CTR,   1,   "T",     "Transit",
		"Whether moon is transitting face of planet"},
	    {CX,    1,   "X (+E)",     "X",
		"Apparent displacement east of planetary center"},
	    {CY,    1,   "Y (+S)",     "Y",
		"Apparent displacement south of planetary center"},
	    {CZ,    1,   "Z (+front)", "Z",
		"Uranus radii towards Earth from planetary center"},
	    {CRA,   0,   "RA",         "RA",
		"Right Ascension (to Main's settings)"},
	    {CDEC,  0,   "Dec",        "Dec",
		"Declination (to Main's settings)"},
	    {CMAG,  0,   "Mag",        "Mag",
		"Apparent visual magnitude"},
	};
	MoonData md[U_NMOONS];
	Widget w;
	Widget rc_w, title_w, sep_w;
	Arg args[20];
	int n;
	int i;

	/* just get moon names */
	uranus_data (0.0, NULL, NULL, NULL, NULL, NULL, NULL, md);

	/* create form */
	n = 0;
	XtSetArg (args[n], XmNautoUnmanage, False); n++;
	XtSetArg (args[n], XmNresizePolicy, XmRESIZE_ANY); n++;
	XtSetArg (args[n], XmNverticalSpacing, 5); n++;
	XtSetArg (args[n], XmNcolormap, xe_cm); n++;
	XtSetArg (args[n], XmNdefaultPosition, False); n++;
	usform_w = XmCreateFormDialog (ushell_w, motif_str("UranusStats"), args, n);
	set_something (usform_w, XmNcolormap, (XtArgVal)xe_cm);
	sr_reg (XtParent(usform_w), "XEphem*UranusStats.x", ucategory, 0);
	sr_reg (XtParent(usform_w), "XEphem*UranusStats.y", ucategory, 0);

	/* set some stuff in the parent DialogShell.
	 * setting XmNdialogTitle in the Form didn't work..
	 */
	n = 0;
	XtSetArg (args[n], XmNtitle, "xephem Uranus info"); n++;
	XtSetValues (XtParent(usform_w), args, n);

	/* make table title label */

	n = 0;
	XtSetArg (args[n], XmNtopAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNtopOffset, 10); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNrightAttachment, XmATTACH_FORM); n++;
	title_w = XmCreateLabel (usform_w, motif_str("UML"), args, n);
	XtManageChild (title_w);
	set_xmstring (title_w, XmNlabelString,"Moon Positions (Uranus radii)");

	/* make the moon table, one column at a time */

	/* moon designator column */

	n = 0;
	XtSetArg (args[n], XmNtopAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNtopWidget, title_w); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNentryAlignment, XmALIGNMENT_BEGINNING); n++;
	XtSetArg (args[n], XmNisAligned, True); n++;
	rc_w = XmCreateRowColumn (usform_w, motif_str("UDes"), args, n);
	XtManageChild (rc_w);

	    n = 0;
	    w = XmCreateLabel (rc_w, motif_str("TL"), args, n);
	    set_xmstring (w, XmNlabelString, "Tag");
	    wtip (w, "Roman Numeral sequence designation of moon");
	    XtManageChild (w);

	    for (i = 0; i < U_NMOONS; i++) {
		const char *tag = md[i].tag;

		n = 0;
		w = XmCreatePushButton (rc_w, motif_str("UTag"), args, n); /*PB for sz */
		set_xmstring (w, XmNlabelString, tag ? tag : " ");
		buttonAsButton (w, False);
		XtManageChild (w);
	    }

	/* moon name column */

	n = 0;
	XtSetArg (args[n], XmNtopAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNtopWidget, title_w); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNleftWidget, rc_w); n++;
	XtSetArg (args[n], XmNentryAlignment, XmALIGNMENT_BEGINNING); n++;
	XtSetArg (args[n], XmNisAligned, True); n++;
	rc_w = XmCreateRowColumn (usform_w, motif_str("UName"), args, n);
	XtManageChild (rc_w);

	    n = 0;
	    w = XmCreateLabel (rc_w, motif_str("NL"), args, n);
	    set_xmstring (w, XmNlabelString, "Name");
	    wtip (w, "Common name of body");
	    XtManageChild (w);

	    for (i = 0; i < U_NMOONS; i++) {
		n = 0;
		w = XmCreatePushButton (rc_w, motif_str("UName"), args, n); /*PB for sz*/
		set_xmstring (w, XmNlabelString, md[i].full);
		buttonAsButton (w, False);
		XtManageChild (w);
	    }

	/* make each of the X/Y/Z/Mag/RA/DEC information columns */

	for (i = 0; i < (int)XtNumber (mc); i++) {
	    MoonColumn *mp = &mc[i];
	    int j;

	    n = 0;
	    XtSetArg (args[n], XmNtopAttachment, XmATTACH_WIDGET); n++;
	    XtSetArg (args[n], XmNtopWidget, title_w); n++;
	    XtSetArg (args[n], XmNleftAttachment, XmATTACH_WIDGET); n++;
	    XtSetArg (args[n], XmNleftWidget, rc_w); n++;
	    XtSetArg (args[n], XmNentryAlignment, XmALIGNMENT_CENTER); n++;
	    XtSetArg (args[n], XmNisAligned, True); n++;
	    rc_w = XmCreateRowColumn (usform_w, motif_str("UMIRC"), args, n);
	    XtManageChild (rc_w);

	    n = 0;
	    w = XmCreateLabel (rc_w, motif_str("ULab"), args, n);
	    set_xmstring (w, XmNlabelString, mp->collabel);
	    if (mp->tip)
		wtip (w, mp->tip);
	    XtManageChild (w);

	    for (j = 0; j < U_NMOONS; j++) {
		if (!mp->moononly || j > 0) {
		    char *sel;

		    sel = XtMalloc ((Cardinal)(strlen(md[j].full) + strlen(mp->suffix)+2));
		    (void) sprintf (sel, "%s.%s", md[j].full, mp->suffix);

		    n = 0;
		    XtSetArg (args[n], XmNuserData, sel); n++;
		    w = XmCreatePushButton(rc_w, motif_str("UPB"), args, n);
		    XtAddCallback(w, XmNactivateCallback, um_activate_cb, 0);
		    u_w[j][mp->col] = w;
		} else {
		    n = 0;
		    w = XmCreateLabel(rc_w, motif_str("UPB"), args, n);
		    set_xmstring (w, XmNlabelString, " ");
		}
		XtManageChild (w);
	    }
	}

	/* make a separator */

	n = 0;
	XtSetArg (args[n], XmNtopAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNtopWidget, rc_w); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNrightAttachment, XmATTACH_FORM); n++;
	sep_w = XmCreateSeparator (usform_w, motif_str("Sep1"), args, n);
	XtManageChild (sep_w);

	/* make a date/time stamp */

	n = 0;
	XtSetArg (args[n], XmNtopAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNtopWidget, sep_w); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNrightAttachment, XmATTACH_FORM); n++;
	sdt_w = XmCreateLabel (usform_w, motif_str("JDateStamp"), args, n);
	wtip (sdt_w, "Date and Time for which data are computed");
	XtManageChild (sdt_w);

	/* make a separator */

	n = 0;
	XtSetArg (args[n], XmNtopAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNtopWidget, sdt_w); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNrightAttachment, XmATTACH_FORM); n++;
	sep_w = XmCreateSeparator (usform_w, motif_str("Sep2"), args, n);
	XtManageChild (sep_w);

	/* make the close button */

	n = 0;
	XtSetArg (args[n], XmNtopAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNtopWidget, sep_w); n++;
	XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
        XtSetArg (args[n], XmNbottomOffset, 5); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_POSITION); n++;
	XtSetArg (args[n], XmNleftPosition, 30); n++;
	XtSetArg (args[n], XmNrightAttachment, XmATTACH_POSITION); n++;
	XtSetArg (args[n], XmNrightPosition, 70); n++;
	w = XmCreatePushButton (usform_w, motif_str("Close"), args, n);
	XtAddCallback (w, XmNactivateCallback, um_sstats_close_cb, 0);
	wtip (w, "Close this dialog");
	XtManageChild (w);
}

/* create utform_w, the top view dialog */
static void
um_create_tvform_w()
{
	Arg args[20];
	int n;

	/* create form */
	n = 0;
	XtSetArg (args[n], XmNautoUnmanage, False); n++;
	XtSetArg (args[n], XmNdefaultPosition, False); n++;
	XtSetArg (args[n], XmNcolormap, xe_cm); n++;
	utform_w = XmCreateFormDialog (ushell_w, motif_str("UranusTV"), args, n);
	set_something (utform_w, XmNcolormap, (XtArgVal)xe_cm);
	XtAddCallback (utform_w, XmNunmapCallback, ut_unmap_cb, 0);
	XtAddCallback (utform_w, XmNmapCallback, ut_map_cb, NULL);

	/* set some stuff in the parent DialogShell.
	 * setting XmNdialogTitle in the Form didn't work..
	 */
	n = 0;
	XtSetArg (args[n], XmNtitle, "xephem Uranus top view"); n++;
	XtSetValues (XtParent(utform_w), args, n);

	/* fill with a drawing area in a frame */

	n = 0;
	XtSetArg (args[n], XmNtopAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNrightAttachment, XmATTACH_FORM); n++;
	utframe_w = XmCreateFrame (utform_w, motif_str("JTVF"), args, n);
	XtManageChild (utframe_w);

	    n = 0;
	    utda_w = XmCreateDrawingArea (utframe_w, "UranusTop", args, n);
	    XtAddCallback (utda_w, XmNexposeCallback, ut_da_exp_cb, NULL);
	    XtAddCallback (utda_w, XmNinputCallback, um_da_input_cb, 
							(XtPointer)(intptr_t)SO_TOP);
	    XtManageChild (utda_w);
}

/* go through all the buttons pickable for plotting and set whether they
 * should appear to look like buttons or just flat labels.
@param whether;	 whether setting up for plotting or for not plotting 
 */
static void
um_set_buttons (int whether)
{
	int i, j;

	for (i = 0; i < U_NMOONS; i++)
	    for (j = 0; j < CNum; j++)
		if (u_w[i][j])
		    buttonAsButton (u_w[i][j], whether);
}

/* callback when the Close button is activated on the stats menu */
/* ARGSUSED */
static void
um_sstats_close_cb (Widget w, XtPointer client, XtPointer call)
{
	XtUnmanageChild (usform_w);
}

/* callback when the More Info button is activated */
/* ARGSUSED */
static void
um_sstats_cb (Widget w, XtPointer client, XtPointer call)
{
	XtManageChild (usform_w);
	um_set_buttons(um_selecting);
}

/* callback when the control menu is becoming visible 
 */
/* ARGSUSED */
static void
um_cpdmapping_cb (Widget w, XtPointer client, XtPointer call)
{
	XtSetSensitive (tel_w, telIsOn());
}

/* callback from any of the option buttons.
 * client points to global flag to set; some don't have any.
 * in any case then just redraw everything.
 */
/* ARGSUSED */
static void
um_option_cb (Widget w, XtPointer client, XtPointer call)
{
	if (client) {
	    int *flagp = (int *)client;
	    *flagp = XmToggleButtonGetState(w);
	    if (flagp == &topview) {
		if (topview) {
		    if (!utform_w)
			um_create_tvform_w();
		    XtManageChild (utform_w);
		} else
		    XtUnmanageChild (utform_w);
	    }
	}

	um_update (mm_get_now(), 1);
}

/* callback from the scales changing.
 * just redraw everything.
 */
/* ARGSUSED */
static void
um_scale_cb (Widget w, XtPointer client, XtPointer call)
{
	um_update (mm_get_now(), 1);
}

/* callback from any of the data menu buttons being activated.
 */
/* ARGSUSED */
static void
um_activate_cb (Widget w, XtPointer client, XtPointer call)
{
	if (um_selecting) {
	    char *name;
	    get_something (w, XmNuserData, (XtArgVal)&name);
	    register_selection (name);
	}
}

/* callback from either expose or resize of the topview.
 */
/* ARGSUSED */
static void
ut_da_exp_cb (Widget w, XtPointer client, XtPointer call)
{
	static int last_nx, last_ny;
	XmDrawingAreaCallbackStruct *c = (XmDrawingAreaCallbackStruct *)call;
        Window win = XtWindow(w);
	Display *dsp = XtDisplay(w);
	unsigned int nx, ny, bw, d;
	Window root;
	int x, y;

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
	    printf ("Unexpected uform_w event. type=%d\n", c->reason);
	    abort();
	}

        XGetGeometry(dsp, win, &root, &x, &y, &nx, &ny, &bw, &d);
	if (!ut_pm || (int)nx != last_nx || (int)ny != last_ny) {
	    if (ut_pm)
		XFreePixmap (dsp, ut_pm);
	    ut_pm = XCreatePixmap (dsp, win, nx, ny, d);
	    last_nx = nx;
	    last_ny = ny;
	    ut_track_size();
	    um_update (mm_get_now(), 1);
	} else
	    XCopyArea (dsp, ut_pm, win, u_fgc, 0, 0, nx, ny, 0, 0);
}

/* called whenever the topview scene is mapped. */
/* ARGSUSED */
static void
ut_map_cb (Widget w, XtPointer client, XtPointer call)
{
	ut_track_size();
}

/* set the width of the topview DrawingArea the same as the main window's.
 * we also try to center it just above, but it doesn't always work.
 */
static void
ut_track_size()
{
	Dimension w, h;
	Position mfx, mfy, mdx, mdy;
	Position sdy;
	Arg args[20];
	int n;

	/* set widths equal */
	n = 0;
	XtSetArg (args[n], XmNwidth, &w); n++;
	XtGetValues (uda_w, args, n);

	n = 0;
	XtSetArg (args[n], XmNwidth, w); n++;
	XtSetValues (utda_w, args, n);

	n = 0;
	XtSetArg (args[n], XmNheight, &h); n++;
	XtGetValues (utda_w, args, n);

	/* set locations -- allow for different stuff on top of drawingareas */
	n = 0;
	XtSetArg (args[n], XmNx, &mfx); n++;
	XtSetArg (args[n], XmNy, &mfy); n++;
	XtGetValues (ushell_w, args, n);
	n = 0;
	XtSetArg (args[n], XmNx, &mdx); n++;
	XtSetArg (args[n], XmNy, &mdy); n++;
	XtGetValues (umframe_w, args, n);
	n = 0;
	XtSetArg (args[n], XmNy, &sdy); n++;
	XtGetValues (utframe_w, args, n);

	n = 0;
	XtSetArg (args[n], XmNx, mfx+mdx); n++;
	XtSetArg (args[n], XmNy, mfy - h - sdy - mdy - 20); n++;
	XtSetValues (utform_w, args, n);
}

/* callback when topview dialog is unmapped */
/* ARGSUSED */
static void
ut_unmap_cb (Widget w, XtPointer client, XtPointer call)
{
	XmToggleButtonSetState (topview_w, False, True);
}

/* callback when main shell is popped down */
/* ARGSUSED */
static void
um_popdown_cb (Widget w, XtPointer client, XtPointer call)
{
	XtUnmanageChild (usform_w);
	XtUnmanageChild (utform_w);

        if (um_pm) {
	    XFreePixmap (XtDisplay(uda_w), um_pm);
	    um_pm = (Pixmap) 0;
	}

	/* free any field stars */
	if (fstars) {
	    free ((void *)fstars);
	    fstars = NULL;
	    nfstars = 0;
	}

	/* stop movie that might be running */
	mm_movie (0.0);

	/* register we are now down */
	setXRes (um_viewupres(), "0");
}

/* callback from the main Close button */
/* ARGSUSED */
static void
um_close_cb (Widget w, XtPointer client, XtPointer call)
{
	/* let popdown do all the work */
	XtPopdown (ushell_w);
}

/* callback to add this scene to the movie loop */
/* ARGSUSED */
static void
um_mloop_cb (Widget w, XtPointer client, XtPointer call)
{
	ml_add (um_pm, dt_w);
}

/* callback from the Movie button
 */
/* ARGSUSED */
static void
um_anim_cb (Widget w, XtPointer client, XtPointer call)
{
	/* best effect if turn off worrying about the sky background */
	skybkg = 0;
	XmToggleButtonSetState (skybkg_w, False, False);

	mm_movie (MOVIE_STEPSZ);
}

/* callback from either expose or resize of the drawing area.
 */
/* ARGSUSED */
static void
um_da_exp_cb (Widget w, XtPointer client, XtPointer call)
{
	static int last_nx, last_ny;
	XmDrawingAreaCallbackStruct *c = (XmDrawingAreaCallbackStruct *)call;
	Window win = XtWindow(w);
	Display *dsp = XtDisplay(w);
	unsigned int nx, ny, bw, d;
	Window root;
	int x, y;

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
	    printf ("Unexpected uform_w event. type=%d\n", c->reason);
	    abort();
	}

	XGetGeometry(dsp, win, &root, &x, &y, &nx, &ny, &bw, &d);
	if (!um_pm || (int)nx != last_nx || (int)ny != last_ny) {
	    if (um_pm)
		XFreePixmap (dsp, um_pm);
	    um_pm = XCreatePixmap (dsp, win, nx, ny, d);
	    last_nx = nx;
	    last_ny = ny;
	    if (topview)
		ut_track_size();
	    um_update (mm_get_now(), 1);
	} else
	    XCopyArea (dsp, um_pm, win, u_fgc, 0, 0, nx, ny, 0, 0);
}

/* callback from mouse or keyboard input over either drawing area.
 * client is one of SOIdx.
 */
/* ARGSUSED */
static void
um_da_input_cb (Widget w, XtPointer client, XtPointer call)
{
	XmDrawingAreaCallbackStruct *c = (XmDrawingAreaCallbackStruct *)call;
	ScreenObj *sop;
	SOIdx soidx;
	XEvent *ev;
	int x, y;

	/* get x and y value iff it was from mouse button 3 */
	if (c->reason != XmCR_INPUT)
	    return;
	ev = c->event;
	if (ev->xany.type != ButtonPress || ev->xbutton.button != 3)
	    return;
	x = ev->xbutton.x;
	y = ev->xbutton.y;

	/* find something close on the screen */
	soidx = (SOIdx)(intptr_t) client;
	sop = close_screenobj (soidx, x, y);
	if (!sop)
	    return;

	/* put info in popup, umpu_w, creating it first if necessary  */
	if (!umpu_w)
	    um_create_popup();
	um_fill_popup (sop);

	/* put it on screen */
	XmMenuPosition (umpu_w, (XButtonPressedEvent *)ev);
	XtManageChild (umpu_w);
}

/* create the (unmanaged for now) popup menu in umpu_w. */
static void
um_create_popup()
{
	static Widget *puw[] = {
	    &umpu_name_w,
	    &umpu_ra_w,
	    &umpu_dec_w,
	    &umpu_mag_w,
	};
	Widget w;
	Arg args[20];
	int n;
	int i;

	n = 0;
	XtSetArg (args[n], XmNisAligned, True); n++;
	XtSetArg (args[n], XmNentryAlignment, XmALIGNMENT_CENTER); n++;
	umpu_w = XmCreatePopupMenu (uda_w, motif_str("UPU"), args, n);

	/* stack everything up in labels */
	for (i = 0; i < (int)XtNumber(puw); i++) {
	    n = 0;
	    w = XmCreateLabel (umpu_w, motif_str("SPUL"), args, n);
	    XtManageChild (w);
	    *puw[i] = w;
	}
}

/* put up a popup at ev with info about sop */
static void
um_fill_popup (ScreenObj * sop)
{
	char *name;
	double ra, dec, mag;
	char buf[64], buf2[128];

	name = sop->o.o_name;
	mag = get_mag(&sop->o);
	ra = sop->o.s_ra;
	dec = sop->o.s_dec;

	(void) sprintf (buf2, "%.*s", MAXNM, name);
	set_xmstring (umpu_name_w, XmNlabelString, buf2);

	fs_ra (buf, ra);
	(void) snprintf (buf2, std::size(buf2), "  RA: %s", buf);
	set_xmstring (umpu_ra_w, XmNlabelString, buf2);

	fs_prdec (buf, dec);
	(void) snprintf (buf2, std::size(buf2), " Dec: %s", buf);
	set_xmstring (umpu_dec_w, XmNlabelString, buf2);

	(void) sprintf (buf2, " Mag: %.3g", mag);
	set_xmstring (umpu_mag_w, XmNlabelString, buf2);
}

/* callback from the Help all button
 */
/* ARGSUSED */
static void
um_help_cb (Widget w, XtPointer client, XtPointer call)
{
	static const char *msg[] = {
"This is a simple schematic depiction of Uranus and its moons.",
};

	hlp_dialog ("Uranus", msg, XtNumber(msg));
}

/* callback from a specific Help button.
 * client is a string to use with hlp_dialog().
 */
/* ARGSUSED */
static void
um_helpon_cb (Widget w, XtPointer client, XtPointer call)
{
	hlp_dialog ((char *)client, NULL, 0);
}

/* callback from the goto control.
 */
/* ARGSUSED */
static void
um_goto_cb (Widget w, XtPointer client, XtPointer call)
{
	Obj *op = db_basic (URANUS);
	telGoto (op);
}

/* find the entry in the given screenobj closest to [x,y] within MINR.
 * if found return the ScreenObj *, else NULL.
 */
static ScreenObj *
close_screenobj (SOIdx soidx, int x, int y)
{
	return (screenobj[soidx].closest (x, y, MINR));
}

/* callback from Print control.
 */
/* ARGSUSED */
static void
um_print_cb (Widget w, XtPointer client, XtPointer call)
{
	XPSAsk ("Uranus", um_print);
}

/* proceed to generate a postscript file.
 * call XPSClose() when finished.
 */
static void
um_print ()
{
	Display *dsp = XtDisplay (uda_w);
	Now *np = mm_get_now();
	unsigned int w, h, bw, d;
	Window root;
	int x, y;

	if (!um_ison()) {
	    xe_msg (1, "Uranus must be open to save a file.");
	    XPSClose();
	    return;
	}

	watch_cursor(1);

	/* get size of the rendering area */
	XGetGeometry(dsp, um_pm, &root, &x, &y, &w, &h, &bw, &d);

	/* draw in an area 6.0w x 6.0h centered 1in down from top */
	if (w >= h)
	    XPSXBegin (um_pm, 0, 0, w, h, 1*72, 10*72, (int)(6.0*72));
	else {
	    int pw = (int)(72*6.0*w/h+.5);	/* width on paper when 6.0 hi */
	    XPSXBegin (um_pm, 0, 0, w, h, (int)((8.5*72-pw)/2), 10*72, pw);
	}

	/* redraw */
	um_update (np, 1);

	/* no more X captures */
	XPSXEnd();

	/* add some extra info */
	um_ps_annotate (np);

	/* finished */
	XPSClose();

	watch_cursor(0);
}

static void
um_ps_annotate (Now * np)
{
	pscap_uranus (XPSOut(), np, mm_getsite());
}

/* the GUI's steps in the drawing described by uranus_describe() */
static void
um_draw_hook (const DLOp &op, Drawable win, void *arg)
{
	unsigned *sz = (unsigned *)arg;		/* nx, ny, fmag */

	switch (op.hook) {
	case MV_HOOK_PSPIXMAP:
	    XPSPixmap (um_pm, sz[0], sz[1], xe_cm, u_bgc, 1);
	    break;
	case MV_HOOK_SKYBKG:
	    sky_background(um_pm, sz[0], sz[1], (int)sz[2], op.d[0], op.d[1],
			op.d[2], op.d[3], flip_tb, flip_lr);
	    break;
	case MV_HOOK_ANNOT:
	    if (win == um_pm)
		ano_draw (uda_w, um_pm, um_ano, 0);
	    else
		ano_draw (utda_w, ut_pm, ut_ano, 0);
	    break;
	}
}

/* given the loc of the moons, draw a nifty little picture.
 * also save resulting screen locs of everything in the screenobj array.
 * scale of the locations is in terms of Uranus radii == 1.
 * unflipped view is S up, E right.
 * planet itself is in md[0], moons in md[1..NM-1].
 *     +md[].x: East, u radii
 *     +md[].y: South, u radii
 *     +md[].z: in front, u radii
 */
static void
um_draw_map (Widget w, Obj * uop, double usize, MoonData md[U_NMOONS])
{
	Display *dsp = XtDisplay(uda_w);
	Window win;
	Window root;
	int sv;
	int fmag;
	int x, y;
	unsigned int nx, ny, bw, d;
	MoonViewIn in;
	DrawList mdl, tdl;
	GC gcs[3] = {u_fgc, u_bgc, u_xgc};
	unsigned hookarg[3];
	DLXTarget t;

	/* first the main graphic */
	win = XtWindow (uda_w);

	XmScaleGetValue (limmag_w, &fmag);
	XmScaleGetValue (scale_w, &sv);

	/* get size */
	XGetGeometry(dsp, win, &root, &x, &y, &nx, &ny, &bw, &d);

	in.nx = nx;
	in.ny = ny;
	in.want_top = topview && ut_pm;	/* else let expose make new pixmap */
	in.tnx = in.tny = 0;
	if (in.want_top)
	    XGetGeometry(dsp, XtWindow (utda_w), &root, &x, &y, &in.tnx, &in.tny, &bw, &d);
	in.sv = sv;
	in.fmag = fmag;
	in.flip_tb = flip_tb;
	in.flip_lr = flip_lr;
	in.brmoons = brmoons;
	in.tags = tags;
	in.skybkg = skybkg;
	in.font.cw = u_cw;
	in.font.ch = u_ch;
	in.font.ascent = u_fs->ascent;
	in.grsl = 0;
	in.mappix = NULL;

	uranus_describe (in, uop, usize, md, mdl, tdl);

	t.dsp = dsp;
	t.win = um_pm;
	t.gcs = gcs;
	t.lists = screenobj;
	t.depth_w = uda_w;
	t.imgpix = NULL;
	t.imgbg = 0;
	t.hook = um_draw_hook;
	t.hookarg = hookarg;
	hookarg[0] = nx;
	hookarg[1] = ny;
	hookarg[2] = (unsigned)fmag;
	dl_render (mdl, t);

	XCopyArea (dsp, um_pm, win, u_fgc, 0, 0, nx, ny, 0, 0);

	/* then the top view, if desired */

	if (!in.want_top)
	    return;

	t.win = ut_pm;
	dl_render (tdl, t);

	XCopyArea (dsp, ut_pm, XtWindow (utda_w), u_fgc, 0, 0, in.tnx, in.tny, 0, 0);
}

/* convert uranus X/Y to/from X windows coords depending on w2x.
 * return whether visible.
 */
static int
um_ano (double *uX, double *uY, int *xp, int *yp, int w2x, int arg)
{
	Display *dsp = XtDisplay (uda_w);
	Window win = XtWindow (uda_w);
	unsigned int nx, ny, bw, d;
	Window root;
	int x, y;
	int sv;

	XGetGeometry(dsp, win, &root, &x, &y, &nx, &ny, &bw, &d);
	XmScaleGetValue (scale_w, &sv);

	return (mv_main_xy (MV_URANUS, nx, ny, sv, flip_tb, flip_lr, uX, uY, xp, yp, w2x));
}

/* convert uranus X/Z to/from X windows coords depending on w2x.
 * return whether visible.
 */
static int
ut_ano (double *uX, double *jZ, int *xp, int *yp, int w2x, int arg)
{
	Display *dsp = XtDisplay (utda_w);
	Window win = XtWindow (utda_w);
	unsigned int nx, ny, bw, d;
	Window root;
	int x, y;
	int sv;

	XGetGeometry(dsp, win, &root, &x, &y, &nx, &ny, &bw, &d);
	XmScaleGetValue (scale_w, &sv);

	return (mv_top_xy (MV_URANUS, nx, ny, sv, flip_lr, uX, jZ, xp, yp, w2x));
}


static void
make_gcs ()
{
	Display *dsp = XtDisplay(toplevel_w);
	Window win = XtWindow(toplevel_w);
	XFontStruct *fsp;
	XGCValues gcv;
	unsigned int gcm;
	Pixel fg, bg;

        get_views_font (dsp, &u_fs);
	u_cw = u_fs->max_bounds.width;
	u_ch = u_fs->max_bounds.ascent + u_fs->max_bounds.descent;

	gcm = GCForeground | GCFont;
	get_color_resource (toplevel_w, "uranusColor", &fg);
	gcv.foreground = fg;
	gcv.font = u_fs->fid;
	u_fgc = XCreateGC (dsp, win, gcm, &gcv);

	gcm = GCForeground;
	get_color_resource (toplevel_w, "UranusBackground", &bg);
	gcv.foreground = bg;
	u_bgc = XCreateGC (dsp, win, gcm, &gcv);

	gcm = GCForeground | GCFunction | GCFont;
	fsp = getXResFont ("moonsFont");
	gcv.foreground = fg ^ bg;
	gcv.function = GXxor;
	gcv.font = fsp->fid;
	u_xgc = XCreateGC (dsp, win, gcm, &gcv);
}

/* draw all database objects in a small sky patch about the given center.
 * get field stars too if enabled and we have moved enough.
 * save objects and screen locs in the global screenobj array for picking.
 * this is used to draw the backgrounds for the planet closeups.
 * Based on work by: Dan Bruton <WDB3926@acs.tamu.edu>
@param win;		 window to draw on 
@param w, h;		 window size 
@param fmag;		 faintest magnitude to display 
@param ra0, dec0;	 center of patch, rads 
@param scale;		 rads per pixel 
@param rad;		 maximum radius to draw away from ra0/dec0, rads 
@param fliptb, fliplr;	 flip direction; default is S up E right 
 */
static void
sky_background (Drawable win, unsigned w, unsigned h, int fmag, double ra0,double dec0,double scale,double rad,int fliptb,int fliplr)
{
	static int before;
	double cdec0 = cos(dec0);
	DBScan dbs;
	Obj *op;
	double hfov = w * scale;
	double vfov = h * scale;

	if (!before && pref_get(PREF_EQUATORIAL) == PREF_GEO) {
	    xe_msg (1,
		"Equatorial preference should probably be set to Topocentric");
	    before = 1;
	}

        /* update field star list */
	um_loadfs (ra0, dec0);

	/* scan the database and draw whatever is near */
	for (db_scaninit(&dbs, ALLM, fstars, nfstars);
					    (op = db_scan (&dbs)) != NULL; ) {
	    double dra, ddec;
	    GC gc;
	    int dx, dy, x, y;
	    int diam;

	    if (is_planet (op, URANUS)) {
		/* we draw it elsewhere */
		continue;
	    }

	    db_update (op);

	    /* find size, in pixels. */
	    diam = magdiam (fmag, 1, scale, get_mag(op),
						degrad(op->s_size/3600.0));
	    if (diam <= 0)
		continue;

	    /* find x/y location if it's in the general area */
	    dra = op->s_ra - ra0;	/* + E */
	    ddec = dec0 - op->s_dec;	/* + S */
	    if (fabs(ddec) > rad || delra(dra)*cdec0 > rad)
		continue;
	    dx = (int)(dra/scale);
	    dy = (int)(ddec/scale);
	    x = fliplr ? (int)w/2-dx : (int)w/2+dx;
	    y = fliptb ? (int)h/2+dy : (int)h/2-dy;

	    /* pick a gc */
	    obj_pickgc(op, toplevel_w, &gc);

	    /* draw 'er */
	    sv_draw_obj_x (XtD, win, gc, op, x, y, diam, 0, fliptb, !fliplr, 0, 1, dec0, ra0, vfov, hfov, w, h);

	    /* save 'er */
	    screenobj[SO_MAIN].v.push_back (ScreenObj{*op, x, y});
	}

	sv_draw_obj (XtD, win, (GC)0, NULL, 0, 0, 0, 0);	/* flush */
}

/* load field stars around the given location, unless current set is
 * already close enough.
 */
static void
um_loadfs (double ra, double dec)
{
	Now *np = mm_get_now();

	if (fstars && fabs(dec-fsdec)<FSMOVE && cos(dec)*delra(ra-fsra)<FSMOVE)
	    return;

	if (fstars) {
	    free ((void *)fstars);
	    fstars = NULL;
	    nfstars = 0;
	}

        nfstars = fs_fetch (np, ra, dec, FSFOV, FSMAG, &fstars);

	if (nfstars > 0) {
            xe_msg (0, "Uranus View added %d field stars", nfstars);
	    fsdec = dec;
	    fsra = ra;
	}
}

