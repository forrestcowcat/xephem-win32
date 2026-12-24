/* code to manage the stuff on the "jupiter" menu.
 */

#include <iterator>
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <math.h>
#include <unistd.h>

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
 * [patched] 14: the lists are filled while data/jupview.cpp's drawing is played back.
 */
typedef PickObj ScreenObj;
typedef enum {
    SO_MAIN = MV_SO_MAIN, SO_SHADOW = MV_SO_SHADOW, SO_TOP = MV_SO_TOP, SO_N = MV_SO_N
} SOIdx;
static PickList screenobj[SO_N];

static void jm_create_shell_w (void);
static void jm_create_tvform_w (void);
static void jm_create_jsform_w (void);
static void jm_set_buttons (int whether);
static void jm_sstats_close_cb (Widget w, XtPointer client, XtPointer call);
static void jm_sstats_cb (Widget w, XtPointer client, XtPointer call);
static void jm_option_cb (Widget w, XtPointer client, XtPointer call);
static void jm_cpdmapping_cb (Widget w, XtPointer client, XtPointer call);
static void jm_scale_cb (Widget w, XtPointer client, XtPointer call);
static void jm_activate_cb (Widget w, XtPointer client, XtPointer call);
static int jm_ano (double *latp, double *longp, int *xp, int *yp, int w2x,
    int arg);
static void jt_unmap_cb (Widget w, XtPointer client, XtPointer call);
static void jt_map_cb (Widget w, XtPointer client, XtPointer call);
static void jt_track_size (void);
static void jt_da_exp_cb (Widget w, XtPointer client, XtPointer call);
static int jt_ano (double *latp, double *longp, int *xp, int *yp, int w2x,
    int arg);
static void jm_popdown_cb (Widget w, XtPointer client, XtPointer call);
static void jm_close_cb (Widget w, XtPointer client, XtPointer call);
static void jm_mloop_cb (Widget w, XtPointer client, XtPointer call);
static void jm_anim_cb (Widget w, XtPointer client, XtPointer call);
static void jm_da_exp_cb (Widget w, XtPointer client, XtPointer call);
static void jm_da_input_cb (Widget w, XtPointer client, XtPointer call);
static void jm_create_popup (void);
static void jm_fill_popup (ScreenObj *sop, int justname);
static void jm_help_cb (Widget w, XtPointer client, XtPointer call);
static void jm_helpon_cb (Widget w, XtPointer client, XtPointer call);
static void jm_goto_cb (Widget w, XtPointer client, XtPointer call);
static void jm_print_cb (Widget w, XtPointer client, XtPointer call);
static void jm_print (void);
static void jm_ps_annotate (Now *np);
static void jm_grsl_cb (Widget w, XtPointer client, XtPointer call);
static void make_gcs (void);
static ScreenObj *close_screenobj (SOIdx, int x, int y);
static void jm_draw_map (Widget w, Obj *jop, double jupsize, double cmlII,
    MoonData md[J_NMOONS]);


static void sky_background (Drawable win, unsigned w, unsigned h, int fmag,
    double ra0, double dec0, double scale, double rad, int fliptb, int fliplr);

static Widget jupshell_w;	/* main shell */
static Widget jsform_w;		/* statistics form */
static Widget jmframe_w;	/* main frame */
static Widget jtform_w;		/* top-view form */
static Widget jtframe_w;	/* top-view frame */
static Widget jda_w;		/* main drawing area */
static Widget jtda_w;		/* top-view drawing area */
static Widget cmlI_w, cmlII_w;	/* labels for displaying GRS coords */
static Widget scale_w;		/* size scale */
static Widget limmag_w;		/* limiting magnitude scale */
static Widget dt_w;		/* main date/time stamp widget */
static Widget sdt_w;		/* statistics date/time stamp widget */
static Widget skybkg_w;		/* toggle for controlling sky background */
static Widget topview_w;	/* toggle for controlling top view */
static Widget tel_w;		/* PB to send position to telescope */
static Widget grsl_w;		/* TF of GRS Sys II longitude, degrees */
static Pixmap jm_pm;		/* main pixmap */
static Pixmap jt_pm;		/* top-view pixmap */
static GC j_fgc, j_bgc, j_xgc;	/* various colors and operators */
static XFontStruct *j_fs;	/* font for labels */
static int j_cw, j_ch;		/* size of label font */
static int jm_selecting;	/* set while our fields are being selected */
static int brmoons;		/* whether we want to brightten the moons */
static int tags;		/* whether we want tags on the drawing */
static int flip_tb;		/* whether we want to flip top/bottom */
static int flip_lr;		/* whether we want to flip left/right */
static int skybkg;		/* whether we want sky background */
static int topview;		/* whether we want the top view */

static Widget jmpu_w;		/* main popup */
static Widget jmpu_name_w;	/* popup name label */
static Widget jmpu_ra_w;	/* popup RA label */
static Widget jmpu_dec_w;	/* popup Dec label */
static Widget jmpu_mag_w;	/* popup Mag label */

#define	MOVIE_STEPSZ	0.25	/* movie step size, hours */

/* field star support */
static ObjF *fstars;		/* malloced list of field stars, or NULL */
static int nfstars;		/* number of entries in fstars[] */
static double fsdec, fsra;	/* location when field stars were loaded */
#define	FSFOV	degrad(1.0)	/* size of FOV to fetch, rads */
#define	FSMAG	20.0		/* limiting mag for fetch */
#define	FSMOVE	degrad(.2)	/* reload when jup has moved this far, rads */
static void jm_loadfs (double ra, double dec);

enum {CEV, CSV, CPS, CTR, CX, CY, CZ, CRA, CDEC, CMAG, CNum};  /* j_w col idx */
static Widget j_w[J_NMOONS][CNum];/* the data display widgets */

static char jupcategory[] = "Jupiter";		/* Save category */

/* info about the gif we use to morph an image */
static char jmapbasenm[] = "jupitermap.gif";	/* base file name */
static XColor jmapxcols[256];			/* pixels and colors */
static unsigned char *jmappix;			/* malloced wxh of gif pixels */
static Pixel jbg_p;				/* background color */

static double pole_ra, pole_dec;

/* called when the jupiter menu is activated via the main menu pulldown.
 * if never called before, create and manage all the widgets as a child of a
 * form. otherwise, just get out there and do it!
 */
void
jm_manage ()
{
	if (!jupshell_w) {
	    jm_create_shell_w();
	    jm_create_jsform_w();
	    jm_create_tvform_w();
	    make_gcs();
	}
	
	XtPopup (jupshell_w, XtGrabNone);
	set_something (jupshell_w, XmNiconic, (XtArgVal)False);
	jm_set_buttons(jm_selecting);

	/* register we are now up */
	setXRes (jm_viewupres(), "1");
}

/* called to recompute and fill in values for the jupiter menu.
 * don't bother if it doesn't exist or is unmanaged now or no one is logging.
 */
void
jm_update (Now * np, int how_much)
{
	static char fmt[] = "%7.3f";
	Obj *eop = db_basic (SUN);
	Obj *jop = db_basic (JUPITER);
	MoonData md[J_NMOONS];
	char *dir, buf[1024];
	int wantstats;
	double cmlI, cmlII;
	double jupsize;
	int i;

	/* see if we should bother */
	if (!jupshell_w)
	    return;
	wantstats = XtIsManaged(jsform_w) || any_ison() || how_much;
	if (!isUp(jupshell_w) && !wantstats)
	    return;

	watch_cursor (1);

        /* compute md[0].x/y/z/mag/ra/dec and md[1..NM-1].x/y/z/mag info */
	sprintf (buf, "%s/auxil", getShareDir());
	dir = expand_home (buf);
        jupiter_data (mjd, dir, eop, jop, &jupsize, &cmlI, &cmlII, &pole_ra,
								&pole_dec, md);

	if (wantstats) {
	    for (i = 0; i < J_NMOONS; i++) {
		if (i > 0) {
		    f_double (j_w[i][CEV], "%1.0f", (double)md[i].evis);
		    f_double (j_w[i][CSV], "%1.0f", (double)md[i].svis);
		    f_double (j_w[i][CPS], "%1.0f", (double)md[i].pshad);
		    f_double (j_w[i][CTR], "%1.0f", (double)md[i].trans);
		    f_double (j_w[i][CX], fmt, md[i].x);
		    f_double (j_w[i][CY], fmt, md[i].y);
		    f_double (j_w[i][CZ], fmt, md[i].z);
		}
		f_double (j_w[i][CMAG], "%4.1f", md[i].mag);
		f_ra (j_w[i][CRA], md[i].ra);
		f_prdec (j_w[i][CDEC], md[i].dec);
	    }

	    f_double (cmlI_w, fmt, raddeg(cmlI));
	    f_double (cmlII_w, fmt, raddeg(cmlII));
	    timestamp (np, sdt_w);
	}

	if (isUp(jupshell_w)) {
	    jm_draw_map (jda_w, jop, jupsize, cmlII, md);
	    timestamp (np, dt_w);
	}

	watch_cursor (0);
}

/* called when basic resources change.
 * rebuild and redraw.
 */
void
jm_newres()
{
	if (!jupshell_w)
	    return;
	make_gcs ();
	jm_update (mm_get_now(), 1);
}

/* called when the database has changed.
 * if we are drawing background, we'd best redraw everything.
 */
/* ARGSUSED */
void
jm_newdb (int appended)
{
	if (skybkg)
	    jm_update (mm_get_now(), 1);
}

int
jm_ison()
{
	return (isUp(jupshell_w));
}

/* called by other menus as they want to hear from our buttons or not.
 * the "on"s and "off"s stack - only really redo the buttons if it's the
 * first on or the last off.
@param whether;	whether setting up for plotting or for not plotting 
 */
void
jm_selection_mode (int whether)
{
	if (whether)
	    jm_selecting++;
	else if (jm_selecting > 0)
	    --jm_selecting;

	if (jupshell_w)
	    if ((whether && jm_selecting == 1)     /* first one to want on */
		|| (!whether && jm_selecting == 0) /* last one to want off */)
		jm_set_buttons (whether);
}

/* called to put up or remove the watch cursor.  */
void
jm_cursor (Cursor c)
{
	Window win;

	if (jupshell_w && (win = XtWindow(jupshell_w)) != 0) {
	    Display *dsp = XtDisplay(jupshell_w);
	    if (c)
		XDefineCursor (dsp, win, c);
	    else
		XUndefineCursor (dsp, win);
	}

	if (jsform_w && (win = XtWindow(jsform_w)) != 0) {
	    Display *dsp = XtDisplay(jsform_w);
	    if (c)
		XDefineCursor (dsp, win, c);
	    else
		XUndefineCursor (dsp, win);
	}

	if (jtform_w && (win = XtWindow(jtform_w)) != 0) {
	    Display *dsp = XtDisplay(jtform_w);
	    if (c)
		XDefineCursor (dsp, win, c);
	    else
		XUndefineCursor (dsp, win);
	}
}

/* return the name of the resource containing whether this view is up */
const char *
jm_viewupres()
{
	return ("JupViewUp");
}

/* create the main shell */
static void
jm_create_shell_w()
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
	    {"Intro...",	"Jupiter"},
	    {"on Mouse...",	"Jupiter_mouse"},
	    {"on Control...",	"Jupiter_control"},
	    {"on View...",	"Jupiter_view"},
	};
	Widget w;
	Widget mb_w, pd_w, cb_w;
	Widget jupform_w;
	XmString str;
	Arg args[20];
	int n;
	int i;

	/* create shell and form */
	n = 0;
	XtSetArg (args[n], XmNtitle, "xephem Jupiter view"); n++;
	XtSetArg (args[n], XmNcolormap, xe_cm); n++;
	XtSetArg (args[n], XmNiconName, "Jupiter"); n++;
	XtSetArg (args[n], XmNdeleteResponse, XmUNMAP); n++;
	jupshell_w = XtCreatePopupShell ("Jupiter", topLevelShellWidgetClass,
							toplevel_w, args, n);
	setup_icon (jupshell_w);
	set_something (jupshell_w, XmNcolormap, (XtArgVal)xe_cm);
	XtAddCallback (jupshell_w, XmNpopdownCallback, jm_popdown_cb, 0);
	sr_reg (jupshell_w, "XEphem*Jupiter.width", jupcategory, 0);
	sr_reg (jupshell_w, "XEphem*Jupiter.height", jupcategory, 0);
	sr_reg (jupshell_w, "XEphem*Jupiter.x", jupcategory, 0);
	sr_reg (jupshell_w, "XEphem*Jupiter.y", jupcategory, 0);
	sr_reg (NULL, jm_viewupres(), jupcategory, 0);

	n = 0;
	jupform_w = XmCreateForm (jupshell_w, motif_str("JupiterF"), args, n);
	XtAddCallback (jupform_w, XmNhelpCallback, jm_help_cb, 0);
	XtManageChild (jupform_w);

	/* create the menu bar across the top */

	n = 0;
	XtSetArg (args[n], XmNtopAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNrightAttachment, XmATTACH_FORM); n++;
	mb_w = XmCreateMenuBar (jupform_w, motif_str("MB"), args, n);
	XtManageChild (mb_w);

	/* make the Control pulldown */

	n = 0;
	pd_w = XmCreatePulldownMenu (mb_w, motif_str("ControlPD"), args, n);
	XtAddCallback (pd_w, XmNmapCallback, jm_cpdmapping_cb, NULL);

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
	    XtAddCallback (w, XmNactivateCallback, jm_print_cb, 0);
	    wtip (w, "Print front view and detail table");
	    XtManageChild (w);

	    /* add the "User annot... " push button */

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
	    XtAddCallback (tel_w, XmNactivateCallback, jm_goto_cb, 0);
	    wtip (tel_w, "Send position to external application");
	    XtManageChild (tel_w);

	    /* add the "movie" push button */

	    n = 0;
	    w = XmCreatePushButton (pd_w, motif_str("Anim"), args, n);
	    set_xmstring (w, XmNlabelString, "Animation demo");
	    XtAddCallback (w, XmNactivateCallback, jm_anim_cb, 0);
	    wtip (w, "Start/Stop a fun time-lapse animation");
	    XtManageChild (w);

	    /* add the "Movie loop ... " push button */

	    n = 0;
	    n += ml_addacc (args, n);
	    w = XmCreatePushButton (pd_w, motif_str("ML"), args, n);
	    set_xmstring (w, XmNlabelString, "Add to movie...");
	    XtAddCallback (w, XmNactivateCallback, jm_mloop_cb, 0);
	    wtip (w, "Add this scene to the movie loop");
	    XtManageChild (w);

	    /* add the "close" push button beneath a separator */

	    n = 0;
	    w = XmCreateSeparator (pd_w, motif_str("Sep"), args, n);
	    XtManageChild (w);

	    n = 0;
	    w = XmCreatePushButton (pd_w, motif_str("Close"), args, n);
	    XtAddCallback (w, XmNactivateCallback, jm_close_cb, 0);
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
		w = XmCreateToggleButton (pd_w, motif_str(op->name ? op->name : "JMTB"),
								    args, n);
		XtAddCallback (w, XmNvalueChangedCallback, jm_option_cb, 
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
		    sr_reg (w, NULL, jupcategory, 1);
	    }

	    /* add a separator */

	    n = 0;
	    w = XmCreateSeparator (pd_w, motif_str("Sep"), args, n);
	    XtManageChild (w);

	    /* add the More Info control */

	    n = 0;
	    w = XmCreatePushButton (pd_w, motif_str("Stats"), args, n);
	    set_xmstring (w, XmNlabelString, "More info...");
	    XtAddCallback (w, XmNactivateCallback, jm_sstats_cb, NULL);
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
		XtAddCallback (w, XmNactivateCallback, jm_helpon_cb,
							(XtPointer)(hp->key));
		XtManageChild (w);
		XmStringFree(str);
	    }

	/* make the date/time stamp label */

	n = 0;
	XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNrightAttachment, XmATTACH_FORM); n++;
	dt_w = XmCreateLabel (jupform_w, motif_str("DateStamp"), args, n);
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
	scale_w = XmCreateScale (jupform_w, motif_str("Scale"), args, n);
	XtAddCallback (scale_w, XmNdragCallback, jm_scale_cb, 0);
	XtAddCallback (scale_w, XmNvalueChangedCallback, jm_scale_cb, 0);
	wtip (scale_w, "Zoom in and out");
	XtManageChild (scale_w);
	sr_reg (scale_w, NULL, jupcategory, 0);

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
	limmag_w = XmCreateScale (jupform_w, motif_str("LimMag"), args, n);
	XtAddCallback (limmag_w, XmNdragCallback, jm_scale_cb, 0);
	XtAddCallback (limmag_w, XmNvalueChangedCallback, jm_scale_cb, 0);
	wtip (limmag_w, "Adjust the brightness and limiting magnitude");
	XtManageChild (limmag_w);
	sr_reg (limmag_w, NULL, jupcategory, 0);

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
	jmframe_w = XmCreateFrame (jupform_w, motif_str("JupFrame"), args, n);
	XtManageChild (jmframe_w);

	    /* make a drawing area for drawing the little map */

	    n = 0;
	    jda_w = XmCreateDrawingArea (jmframe_w, "JupiterMap", args, n);
	    gfx_view (jda_w, 0);		/* [patched] 58 */
	    XtAddCallback (jda_w, XmNexposeCallback, jm_da_exp_cb, 0);
	    XtAddCallback (jda_w, XmNinputCallback, jm_da_input_cb, 
	    						(XtPointer)(intptr_t)SO_MAIN);
	    XtManageChild (jda_w);

	/* build the popup now: Motif only keeps it up after a quick click if it
	 * knew the menu before the button went down, so a menu built by the first
	 * right-click vanished at once. requested by Forrest Cowcat.
	 */
	if (!jmpu_w)
	    jm_create_popup();
}

/* make the statistics form dialog */
static void
jm_create_jsform_w()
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
		"Jupiter radii towards Earth from planetary center"},
	    {CRA,   0,  "RA",         "RA",
		"Right Ascension (to Main's settings)"},
	    {CDEC,  0, "Dec",        "Dec",
		"Declination (to Main's settings)"},
	    {CMAG,  0, "Mag",        "Mag",
		"Apparent visual magnitude"},
	};
	MoonData md[J_NMOONS];
	Widget w;
	Widget rc_w, title_w, sep_w;
	Arg args[20];
	int n;
	int i;

	/* just get moon names */
	jupiter_data (0.0, NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL, md);

	/* create form */
	n = 0;
	XtSetArg (args[n], XmNautoUnmanage, False); n++;
	XtSetArg (args[n], XmNresizePolicy, XmRESIZE_ANY); n++;
	XtSetArg (args[n], XmNverticalSpacing, 5); n++;
	XtSetArg (args[n], XmNcolormap, xe_cm); n++;
	XtSetArg (args[n], XmNdefaultPosition, False); n++;
	jsform_w = XmCreateFormDialog (jupshell_w, motif_str("JupiterStats"), args, n);
	set_something (jsform_w, XmNcolormap, (XtArgVal)xe_cm);
	sr_reg (XtParent(jsform_w),"XEphem*JupiterStats.x",jupcategory,0);
	sr_reg (XtParent(jsform_w),"XEphem*JupiterStats.y",jupcategory,0);

	/* set some stuff in the parent DialogShell.
	 * setting XmNdialogTitle in the Form didn't work..
	 */
	n = 0;
	XtSetArg (args[n], XmNtitle, "xephem Jupiter info"); n++;
	XtSetValues (XtParent(jsform_w), args, n);

	/* make CML title label */

	n = 0;
	XtSetArg (args[n], XmNtopAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNrightAttachment, XmATTACH_FORM); n++;
	title_w = XmCreateLabel (jsform_w, motif_str("JupTL"), args, n);
	XtManageChild (title_w);
	set_xmstring (title_w, XmNlabelString,
					"Central Meridian Longitudes (degs):");

	/* make the Sys I r/c */

	n = 0;
	XtSetArg (args[n], XmNtopAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNtopWidget, title_w); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNorientation, XmHORIZONTAL); n++;
	XtSetArg (args[n], XmNpacking, XmPACK_COLUMN); n++;
	XtSetArg (args[n], XmNnumColumns, 1); n++;
	rc_w = XmCreateRowColumn (jsform_w, motif_str("IRC"), args, n);
	XtManageChild (rc_w);

	    n = 0;
	    w = XmCreateLabel (rc_w, motif_str("JupCMLIMsg"), args, n);
	    set_xmstring (w, XmNlabelString, "Sys I:");
	    XtManageChild (w);

	    n = 0;
	    XtSetArg (args[n], XmNuserData, "Jupiter.CMLI"); n++;
	    cmlI_w = XmCreatePushButton (rc_w, motif_str("JupCMLI"), args, n);
	    XtAddCallback (cmlI_w, XmNactivateCallback, jm_activate_cb, 0);
	    wtip (cmlI_w, "Longitude currently facing Earth, in system I coordinates");
	    XtManageChild (cmlI_w);

	/* make the Sys II r/c */

	n = 0;
	XtSetArg (args[n], XmNtopAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNtopWidget, title_w); n++;
	XtSetArg (args[n], XmNrightAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNorientation, XmHORIZONTAL); n++;
	XtSetArg (args[n], XmNpacking, XmPACK_COLUMN); n++;
	XtSetArg (args[n], XmNnumColumns, 1); n++;
	rc_w = XmCreateRowColumn (jsform_w, motif_str("IIRC"), args, n);
	XtManageChild (rc_w);

	    n = 0;
	    w = XmCreateLabel (rc_w, motif_str("JupCMLIIMsg"), args, n);
	    set_xmstring (w, XmNlabelString, "Sys II:");
	    XtManageChild (w);

	    n = 0;
	    XtSetArg (args[n], XmNuserData, "Jupiter.CMLII"); n++;
	    cmlII_w = XmCreatePushButton (rc_w, motif_str("JupCMLII"), args, n);
	    XtAddCallback (cmlII_w, XmNactivateCallback, jm_activate_cb, 0);
	    wtip (cmlII_w, "Longitude currently facing Earth, in system II coordinates");
	    XtManageChild (cmlII_w);

	/* make the GRS/CML prompt and TF */

	n = 0;
	XtSetArg (args[n], XmNtopAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNtopWidget, rc_w); n++;
	XtSetArg (args[n], XmNtopOffset, 5); n++;
	XtSetArg (args[n], XmNrightAttachment, XmATTACH_POSITION); n++;
	XtSetArg (args[n], XmNrightPosition, 48); n++;
	w = XmCreateLabel (jsform_w, motif_str("GRSCMLL"), args, n);
	XtManageChild (w);
	set_xmstring (w, XmNlabelString, "GRS Sys II Long:");

	n = 0;
	XtSetArg (args[n], XmNtopAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNtopWidget, rc_w); n++;
	XtSetArg (args[n], XmNtopOffset, 5); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_POSITION); n++;
	XtSetArg (args[n], XmNleftPosition, 52); n++;
	XtSetArg (args[n], XmNcolumns, 10); n++;
	grsl_w = XmCreateTextField (jsform_w, motif_str("GRSSysIILong"), args, n);
	XtAddCallback (grsl_w, XmNactivateCallback, jm_grsl_cb, NULL);
	XtManageChild (grsl_w);
	sr_reg (grsl_w, NULL, jupcategory, 1);

	/* make table title label */

	n = 0;
	XtSetArg (args[n], XmNtopAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNtopWidget, grsl_w); n++;
	XtSetArg (args[n], XmNtopOffset, 10); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNrightAttachment, XmATTACH_FORM); n++;
	title_w = XmCreateLabel (jsform_w, motif_str("JupML"), args, n);
	XtManageChild (title_w);
	set_xmstring (title_w, XmNlabelString,"Moon Positions (Jupiter radii)");

	/* make the moon table, one column at a time */

	/* moon designator column */

	n = 0;
	XtSetArg (args[n], XmNtopAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNtopWidget, title_w); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNentryAlignment, XmALIGNMENT_BEGINNING); n++;
	XtSetArg (args[n], XmNisAligned, True); n++;
	rc_w = XmCreateRowColumn (jsform_w, motif_str("JupDes"), args, n);
	XtManageChild (rc_w);

	    n = 0;
	    w = XmCreateLabel (rc_w, motif_str("TL"), args, n);
	    set_xmstring (w, XmNlabelString, "Tag");
	    wtip (w, "Roman Numeral sequence designation of moon");
	    XtManageChild (w);

	    for (i = 0; i < J_NMOONS; i++) {
		const char *tag = md[i].tag;

		n = 0;
		w = XmCreatePushButton (rc_w, motif_str("JupTag"), args, n); /*PB for sz */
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
	rc_w = XmCreateRowColumn (jsform_w, motif_str("JupName"), args, n);
	XtManageChild (rc_w);

	    n = 0;
	    w = XmCreateLabel (rc_w, motif_str("NL"), args, n);
	    set_xmstring (w, XmNlabelString, "Name");
	    wtip (w, "Common name of body");
	    XtManageChild (w);

	    for (i = 0; i < J_NMOONS; i++) {
		n = 0;
		w = XmCreatePushButton (rc_w, motif_str("JupName"), args, n); /*PB for sz*/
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
	    rc_w = XmCreateRowColumn (jsform_w, motif_str("JMIRC"), args, n);
	    XtManageChild (rc_w);

	    n = 0;
	    w = XmCreateLabel (rc_w, motif_str("JupLab"), args, n);
	    set_xmstring (w, XmNlabelString, mp->collabel);
	    if (mp->tip)
		wtip (w, mp->tip);
	    XtManageChild (w);

	    for (j = 0; j < J_NMOONS; j++) {
		if (!mp->moononly || j > 0) {
		    char *sel;

		    sel = XtMalloc ((Cardinal)(strlen(md[j].full) + strlen(mp->suffix)+2));
		    (void) sprintf (sel, "%s.%s", md[j].full, mp->suffix);

		    n = 0;
		    XtSetArg (args[n], XmNuserData, sel); n++;
		    w = XmCreatePushButton(rc_w, motif_str("JupPB"), args, n);
		    XtAddCallback(w, XmNactivateCallback, jm_activate_cb, 0);
		    j_w[j][mp->col] = w;
		} else {
		    n = 0;
		    w = XmCreateLabel(rc_w, motif_str("JupPB"), args, n);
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
	sep_w = XmCreateSeparator (jsform_w, motif_str("Sep1"), args, n);
	XtManageChild (sep_w);

	/* make a date/time stamp */

	n = 0;
	XtSetArg (args[n], XmNtopAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNtopWidget, sep_w); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNrightAttachment, XmATTACH_FORM); n++;
	sdt_w = XmCreateLabel (jsform_w, motif_str("JDateStamp"), args, n);
	wtip (sdt_w, "Date and Time for which data are computed");
	XtManageChild (sdt_w);

	/* make a separator */

	n = 0;
	XtSetArg (args[n], XmNtopAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNtopWidget, sdt_w); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNrightAttachment, XmATTACH_FORM); n++;
	sep_w = XmCreateSeparator (jsform_w, motif_str("Sep2"), args, n);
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
	w = XmCreatePushButton (jsform_w, motif_str("Close"), args, n);
	XtAddCallback (w, XmNactivateCallback, jm_sstats_close_cb, 0);
	wtip (w, "Close this dialog");
	XtManageChild (w);
}

/* create jtform_w, the top view dialog */
static void
jm_create_tvform_w()
{
	Arg args[20];
	int n;

	/* create form */
	n = 0;
	XtSetArg (args[n], XmNautoUnmanage, False); n++;
	XtSetArg (args[n], XmNdefaultPosition, False); n++;
	XtSetArg (args[n], XmNcolormap, xe_cm); n++;
	jtform_w = XmCreateFormDialog (jupshell_w, motif_str("JupiterTV"), args, n);
	set_something (jtform_w, XmNcolormap, (XtArgVal)xe_cm);
	XtAddCallback (jtform_w, XmNunmapCallback, jt_unmap_cb, 0);
	XtAddCallback (jtform_w, XmNmapCallback, jt_map_cb, NULL);

	/* set some stuff in the parent DialogShell.
	 * setting XmNdialogTitle in the Form didn't work..
	 */
	n = 0;
	XtSetArg (args[n], XmNtitle, "xephem Jupiter top view"); n++;
	XtSetValues (XtParent(jtform_w), args, n);

	/* fill with a drawing area in a frame */

	n = 0;
	XtSetArg (args[n], XmNtopAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNrightAttachment, XmATTACH_FORM); n++;
	jtframe_w = XmCreateFrame (jtform_w, motif_str("JTVF"), args, n);
	XtManageChild (jtframe_w);

	    n = 0;
	    jtda_w = XmCreateDrawingArea (jtframe_w, "JupiterTop", args, n);
	    XtAddCallback (jtda_w, XmNexposeCallback, jt_da_exp_cb, NULL);
	    XtAddCallback (jtda_w, XmNinputCallback, jm_da_input_cb, 
							(XtPointer)(intptr_t)SO_TOP);
	    XtManageChild (jtda_w);
}

/* go through all the buttons pickable for plotting and set whether they
 * should appear to look like buttons or just flat labels.
@param whether;	whether setting up for plotting or for not plotting 
 */
static void
jm_set_buttons (int whether)
{
	int i, j;

	for (i = 0; i < J_NMOONS; i++)
	    for (j = 0; j < CNum; j++)
		if (j_w[i][j])
		    buttonAsButton (j_w[i][j], whether);

	buttonAsButton (cmlI_w, whether);
	buttonAsButton (cmlII_w, whether);
}

/* callback when the ENTER key is typed on the GRS Long TF */
/* ARGSUSED */
static void
jm_grsl_cb (Widget w, XtPointer client, XtPointer call)
{
	jm_update (mm_get_now(), 1);
}

/* callback when the Close button is activated on the stats menu */
/* ARGSUSED */
static void
jm_sstats_close_cb (Widget w, XtPointer client, XtPointer call)
{
	XtUnmanageChild (jsform_w);
}

/* callback when the More Info button is activated */
/* ARGSUSED */
static void
jm_sstats_cb (Widget w, XtPointer client, XtPointer call)
{
	XtManageChild (jsform_w);
	jm_set_buttons(jm_selecting);
}

/* callback when the control menu is becoming visible 
 */
/* ARGSUSED */
static void
jm_cpdmapping_cb (Widget w, XtPointer client, XtPointer call)
{
	XtSetSensitive (tel_w, telIsOn());
}

/* callback from any of the option buttons.
 * client points to global flag to set; some don't have any.
 * in any case then just redraw everything.
 */
/* ARGSUSED */
static void
jm_option_cb (Widget w, XtPointer client, XtPointer call)
{
	if (client) {
	    int *flagp = (int *)client;
	    *flagp = XmToggleButtonGetState(w);
	    if (flagp == &topview) {
		if (topview) {
		    if (!jtform_w)
			jm_create_tvform_w();
		    XtManageChild (jtform_w);
		} else
		    XtUnmanageChild (jtform_w);
	    }
	}

	jm_update (mm_get_now(), 1);
}

/* callback from the scales changing.
 * just redraw everything.
 */
/* ARGSUSED */
static void
jm_scale_cb (Widget w, XtPointer client, XtPointer call)
{
	jm_update (mm_get_now(), 1);
}

/* callback from any of the data menu buttons being activated.
 */
/* ARGSUSED */
static void
jm_activate_cb (Widget w, XtPointer client, XtPointer call)
{
	if (jm_selecting) {
	    char *name;
	    get_something (w, XmNuserData, (XtArgVal)&name);
	    register_selection (name);
	}
}

/* callback from either expose or resize of the topview.
 */
/* ARGSUSED */
static void
jt_da_exp_cb (Widget w, XtPointer client, XtPointer call)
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
	    printf ("Unexpected jupform_w event. type=%d\n", c->reason);
	    abort();
	}

        XGetGeometry(dsp, win, &root, &x, &y, &nx, &ny, &bw, &d);
	if (!jt_pm || (int)nx != last_nx || (int)ny != last_ny) {
	    if (jt_pm)
		XFreePixmap (dsp, jt_pm);
	    jt_pm = XCreatePixmap (dsp, win, nx, ny, d);
	    last_nx = nx;
	    last_ny = ny;
	    jt_track_size();
	    jm_update (mm_get_now(), 1);
	} else
	    XCopyArea (dsp, jt_pm, win, j_fgc, 0, 0, nx, ny, 0, 0);
}

/* called whenever the topview scene is mapped. */
/* ARGSUSED */
static void
jt_map_cb (Widget w, XtPointer client, XtPointer call)
{
	jt_track_size();
}

/* set the width of the topview DrawingArea the same as the main window's.
 * we also try to center it just above, but it doesn't always work.
 */
static void
jt_track_size()
{
	Dimension w, h;
	Position mfx, mfy, mdx, mdy;
	Position sdy;
	Arg args[20];
	int n;

	/* set widths equal */
	n = 0;
	XtSetArg (args[n], XmNwidth, &w); n++;
	XtGetValues (jda_w, args, n);

	n = 0;
	XtSetArg (args[n], XmNwidth, w); n++;
	XtSetValues (jtda_w, args, n);

	n = 0;
	XtSetArg (args[n], XmNheight, &h); n++;
	XtGetValues (jtda_w, args, n);

	/* set locations -- allow for different stuff on top of drawingareas */
	n = 0;
	XtSetArg (args[n], XmNx, &mfx); n++;
	XtSetArg (args[n], XmNy, &mfy); n++;
	XtGetValues (jupshell_w, args, n);
	n = 0;
	XtSetArg (args[n], XmNx, &mdx); n++;
	XtSetArg (args[n], XmNy, &mdy); n++;
	XtGetValues (jmframe_w, args, n);
	n = 0;
	XtSetArg (args[n], XmNy, &sdy); n++;
	XtGetValues (jtframe_w, args, n);

	n = 0;
	XtSetArg (args[n], XmNx, mfx+mdx); n++;
	XtSetArg (args[n], XmNy, mfy - h - sdy - mdy - 20); n++;
	XtSetValues (jtform_w, args, n);
}

/* callback when topview dialog is unmapped */
/* ARGSUSED */
static void
jt_unmap_cb (Widget w, XtPointer client, XtPointer call)
{
	XmToggleButtonSetState (topview_w, False, True);
}

/* callback when main shell is popped down */
/* ARGSUSED */
static void
jm_popdown_cb (Widget w, XtPointer client, XtPointer call)
{
	XtUnmanageChild (jsform_w);
	XtUnmanageChild (jtform_w);

	/* free pixmap */
        if (jm_pm) {
	    XFreePixmap (XtDisplay(jda_w), jm_pm);
	    jm_pm = (Pixmap) 0;
	}

	/* free image info */
	if (jmappix) {
	    free ((char *)jmappix);
	    jmappix = 0;
	    freeXColors (XtD, xe_cm, jmapxcols, 256);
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
	setXRes (jm_viewupres(), "0");
}

/* callback from the main Close button */
/* ARGSUSED */
static void
jm_close_cb (Widget w, XtPointer client, XtPointer call)
{
	/* let popdown do all the work */
	XtPopdown (jupshell_w);
}

/* callback to add scene to the movie loop */
/* ARGSUSED */
static void
jm_mloop_cb (Widget w, XtPointer client, XtPointer call)
{
	ml_add (jm_pm, dt_w);
}

/* callback from the Movie button
 */
/* ARGSUSED */
static void
jm_anim_cb (Widget w, XtPointer client, XtPointer call)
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
jm_da_exp_cb (Widget w, XtPointer client, XtPointer call)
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
	    printf ("Unexpected jupform_w event. type=%d\n", c->reason);
	    abort();
	}

	XGetGeometry(dsp, win, &root, &x, &y, &nx, &ny, &bw, &d);
	if (!jm_pm || (int)nx != last_nx || (int)ny != last_ny) {
	    if (jm_pm)
		XFreePixmap (dsp, jm_pm);
	    jm_pm = XCreatePixmap (dsp, win, nx, ny, d);
	    last_nx = nx;
	    last_ny = ny;
	    if (topview)
		jt_track_size();
	    jm_update (mm_get_now(), 1);
	} else
	    XCopyArea (dsp, jm_pm, win, j_fgc, 0, 0, nx, ny, 0, 0);
}

/* callback from mouse or keyboard input over either drawing area.
 * client is one of SOIdx.
 */
/* ARGSUSED */
static void
jm_da_input_cb (Widget w, XtPointer client, XtPointer call)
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
	if (!sop && soidx == SO_MAIN) {
	    /* try shadows */
	    soidx = SO_SHADOW;
	    sop = close_screenobj (soidx, x, y);
	}
	if (!sop)
	    return;

	/* put info in popup, jmpu_w, creating it first if necessary  */
	if (!jmpu_w)
	    jm_create_popup();
	jm_fill_popup (sop, soidx == SO_SHADOW);

	/* put it on screen */
	XmMenuPosition (jmpu_w, (XButtonPressedEvent *)ev);
	XtManageChild (jmpu_w);
}

/* create the (unmanaged for now) popup menu in jmpu_w. */
static void
jm_create_popup()
{
	static Widget *puw[] = {
	    &jmpu_name_w,
	    &jmpu_ra_w,
	    &jmpu_dec_w,
	    &jmpu_mag_w,
	};
	Widget w;
	Arg args[20];
	int n;
	int i;

	n = 0;
	XtSetArg (args[n], XmNisAligned, True); n++;
	XtSetArg (args[n], XmNentryAlignment, XmALIGNMENT_CENTER); n++;
	jmpu_w = XmCreatePopupMenu (jda_w, motif_str("JupPU"), args, n);

	/* stack everything up in labels */
	for (i = 0; i < (int)XtNumber(puw); i++) {
	    n = 0;
	    w = XmCreateLabel (jmpu_w, motif_str("SPUL"), args, n);
	    XtManageChild (w);
	    *puw[i] = w;
	}
}

/* put up a popup at ev with info about sop */
static void
jm_fill_popup (ScreenObj * sop, int justname)
{
	char *name;
	double ra, dec, mag;
	char buf[64], buf2[128];

	name = sop->o.o_name;
	(void) sprintf (buf2, "%.*s", MAXNM, name);
	set_xmstring (jmpu_name_w, XmNlabelString, buf2);

	if (justname) {
	    XtUnmanageChild (jmpu_mag_w);
	    XtUnmanageChild (jmpu_ra_w);
	    XtUnmanageChild (jmpu_dec_w);
	} else {
	    mag = get_mag(&sop->o);
	    (void) sprintf (buf2, " Mag: %.3g", mag);
	    set_xmstring (jmpu_mag_w, XmNlabelString, buf2);
	    XtManageChild (jmpu_mag_w);

	    ra = sop->o.s_ra;
	    fs_ra (buf, ra);
	    (void) snprintf (buf2, std::size(buf2), "  RA: %s", buf);
	    set_xmstring (jmpu_ra_w, XmNlabelString, buf2);
	    XtManageChild (jmpu_ra_w);

	    dec = sop->o.s_dec;
	    fs_prdec (buf, dec);
	    (void) snprintf (buf2, std::size(buf2), " Dec: %s", buf);
	    set_xmstring (jmpu_dec_w, XmNlabelString, buf2);
	    XtManageChild (jmpu_dec_w);
	}
}

/* callback from the Help all button
 */
/* ARGSUSED */
static void
jm_help_cb (Widget w, XtPointer client, XtPointer call)
{
	static const char *msg[] = {
"This is a simple schematic depiction of Jupiter and its moons.",
};

	hlp_dialog ("Jupiter", msg, XtNumber(msg));
}

/* callback from a specific Help button.
 * client is a string to use with hlp_dialog().
 */
/* ARGSUSED */
static void
jm_helpon_cb (Widget w, XtPointer client, XtPointer call)
{
	hlp_dialog ((char *)client, NULL, 0);
}

/* callback from the goto control.
 */
/* ARGSUSED */
static void
jm_goto_cb (Widget w, XtPointer client, XtPointer call)
{
	Obj *op = db_basic (JUPITER);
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
jm_print_cb (Widget w, XtPointer client, XtPointer call)
{
	XPSAsk ("Jupiter", jm_print);
}

/* proceed to generate a postscript file.
 * call XPSClose() when finished.
 */
static void
jm_print ()
{
	Display *dsp = XtDisplay (jda_w);
	Now *np = mm_get_now();
	unsigned int w, h, bw, d;
	Window root;
	int x, y;

	if (!jm_ison()) {
	    xe_msg (1, "Jupiter must be open to save a file.");
	    XPSClose();
	    return;
	}

	watch_cursor(1);

	/* get size of the rendering area */
	XGetGeometry(dsp, jm_pm, &root, &x, &y, &w, &h, &bw, &d);

	/* draw in an area 6.5w x 6.5h centered 1in down from top */
	if (w >= h)
	    XPSXBegin (jm_pm, 0, 0, w, h, 1*72, 10*72, (int)(6.5*72));
	else {
	    int pw = (int)(72*6.5*w/h+.5);	/* width on paper when 6.5 hi */
	    XPSXBegin (jm_pm, 0, 0, w, h, (int)((8.5*72-pw)/2), 10*72, pw);
	}

	/* redraw */
	jm_update (np, 1);

	/* no more X captures */
	XPSXEnd();

	/* add some extra info */
	jm_ps_annotate (np);

	/* finished */
	XPSClose();

	watch_cursor(0);
}

static void
jm_ps_annotate (Now * np)
{
	char *bp = XmTextFieldGetString (grsl_w);

	pscap_jupiter (XPSOut(), np, mm_getsite(), atod(bp));
	XtFree (bp);
}

/* read the jupiter map gif.
 * harmless if called again.
 * return 0 if ok else -1.
 */
static int
jm_getgif(Display * dsp)
{
	unsigned char *gif;
	int ngif;
	char fn[256];
	char buf[256];
	int w, h;
	FILE *fp;

	/* benign if called again */
	if (jmappix)
	    return (0);

	/* read in the gif */
	sprintf (fn, "%s/auxil/%s",  getShareDir(), jmapbasenm);
	fp = fopenh (fn, "r");
	if (!fp) {
	    xe_msg (1, "%s:\n%s", fn, syserrstr());
	    return (-1);
	}
	if (fseek (fp, 0L, SEEK_END) < 0) {
	    xe_msg (1, "%s:\nCan not seek", jmapbasenm);
	    fclose (fp);
	    return (-1);
	}
	ngif = ftell (fp);
	gif = (unsigned char *) XtMalloc (ngif);
	rewind (fp);
	if (fread (gif, ngif, 1, fp) != 1) {
	    xe_msg (1, "%s:\n%s", jmapbasenm, syserrstr());
	    fclose (fp);
	    return (-1);
	}
	fclose (fp);

	/* explode */
	if (gif2X (dsp, xe_cm, gif, ngif, &w, &h, &jmappix,
						    jmapxcols, buf) < 0) {
	    XtFree ((char *)gif);
	    xe_msg (1, "%s:\n%s", jmapbasenm, buf);
	    return (-1);
	}

	if (w != JUP_MAPW || h != JUP_MAPH) {
	    XtFree ((char *)gif);
	    XtFree ((char *)jmappix);
	    xe_msg (1, "%s:\nincorrect file size", jmapbasenm);
	    return (-1);
	}

	return (0);
}

/* the GUI's steps in the drawing described by jup_describe() */
static void
jm_draw_hook (const DLOp &op, Drawable win, void *arg)
{
	unsigned *sz = (unsigned *)arg;		/* nx, ny, fmag */

	switch (op.hook) {
	case MV_HOOK_PSPIXMAP:
	    XPSPixmap (jm_pm, sz[0], sz[1], xe_cm, j_bgc, 1);
	    break;
	case MV_HOOK_SKYBKG:
	    sky_background(jm_pm, sz[0], sz[1], (int)sz[2], op.d[0], op.d[1],
			op.d[2], op.d[3], flip_tb, flip_lr);
	    break;
	case MV_HOOK_ANNOT:
	    if (win == jm_pm)
		ano_draw (jda_w, jm_pm, jm_ano, 0);
	    else
		ano_draw (jtda_w, jt_pm, jt_ano, 0);
	    break;
	}
}

/* given the loc of the moons, draw a nifty little picture.
 * also save resulting screen locs of everything in the screenobj array.
 * scale of the locations is in terms of jupiter radii == 1.
 * unflipped view is S up, E right.
 * planet itself is in md[0], moons in md[1..NM-1].
 *     +md[].x: East, jup radii
 *     +md[].y: South, jup radii
 *     +md[].z: in front, jup radii
 * [patched] 14: the drawing itself is data/jupview.cpp's jup_describe(); this plays it back.
 */
static void
jm_draw_map (Widget w, Obj * jop, double jupsize, double cmlII, MoonData md[J_NMOONS])
{
	Display *dsp = XtDisplay(w);
	Window win;
	Window root;
	int sv;
	int fmag;
	char *grslstr;
	int x, y;
	unsigned int nx, ny, bw, d;
	MoonViewIn in;
	DrawList mdl, tdl;
	GC gcs[3] = {j_fgc, j_bgc, j_xgc};
	unsigned long imgpix[256];
	unsigned hookarg[3];
	DLXTarget t;
	int i;

	/* first the main graphic */
	win = XtWindow (jda_w);

	XmScaleGetValue (limmag_w, &fmag);
	XmScaleGetValue (scale_w, &sv);

	/* get size */
	XGetGeometry(dsp, win, &root, &x, &y, &nx, &ny, &bw, &d);

	in.nx = nx;
	in.ny = ny;
	in.want_top = topview && jt_pm;		/* else let expose make new pixmap */
	in.tnx = in.tny = 0;
	if (in.want_top)
	    XGetGeometry(dsp, XtWindow (jtda_w), &root, &x, &y, &in.tnx, &in.tny, &bw, &d);
	in.sv = sv;
	in.fmag = fmag;
	grslstr = XmTextFieldGetString (grsl_w);
	in.grsl = atod(grslstr);
	XtFree (grslstr);
	in.flip_tb = flip_tb;
	in.flip_lr = flip_lr;
	in.brmoons = brmoons;
	in.tags = tags;
	in.skybkg = skybkg;
	in.font.cw = j_cw;
	in.font.ch = j_ch;
	in.font.ascent = j_fs->ascent;
	in.mappix = jm_getgif(dsp) < 0 ? NULL : jmappix;

	jup_describe (in, jop, jupsize, cmlII, pole_ra, pole_dec, md, mdl, tdl);

	for (i = 0; i < 256; i++)
	    imgpix[i] = jmapxcols[i].pixel;
	t.dsp = dsp;
	t.win = jm_pm;
	t.gcs = gcs;
	t.lists = screenobj;
	t.depth_w = jda_w;
	t.imgpix = imgpix;
	t.imgbg = jbg_p;
	t.hook = jm_draw_hook;
	t.hookarg = hookarg;
	hookarg[0] = nx;
	hookarg[1] = ny;
	hookarg[2] = (unsigned)fmag;
	dl_render (mdl, t);

	XCopyArea (dsp, jm_pm, win, j_fgc, 0, 0, nx, ny, 0, 0);

	/* then the top view, if desired */

	if (!in.want_top)
	    return;

	t.win = jt_pm;
	dl_render (tdl, t);

	XCopyArea (dsp, jt_pm, XtWindow (jtda_w), j_fgc, 0, 0, in.tnx, in.tny, 0, 0);
}

/* convert jupiter X/Y to/from X windows coords depending on w2x.
 * return whether visible.
 */
static int
jm_ano (double *jX, double *jY, int *xp, int *yp, int w2x, int arg)
{
	Display *dsp = XtDisplay (jda_w);
	Window win = XtWindow (jda_w);
	unsigned int nx, ny, bw, d;
	Window root;
	int x, y;
	int sv;

	XGetGeometry(dsp, win, &root, &x, &y, &nx, &ny, &bw, &d);
	XmScaleGetValue (scale_w, &sv);

	return (mv_main_xy (MV_JUPITER, nx, ny, sv, flip_tb, flip_lr, jX, jY, xp, yp, w2x));
}

/* convert jupiter X/Z to/from X windows coords depending on w2x.
 * return whether visible.
 */
static int
jt_ano (double *jX, double *jZ, int *xp, int *yp, int w2x, int arg)
{
	Display *dsp = XtDisplay (jtda_w);
	Window win = XtWindow (jtda_w);
	unsigned int nx, ny, bw, d;
	Window root;
	int x, y;
	int sv;

	XGetGeometry(dsp, win, &root, &x, &y, &nx, &ny, &bw, &d);
	XmScaleGetValue (scale_w, &sv);

	return (mv_top_xy (MV_JUPITER, nx, ny, sv, flip_lr, jX, jZ, xp, yp, w2x));
}

/* make the colors and GCs.
 * TODO: reclaim old stuff if called again.
 */
static void
make_gcs ()
{
	Display *dsp = XtDisplay(toplevel_w);
	Window win = XtWindow(toplevel_w);
	XFontStruct *fsp;
	XGCValues gcv;
	unsigned int gcm;
	Pixel fg;

	get_views_font (dsp, &j_fs);
	j_cw = j_fs->max_bounds.width;
	j_ch = j_fs->max_bounds.ascent + j_fs->max_bounds.descent;

	gcm = GCForeground | GCFont;
	get_color_resource (toplevel_w, "jupiterColor", &fg);
	gcv.foreground = fg;
	gcv.font = j_fs->fid;
	j_fgc = XCreateGC (dsp, win, gcm, &gcv);

	gcm = GCForeground;
	get_color_resource (toplevel_w, "JupiterBackground", &jbg_p);
	gcv.foreground = jbg_p;
	j_bgc = XCreateGC (dsp, win, gcm, &gcv);

	gcm = GCForeground | GCFunction | GCFont;
	fsp = getXResFont ("moonsFont");
	gcv.foreground = fg ^ jbg_p;
	gcv.function = GXxor;
	gcv.font = fsp->fid;
	j_xgc = XCreateGC (dsp, win, gcm, &gcv);
}

/* draw all database objects in a small sky patch about the given center.
 * get field stars too if enabled and we have moved enough.
 * save objects and screen locs in the global screenobj array for picking.
 * this is used to draw the backgrounds for the planet closeups.
 * Based on work by: Dan Bruton <WDB3926@acs.tamu.edu>
@param win;		window to draw on 
@param w, h;		window size 
@param fmag;		faintest magnitude to display 
@param ra0, dec0;	center of patch, rads 
@param scale;		rads per pixel 
@param rad;		maximum radius to draw away from ra0/dec0, rads 
@param fliptb, fliplr;	flip direction; default is S up E right 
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
	    xe_msg (1, "Equatorial preference should probably be set to Topocentric");
	    before = 1;
	}

        /* update field star list */
	jm_loadfs (ra0, dec0);

	/* scan the database and draw whatever is near */
	for (db_scaninit(&dbs, ALLM, fstars, nfstars);
					    (op = db_scan (&dbs)) != NULL; ) {
	    double dra, ddec;
	    GC gc;
	    int dx, dy, x, y;
	    int diam;

	    if (is_planet (op, JUPITER)) {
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
jm_loadfs (double ra, double dec)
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
            xe_msg (0, "Jupiter View added %d field stars", nfstars);
	    fsdec = dec;
	    fsra = ra;
	}
}

