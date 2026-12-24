/* code to manage the stuff on the solar system display.
 * functions and data to support the main display begin with ss_.
 * function and data to support the stereo display begin with st_.
 */

#include <algorithm>
#include <stdio.h>
#include <ctype.h>
#include <math.h>
#include <stdlib.h>
#include <vector>

#include <X11/Xlib.h>
#include <Xm/Xm.h>
#include <Xm/Form.h>
#include <Xm/Frame.h>
#include <Xm/DrawingA.h>
#include <Xm/RowColumn.h>
#include <Xm/Label.h>
#include <Xm/PushB.h>
#include <Xm/CascadeB.h>
#include <Xm/Separator.h>
#include <Xm/ToggleB.h>
#include <Xm/Text.h>
#include <Xm/Scale.h>

#include "xephem.h"
#include "solsysview.h"	/* [patched] 18: the view without a GUI, data/solsysview.cpp */
#include "drawlist_x.h"
#include "viewgrab.h"
#include "pscap.h"

/* HLoc (heliocentric coordinates, and enough info to locate it on screen) and AllP (an "all
 * objects" dot) are in data/solsysview.h since 18.
 */

static void ss_create_shell (void);
static void st_create_form (void);
static void ss_trail_cb (Widget w, XtPointer client, XtPointer call);
static void ss_activate_cb (Widget w, XtPointer client, XtPointer call);
static void ss_changed_cb (Widget w, XtPointer client, XtPointer call);
static void ss_close_cb (Widget w, XtPointer client, XtPointer call);
static void ss_mloop_cb (Widget w, XtPointer client, XtPointer call);
static void ss_popdown_cb (Widget w, XtPointer client, XtPointer call);
static void ss_print_cb (Widget w, XtPointer client, XtPointer call);
static void ss_print (void);
static void ss_ps_annotate (Now *np);
static void ss_anim_cb (Widget w, XtPointer client, XtPointer call);
static void ss_help_cb (Widget w, XtPointer client, XtPointer call);
static void ss_helpon_cb (Widget w, XtPointer client, XtPointer call);
static void ss_da_exp_cb (Widget w, XtPointer client, XtPointer call);
static void ss_da_input_cb (Widget w, XtPointer client, XtPointer call);
static void ss_hand_eh (Widget w, XtPointer client, XEvent *ev, Boolean *cont);
static void st_parallax_cb (Widget w, XtPointer client, XtPointer call);
static void st_map_cb (Widget wid, XtPointer client, XtPointer call);
static void st_track_size (void);
static void st_unmap_cb (Widget wid, XtPointer client, XtPointer call);
static void st_da_exp_cb (Widget w, XtPointer client, XtPointer call);
static void ss_popup (XEvent *ev, Obj *op, double Mjd, int fav);
static void ss_fav_cb (Widget w, XtPointer client, XtPointer call);
static void ss_create_popup (void);
static void ss_all (void);
static void ss_redraw (void);
static void ss_refresh (void);
static int ss_ano (double *fracx, double *fracy, int *xp, int *yp, int w2x,
    int arg);
static void st_redraw (void);
static void st_refresh (void);
static int st_ano (double *fracx, double *fracy, int *xp, int *yp, int w2x,
    int arg);
static void ss_draw (int stview);
static int ss_newtrail (TrTS ts[], TrState *statep, XtPointer client);
static void hloc_reset (Now *np);
static HLoc *hloc_grow (int dbidx);
static int hloc_add (int dbidx, Now *np, int lbl);
static void ap_free (void);
static void ap_label_cb (Widget w, XtPointer client, XtPointer call);
static void mk_gcs (void);

static Widget ssshell_w;	/* main solar system shell */
static Widget hr_w, hlng_w, hlat_w; /* scales for heliocentric R, long, lat */
static Widget ssda_w;		/* solar system drawring area */
static Widget ssframe_w;	/* main's DA frame */
static Widget dt_w;		/* date/time stamp label widget */
static Pixmap ss_pm;		/* main view pixmap */
static GC bgc;			/* background GC */

static Widget stform_w;		/* main stereo form dialog */
static Widget parallax_w;	/* scale to set amount of parallax */
static Widget stda_w;		/* stereo solar system drawring area */
static Widget stframe_w;	/* stereo's DA frame */
static Pixmap st_pm;		/* stereo view pixmap */
static Widget stereo_w;		/* stereo option TB */
static int ss_w, ss_h;		/* main window size */
static int st_w, st_h;		/* stereo window size */

static TrState trstate = {
    TRLR_NONE, TRI_DAY, TRF_DATE, TRR_DAY, TRO_RIGHT, TRS_SMALL, 30
};

enum {DRAGTOO, TRAILS, ECLIPTIC, LABELS, LEGS, DBTOO, STEREO};

#define	WANTLBL		FUSER2	/* mark object to be labeled */

#define	MOVIE_STEPSZ	120.0	/* movie step size, hours */
#define	PICKRANGE	100	/* sqr of dist allowed from pointer */
/* MINMAG, MAXMAG, GAP, NECLPT, NECLSEG, BLOBW: data/solsysview.cpp since 18 */

/* whether each option is currently on */
static int dbtoo;
static int dragtoo;
static int trails;
static Widget trails_w;		/* trails TB, so we can turn on automatically*/
static int ecliptic;
static int legs;
static int nametags;
static int stereo;
static int parallax;		/* current value of desired parallax */
static int anytrails;		/* set if any trails -- for postscript label */

/* these are managed by the hloc_* functions.
 * there is always at least one to show the object at the current location.
 */
static HLoc **points;		/* malloc'd lists of points for each fav now */
static int *npoints;		/* number of points for each fav */
static Obj **favs;		/* current list of Favorites */
static int nfavs;		/* n */

static std::vector<AllP> allp;	/* list of "all" objects ([patched] 18: was malloced) */

/* info about the popup widget and what it is currently working with */
typedef struct {
    Widget pu_w;
    Widget name_w;
    Widget ud_w;
    Widget ut_w;
    Widget ra_w;
    Widget dec_w;
    Widget hlong_w;
    Widget hlat_w;
    Widget eadst_w;
    Widget sndst_w;
    Widget elong_w;
    Widget mag_w;
    Widget lbl_w;
    Widget fav_w;
    Obj *op;			/* selected object */
} Popup;
static Popup pu;

static GC egc;			/* gc for drawing */
static XFontStruct *efsp;	/* text info for drawing */

/* connect handler for some fun kb shortcuts */
static void ss_shortcuts (Widget w, XEvent *e,String *args,Cardinal *nargs);
static XtActionsRec scuts[] = {
    {"SSScut", ss_shortcuts}
};


static char earthname[] = "Earth";		/* local "Moon" alias */
static char sscategory[] = "Solar System";	/* Save category */
static char sstrres[] = "SolSysTrailState";	/* trail resource */

/* called when the solar system view is activated via the main menu pulldown.
 * if never called before, create and manage all the widgets as a child of a
 * form. otherwise, just go for it.
 */
void
ss_manage ()
{
	if (!ssshell_w) {
	    XtAppAddActions (xe_app, scuts, XtNumber(scuts));
	    ss_create_shell();
	    st_create_form();
	    hloc_reset (mm_get_now());
	    timestamp (mm_get_now(), dt_w);
	}
	
	XtPopup (ssshell_w, XtGrabNone);
	set_something (ssshell_w, XmNiconic, (XtArgVal)False);

	/* [patched] BUGFIXES 23: Stereo.set True: open its window too (once ours is up) */
	if (stereo && !XtIsManaged (stform_w))
	    XtManageChild (stform_w);

	/* register we are now up */
	setXRes (ss_viewupres(), "1");
}

/* called when we are to update our view.
 * don't bother if we are unmanaged.
 */
/* ARGSUSED */
void
ss_update (Now * np, int how_much)
{
	if (!isUp(ssshell_w))
	    return;

	watch_cursor (1);

	/* set the first (current) entry for each favorite object to now
	 * and erase all other entries.
	 */
	hloc_reset (np);

	/* redraw everything */
	ss_all();
	timestamp (np, dt_w);

	watch_cursor (0);
}

/* called when basic resources change.
 * rebuild and redraw.
 */
void
ss_newres()
{
	if (!ssshell_w)
	    return;
	mk_gcs();
	ss_update (mm_get_now(), 1);
}

/* database has changed, or been appended to.
 */
void
ss_newdb (int appended)
{
	ss_update (mm_get_now(), 1);
}

int
ss_ison()
{
	return (isUp(ssshell_w));
}

/* called to put up or remove the watch cursor.  */
void
ss_cursor (Cursor c)
{
	Window win;

	if (ssshell_w && (win = XtWindow(ssshell_w)) != 0) {
	    Display *dsp = XtDisplay(ssshell_w);
	    if (c)
		XDefineCursor (dsp, win, c);
	    else
		XUndefineCursor (dsp, win);
	}
}

/* return the name of the resource containing whether this view is up */
const char *
ss_viewupres()
{
	return ("SolSysViewUp");
}

/* create the main solarsystem shell */
static void
ss_create_shell()
{
	typedef struct {
	    const char *label;	/* what goes on the help label */
	    const char *key;		/* string to call hlp_dialog() */
	} HelpOn;
	static HelpOn helpon[] = {
	    {"Intro...",	"Solsys"},
	    {"on Scales...",	"Solsys_scales"},
	    {"on Mouse...",	"Solsys_mouse"},
	    {"on Control...",	"Solsys_control"},
	    {"on View...",	"Solsys_view"},
	};
	typedef struct {
	    const char *name;		/* name of widget, or NULL for sep */
	    const char *label;	/* label on toggle button */
	    int id;		/* one of the toggle ids */
	    int *state;		/* int we use to keep state */
	    Widget *wp;		/* widget, or NULL */
	    const char *tip;		/* tips text */
	} DrCtrl;
	static DrCtrl drctrls[] = {
	    {"Trails",   "Trails",   TRAILS,   &trails,   &trails_w, 
	    	"Display trails, if currently defined"},
	    {"Ecliptic", "Ecliptic", ECLIPTIC, &ecliptic, NULL, 
	    	"Display sun-centered circles to mark the ecliptic plane"},
	    {"Labels",   "Labels",   LABELS,   &nametags, NULL, 
	    	"Label Favorites with their names "},
	    {"Legs",     "Legs",     LEGS,     &legs,   NULL,
	    	"Connect objects to the ecliptic to depict height"},
	    {"DBToo",    "DB too",   DBTOO,    &dbtoo,   NULL,
	    	"Display all loaded solar system objects, not just favorites"},
	};
	Widget mb_w, pd_w, cb_w;
	Widget w;
	Widget ssform_w;
	XmString str;
	Arg args[20];
	int i;
	int n;

	/* create the form and shell */
	n = 0;
	XtSetArg (args[n], XmNtitle, "xephem Solar System view"); n++;
	XtSetArg (args[n], XmNcolormap, xe_cm); n++;
	XtSetArg (args[n], XmNiconName, "SolSys"); n++;
	XtSetArg (args[n], XmNdeleteResponse, XmUNMAP); n++;
	ssshell_w = XtCreatePopupShell ("SolarSystem", topLevelShellWidgetClass,
							toplevel_w, args, n);
	setup_icon (ssshell_w);
	set_something (ssshell_w, XmNcolormap, (XtArgVal)xe_cm);
	XtAddCallback (ssshell_w, XmNpopdownCallback, ss_popdown_cb, 0);
	sr_reg (ssshell_w, "XEphem*SolarSystem.width", sscategory, 0);
	sr_reg (ssshell_w, "XEphem*SolarSystem.height", sscategory, 0);
	sr_reg (ssshell_w, "XEphem*SolarSystem.x", sscategory, 0);
	sr_reg (ssshell_w, "XEphem*SolarSystem.y", sscategory, 0);
	sr_reg (NULL, ss_viewupres(), sscategory, 0);

	n = 0;
	ssform_w = XmCreateForm (ssshell_w, motif_str("SSF"), args, n);
	XtAddCallback (ssform_w, XmNhelpCallback, ss_help_cb, 0);
	XtManageChild (ssform_w);

	/* put a menu bar across the top with the various pulldown menus */

	n = 0;
	XtSetArg (args[n], XmNtopAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNrightAttachment, XmATTACH_FORM); n++;
	mb_w = XmCreateMenuBar (ssform_w, motif_str("MB"), args, n);
	XtManageChild (mb_w);

	/* make the Control pulldown */

	n = 0;
	pd_w = XmCreatePulldownMenu (mb_w, motif_str("ControlPD"), args, n);

	    n = 0;
	    XtSetArg (args[n], XmNsubMenuId, pd_w);  n++;
	    XtSetArg (args[n], XmNmnemonic, 'C'); n++;
	    cb_w = XmCreateCascadeButton (mb_w, motif_str("ControlCB"), args, n);
	    set_xmstring (cb_w, XmNlabelString, "Control");
	    XtManageChild (cb_w);

	    /* add the print push button */

	    n = 0;
	    w = XmCreatePushButton (pd_w, motif_str("SSPrint"), args, n);
	    set_xmstring (w, XmNlabelString, "Print...");
	    XtAddCallback (w, XmNactivateCallback, ss_print_cb, (XtPointer)(intptr_t)1);
	    wtip (w, "Print this view");
	    XtManageChild (w);

	    /* add the favorites push button */

	    n = 0;
	    w = XmCreatePushButton (pd_w, motif_str("SSFav"), args, n);
	    set_xmstring (w, XmNlabelString, "Favorites...");
	    XtAddCallback (w, XmNactivateCallback,(XtCallbackProc)fav_manage,0);
	    wtip (w, "Bring up the Favorites window");
	    XtManageChild (w);

	    /* add the annot push button */

	    n = 0;
	    w = XmCreatePushButton (pd_w, motif_str("SSUA"), args, n);
	    set_xmstring (w, XmNlabelString, "User annotation...");
	    XtAddCallback (w, XmNactivateCallback, ano_cb, NULL);
	    wtip (w, "Open window to create and manage your own annotation");
	    XtManageChild (w);

	    /* make a PB to bring up the trail definer */

	    str = XmStringCreate(motif_str("Create Trails..."), XmSTRING_DEFAULT_CHARSET);
	    n = 0;
	    XtSetArg (args[n], XmNlabelString, str); n++;
	    w = XmCreatePushButton (pd_w, motif_str("TPB"), args, n);
	    XtAddCallback (w, XmNactivateCallback, ss_trail_cb, NULL);
	    wtip (w, "Set up to display object locations over time");
	    XtManageChild (w);
	    XmStringFree (str);

	    /* add the "movie" push button */

	    n = 0;
	    w = XmCreatePushButton (pd_w, motif_str("Anim"), args, n);
	    set_xmstring (w, XmNlabelString, "Animation demo");
	    XtAddCallback (w, XmNactivateCallback, ss_anim_cb, 0);
	    wtip (w, "Start/Stop a fun time-lapse animation");
	    XtManageChild (w);

	    /* add the movie loop push button */

	    n = 0;
	    n += ml_addacc (args, n);
	    w = XmCreatePushButton (pd_w, motif_str("SSML"), args, n);
	    set_xmstring (w, XmNlabelString, "Add to movie...");
	    XtAddCallback (w, XmNactivateCallback, ss_mloop_cb, NULL);
	    wtip (w, "Add this scene to the movie loop");
	    XtManageChild (w);

	    /* add the "drag too" toggle button after a sep */

	    n = 0;
	    w = XmCreateSeparator (pd_w, motif_str("Sep"), args, n);
	    XtManageChild (w);

	    n = 0;
	    XtSetArg (args[n], XmNvisibleWhenOff, True); n++;
	    XtSetArg (args[n], XmNmarginHeight, 0); n++;
	    XtSetArg (args[n], XmNindicatorType, XmN_OF_MANY); n++;
	    w = XmCreateToggleButton (pd_w, motif_str("LiveDrag"), args, n);
	    XtAddCallback (w, XmNvalueChangedCallback, ss_activate_cb,
							(XtPointer)(intptr_t)DRAGTOO);
	    wtip(w,"Update scene while dragging scales, not just when release");
	    XtManageChild (w);
	    set_xmstring (w, XmNlabelString, "Live Dragging");
	    dragtoo = XmToggleButtonGetState (w);
	    sr_reg (w, NULL, sscategory, 1);

	    /* add the "stereo" toggle button */

	    n = 0;
	    XtSetArg (args[n], XmNvisibleWhenOff, True); n++;
	    XtSetArg (args[n], XmNmarginHeight, 0); n++;
	    XtSetArg (args[n], XmNindicatorType, XmN_OF_MANY); n++;
	    stereo_w = XmCreateToggleButton (pd_w, motif_str("Stereo"), args, n);
	    XtAddCallback (stereo_w, XmNvalueChangedCallback, ss_activate_cb, 
							    (XtPointer)(intptr_t)STEREO);
	    wtip (stereo_w, "Open another window showing view for 2nd eye");
	    set_xmstring (stereo_w, XmNlabelString, "Stereo pair");
	    XtManageChild (stereo_w);
	    stereo = XmToggleButtonGetState (stereo_w);

	    /* add the "close" push button beneath a separator */

	    n = 0;
	    w = XmCreateSeparator (pd_w, motif_str("Sep"), args, n);
	    XtManageChild (w);

	    n = 0;
	    w = XmCreatePushButton (pd_w, motif_str("Close"), args, n);
	    XtAddCallback (w, XmNactivateCallback, ss_close_cb, 0);
	    wtip (w, "Close this and all supporing dialogs");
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

	    /* make all the view options TBs */

	    for (i = 0; i < (int)XtNumber(drctrls); i++) {
		DrCtrl *cp = &drctrls[i];

		if (cp->name) {
		    str = XmStringCreate(motif_str(cp->label), XmSTRING_DEFAULT_CHARSET);
		    n = 0;
		    XtSetArg (args[n], XmNvisibleWhenOff, True); n++;
		    XtSetArg (args[n], XmNmarginHeight, 0); n++;
		    XtSetArg (args[n], XmNindicatorType, XmN_OF_MANY); n++;
		    XtSetArg (args[n], XmNlabelString, str); n++;
		    w = XmCreateToggleButton(pd_w, motif_str(cp->name), args, n);
		    *(cp->state) = XmToggleButtonGetState (w);
		    XtAddCallback(w, XmNvalueChangedCallback, ss_activate_cb,
							    (XtPointer)(intptr_t)cp->id);
		    if (cp->wp)
			*(cp->wp) = w;
		    if (cp->tip)
			wtip (w, cp->tip);
		    XtManageChild (w);
		    XmStringFree (str);
		    sr_reg (w, NULL, sscategory, 1);
		} else {
		    n = 0;
		    w = XmCreateSeparator (pd_w, motif_str("Sep"), args, n);
		    XtManageChild (w);
		}
	    }

	/* make the "help" pulldown */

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
		HelpOn *hop = &helpon[i];

		n = 0;
		w = XmCreatePushButton (pd_w, motif_str("Help"), args, n);
		XtManageChild (w);
		XtAddCallback (w, XmNactivateCallback, ss_helpon_cb, 
							(XtPointer)(hop->key));
		set_xmstring (w, XmNlabelString, hop->label);
	    }

	/* make the time/date stamp label across the bottom */

	n = 0;
	XtSetArg (args[n], XmNrightAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNalignment, XmALIGNMENT_CENTER); n++;
	dt_w = XmCreateLabel (ssform_w, motif_str("DateStamp"), args, n);
	wtip (dt_w, "Date and Time for which map is computed");
	XtManageChild (dt_w);

	/* make the bottom scale */

	n = 0;
	XtSetArg (args[n], XmNrightAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNbottomAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNbottomWidget, dt_w); n++;
	XtSetArg (args[n], XmNmaximum, 359); n++;
	XtSetArg (args[n], XmNminimum, 0); n++;
	XtSetArg (args[n], XmNscaleMultiple, 1); n++;
	XtSetArg (args[n], XmNorientation, XmHORIZONTAL); n++;
	XtSetArg (args[n], XmNprocessingDirection, XmMAX_ON_RIGHT); n++;
	XtSetArg (args[n], XmNshowValue, True); n++;
	hlng_w = XmCreateScale (ssform_w, motif_str("HLongScale"), args, n);
	XtAddCallback (hlng_w, XmNdragCallback, ss_changed_cb, 0);
	XtAddCallback (hlng_w, XmNvalueChangedCallback, ss_changed_cb, 0);
	wtip (hlng_w, "Set heliocentric longitude of vantage point");
	XtManageChild (hlng_w);
	sr_reg (hlng_w, NULL, sscategory, 0);

	/* make the left scale */

	n = 0;
	XtSetArg (args[n], XmNtopAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNtopWidget, mb_w); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNbottomAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNbottomWidget, hlng_w); n++;
	XtSetArg (args[n], XmNdecimalPoints, 1); n++;
	XtSetArg (args[n], XmNmaximum, 100); n++;
	XtSetArg (args[n], XmNminimum, 0); n++;
	XtSetArg (args[n], XmNscaleMultiple, 1); n++;
	XtSetArg (args[n], XmNorientation, XmVERTICAL); n++;
	XtSetArg (args[n], XmNprocessingDirection, XmMAX_ON_TOP); n++;
	hr_w = XmCreateScale (ssform_w, motif_str("DistScale"), args, n);
	XtAddCallback (hr_w, XmNdragCallback, ss_changed_cb, 0);
	XtAddCallback (hr_w, XmNvalueChangedCallback, ss_changed_cb, 0);
	wtip (hr_w, "Zoom in and out");
	XtManageChild (hr_w);
	sr_reg (hr_w, NULL, sscategory, 0);

	/* make the right scale */

	n = 0;
	XtSetArg (args[n], XmNtopAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNtopWidget, mb_w); n++;
	XtSetArg (args[n], XmNrightAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNbottomAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNbottomWidget, hlng_w); n++;
	XtSetArg (args[n], XmNmaximum, 90); n++;
	XtSetArg (args[n], XmNminimum, -90); n++;
	XtSetArg (args[n], XmNscaleMultiple, 1); n++;
	XtSetArg (args[n], XmNprocessingDirection, XmMAX_ON_TOP); n++;
	XtSetArg (args[n], XmNprocessingDirection, XmMAX_ON_TOP); n++;
	XtSetArg (args[n], XmNshowValue, True); n++;
	hlat_w = XmCreateScale (ssform_w, motif_str("HLatScale"), args, n);
	XtAddCallback (hlat_w, XmNdragCallback, ss_changed_cb, 0);
	XtAddCallback (hlat_w, XmNvalueChangedCallback, ss_changed_cb, 0);
	wtip (hlat_w, "Set heliocentric latitude of vantage point");
	XtManageChild (hlat_w);
	sr_reg (hlat_w, NULL, sscategory, 0);

	/* make a frame for the drawing area */

	n = 0;
	XtSetArg (args[n], XmNtopAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNtopWidget, mb_w); n++;
	XtSetArg (args[n], XmNbottomAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNbottomWidget, hlng_w); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNleftWidget, hr_w); n++;
	XtSetArg (args[n], XmNrightAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNrightWidget, hlat_w); n++;
	XtSetArg (args[n], XmNshadowType, XmSHADOW_ETCHED_OUT); n++;
	ssframe_w = XmCreateFrame (ssform_w, motif_str("SolarFrame"), args, n);
	XtManageChild (ssframe_w);

	/* make a drawing area for drawing the solar system */

	n = 0;
	ssda_w = XmCreateDrawingArea (ssframe_w, "SolSysMap", args, n);
	gfx_view (ssda_w, 0);		/* [patched] 58 */
	XtAddCallback (ssda_w, XmNexposeCallback, ss_da_exp_cb, 0);
	XtAddCallback (ssda_w, XmNinputCallback, ss_da_input_cb, 0);
	XtAddEventHandler (ssda_w, ButtonPressMask|ButtonReleaseMask|Button1MotionMask|PointerMotionHintMask, False,
									ss_hand_eh, 0);
	XtManageChild (ssda_w);

	/* register trail resource and init setup */
	sr_reg (NULL, sstrres, sscategory, 0);
	tr_getres (sstrres, &trstate);

	/* build the popup now: Motif only keeps it up after a quick click if it
	 * knew the menu before the button went down, so a menu built by the first
	 * right-click vanished at once. requested by Forrest Cowcat.
	 */
	if (!pu.pu_w)
	    ss_create_popup();
}

/* create the stereo solarsystem form */
static void
st_create_form()
{
	Arg args[20];
	int n;

	/* create form */
	n = 0;
	XtSetArg (args[n], XmNautoUnmanage, False); n++;
	XtSetArg (args[n], XmNdefaultPosition, False); n++;
	XtSetArg (args[n], XmNnoResize, True); n++;	/* user can't resize */
	XtSetArg (args[n], XmNcolormap, xe_cm); n++;
	stform_w = XmCreateFormDialog (ssshell_w, motif_str("StereoSolarSystem"), args,n);
	set_something (stform_w, XmNcolormap, (XtArgVal)xe_cm);
	XtAddCallback (stform_w, XmNmapCallback, st_map_cb, NULL);
	XtAddCallback (stform_w, XmNunmapCallback, st_unmap_cb, 0);

	/* set some stuff in the parent DialogShell.
	 * setting XmNdialogTitle in the Form didn't work..
	 */
	n = 0;
	XtSetArg (args[n], XmNtitle, "xephem Stereo Solar System"); n++;
	XtSetValues (XtParent(stform_w), args, n);

	/* make the parallax scale at the bottom.
	 * the value is the offset of the sun (at a=0), in pixels.
	 */

	n = 0;
	XtSetArg (args[n], XmNrightAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNmaximum, 20); n++;
	XtSetArg (args[n], XmNminimum, -20); n++;
	XtSetArg (args[n], XmNscaleMultiple, 2); n++;
	XtSetArg (args[n], XmNorientation, XmHORIZONTAL); n++;
	XtSetArg (args[n], XmNprocessingDirection, XmMAX_ON_RIGHT); n++;
	parallax_w = XmCreateScale (stform_w, motif_str("Parallax"), args, n);
	XtAddCallback (parallax_w, XmNdragCallback, st_parallax_cb, 0);
	XtAddCallback (parallax_w, XmNvalueChangedCallback, st_parallax_cb, 0);
	XtManageChild (parallax_w);
	XmScaleGetValue (parallax_w, &parallax);

	/* make a frame for the drawing area */

	n = 0;
	XtSetArg (args[n], XmNtopAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNbottomAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNbottomWidget, parallax_w); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNrightAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNshadowType, XmSHADOW_ETCHED_OUT); n++;
	stframe_w = XmCreateFrame (stform_w, motif_str("StereoFrame"), args, n);
	XtManageChild (stframe_w);

	/* make a drawing area for drawing the stereo solar system */

	n = 0;
	stda_w = XmCreateDrawingArea (stframe_w, "SSStereo", args, n);
	XtAddCallback (stda_w, XmNexposeCallback, st_da_exp_cb, 0);
	XtAddCallback (stda_w, XmNinputCallback, ss_da_input_cb, 0);
	XtAddEventHandler (stda_w, ButtonPressMask|ButtonReleaseMask|Button1MotionMask|PointerMotionHintMask, False,
									ss_hand_eh, 0);
	XtManageChild (stda_w);
}

/* callback to bring up the "Create trails.." PB.
 */
/* ARGSUSED */
static void
ss_trail_cb (Widget w, XtPointer client, XtPointer call)
{
	tr_setup ("xephem Solar System trails setup", "Solar System", &trstate,
							    ss_newtrail, NULL);
}

/* callback from the control toggle buttons
 */
/* ARGSUSED */
static void
ss_activate_cb (Widget w, XtPointer client, XtPointer call)
{
	int what = (int)((intptr_t) client);

	switch (what) {
	case DRAGTOO:
	    dragtoo = XmToggleButtonGetState(w);
	    break;
	case TRAILS:
	    trails = XmToggleButtonGetState(w);
	    ss_all ();
	    break;
	case ECLIPTIC:
	    ecliptic = XmToggleButtonGetState(w);
	    ss_all ();
	    break;
	case LEGS:
	    legs = XmToggleButtonGetState(w);
	    ss_all ();
	    break;
	case LABELS:
	    nametags = XmToggleButtonGetState(w);
	    ss_all ();
	    break;
	case DBTOO:
	    dbtoo = XmToggleButtonGetState(w);
	    ss_all ();
	    break;
	case STEREO:
	    stereo = XmToggleButtonGetState(w);
	    if (stereo)
		XtManageChild(stform_w); /* expose will update it */
	    else
		XtUnmanageChild(stform_w);
	    break;
	default:
	    printf ("solsysmenu.c: unknown toggle button\n");
	    abort();
	}
}

/* callback when any of the scales change value.
 * we disable dragging when "All objects" is on.
 */
/* ARGSUSED */
static void
ss_changed_cb (Widget w, XtPointer client, XtPointer call)
{
	XmScaleCallbackStruct *sp = (XmScaleCallbackStruct *) call;

	if (w != hr_w && w != hlng_w && w != hlat_w) {
	    printf ("solsysmenu.c: Unknown scaled callback\n");
	    abort();
	}

	if (!dbtoo || dragtoo || sp->reason == XmCR_VALUE_CHANGED)
	    ss_all();
}

/* callback from the Close button.
 */
/* ARGSUSED */
static void
ss_close_cb (Widget w, XtPointer client, XtPointer call)
{
	/* let popdown do rest of the work */
	XtPopdown (ssshell_w);
}

/* callback to add scene to the movie loop
 */
/* ARGSUSED */
static void
ss_mloop_cb (Widget w, XtPointer client, XtPointer call)
{
	ml_add (ss_pm, dt_w);
}

/* callback from popping down the main view */
/* ARGSUSED */
static void
ss_popdown_cb (Widget w, XtPointer client, XtPointer call)
{
	XtUnmanageChild (stform_w);

	if (ss_pm) {
	    XFreePixmap (XtD, ss_pm);
	    ss_pm = (Pixmap) 0;
	}

	/* stop movie that might be running */
	mm_movie (0.0);

	ap_free();

	/* register we are now down */
	setXRes (ss_viewupres(), "0");
}

/* callback from the Print button.
 */
/* ARGSUSED */
static void
ss_print_cb (Widget w, XtPointer client, XtPointer call)
{
        XPSAsk ("Solar System", ss_print);
}

/* proceed to generate a postscript file.
 * call XPSClose() when finished.
 */
static void
ss_print ()
{
	Now *np = mm_get_now();
        unsigned int nx, ny;
	unsigned int bw, d;
	Window root;
	int x, y;

	if (!ss_ison()) {
	    xe_msg (1, "Solar System View must be open to print.");
	    XPSClose();
	    return;
	}

	watch_cursor(1);

	/* get info about ss_pm size */
        XGetGeometry(XtD, ss_pm, &root, &x, &y, &nx, &ny, &bw, &d);

	/* draw in an area 6.5w x 7h centered 1in down from top */
	if (14*nx >= 13*ny)
	    XPSXBegin (ss_pm, 0, 0, nx, ny, 1*72, 10*72, (int)(6.5*72));
	else {
	    int pw = 72*7*nx/ny;	/* width on paper when 7 hi */
	    XPSXBegin (ss_pm, 0, 0, nx, ny, (int)((8.5*72-pw)/2), 10*72, pw);
	}

	/* redraw the main view -- *not* the stereo view */
	ss_redraw ();

	/* no more X captures */
	XPSXEnd();

	/* add some extra info */
	ss_ps_annotate (np);

	/* finished */
	XPSClose();

	watch_cursor(0);
}

static void
ss_ps_annotate (Now * np)
{
	double elt, elng;
	int sv;

	XmScaleGetValue (hlat_w, &sv);
	elt = degrad(sv);
	XmScaleGetValue (hlng_w, &sv);
	elng = degrad(sv);

	pscap_solsys (XPSOut(), np, elt, elng, trails && anytrails ? &trstate : NULL);
}

/* action routine to implement some keyboard shortcuts.
 * SSScut(a,x) where a selects what and x is a factor.
 */
static void
ss_shortcuts (Widget w, XEvent * e, String *p, Cardinal *n)
{
	int what, scale;
	int add;

	if (!(n && *n == 2)) {
	    printf ("Bad ss_shortcuts: %p %d %p\n", n, n?*n:0, p);
	    abort();
	}

	what = atoi(p[0]);
	add = atoi(p[1]);
	switch (what) {
	case 0:			/* rotate */
	    XmScaleGetValue (hlng_w, &scale);
	    scale += add;
	    if (scale < 0)   scale += 360;
	    if (scale > 359) scale -= 360;
	    XmScaleSetValue (hlng_w, scale);
	    break;

	case 1:			/* tilt */
	    XmScaleGetValue (hlat_w, &scale);
	    scale += add;
	    if (scale < -90) scale = -90;
	    if (scale >  90) scale =  90;
	    XmScaleSetValue (hlat_w, scale);
	    break;

	case 2:			/* zoom */
	    XmScaleGetValue (hr_w, &scale);
	    scale += add;
	    if (scale <   0) scale = 0;
	    if (scale > 100) scale = 100;
	    XmScaleSetValue (hr_w, scale);
	    break;

	case 3:			/* perspective */
	    XmScaleGetValue (parallax_w, &scale);
	    scale += add;
	    if (scale < -20) scale = -20;
	    if (scale >  20) scale =  20;
	    parallax = scale;
	    XmScaleSetValue (parallax_w, scale);
	    break;
	}

	/* draw then abandon auto repeats.
	 * N.B.: you'd think XmScaleSetValue would trigger callback but nope.
	 */
	ss_all();
	XSync (XtD, True);
}

/* callback from the Movie button.
 */
/* ARGSUSED */
static void
ss_anim_cb (Widget w, XtPointer client, XtPointer call)
{
	mm_movie (MOVIE_STEPSZ);
}

/* callback from the Help button.
 */
/* ARGSUSED */
static void
ss_help_cb (Widget w, XtPointer client, XtPointer call)
{
	static const char *msg[] = {
"This displays the solar system. The sun is always at the center. The left",
"slider controls your distance from the sun - further up is closer. The",
"bottom slider controls your heliocentric longitude. The right slider controls",
"your heliocentric latitude - your angle above the ecliptic."
};

	hlp_dialog ("Solsys", msg, sizeof(msg)/sizeof(msg[0]));
}

/* callback from a specific Help button.
 * client is a string to use with hlp_dialog().
 */
/* ARGSUSED */
static void
ss_helpon_cb (Widget w, XtPointer client, XtPointer call)
{
	hlp_dialog ((char *)client, NULL, 0);
}

/* expose of solar system drawing area.
 */
/* ARGSUSED */
static void
ss_da_exp_cb (Widget w, XtPointer client, XtPointer call)
{
	XmDrawingAreaCallbackStruct *c = (XmDrawingAreaCallbackStruct *)call;
	Display *dsp = XtDisplay (w);
	Window win = XtWindow (w);
	unsigned int new_w, new_h;
	unsigned int bw, d;
	Window root;
	int x, y;

	switch (c->reason) {
	case XmCR_EXPOSE: {
	    /* turn off gravity so we get expose events for either shrink or
	     * expand.
	     */
	    static int before;
	    XExposeEvent *e = &c->event->xexpose;

	    if (!before) {
		XSetWindowAttributes swa;
		swa.bit_gravity = ForgetGravity;
		XChangeWindowAttributes (e->display, e->window,
							    CWBitGravity, &swa);
		before = 1;
	    }
	    /* wait for the last in the series */
	    if (e->count != 0)
		return;
	    break;
	    }
	default:
	    printf ("Unexpected ssda_w event. type=%d\n", c->reason);
	    abort();
	}

	/* make sure gc's are ready */
	if (!bgc)
	    mk_gcs();

	/* make the pixmap if new or changed size */
	XGetGeometry(dsp, win, &root, &x, &y, &new_w, &new_h, &bw, &d);
	if (!ss_pm || ss_w != (int)new_w || ss_h != (int)new_h) {
	    ss_w = new_w;
	    ss_h = new_h;
	    if (ss_pm)
		XFreePixmap (dsp, ss_pm);
	    ss_pm = XCreatePixmap (dsp, win, ss_w, ss_h, d);
	    if (stereo)
		st_track_size();
	    ss_redraw();
	}

	ss_refresh();
}

/* ARGSUSED */
static void
st_parallax_cb (Widget w, XtPointer client, XtPointer call)
{
	XmScaleGetValue (w, &parallax);
	ss_all ();
}

/* called whenever the stereo scene is mapped. */
/* ARGSUSED */
static void
st_map_cb (Widget w, XtPointer client, XtPointer call)
{
	st_track_size();
}

/* set the size of the stereo DrawingArea the same as the main window's.
 * we also try to position it just to the left, but it doesn't always work.
 */
static void
st_track_size()
{
	Dimension w, h;
	Position mfx, mfy;
	Arg args[20];
	int n;

	/* set sizes equal */
	n = 0;
	XtSetArg (args[n], XmNwidth, &w); n++;
	XtSetArg (args[n], XmNheight, &h); n++;
	XtGetValues (ssda_w, args, n);

	n = 0;
	XtSetArg (args[n], XmNwidth, w); n++;
	XtSetArg (args[n], XmNheight, h); n++;
	XtSetValues (stda_w, args, n);

	/* set locations */
	n = 0;
	XtSetArg (args[n], XmNx, &mfx); n++;
	XtSetArg (args[n], XmNy, &mfy); n++;
	XtGetValues (ssshell_w, args, n);

	n = 0;
	XtSetArg (args[n], XmNx, mfx-w-30); n++;
	XtSetArg (args[n], XmNy, mfy); n++;
	XtSetValues (XtParent(stform_w), args, n);
}

/* callback from unmapping the stereo view */
/* ARGSUSED */
static void
st_unmap_cb (Widget w, XtPointer client, XtPointer call)
{
	stereo = 0;
	XmToggleButtonSetState(stereo_w, False, False);

	if (st_pm) {
	    XFreePixmap (XtD, st_pm);
	    st_pm = (Pixmap) 0;
	}
}

/* expose of stereo solar system drawing area.
 */
/* ARGSUSED */
static void
st_da_exp_cb (Widget w, XtPointer client, XtPointer call)
{
	XmDrawingAreaCallbackStruct *c = (XmDrawingAreaCallbackStruct *)call;
	Display *dsp = XtDisplay (w);
	Window win = XtWindow (w);
	unsigned int new_w, new_h;
	unsigned int bw, d;
	Window root;
	int x, y;

	switch (c->reason) {
	case XmCR_EXPOSE: {
	    /* turn off gravity so we get expose events for either shrink or
	     * expand.
	     */
	    static int before;
	    XExposeEvent *e = &c->event->xexpose;

	    if (!before) {
		XSetWindowAttributes swa;
		swa.bit_gravity = ForgetGravity;
		XChangeWindowAttributes (e->display, e->window,
							    CWBitGravity, &swa);
		before = 1;
	    }
	    /* wait for the last in the series */
	    if (e->count != 0)
		return;
	    break;
	    }
	default:
	    printf ("Unexpected stda_w event. type=%d\n", c->reason);
	    abort();
	}

	/* make sure gc's are ready */
	if (!bgc)
	    mk_gcs();

	/* make the pixmap if new or changed size */
	XGetGeometry(dsp, win, &root, &x, &y, &new_w, &new_h, &bw, &d);
	if (!st_pm || st_w != (int)new_w || st_h != (int)new_h) {
	    st_w = new_w;
	    st_h = new_h;
	    if (st_pm)
		XFreePixmap (dsp, st_pm);
	    st_pm = XCreatePixmap (dsp, win, st_w, st_h, d);
	    st_track_size();
	    st_redraw();
	}

	st_refresh();
}

/* 59, requested by Forrest Cowcat: button 1 turns it; the scales go along */
/* ARGSUSED */
static void
ss_hand_eh (Widget w, XtPointer client, XEvent *ev, Boolean *cont)
{
	static HandDrag hand;
	static int moved;		/* turned, but not drawn yet */
	Window root, child;
	int rx, ry, x, y, dx, dy, olo, ola;
	unsigned mask;

	if (ev->type == ButtonPress && ev->xbutton.button == Button1) {
	    hand.press (ev->xbutton.x, ev->xbutton.y);
	    XmScaleGetValue (hlat_w, &ola);
	    XmScaleGetValue (hlng_w, &olo);
	    hand.la = ola;
	    hand.lo = olo;
	    moved = 0;
	    hand_cursor (w, 1);
	} else if (ev->type == ButtonRelease && ev->xbutton.button == Button1 && hand.down) {
	    hand.release();
	    hand_cursor (w, 0);
	    if (moved)
		ss_all();
	    moved = 0;
	} else if (ev->type == MotionNotify && hand.down) {
	    Dimension wide, high;
	    XQueryPointer (XtDisplay (w), XtWindow (w), &root, &child, &rx, &ry, &x, &y, &mask);
	    if (!hand.move (x, y, dx, dy))
		return;
	    get_something (w, XmNwidth, (XtArgVal)&wide);
	    get_something (w, XmNheight, (XtArgVal)&high);
	    double k = 180.0/std::max (1, std::min ((int)wide, (int)high));	/* across the window: half a turn */
	    int nlng = (int)floor (hand.lo - (x - hand.x0)*k + 0.5), nlat = (int)floor (hand.la + (y - hand.y0)*k + 0.5);
	    nlng = ((nlng % 360) + 360) % 360;
	    nlat = std::min (std::max (nlat, -90), 90);
	    XmScaleGetValue (hlat_w, &ola);
	    XmScaleGetValue (hlng_w, &olo);
	    if (nlng == olo && nlat == ola)
		return;
	    XmScaleSetValue (hlng_w, nlng);
	    XmScaleSetValue (hlat_w, nlat);
	    if (!dbtoo || dragtoo)		/* as when a scale is dragged */
		ss_all();
	    else
		moved = 1;
	}
}

/* a dot has been picked: find what it is and report it.
 * used for both main and stereo windows, decide based on w.
 */
/* ARGSUSED */
static void
ss_da_input_cb (Widget w, XtPointer client, XtPointer call)
{
	Now *np = mm_get_now();
	XmDrawingAreaCallbackStruct *c = (XmDrawingAreaCallbackStruct *)call;
	XEvent *ev = c->event;		/* what happened */
	int st = w == stda_w;		/* whether stereo or main window */
	int mind = PICKRANGE+1;		/* min cursor distance so far */
	Obj *op = 0;			/* closest */
	int fav = 0;			/* whether op is fav or at large db */
	double Mjd = 0;			/* when op is valid */
	int x, y;			/* mouse coords */
	int i, j;			/* indices */

	if (c->reason != XmCR_INPUT)
	    return;
	ev = c->event;
	if (ev->xany.type != ButtonPress || ev->xbutton.button != Button3)
	    return;

	x = ((XButtonPressedEvent *)ev)->x;
	y = ((XButtonPressedEvent *)ev)->y;

	/* first check the fav objects and their trails */
	for (i = 0; i < nfavs; i++) {
	    if (!is_ssobj(favs[i]))
		continue;
	    for (j = 0; j < npoints[i]; j++) {
		HLoc *hp = &points[i][j];
		int dx = st ? x - hp->stx : x - hp->sx;
		int d = dx*dx + (y - hp->sy)*(y - hp->sy);
		if (d < mind) {
		    mind = d;
		    op = &hp->o;
		    Mjd = hp->trts.t;
		    fav = 1;
		}
	    }
	}

	/* then check the other objects for anything closer still */
	for (i = 0; i < (int)allp.size(); i++) {
	    AllP *ap = &allp[i];
	    int dx = st ? x - ap->stx : x - ap->sx;
	    int d = dx*dx + (y - ap->sy)*(y - ap->sy);
	    if (d < mind) {
		mind = d;
		op = ap->op;
		Mjd = mjd;
		fav = 0;
	    }
	}

	/* do nothing if whatever was closest is within picking range */
	if (mind > PICKRANGE)
	    return;

	/* advertise op for the controls and put up info */
	pu.op = op;
	ss_popup (ev, op, Mjd, fav);
}

/* fill in the popup with info from op whose info is valid at Mjd.
 * fav is set if op is already one of the favorites.
 * display fields the same way they are in main data menu.
 * position the popup as indicated by ev and display it.
 * it goes down by itself.
 */
static void
ss_popup (XEvent *ev, Obj *op, double Mjd, int fav)
{
	char buf[128];
	double d;

	/* create the popup first time */
	if (!pu.pu_w)
	    ss_create_popup();

	/* set TB based on op */
	XmToggleButtonSetState (pu.lbl_w, !!(op->o_flags & WANTLBL), False);

	if (is_planet(op, MOON)) {
	    /* MOON is used to hold Earth info */
	    set_xmstring (pu.name_w, XmNlabelString, earthname);
	    XtManageChild (pu.ud_w);
	    XtManageChild (pu.ut_w);
	    XtManageChild (pu.hlong_w);
	    XtUnmanageChild (pu.ra_w);
	    XtUnmanageChild (pu.dec_w);
	    XtUnmanageChild (pu.mag_w);
	    XtUnmanageChild (pu.hlat_w);
	    XtUnmanageChild (pu.eadst_w);
	    XtManageChild (pu.sndst_w);
	    XtUnmanageChild (pu.elong_w);
	} else {
	    set_xmstring (pu.name_w, XmNlabelString, op->o_name);
	    XtManageChild (pu.ra_w);
	    XtManageChild (pu.dec_w);
	    XtManageChild (pu.mag_w);
	    if (is_planet (op, SUN)) {
		XtUnmanageChild (pu.ud_w);
		XtUnmanageChild (pu.ut_w);
		XtUnmanageChild (pu.hlong_w);
		XtUnmanageChild (pu.hlat_w);
		XtUnmanageChild (pu.eadst_w);
		XtUnmanageChild (pu.sndst_w);
		XtUnmanageChild (pu.elong_w);
	    } else {
		XtManageChild (pu.ud_w);
		XtManageChild (pu.ut_w);
		XtManageChild (pu.hlong_w);
		XtManageChild (pu.hlat_w);
		XtManageChild (pu.eadst_w);
		XtManageChild (pu.sndst_w);
		XtManageChild (pu.elong_w);
	    }
	}

	if (fav)
	    XtUnmanageChild (pu.fav_w);
	else
	    XtManageChild (pu.fav_w);

	(void)strcpy (buf, "UT Date: ");
	fs_date (buf+strlen(buf), pref_get(PREF_DATE_FORMAT), mjd_day(Mjd));
	set_xmstring (pu.ud_w, XmNlabelString, buf);

	(void)strcpy (buf, "UT Time: ");
	fs_time (buf+strlen(buf), mjd_hr(Mjd));
	set_xmstring (pu.ut_w, XmNlabelString, buf);

	(void)strcpy (buf, "RA: ");
	fs_ra (buf+strlen(buf), op->s_ra);
	set_xmstring (pu.ra_w, XmNlabelString, buf);

	(void)strcpy (buf, "Dec: ");
	fs_prdec (buf+strlen(buf), op->s_dec);
	set_xmstring (pu.dec_w, XmNlabelString, buf);

	(void) sprintf (buf, "Mag: %.3g", get_mag(op));
	set_xmstring (pu.mag_w, XmNlabelString, buf);

	(void)strcpy (buf, "Hel Long: ");
	fs_pangle (buf+strlen(buf), op->s_hlong);
	set_xmstring (pu.hlong_w, XmNlabelString, buf);

	(void)strcpy (buf, "Hel Lat: ");
	fs_pangle (buf+strlen(buf), op->s_hlat);
	set_xmstring (pu.hlat_w, XmNlabelString, buf);

	d = op->s_edist;
	(void)strcpy (buf, "Earth Dist: ");
	(void)sprintf (buf+strlen(buf), d >= 9.99995 ? "%6.3f" : "%6.4f", d);
	set_xmstring (pu.eadst_w, XmNlabelString, buf);

	(void)strcpy (buf, "Sun Dist: ");
	d = is_planet(op, MOON) ? op->s_edist : op->s_sdist;
	(void)sprintf (buf+strlen(buf), d >= 9.99995 ? "%6.3f" : "%6.4f", d);
	set_xmstring (pu.sndst_w, XmNlabelString, buf);

	(void)strcpy (buf, "Elongation: ");
	(void)sprintf (buf+strlen(buf), "%6.1f", op->s_elong);
	set_xmstring (pu.elong_w, XmNlabelString, buf);

	XmMenuPosition (pu.pu_w, (XButtonPressedEvent *)ev);
	XtManageChild (pu.pu_w);
}

/* create the id popup */
static void
ss_create_popup()
{
	static struct {
	    Widget *wp;
	    const char *tip;
	} puw[] = {
	    {&pu.name_w,  "Object name"},
	    {&pu.ud_w,    "UT Date of this information"},
	    {&pu.ut_w,    "UT Time of this information"},
	    {&pu.ra_w,	  "RA of object"},
	    {&pu.dec_w,   "Declination of object"},
	    {&pu.hlong_w, "Heliocentric longitude"},
	    {&pu.hlat_w,  "Heliocentric latitide"},
	    {&pu.eadst_w, "AU from Earth to object"},
	    {&pu.sndst_w, "AU from Sun to object"},
	    {&pu.elong_w, "Angle between Sun and object, +East"},
	    {&pu.mag_w,   "Nominal magnitude"},
	};
	Arg args[20];
	Widget w;
	int n;
	int i;

	/* create the popup */
	n = 0;
	XtSetArg (args[n], XmNisAligned, True); n++;
	XtSetArg (args[n], XmNentryAlignment, XmALIGNMENT_CENTER); n++;
	pu.pu_w = XmCreatePopupMenu (ssda_w, motif_str("SSPopup"), args, n);

	/* create the main label widgets */

	for (i = 0; i < (int)XtNumber(puw); i++) {
	    n = 0;
	    w = XmCreateLabel (pu.pu_w, motif_str("SSPopLbl"), args, n);
	    XtManageChild (w);
	    *(puw[i].wp) = w;
	    wtip (w, puw[i].tip);
	}

	/* separator */

	n = 0;
	w = XmCreateSeparator (pu.pu_w, motif_str("Sep"), args, n);
	XtManageChild (w);

	/* the label TB */

	n = 0;
	XtSetArg (args[n], XmNvisibleWhenOff, True); n++;
	XtSetArg (args[n], XmNindicatorType, XmN_OF_MANY); n++;
	pu.lbl_w = XmCreateToggleButton (pu.pu_w, motif_str("LblTB"), args, n);
	XtAddCallback (pu.lbl_w, XmNvalueChangedCallback, ap_label_cb, NULL);
	set_xmstring (pu.lbl_w, XmNlabelString, "Persistent Label");
	wtip (pu.lbl_w, "Whether to always label this object on the map");
	XtManageChild (pu.lbl_w);

	/* PB to add to favorites */

	n = 0;
	pu.fav_w = XmCreatePushButton (pu.pu_w, motif_str("FPB"), args, n);
	XtAddCallback (pu.fav_w, XmNactivateCallback, ss_fav_cb, NULL);
	set_xmstring (pu.fav_w, XmNlabelString, "Add to Favorites");
	wtip (pu.fav_w, "Add this object to the Favorites list");
	XtManageChild (pu.fav_w);
}

/* redraw the main view and, if enables, the stereo view.
 * ok to use this everywhere _except_ the individual window expose callbacks.
 */
static void
ss_all()
{
	watch_cursor (1);

	ss_redraw();
	if (stereo && st_pm)	/* [patched] BUGFIXES 23: not before its first expose */
	    st_redraw();
	ss_refresh();
	if (stereo && st_pm)
	    st_refresh();

	watch_cursor (0);
}

/* the pens of each colour of data/solsysview.h, for one drawing */
struct SSDraw {
	std::vector<GC> gcs;
	Drawable pm;
	int stview;
};

/* the steps of a drawing only the GUI can do */
static void
ss_draw_hook (const DLOp &op, Drawable win, void *arg)
{
	SSDraw *sd = (SSDraw *)arg;

	switch (op.hook) {
	case SS_HOOK_EFONT:
	    XSetFont (XtD, egc, efsp->fid);
	    break;
	case SS_HOOK_TRAIL: {
	    int i = (int)op.d[0], j = (int)op.d[1];
	    HLoc *hp = &points[i][j];
	    HLoc *pp = &points[i][j-1];	/* prior trail point */

	    tr_draw (XtD, win, sd->gcs[op.color], 0, 0, &hp->trts, j==2 ? &pp->trts : NULL,
		    &trstate, (int)op.d[2], (int)op.d[3], (int)op.d[4], (int)op.d[5]);
	    break;
	    }
	case SS_HOOK_ANNOT:
	    if (sd->stview)
		ano_draw (stda_w, st_pm, st_ano, 0);
	    else
		ano_draw (ssda_w, ss_pm, ss_ano, 0);
	    break;
	}
}

/* [patched] 18, requested by Forrest Cowcat: ss_redraw and st_redraw draw what
 * data/solsysview.cpp describes, with the same X calls in the same order as before.
 */
static void
ss_draw (int stview)
{
	SolSysIn in;
	SolSysOut out;
	DrawList dl;
	SSDraw sd;
	int hr, hlat, hlng, i;

	/* establish the scales */
	XmScaleGetValue (hr_w, &hr);
	XmScaleGetValue (hlat_w, &hlat);
	XmScaleGetValue (hlng_w, &hlng);
	ss_eye (in.eye, hr, hlat, hlng, parallax);
	in.stview = stview;
	in.nx = stview ? st_w : ss_w;
	in.ny = stview ? st_h : ss_h;
	in.ecliptic = ecliptic;
	in.dbtoo = dbtoo;
	in.trails = trails;
	in.legs = legs;
	in.nametags = nametags;
	in.np = mm_get_now();
	in.dateok = dateOK;
	in.nfavs = nfavs;
	in.favs = favs;
	in.npoints = npoints;
	in.points = points;

	ss_describe (dl, in, out);
	anytrails += out.anytrails;
	if (!stview)
	    allp = out.allp;

	/* the pens: obj_pickgc as the original asked for them */
	sd.gcs.assign (SS_FAV + nfavs, (GC)0);
	sd.gcs[SS_BG] = bgc;
	sd.gcs[SS_ECL] = egc;
	if (out.allop)
	    obj_pickgc (out.allop, ssda_w, &sd.gcs[SS_ALL]);
	for (i = 0; i < nfavs; i++)
	    if (is_ssobj(favs[i]))
		obj_pickgc (favs[i], ssda_w, &sd.gcs[SS_FAV+i]); /* moonColor for Earth? */
	sd.pm = stview ? st_pm : ss_pm;
	sd.stview = stview;

	DLXTarget t = {XtD, sd.pm, sd.gcs.data(), NULL, NULL, NULL, 0, ss_draw_hook, &sd};
	dl_render (dl, t);
}

/* redraw the main sol system view.
 */
static void
ss_redraw()
{
	watch_cursor (1);

	/* flag set for postscript if any trails drawn */
	anytrails = 0;

	ap_free();
	ss_draw (0);

	/* all finished */
	watch_cursor (0);
}

/* convert X Windows coords to/from X Windows coords depending on w2x (!) 
 * TODO: I know this is lame but au scale uses tickmarks, making it hard to use
 *   relative screen loc and the scene is 3D making it ambiguous to try and
 *   store a sol sys position.
 * return whether visible
 */
static int
ss_ano (double *sxp, double *syp, int *xp, int *yp, int w2x, int arg)
{
	if (w2x) {
	    *xp = (int)*sxp;
	    *yp = (int)*syp;
	} else {
	    *sxp = (double)*xp;
	    *syp = (double)*yp;
	}

	return (1);
}

/* copy the existing main pixmap to the visible screen window */
static void
ss_refresh ()
{
	Display *dsp = XtDisplay(ssda_w);
	Window win = XtWindow(ssda_w);

	/* copy the work pixmap to the screen */
	XCopyArea (dsp, ss_pm, win, bgc, 0, 0, ss_w, ss_h, 0, 0);
}

/* redraw the stereo view.
 */
static void
st_redraw()
{
	watch_cursor (1);

	ss_draw (1);

	/* all finished */
	watch_cursor (0);
}

/* convert X Windows coords to/from X Windows coords depending on w2x (!) 
 * this is lame but au scale uses tickmarks, making it hard to use relative
 *   screen loc and the scene is 3D making it ambiguous to try and store a
 *   sol sys position.
 * return whether visible
 */
static int
st_ano (double *sxp, double *syp, int *xp, int *yp, int w2x, int arg)
{
	if (w2x) {
	    *xp = (int)*sxp;
	    *yp = (int)*syp;
	} else {
	    *sxp = (double)*xp;
	    *syp = (double)*yp;
	}

	return (1);
}

/* copy the existing stereo pixmap to the visible screen window */
static void
st_refresh()
{
	Display *dsp = XtDisplay(stda_w);
	Window win = XtWindow(stda_w);

	/* copy the work pixmap to the screen */
	XCopyArea (dsp, st_pm, win, bgc, 0, 0, st_w, st_h, 0, 0);
}

/* called by trails.c to create a new set of trails for all solar sys favorites.
 * TODO: client is unused; any validation checks we can do?
 * return 0 if ok else -1.
 */
/* ARGSUSED */
static int
ss_newtrail (TrTS ts[], TrState * statep, XtPointer client)
{
	Now *np = mm_get_now();
	int i;
	Now n;

	watch_cursor (1);

	/* discard previous set and just insert the current position */
	hloc_reset(np);

	/* work with a local copy since we change mjd */
	n = *np;

	/* add statep->nticks entries for each object.
	 * N.B. we tag earth's data (from SUN object) as object MOON.
	 */
	for (i = 0; i < nfavs; i++) {
	    int j;

	    if (!is_ssobj(favs[i]))
		continue;

	    for (j = 0; j < statep->nticks; j++) {
		TrTS *tp = &ts[j];

		/* set up n.n_mjd */
		n.n_mjd = tp->t;
		if (dateOK (&n, favs[i]) < 0)
		    continue;

		/* add an entry */
		if (hloc_add (i, &n, tp->lbl) < 0)
		    break;
	    }
	}

	/* retain state for next time */
	trstate = *statep;

	/* update trail state resource */
	tr_setres (sstrres, &trstate);

	/* enable Trail option as a service */
	if (!trails) {
	    XmToggleButtonSetState (trails_w, True, False);
	    trails = 1;
	}

	/* redraw everything to display the new trails, if we are up */
	if (isUp(ssshell_w))
	    ss_all ();

	watch_cursor (0);

	return (0);
}

/* set the first entry (the one for the current object location) for each
 * new favorite at *np, and erase any other entries.
 */
static void
hloc_reset (Now * np)
{
	int i;

	/* free the existing favorite info */
	if (points) {
	    for (i = 0; i < nfavs; i++)  {
		if (points[i]) {
		    free ((char*)points[i]);
		    points[i] = NULL;
		}
	    }
	    free ((char *)points);
	    points = NULL;
	}
	if (npoints) {
	    free ((char *)npoints);
	    npoints = NULL;
	}

	/* get fresh list of favorites */
	nfavs = fav_get_loaded (&favs);

	/* add a single entry for current location of object */
	for (i = 0; i < nfavs; i++) {
	    if (!is_ssobj(favs[i]) || dateOK (np, favs[i]) < 0)
		continue;
	    (void) hloc_add (i, np, 0);
	}
}

/* make room for one more entry for the given favorite in the points array and
 *   return its new address or NULL and xe_msg() if no more memory.
 */
static HLoc *
hloc_grow (int favi)
{
	char *newmem;
	int i, n;

	if (favi >= nfavs) {
	    printf ("hloc_grow %d >= %d\n", favi, nfavs);
	    abort();
	}

	/* build lists themselves if new */
	if (!points) {
	    /* first entry */
	    points = (HLoc **) malloc (nfavs*sizeof(HLoc *));
	    npoints = (int *) malloc (nfavs*sizeof(int));
	    for (i = 0; i < nfavs; i++) {
		points[i] = (HLoc *) malloc (sizeof(HLoc));
		npoints[i] = 0;
	    }
	}

	n = npoints[favi] + 1;
	newmem = static_cast<char *>(realloc (points[favi], n*sizeof(HLoc)));
	if (!newmem) {
	    xe_msg (0, "No memory for new point");
	    return (NULL);
	}

	points[favi] = (HLoc *) newmem;
	npoints[favi] = n;

	return (&points[favi][n-1]);
}

/* add one entry for the given favorite for np.
 * N.B. we tag earth's data (from SUN object) as object MOON.
 * return 0 if ok else xe_msg() and -1 if trouble.
 */
static int
hloc_add (int favi, Now * np, int lbl)
{
	Obj *op = favs[favi];
	HLoc *hp;

	/* just one SUN entry will do since it is fixed at the center */
	if (favs[favi] == db_basic(SUN) && npoints && npoints[favi] > 0)	/* BUGFIXES 22: was npoints[SUN] */
	    return(0);

	/* add memory for one more entry */
	hp = hloc_grow (favi);
	if (!hp)
	    return (-1); /* go with what we have */

	/* compute the circumstances at np (data/solsysview.cpp since 18) */
	ss_hloc (hp, op, np, lbl);

	return (0);
}

/* free allp array, if any */
static void
ap_free()
{
	std::vector<AllP>().swap (allp);
}

/* called by the persistent label popup PB.
 * toggle the WANTLBL of pu.op and redraw.
 */
/* ARGSUSED */
static void
ap_label_cb (Widget w, XtPointer client, XtPointer call)
{
	Obj *op = pu.op;

	if (op->o_flags & WANTLBL)
	    op->o_flags &= ~WANTLBL;
	else
	    op->o_flags |= WANTLBL;

	ss_all();
}

/* called to add pu.op to the Favorites list.
 */
/* ARGSUSED */
static void
ss_fav_cb (Widget w, XtPointer client, XtPointer call)
{
	Obj *op = pu.op;
	if (op == db_basic(MOON))
	    op = db_basic(SUN);
	fav_add (op);
}

/* create our GCs.
 * TODO: reclaim old stuff if called again.
 */
static void
mk_gcs()
{
	Display *dsp = XtDisplay(ssda_w);
	Window win = XtWindow(ssda_w);
	XGCValues gcv;
	unsigned int gcm;
	Pixel p;

	get_color_resource (toplevel_w, "SolSysBackground", &p);
	gcm = GCForeground;
	gcv.foreground = p;
	bgc = XCreateGC (dsp, win, gcm, &gcv);

	gcm = GCForeground;
	get_something (ssda_w, XmNforeground, (XtArgVal)&p);
	gcv.foreground = p;
	egc = XCreateGC (dsp, win, gcm, &gcv);
	get_views_font (XtD, &efsp);
}

