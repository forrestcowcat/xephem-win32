/* code to manage the stuff on the search menu.
 * to show all names, entries are built from db_dups() list, not the real db.
 */

#include "strfill.h"
#include <stdio.h>
#include <ctype.h>
#include <math.h>
#include <stdlib.h>
#include <string>

#include <X11/Xlib.h>
#include <Xm/Xm.h>
#include <Xm/Form.h>
#include <Xm/Frame.h>
#include <Xm/Label.h>
#include <Xm/PushB.h>
#include <Xm/ToggleB.h>
#include <Xm/RowColumn.h>
#include <Xm/ScrollBar.h>
#include <Xm/SelectioB.h>
#include <Xm/Separator.h>
#include <Xm/TextF.h>
#include <Xm/Text.h>

#include "xephem.h"
#include "objinfo.h"


static void obj_unsetinfo (void);
static void obj_setinfo (Obj *op);
static void obj_create_shell (void);
static void obj_ctl_cb (Widget w, XtPointer client, XtPointer call);
static void obj_help (void);
static void obj_type_cb (Widget w, XtPointer client, XtPointer call);
static void obj_select_cb (Widget w, XtPointer client, XtPointer call);
static void obj_scroll_cb (Widget w, XtPointer client, XtPointer call);
static void obj_srch_cb (Widget w, XtPointer client, XtPointer call);
static void obj_newlist (void);
static void obj_setnames (void);
static void dbFld (Obj *op);
static OIType type_on (void);


#define	NBTNS		20		/* number of buttons in name list */
#define	SB_WIDTH	12		/* scroll bar width, pixels */

static Widget objshell_w;		/* overall shell */
static Widget scroll_w;			/* scroll widget */
static Widget copt_w;			/* text widet to show cop info */
static Widget showgal_w;		/* PB whether display gallery image */
static Widget edb_w;			/* text widet to show edb form */
static Widget srch_w;			/* the search text field */
static Widget ss_w;			/* display only solar system objs */
static Widget ds_w;			/* display only deep sky objs */
static Widget es_w;			/* display only earth sat objs */
static Widget st_w;			/* display only stellar objs */
static Widget bi_w;			/* display only binary stars */
static Widget all_w;			/* display all objs */
static Widget tel_w;			/*PB to send obj to external app */

static Widget namepb_w[NBTNS];		/* each name selection button */
static Obj *cop;			/* current obj being displayed */
static int newdb;			/* set when db changed & we are down */
static int myfav;			/* avoid rebuild when we set fav here */
/* [patched] 64: the names of the current type, and the search, are data/objinfo.cpp's */
static ObjIndex names;
#define	mtdups		names.list	/* dupnames matching current type */
#define	nmtdups		((int)names.list.size())	/* number of them */
static int topi;			/* mtdups index of top button */

/* bottom control panel buttons */
enum {
    /* [patched] 11: POINT is a type in windows.h (requested by Forrest Cowcat) */
    SKYPOINT, SETTEL, FAVORITE, SHOWGAL, CANCEL, HELP
};

static char objcategory[] = "Date index";	/* Save category */

/* called by the main menu pick.
 * create the main form, if this is the first time we've been called.
 * then we go for it.
 */
void
obj_manage()
{
	if (!objshell_w) {
	    obj_create_shell();
	    newdb = 1;	/* force a fresh list */
	}
	
	/* we don't bother to update the scrolled area while we are down
	 * but this flag tells us it has changed so we do it when coming up.
	 */
	if (newdb) {
	    obj_newlist();
	    newdb = 0;
	}

	XtSetSensitive (tel_w, telIsOn());
	XtPopup (objshell_w, XtGrabNone);
	set_something (objshell_w, XmNiconic, (XtArgVal)False);
}

/* called when a font has changed */
void
obj_newres()
{
	if (cop)
	    obj_setinfo(cop);
}

/* called when the db has changed.
 * we don't care whether it was appended or deleted because we need to 
 * rebuild the whole list either way.
 * if we are not up, don't bother building a new scrolled list, but 
 * set a flag so we know we need to the next time we do come up.
 * N.B. ignore the case when we are called because we set a new fav.
 */
/* ARGSUSED */
void
obj_newdb(int appended)
{
	/* the current object may be gone with its catalog (BUGFIXES 45) */
	if (!appended)
	    cop = NULL;

	if (!isUp(objshell_w)) {
	    newdb = 1;
	    return;
	}

	if (!myfav)
	    obj_newlist();
}

/* called to put up or remove the watch cursor.  */
void
obj_cursor (Cursor c)
{
	Window win;

	if (objshell_w && (win = XtWindow(objshell_w)) != 0) {
	    Display *dsp = XtDisplay(objshell_w);
	    if (c)
		XDefineCursor (dsp, win, c);
	    else
		XUndefineCursor (dsp, win);
	}
}

/* called once to build the basic shell and form.
 */
static void
obj_create_shell ()
{
	typedef struct {
	    int id;
	    Widget *wp;
	    const char *name;
	    const char *label;
	    const char *tip;
	} Btns;
	static Btns ctlbtns[] = {
	    {CANCEL, NULL, NULL, "Close",
	    	"Center Sky View on this Object and mark"},
	    {SKYPOINT, NULL, NULL, "Sky Point",
	    	"Mark this object on Sky View, recentering if out of field"},
	    {SHOWGAL, &showgal_w, NULL, "Show in\nGallery",
	        "Show the Gallery image of this target"},
	    {FAVORITE, NULL, NULL, "Save as\nFavorite",
		"Add this object to list of Favorites"},
	    {SETTEL, &tel_w, NULL, "Telescope\nGoto",
		"Send coordinates of this Object to an external application"},
	    {HELP, NULL, NULL, "Help",
		"Display detailed help information"},
	};
	static Btns typebtns[] = {
	    {0, &all_w, "All",     "All",       "List objects of all types"},
	    {0, &ds_w,  "DeepSky", "Deep sky",  "List deep sky objects"},
	    {0, &st_w,  "Stellar", "Stellar",   "List stellar objects"},
	    {0, &bi_w,  "Binaries","Binaries",  "List binary systems"},
	    {0, &ss_w,  "SolSys",  "Sol sys",   "List objects in solar system"},
	    {0, &es_w,  "EarthSat","Earth sat", "List earth satellites"},
	};
	Widget typrb_w;
	Widget namerc_w;
	Widget objform_w;
	Widget ctl_w;
	Widget srchpb_w;
	Widget edbl_w;
	Widget w;
	Arg args[20];
	int n;
	int i;

	/* create shell */
	n = 0;
	XtSetArg (args[n], XmNallowShellResize, True); n++;
	XtSetArg (args[n], XmNcolormap, xe_cm); n++;
	XtSetArg (args[n], XmNtitle, "xephem Loaded Object Index"); n++;
	XtSetArg (args[n], XmNiconName, "Objects"); n++;
	XtSetArg (args[n], XmNdeleteResponse, XmUNMAP); n++;
	objshell_w = XtCreatePopupShell ("Objects", topLevelShellWidgetClass,
							toplevel_w, args, n);
	setup_icon (objshell_w);
	set_something (objshell_w, XmNcolormap, (XtArgVal)xe_cm);
	sr_reg (objshell_w, "XEphem*Objects.x", objcategory, 0);
	sr_reg (objshell_w, "XEphem*Objects.y", objcategory, 0);

	/* create form */
	n = 0;
	XtSetArg (args[n], XmNallowOverlap, False); n++;
	XtSetArg (args[n], XmNallowShellResize, True); n++;
	XtSetArg (args[n], XmNhorizontalSpacing, 5); n++;
	XtSetArg (args[n], XmNverticalSpacing, 5); n++;
	XtSetArg (args[n], XmNmarginHeight, 10); n++;
	XtSetArg (args[n], XmNmarginWidth, 10); n++;
	objform_w = XmCreateForm (objshell_w, motif_str("ObjF"), args, n);
	set_something (objform_w, XmNcolormap, (XtArgVal)xe_cm);
	XtAddCallback (objform_w, XmNhelpCallback, obj_ctl_cb, (XtPointer)(intptr_t)HELP);
	XtManageChild (objform_w);

	/* make a form to hold the bottom control buttons */

	n = 0;
	XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNrightAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNfractionBase, 35); n++;
	ctl_w = XmCreateForm (objform_w, motif_str("CtlForm"), args, n);
	XtManageChild (ctl_w);

	    /* make the control buttons */

	    for (i = 0; i < (int)XtNumber(ctlbtns); i++) {
		Btns *bp = &ctlbtns[i];
		n = 0;
		XtSetArg (args[n], XmNtopAttachment, XmATTACH_FORM); n++;
		XtSetArg (args[n], XmNtopOffset, 10); n++;
		XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
		XtSetArg (args[n], XmNbottomOffset, 10); n++;
		XtSetArg (args[n], XmNleftAttachment, XmATTACH_POSITION); n++;
		XtSetArg (args[n], XmNleftPosition, i*6); n++;
		XtSetArg (args[n], XmNrightAttachment, XmATTACH_POSITION); n++;
		XtSetArg (args[n], XmNrightPosition, 5 + i*6); n++;
		w = XmCreatePushButton (ctl_w, motif_str("OCB"), args, n);
		XtAddCallback (w, XmNactivateCallback, obj_ctl_cb,
							(XtPointer)(intptr_t)bp->id);
		set_xmstring (w, XmNlabelString, bp->label);
		wtip (w, bp->tip);
		XtManageChild (w);
		if (bp->wp)
		    *bp->wp = w;
	    }

	/* text field to show edb form */

	n = 0;
	XtSetArg (args[n], XmNbottomAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNbottomWidget, ctl_w); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_FORM); n++;
	edbl_w = XmCreateLabel(objform_w, motif_str("EL"), args, n);
	set_xmstring (edbl_w, XmNlabelString, ".edb:");
	XtManageChild (edbl_w);

	n = 0;
	XtSetArg (args[n], XmNbottomAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNbottomWidget, ctl_w); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNleftWidget, edbl_w); n++;
	XtSetArg (args[n], XmNrightAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNeditable, False); n++;
	XtSetArg (args[n], XmNcursorPositionVisible, True); n++; /* scrollable*/
	XtSetArg (args[n], XmNblinkRate, 0); n++;
	edb_w = XmCreateTextField(objform_w, motif_str("OT"), args, n);
	wtip (edb_w, "XEphem's .edb file format for this object");
	XtManageChild (edb_w);

	/* make the type control radio box . */

	n = 0;
	XtSetArg (args[n], XmNtopAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNrightAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNorientation, XmVERTICAL); n++;
	XtSetArg (args[n], XmNpacking, XmPACK_COLUMN); n++;
	XtSetArg (args[n], XmNnumColumns, XtNumber(typebtns)); n++;
	typrb_w = XmCreateRadioBox (objform_w, motif_str("TypeRB"), args, n);
	XtManageChild (typrb_w);

	    for (i = 0; i < (int)XtNumber(typebtns); i++) {
		Btns *bp = &typebtns[i];
		n = 0;
		XtSetArg (args[n], XmNmarginLeft, 2); n++;
		w = XmCreateToggleButton (typrb_w, motif_str(bp->name), args, n);
		XtAddCallback (w, XmNvalueChangedCallback, obj_type_cb, 0);
		set_xmstring (w, XmNlabelString, bp->label);
		wtip (w, bp->tip);
		sr_reg (w, NULL, objcategory, 0);
		XtManageChild (w);
		*bp->wp = w;
	    }

	/* make the scrollbar on the right edge */

	n = 0;
	XtSetArg (args[n], XmNtopAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNtopWidget, typrb_w); n++;
	XtSetArg (args[n], XmNbottomAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNbottomWidget, edb_w); n++;
	XtSetArg (args[n], XmNrightAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNpageIncrement, NBTNS-1); n++;
	XtSetArg (args[n], XmNminimum, 0); n++;
	XtSetArg (args[n], XmNwidth, SB_WIDTH); n++;
	scroll_w = XmCreateScrollBar (objform_w, motif_str("ScrollB"), args, n);
	XtAddCallback (scroll_w, XmNdragCallback, obj_scroll_cb, 0);
	XtAddCallback (scroll_w, XmNvalueChangedCallback, obj_scroll_cb, 0);
	XtManageChild (scroll_w);

	/* make an rc to hold the scroll buttons */

	n = 0;
	XtSetArg (args[n], XmNtopAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNtopWidget, typrb_w); n++;
	XtSetArg (args[n], XmNbottomAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNbottomWidget, edb_w); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_POSITION); n++;
	XtSetArg (args[n], XmNleftPosition, 60); n++;
	XtSetArg (args[n], XmNrightAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNrightWidget, scroll_w); n++;
	namerc_w = XmCreateRowColumn (objform_w, motif_str("NameRC"), args, n);
	XtManageChild (namerc_w);

	    for (i = 0; i < NBTNS; i++) {
		n = 0;
		w = XmCreatePushButton (namerc_w, motif_str("NamePB"), args, n);
		XtAddCallback (w, XmNactivateCallback, obj_select_cb,
								(XtPointer)(intptr_t)i);
		XtManageChild (w);
		wtip (w, "Click to view any Object's definition");
		namepb_w[i] = w;
	    }


	/* make the search pb and its text field */

	n = 0;
	XtSetArg (args[n], XmNtopAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNtopWidget, typrb_w); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_FORM); n++;
	srchpb_w = XmCreatePushButton (objform_w, motif_str("SrchL"), args, n);
	set_xmstring (srchpb_w, XmNlabelString, "Search:");
	XtAddCallback (srchpb_w, XmNactivateCallback, obj_srch_cb, NULL);
	wtip (srchpb_w,
	    "Scan for next Object in memory whose name matches glob at right");
	XtManageChild (srchpb_w);

	n = 0;
	XtSetArg (args[n], XmNtopAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNtopWidget, typrb_w); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNleftWidget, srchpb_w); n++;
	XtSetArg (args[n], XmNrightAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNrightWidget, namerc_w); n++;
	XtSetArg (args[n], XmNmaxLength, MAXNM-1); n++;
	srch_w = XmCreateTextField (objform_w, motif_str("SrchTF"), args, n);
	wtip (srch_w, "Enter glob, click Search or type RETURN to search");
	XtAddCallback (srch_w, XmNactivateCallback, obj_srch_cb, NULL);
	XtManageChild (srch_w);

#if XmVersion >= 1001
	/* init kb focus here if possible */
	XmProcessTraversal (srch_w, XmTRAVERSE_CURRENT);
	XmProcessTraversal (srch_w, XmTRAVERSE_CURRENT);
#endif

	/* make a R/O text field to show current object info */

	n = 0;
	XtSetArg (args[n], XmNtopAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNtopWidget, srch_w); n++;
	XtSetArg (args[n], XmNbottomAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNbottomWidget, edb_w); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNrightAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNrightWidget, namerc_w); n++;
	XtSetArg (args[n], XmNeditable, False); n++;
	XtSetArg (args[n], XmNeditMode, XmMULTI_LINE_EDIT); n++;
	XtSetArg (args[n], XmNcursorPositionVisible, False); n++;
	XtSetArg (args[n], XmNblinkRate, 0); n++;
	copt_w = XmCreateText(objform_w, motif_str("OT"), args, n);
	wtip (copt_w, "Database fields for selected object");
	XtManageChild (copt_w);
}

/* display info about op
 */
static void
obj_setinfo(Obj *op)
{
	Now *np = mm_get_now();
	short nc;

	if (!objshell_w)
	    return;

	/* get field width */
	XtVaGetValues (copt_w, XmNcolumns, &nc, NULL);

	/* [patched] 64: formatted by data/objinfo.cpp */
	std::string buf = oi_info (np, op, nc, pref_get(PREF_DATE_FORMAT));

	/* display */
	XmTextSetString (copt_w, &buf[0]);

	/* whether in gallery */
	XtSetSensitive (showgal_w, gal_opfind(op) >= 0);

	/* .edb too */
	dbFld (op);
}

static void
dbFld (Obj *op)
{
	char dbuf[1024];

	db_write_line (op, dbuf);
	XmTextFieldSetString (edb_w, dbuf);
}

/* erase info about object
 */
static void
obj_unsetinfo()
{
	if (!objshell_w)
	    return;

	XmTextSetString (copt_w, motif_str(""));
}

/* callback from any of the botton control buttons.
 * id is in client.
 */
/* ARGSUSED */
static void
obj_ctl_cb (Widget w, XtPointer client, XtPointer call)
{
	int id = (int)((intptr_t) client);

	switch (id) {
	case CANCEL:
	    XtPopdown (objshell_w);
	    break;

	case SKYPOINT:
	    if (cop) {
		db_update (cop);
		sv_point (cop);
	    } else
		xe_msg (1, "No current object");
	    break;

	case FAVORITE:
	    if (cop) {
		myfav = 1;
		fav_add (cop);
		myfav = 0;
	    } else
		xe_msg (1, "No current object");
	    break;

	case SHOWGAL:
	    if (cop)
		gal_opscroll (cop);
	    else
		xe_msg (1, "No current object");
	    break;

	case SETTEL:
	    if (cop) {
		db_update (cop);
		telGoto (cop);
	    } else
		xe_msg (1, "No current object");
	    break;

	case HELP:
	    obj_help();
	    break;
	}
}

static void
obj_help()
{
	static const char *msg[] = {
	    "List objects in memory, search for an object by name,",
	    "or assign it to a Favorite."
	};
	hlp_dialog ("Object", msg, sizeof(msg)/sizeof(msg[0]));
}

/* callback for what type of object toggles.
 * type is just determined by which TB is set.
 */
/* ARGSUSED */
static void
obj_type_cb (Widget w, XtPointer client, XtPointer call)
{
	if (XmToggleButtonGetState(w))
	    obj_newlist();
}

/* callback when an item is selected from the scrolled list.
 * client is the button number from 0.
 */
/* ARGSUSED */
static void
obj_select_cb (Widget w, XtPointer client, XtPointer call)
{
	int bi = (int)((intptr_t)client);
	int idx = topi + bi;

	/* guard a rouge button off the end of the list */
	if (idx >= nmtdups)
	    return;

	cop = mtdups[idx].op;
	obj_setinfo(cop);
}

/* callback when the scroll bar is moved.
 * scrollbar value is new topi.
 */
/* ARGSUSED */
static void
obj_scroll_cb (Widget w, XtPointer client, XtPointer call)
{
	XmScrollBarCallbackStruct *sp = (XmScrollBarCallbackStruct *)call;
	int idx = sp->value;

	/* guard rolling off end of the list */
	if (idx < 0 || idx >= nmtdups)
	    return;

	topi = idx;
	obj_setnames ();
}

/* callback when CR is hit in the Srch text field or when the Search: PB is
 * activated.
 * N.B. Since we are used by two different kinds of widgets don't use w or call.
 */
/* ARGSUSED */
static void
obj_srch_cb (Widget w, XtPointer client, XtPointer call)
{
	char *str;
	int idx;

	/* get string to find */
	str = XmTextFieldGetString (srch_w);

	/* scan list, resuming from last if the string is the same (BUGFIXES 44: it may be longer than a name) */
	idx = names.search (str);
	if (idx >= 0) {
	    int scrollidx;

	    /* set scroll bar, scroll only down to last whole set */
	    scrollidx = idx;
	    if (scrollidx > nmtdups - NBTNS)
		scrollidx = nmtdups - NBTNS;
	    if (scrollidx < 0)
		scrollidx = 0;		/* less than a set */
	    set_something (scroll_w, XmNvalue, (XtArgVal)scrollidx);

	    /* set buttons */
	    topi = idx;
	    obj_setnames ();

	    /* show info about the item and make current */
	    obj_setinfo(cop = mtdups[idx].op);
	} else
	    xe_msg (1, "%s: not found", str);

	XtFree (str);
}

/* set up and display first NBTNS of the dupnames list.
 */
static void
obj_newlist()
{
	int n, ssize, max;
	Arg args[20];

	watch_cursor(1);

	/* build list with just our types */
	names.newlist (type_on());

	/* set scrollbar limits, beware of 0 */
	max = nmtdups;
	if (max < 1)
	    max = 1;
	ssize = max;
	if (ssize > NBTNS)
	    ssize = NBTNS;
	n = 0;
	XtSetArg (args[n], XmNmaximum, max); n++;
	XtSetArg (args[n], XmNsliderSize, ssize); n++;
	XtSetArg (args[n], XmNvalue, 0); n++;
	XtSetValues (scroll_w, args, n);
	XtManageChild(scroll_w);

	topi = 0;
	obj_unsetinfo();
	obj_setnames();

	watch_cursor(0);
}

/* the type whose toggle is on ([patched] 64: ty_test, is_ss ... are in data/objinfo.cpp) */
static OIType
type_on()
{
	if (XmToggleButtonGetState(ss_w))
	    return (OI_SOLSYS);
	else if (XmToggleButtonGetState(ds_w))
	    return (OI_DEEPSKY);
	else if (XmToggleButtonGetState(es_w))
	    return (OI_EARTHSAT);
	else if (XmToggleButtonGetState(st_w))
	    return (OI_STELLAR);
	else if (XmToggleButtonGetState(bi_w))
	    return (OI_BINARIES);
	else
	    return (OI_ALL);
}

/* fill the name buttons with the next set starting at topi */
static void
obj_setnames()
{
	char name[MAXNM];
	int nb;		/* number of good buttons to set, turn off others */
	int i;		/* namepb_w[] index */

	nb = nmtdups - topi;
	if (nb > NBTNS)
	    nb = NBTNS;

	for (i = 0; i < NBTNS; i++) {
	    int sens;
	    if (i < nb) {
		sprintf (name, "%-*s", MAXNM-1, mtdups[topi+i].nm);
		buttonAsButton(namepb_w[i], 1);
		sens = 1;
	    } else {
		sprintf (name, "%-*s", MAXNM-1, "");
		buttonAsButton(namepb_w[i], 0);
		sens = 0;
	    }

	    XtSetSensitive (namepb_w[i], sens);
	    set_xmstring (namepb_w[i], XmNlabelString, name);
	}
}

