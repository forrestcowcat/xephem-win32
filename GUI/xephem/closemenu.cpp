/* code to handle the close objects menu.
 *
 * the basic idea is to sort all objects into bands of dec (or alt).
 * then scan for pairs of close objects within one and adjacent bands.
 */

#include "strfill.h"
#include <stdio.h>
#include <ctype.h>
#include <math.h>
#include <stdlib.h>

#include <Xm/Xm.h>
#include <Xm/Form.h>
#include <Xm/Frame.h>
#include <Xm/Label.h>
#include <Xm/PushB.h>
#include <Xm/CascadeB.h>
#include <Xm/SelectioB.h>
#include <Xm/ToggleB.h>
#include <Xm/RowColumn.h>
#include <Xm/List.h>
#include <Xm/Separator.h>
#include <Xm/TextF.h>

#include "xephem.h"
#include "closepairs.h"


#define	MINSEP	CP_MINSEP	/* smallest sep we allow (degrad(.1); data/closepairs.h).
				 * this is not a hard limit, just a sanity
				 * check. as sep shrinks, we make more and
				 * more tiny little malloced bands.
				 */

/* records of a band and of a pair: data/closepairs.h since 40 */
typedef CPBand Band;
typedef CPPair Pair;

static void c_create_shell (void);
static void c_help_cb (Widget w, XtPointer client, XtPointer call);
static void c_helpon_cb (Widget w, XtPointer client, XtPointer call);
static void c_popdown_cb (Widget w, XtPointer client, XtPointer call);
static void c_close_cb (Widget w, XtPointer client, XtPointer call);
static void c_flist_cb (Widget w, XtPointer client, XtPointer call);
static void c_actlist_cb (Widget w, XtPointer client, XtPointer call);
static void c_skypoint_cb (Widget w, XtPointer client, XtPointer call);
static void c_go_cb (Widget w, XtPointer client, XtPointer call);
static int sky_point (void);
static void do_search (void);
static int get_options (double *sp, double *mp, int *wp, int *op);
static void free_band (Band bp[], int nb);
static int init_bands (double sep, double mag, Band **bpp);
static int find_close (Band bp[], int nb, double maxsep, int wander, int
    ownmoons, Pair **ppp);
static int dspl_pairs (Pair p[], int np, double sep);

static void c_create_flist_w (void);
static void c_flistok_cb (Widget w, XtPointer client, XtPointer call);
static void flistok_append_cb (void);
static void flistok_overwrite_cb (void);
static void make_flist (char *name, const char *how);
static void write_flist (FILE *fp);


static Widget cshell_w;		/* main shell */
static Widget sep_w;		/* text widget to hold max sep */
static Widget mag_w;		/* text widget to hold mag limit */
static Widget timestmp_w;	/* label for time stamp */
static Widget count_w;		/* label for count of objects in list */
static Widget list_w;		/* the list of close objects */
static Widget flist_w;		/* the file list dialog */
static Widget wander_w;		/* toggle to omit pairs of fixed objs*/
static Widget ownmoons_w;	/* toggle to omit a planet's own moons */
static Widget autoup_w;		/* toggle to automatically redo on updates */
static Widget autols_w;		/* toggle to automatically list on updates */

static char closecategory[] = "Close pairs"; 	/* Save category */

/* bring up Close pairs shell, creating if first time */
void
c_manage()
{
	if (!cshell_w) {
	    c_create_shell();
	    c_create_flist_w ();
	}
	XtPopup (cshell_w, XtGrabNone);
	set_something (cshell_w, XmNiconic, (XtArgVal)False);
}

/* called when time has advanced.
 * compute a new Close list if desired.
 */
/* ARGSUSED */
void
c_update (Now * np, int force)
{
	if (!isUp(cshell_w) || !XmToggleButtonGetState (autoup_w))
	    return;

	do_search();
}


/* called to put up or remove the watch cursor.  */
void
c_cursor (Cursor c)
{
	Window win;

	if (cshell_w && (win = XtWindow(cshell_w)) != 0) {
	    Display *dsp = XtDisplay(cshell_w);
	    if (c)
		XDefineCursor (dsp, win, c);
	    else
		XUndefineCursor (dsp, win);
	}
}

/* create a form in a shell to allow user to work with the list. */
static void
c_create_shell ()
{
	typedef struct {
	    const char *label;	/* what goes on the help label */
	    const char *key;		/* string to call hlp_dialog() */
	} HelpOn;
	static HelpOn helpon[] = {
	    {"Intro...",	"CloseObjects"},
	    {"on Control...",	"CloseObjects_control"},
	    {"on Options...",	"CloseObjects_options"},
	    {"Misc...",		"CloseObjects_misc"},
	};
	Widget mb_w, pd_w, cb_w;
	Widget s_w;
	XmString str;
	Widget cform_w;
	Widget w;
	Arg args[20];
	int n;
	int i;
	
	/* create outter shell and form */

	n = 0;
	XtSetArg (args[n], XmNcolormap, xe_cm); n++;
	XtSetArg (args[n], XmNtitle, "xephem Close Pairs"); n++;
	XtSetArg (args[n], XmNiconName, "Close"); n++;
	XtSetArg (args[n], XmNdeleteResponse, XmUNMAP); n++;
	cshell_w = XtCreatePopupShell ("CloseObjs", topLevelShellWidgetClass,
							toplevel_w, args, n);
	setup_icon (cshell_w);
	set_something (cshell_w, XmNcolormap, (XtArgVal)xe_cm);
	XtAddCallback (cshell_w, XmNpopdownCallback, c_popdown_cb, NULL);
	sr_reg (cshell_w, "XEphem*CloseObjs.width", closecategory, 0);
	sr_reg (cshell_w, "XEphem*CloseObjs.height", closecategory, 0);
	sr_reg (cshell_w, "XEphem*CloseObjs.x", closecategory, 0);
	sr_reg (cshell_w, "XEphem*CloseObjs.y", closecategory, 0);

	n = 0;
	XtSetArg (args[n], XmNresizePolicy, XmRESIZE_NONE); n++;
	XtSetArg (args[n], XmNverticalSpacing, 5); n++;
	cform_w = XmCreateForm(cshell_w, motif_str("CloseSh"), args, n);
	XtAddCallback (cform_w, XmNhelpCallback, c_help_cb, NULL);
	XtManageChild (cform_w);

	/* create the menu bar across the top */

	n = 0;
	XtSetArg (args[n], XmNtopAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNrightAttachment, XmATTACH_FORM); n++;
	mb_w = XmCreateMenuBar (cform_w, motif_str("MB"), args, n);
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

	    /* make the Go button */

	    n = 0;
	    w = XmCreatePushButton (pd_w, motif_str("Run"), args, n);
	    XtAddCallback (w, XmNactivateCallback, c_go_cb, 0);
	    wtip (w, "Perform one scan for close pairs");
	    XtManageChild (w);

	    /* make the sky point button */

	    n = 0;
	    w = XmCreatePushButton (pd_w, motif_str("SkyPt"), args, n);
	    XtAddCallback (w, XmNactivateCallback, c_skypoint_cb, 0);
	    set_xmstring(w, XmNlabelString, "Sky point");
	    wtip (w, "Center the Sky View on the pair selected in the list");
	    XtManageChild (w);

	    /* make the file list button */

	    n = 0;
	    w = XmCreatePushButton (pd_w, motif_str("File"), args, n);
	    XtAddCallback (w, XmNactivateCallback, c_flist_cb, 0);
	    set_xmstring(w, XmNlabelString, "List to file...");
	    wtip (w, "Save the current list to a file");
	    XtManageChild (w);

	    /* add a separator */

	    n = 0;
	    w = XmCreateSeparator (pd_w, motif_str("Sep3"), args, n);
	    XtManageChild (w);

	    /* add the close button */

	    n = 0;
	    w = XmCreatePushButton (pd_w, motif_str("Close"), args, n);
	    XtAddCallback (w, XmNactivateCallback, c_close_cb, 0);
	    wtip (w, "Close this window");
	    XtManageChild (w);

	/* make the options pulldown */

	n = 0;
	pd_w = XmCreatePulldownMenu (mb_w, motif_str("OptionsPD"), args, n);

	    n = 0;
	    XtSetArg (args[n], XmNsubMenuId, pd_w);  n++;
	    XtSetArg (args[n], XmNmnemonic, 'O'); n++;
	    cb_w = XmCreateCascadeButton (mb_w, motif_str("OptionsCB"), args, n);
	    set_xmstring (cb_w, XmNlabelString, "Options");
	    XtManageChild (cb_w);

	    /* make the auto update button */

	    n = 0;
	    XtSetArg (args[n], XmNvisibleWhenOff, True); n++;
	    autoup_w = XmCreateToggleButton (pd_w, motif_str("AutoUp"), args, n);
	    set_xmstring(autoup_w, XmNlabelString, "Auto run");
	    wtip (autoup_w, "Whether to automatically perform a new scan after each Main menu Update.");
	    XtManageChild (autoup_w);
	    sr_reg (autoup_w, NULL, closecategory, 1);
	    
	    /* make the auto list button */

	    n = 0;
	    XtSetArg (args[n], XmNvisibleWhenOff, True); n++;
	    autols_w = XmCreateToggleButton (pd_w, motif_str("AutoList"), args, n);
	    set_xmstring(autols_w, XmNlabelString, "Auto list");
	    wtip (autols_w,
	     "Whether to automatically append each new scan to the list file.");
	    XtManageChild (autols_w);
	    sr_reg (autols_w, NULL, closecategory, 1);

	    /* make the button to omit fixed pairs */

	    n = 0;
	    XtSetArg (args[n], XmNvisibleWhenOff, True); n++;
	    wander_w = XmCreateToggleButton (pd_w, motif_str("OmitFixedPairs"), args, n);
	    set_xmstring(wander_w, XmNlabelString, "Omit fixed pairs");
	    wtip (wander_w, "Whether pairs of Fixed objects are not shown.");
	    XtManageChild (wander_w);
	    sr_reg (wander_w, NULL, closecategory, 1);

	    /* make the button to omit planets and their own satellites */

	    n = 0;
	    XtSetArg (args[n], XmNvisibleWhenOff, True); n++;
	    ownmoons_w = XmCreateToggleButton (pd_w, motif_str("OmitOwnMoons"), args, n);
	    set_xmstring(ownmoons_w, XmNlabelString, "Omit planet's own moons");
	    wtip (ownmoons_w,
		"Whether to skip pairs that are a planet and it's own moons.");
	    XtManageChild (ownmoons_w);
	    sr_reg (ownmoons_w, NULL, closecategory, 1);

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
		XtAddCallback (w, XmNactivateCallback, c_helpon_cb,
							(XtPointer)(hp->key));
		XtManageChild (w);
		XmStringFree(str);
	    }

	/* make the separation label and entry field */

	n = 0;
	XtSetArg (args[n], XmNtopAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNtopWidget, mb_w); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_POSITION); n++;
	XtSetArg (args[n], XmNleftPosition, 20); n++;
	XtSetArg (args[n], XmNrightAttachment, XmATTACH_POSITION); n++;
	XtSetArg (args[n], XmNrightPosition, 47); n++;
	XtSetArg (args[n], XmNalignment, XmALIGNMENT_END); n++;
	w = XmCreateLabel (cform_w, motif_str("SepLabel"), args, n);
	set_xmstring (w, XmNlabelString, "Max Sep (degs): ");
	XtManageChild (w);

	n = 0;
	XtSetArg (args[n], XmNtopAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNtopWidget, mb_w); n++;
	XtSetArg (args[n], XmNrightAttachment, XmATTACH_POSITION); n++;
	XtSetArg (args[n], XmNrightPosition, 80); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_POSITION); n++;
	XtSetArg (args[n], XmNleftPosition, 53); n++;
	XtSetArg (args[n], XmNcolumns, 10); n++;
	sep_w = XmCreateTextField (cform_w, motif_str("Sep"), args, n);
	wtip (sep_w, "Enter desired max separation to list");
	XtManageChild (sep_w);

	/* make the limiting mag label and entry field */

	n = 0;
	XtSetArg (args[n], XmNtopAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNtopWidget, sep_w); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_POSITION); n++;
	XtSetArg (args[n], XmNleftPosition, 20); n++;
	XtSetArg (args[n], XmNrightAttachment, XmATTACH_POSITION); n++;
	XtSetArg (args[n], XmNrightPosition, 47); n++;
	XtSetArg (args[n], XmNalignment, XmALIGNMENT_END); n++;
	w = XmCreateLabel (cform_w, motif_str("MagLabel"), args, n);
	set_xmstring (w, XmNlabelString, "Mag limit: ");
	XtManageChild (w);

	n = 0;
	XtSetArg (args[n], XmNtopAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNtopWidget, sep_w); n++;
	XtSetArg (args[n], XmNrightAttachment, XmATTACH_POSITION); n++;
	XtSetArg (args[n], XmNrightPosition, 80); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_POSITION); n++;
	XtSetArg (args[n], XmNleftPosition, 53); n++;
	XtSetArg (args[n], XmNcolumns, 10); n++;
	mag_w = XmCreateTextField (cform_w, motif_str("Mag"), args, n);
	wtip (mag_w, "Enter desired limiting magnitude");
	XtManageChild (mag_w);

	/* make a separator */

	n = 0;
	XtSetArg (args[n], XmNtopAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNtopWidget, mag_w); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNrightAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNseparatorType, XmDOUBLE_LINE); n++;
	s_w = XmCreateSeparator (cform_w, motif_str("Sep1"), args, n);
	XtManageChild (s_w);

	/* make the list count label */

	n = 0;
	XtSetArg (args[n], XmNtopAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNtopWidget, s_w); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNrightAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNalignment, XmALIGNMENT_CENTER); n++;
	count_w = XmCreateLabel (cform_w, motif_str("Count"), args, n);
	set_xmstring (count_w, XmNlabelString, "0 Pairs");
	XtManageChild (count_w);

	/* make the time stamp label at the bottom */

	n = 0;
	XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNrightAttachment, XmATTACH_FORM); n++;
	timestmp_w = XmCreateLabel (cform_w, motif_str("TSL"), args, n);
	set_xmstring (timestmp_w, XmNlabelString, " -- ");
	wtip (timestmp_w, "Date and Time for which data are computed");
	XtManageChild (timestmp_w);

	/* make the list between the count and the time */

	n = 0;
	XtSetArg (args[n], XmNtopAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNtopWidget, count_w); n++;
	XtSetArg (args[n], XmNbottomAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNbottomWidget, timestmp_w); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNleftOffset, 10); n++;
	XtSetArg (args[n], XmNrightAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNrightOffset, 10); n++;
	XtSetArg (args[n], XmNselectionPolicy, XmBROWSE_SELECT); n++;
	XtSetArg (args[n], XmNlistSizePolicy, XmCONSTANT); n++;
	list_w = XmCreateScrolledList (cform_w, motif_str("List"), args, n);
	XtAddCallback (list_w, XmNdefaultActionCallback, c_actlist_cb, NULL);
	wtip (list_w, "The list of close pairs");
	XtManageChild (list_w);
}

/* called when the general help key is pressed */
/* ARGSUSED */
static void
c_help_cb (Widget w, XtPointer client, XtPointer call)
{
	static const char *msg[] = {
"Select desired max separation and viewpoint, then Control->Start to find all",
"pairs of objects separated by less than the given angular distance.",
};
	
	hlp_dialog ("CloseObjects", msg, XtNumber(msg));
}

/* called when any of the individual help entries are selected.
 * client contains the string for hlp_dialog().
 */
/* ARGSUSED */
static void
c_helpon_cb (Widget w, XtPointer client, XtPointer call)
{
	hlp_dialog ((char *)client, NULL, 0);
}

/* callback from file List control button. */
/* ARGSUSED */
static void
c_flist_cb (Widget w, XtPointer client, XtPointer call)
{
	XtManageChild (flist_w);
}

/* called when our toplevel shell is popped down */
/* ARGSUSED */
static void
c_popdown_cb (Widget w, XtPointer client, XtPointer call)
{
	if (XtIsManaged(flist_w))
	    XtUnmanageChild (flist_w);
}

/* called when the Close pushbutton is activated */
/* ARGSUSED */
static void
c_close_cb (Widget w, XtPointer client, XtPointer call)
{
	/* let the popdown do the rest of the work */
	XtPopdown (cshell_w);
}

/* called when a list item is double-clicked */
/* ARGSUSED */
static void
c_actlist_cb (Widget w, XtPointer client, XtPointer call)
{
	(void) sky_point();
}

/* called when the Sky Point pushbutton is activated */
/* ARGSUSED */
static void
c_skypoint_cb (Widget w, XtPointer client, XtPointer call)
{
	if (sky_point() < 0)
	    xe_msg (1, "First select a line from the list.");
}

/* called when the Perform Search pushbutton is activated */
/* ARGSUSED */
static void
c_go_cb (Widget w, XtPointer client, XtPointer call)
{
	do_search();
}

/* tell sky view to point to the first object named in the current selection.
 * return 0 if ok, else -1.
 */
static int
sky_point()
{
	char *sel;
	char objname[MAXNM];
	XmStringTable si;
	int sic;
	DBScan dbs;
	Obj *op;
	int i;

	/* get the current select item, if any */
	get_something (list_w, XmNselectedItemCount, (XtArgVal)&sic);
	if (sic < 1)
	    return (-1);
	get_something (list_w, XmNselectedItems, (XtArgVal)&si); /* don't free*/
	XmStringGetLtoR (si[0], XmSTRING_DEFAULT_CHARSET, &sel); /* free */

	/* extract the name of the first object -- see dspl_pairs's formating */
	(void) str_fill (objname, sel+7, sizeof(objname));
	XtFree (sel);
	objname[sizeof(objname)-1] = '\0';
	for (i = MAXNM-2; i >= 0; --i)
	    if (objname[i] == ' ')
		objname[i] = '\0';
	    else
		break;

	/* scan the db for the object */
	for (db_scaninit (&dbs, ALLM, NULL, 0); (op = db_scan(&dbs)) != NULL; )
	    if (strcmp (op->o_name, objname) == 0)
		break;

	/* point sky if found */
	if (op)
	    sv_point (op);
	else
	    xe_msg (1, "Can not find `%s' in memory!", objname);

	return (0);
}


static void
do_search()
{
	int als = XmToggleButtonGetState(autols_w);
	double sep;	/* desired max separation, rads */
	double mag;	/* limiting magnitude */
	int wander;	/* 1 to limit list to at least one wanderer */
	int ownmoons;	/* 1 to omit planet's own moons */
	Band *bp = NULL;/* malloced array of nb bands */
	int nb;		/* number of dec (or alt) bands */
	Pair *pp = NULL;/* malloced list of close pairs */
	int np;		/* number of pairs */

	/* retrieve user option settings */
	if (get_options (&sep, &mag, &wander, &ownmoons) < 0)
	    return;

	/* ok, let's get to the real work */
	watch_cursor (1);

	/* compute band size, deal and sort objects into their own and adjacent
	 * bands.
	 */
	nb = init_bands (sep, mag, &bp);
	if (nb < 0) {
	    watch_cursor (0);
	    return;
	}

	/* look through bands for all pairs closer than sep.
	 * form sorted lists of them in malloced pp array.
	 */
	np = find_close (bp, nb, sep, wander, ownmoons, &pp);

	/* finished with the bands now */
	free_band (bp, nb);

	/* report what we found */
	if (np > 0)
	    (void) dspl_pairs (pp, np, sep);
	else if (!als)
	    xe_msg (1, "No such pairs found.");

	/* add to file if on */
	if (als)
	    flistok_append_cb ();

	/* finished */
	if (pp)
	    free ((char *)pp);
	watch_cursor (0);
}

/* retrieve the desired separation and other user option settings.
 * return 0 if ok, else -1
* @param sp max separation, rads
* @param mp limiting magnitude
* @param wp wanderer flag
* @param op ownmoons flag
 */
static int
get_options (double * sp, double * mp, int *wp, int *op)
{
	char *str;

	str = XmTextFieldGetString (sep_w);
	*sp = degrad(atod(str));
	XtFree (str);
	if (*sp < MINSEP) {
	    xe_msg (1, "Please specify a max separation >= %g degrees.",
	    							raddeg(MINSEP));
	    return (-1);
	}

	str = XmTextFieldGetString (mag_w);
	*mp = atod(str);
	XtFree (str);

	*wp = XmToggleButtonGetState (wander_w);

	*op = XmToggleButtonGetState (ownmoons_w);

	return (0);
}

/* free a list of nb Bands.  [patched] 40: data/closepairs.cpp */
static void
free_band (Band bp[], int nb)
{
	cp_free_band (bp, nb);
}

/* build up the array of bands.  [patched] 40: data/closepairs.cpp */
static int
init_bands (double sep, double mag, Band **bpp)
{
	return (cp_init_bands (sep, mag, bpp, pm_set));
}


/* malloc and fill *ppp with the close pairs in the sorted bands.  [patched] 40:
 * data/closepairs.cpp */
static int
find_close (Band bp[], int nb, double maxsep, int wander, int ownmoons, Pair **ppp)
{
	return (cp_find_close (bp, nb, maxsep, wander, ownmoons, ppp, pm_set));
}



/* fill the list widget with the given set of pairs.
 * also update the attendent messages.
 * return 0 if ok else -1.
 */
static int
dspl_pairs (Pair pp[], int np, double sep)
{
	XmString *xmstrtbl;
	char buf[128];
	int ns;
	int i;

	/* sort, drop duplicates, format.  [patched] 40: data/closepairs.cpp */
	std::vector<std::string> lines;
	cp_lines (pp, np, lines, pm_set);
	ns = (int)lines.size();
	xmstrtbl = (XmString *) malloc ((ns ? ns : 1) * sizeof(XmString));
	if (!xmstrtbl) {
	    xe_msg (1, "No memory for %d XmStrings", np);
	    return (-1);
	}
	for (i = 0; i < ns; i++)
	    xmstrtbl[i] = XmStringCreateSimple (const_cast<char *>(lines[i].c_str()));

	/* reload the list */
	XtUnmanageChild (list_w);
	XmListDeleteAllItems (list_w);
	XmListAddItems (list_w, xmstrtbl, ns, 0);
	XtManageChild (list_w);

	/* finished with xmstrtbl */
	for (i = 0; i < ns; i++) 
	    XmStringFree (xmstrtbl[i]);
	free ((char *)xmstrtbl);

	/* update the messages.  [patched] 40: data/closepairs.cpp */
	cp_count_msg (buf, ns, sep);
	set_xmstring (count_w, XmNlabelString, buf);
	timestamp (mm_get_now(), timestmp_w);

	pm_set (100);

	return (0);
}

/* create the list filename prompt */
static void
c_create_flist_w()
{
	Arg args[20];
	Widget tw;
	int n;

	n = 0;
	XtSetArg (args[n], XmNcolormap, xe_cm); n++;
	XtSetArg(args[n], XmNmarginWidth, 20);  n++;
	XtSetArg(args[n], XmNmarginHeight, 20);  n++;
	flist_w = XmCreatePromptDialog (cshell_w, "CloseList", args,n);
	set_something (flist_w, XmNcolormap, (XtArgVal)xe_cm);
	set_xmstring (flist_w, XmNdialogTitle, "xephem Close list");
	set_xmstring (flist_w, XmNselectionLabelString, "File name:");
	tw = XmSelectionBoxGetChild(flist_w, XmDIALOG_TEXT);
	defaultTextFN (tw, 1, "closelist.txt", NULL);
	sr_reg (tw, NULL, closecategory, 1);
	XtUnmanageChild (XmSelectionBoxGetChild(flist_w, XmDIALOG_HELP_BUTTON));
	XtAddCallback (flist_w, XmNokCallback, c_flistok_cb, NULL);
	XtAddCallback (flist_w, XmNmapCallback, prompt_map_cb, NULL);
}

/* called when the Ok button is hit in the file flist prompt */
/* ARGSUSED */
static void
c_flistok_cb (Widget w, XtPointer client, XtPointer call)
{
	char buf[1024];
	int icount;
	char *name;

	get_xmstring(w, XmNtextString, &name);

	if (strlen(name) == 0) {
	    xe_msg (1, "Please enter a file name.");
	    XtFree (name);
	    return;
	}

	get_something (list_w, XmNitemCount, (XtArgVal)&icount);
	if (icount == 0) {
	    xe_msg (1, "No items in list -- no file action.");
	    XtFree (name);
	    return;
	}

	if (existd (name,NULL) == 0 && confirm()) {
	    (void) sprintf (buf, "%s exists:\nAppend or Overwrite?", name);
	    query (cshell_w, buf, "Append", "Overwrite", "Cancel",
				flistok_append_cb, flistok_overwrite_cb, NULL);
	} else
	    flistok_overwrite_cb();

	XtFree (name);
}

/* called when we want to append to a flist file */
static void
flistok_append_cb ()
{
	char *name;

	get_xmstring (flist_w, XmNtextString, &name);
	make_flist (name, "a");
	XtFree (name);
}

/* called when we want to ceate a new flist file */
static void
flistok_overwrite_cb ()
{
	char *name;

	get_xmstring (flist_w, XmNtextString, &name);
	make_flist (name, "w");
	XtFree (name);
}

/* open the named flist file "a" or "w" and fill it in. */
static void
make_flist (char * name, const char * how)
{
	FILE *fp = fopend (name, NULL, how);

	if (fp) {
	    write_flist (fp);
	    (void) fclose (fp);
	} else {
	    XmToggleButtonSetState (autols_w, False, False);
	    XmToggleButtonSetState (autoup_w, False, False);
	}
}

/* write out all objects currently in the list, with header, to fp */
static void
write_flist (FILE * fp)
{
	XmStringTable items;
	int icount;
	char *p;
	int i;

	get_something (list_w, XmNitemCount, (XtArgVal)&icount);
	if (icount <= 0)
	    return;

	watch_cursor(1);

	get_xmstring (count_w, XmNlabelString, &p);
	(void) fprintf (fp, "%s", p);
	XtFree (p);
	get_xmstring (timestmp_w, XmNlabelString, &p);
	(void) fprintf (fp, " at %s\n", p);
	XtFree (p);

	get_something (list_w, XmNitems, (XtArgVal)&items);

	for (i = 0; i < icount; i++) {
	    XmStringGetLtoR (items[i], XmSTRING_DEFAULT_CHARSET, &p);
	    (void) fprintf (fp, "%s\n", p);
	    XtFree (p);
	}

	watch_cursor(0);
}

