/* provide a simple observer's log facility.
 */

#include "strfill.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <time.h>
#include <ctype.h>

#include <string>

#include <Xm/Xm.h>
#include <Xm/RowColumn.h>
#include <Xm/Label.h>
#include <Xm/TextF.h>
#include <Xm/Text.h>
#include <Xm/Form.h>
#include <Xm/ToggleB.h>
#include <Xm/PushB.h>
#include <Xm/Separator.h>

#include "lilxml.h"
#include "xephem.h"
#include "obslog.h"

/* 67: the fields, the file and the listing are in data/obslog.cpp */
static ObsLog olog;

/* the widgets of each of logfields[] */
typedef struct {
    Widget tfw;				/* TF for display/entry */
    Widget ktb;				/* TB whether to use as sort key */
    Widget ltb;				/* TB whether to list */
    Widget stb;				/* TB whether to use as search key */
} LogRow;
static LogRow logrows[LOG_NFLDS];

#define	NFLDS	LOG_NFLDS
#define	TFCOL	20			/* n text field columns */
#define	TFROW	5			/* text field rows in notes field */

#define	KTBPOS	0			/* position % for sort key TB */
#define	LTBPOS	8			/* position % for list TB */
#define	STBPOS	16			/* position % for search TB */
#define	LPOS	24			/* position % for label */
#define	LTFPOS	55			/* position % of text field left side */

static void ol_create(void);
static void oll_create(void);
static void ol_key_cb (Widget w, XtPointer client, XtPointer call);
static void ol_help_cb (Widget w, XtPointer client, XtPointer call);
static void ol_close_cb (Widget w, XtPointer client, XtPointer call);
static void ol_list_cb (Widget w, XtPointer client, XtPointer call);
static void ol_add_cb (Widget w, XtPointer client, XtPointer call);
static void ol1row (Widget rc_w, const LogField *lp, LogRow *rp);
static void ol_fetch (void);
static void ol_writeLB(void);
static void ol_listLB(void);
static void oll_save_cb (Widget w, XtPointer client, XtPointer call);
static void oll_save(void);
static void oll_close_cb (Widget w, XtPointer client, XtPointer call);
static void oll_info_eh (Widget w, XtPointer client, XEvent *ev, Boolean *ctd);

static Widget olshell_w;		/* main shell */
static Widget ollshell_w;		/* list shell */
static Widget ollst_w;			/* scrolled list */
static Widget ollstf_w;			/* save text field */
static Widget notes_w;			/* notes Text */
static Widget notesltb_w;		/* notes list TB */
static Widget notesstb_w;		/* notes search TB */



static char olcategory[] = "Logbook";	/* save category */

/* bring up observer's log, create if first time */
void
ol_manage()
{
	if (!olshell_w) {
	    ol_create();
	    oll_create();
	}

	XtPopup (olshell_w, XtGrabNone);
	set_something (olshell_w, XmNiconic, (XtArgVal)False);
}

/* return whether logbook is currently showing */
int
ol_isUp()
{
	return(isUp(olshell_w));
}

/* fill log fields from given object, and Now */
void
ol_setObj (Obj *op)
{
	Now *np = mm_get_now();
	int i;

	ol_fetch();
	olog.setObj (np, op, mm_getsite());
	for (i = 0; i < (int)NFLDS; i++)
	    if (logrows[i].tfw)
		XmTextFieldSetString (logrows[i].tfw, motif_str(olog.value[i].c_str()));
}

/* called to put up or remove the watch cursor.  */
void
ol_cursor (Cursor c)
{
	Window win;

	if (olshell_w && (win = XtWindow(olshell_w)) != 0) {
	    Display *dsp = XtDisplay(olshell_w);
	    if (c)
		XDefineCursor (dsp, win, c);
	    else
		XUndefineCursor (dsp, win);
	}
}

/* create the observer log window */
static void
ol_create()
{
	Widget w, sep_w;
	Widget rc_w, fo_w;
	Arg args[20];
	int i, n;

	/* create the shell and form */

	n = 0;
	XtSetArg (args[n], XmNallowShellResize, True); n++;
	XtSetArg (args[n], XmNcolormap, xe_cm); n++;
	XtSetArg (args[n], XmNtitle, "xephem Observer's log"); n++;
	XtSetArg (args[n], XmNiconName, "Logbook"); n++;
	XtSetArg (args[n], XmNdeleteResponse, XmUNMAP); n++;
	olshell_w = XtCreatePopupShell ("Logbook", topLevelShellWidgetClass,
							toplevel_w, args, n);
	setup_icon (olshell_w);
	set_something (olshell_w, XmNcolormap, (XtArgVal)xe_cm);
	sr_reg (olshell_w, "XEphem*Logbook.x", olcategory, 0);
	sr_reg (olshell_w, "XEphem*Logbook.y", olcategory, 0);

	n = 0;
	XtSetArg (args[n], XmNverticalSpacing, 10); n++;
	XtSetArg (args[n], XmNmarginHeight, 10); n++;
	XtSetArg (args[n], XmNmarginWidth, 10); n++;
	XtSetArg (args[n], XmNfractionBase, 17); n++;
	fo_w = XmCreateForm (olshell_w, motif_str("LF"), args, n);
	XtAddCallback (fo_w, XmNhelpCallback, ol_help_cb, 0);
	XtManageChild (fo_w);

	/* controls attached across the bottom */

	n = 0;
	XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_POSITION); n++;
	XtSetArg (args[n], XmNleftPosition, 1); n++;
	XtSetArg (args[n], XmNrightAttachment, XmATTACH_POSITION); n++;
	XtSetArg (args[n], XmNrightPosition, 4); n++;
	w = XmCreatePushButton (fo_w, motif_str("Close"), args, n);
	wtip (w, "Close this window");
	XtAddCallback (w, XmNactivateCallback, ol_close_cb, 0);
	XtManageChild (w);

	n = 0;
	XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_POSITION); n++;
	XtSetArg (args[n], XmNleftPosition, 5); n++;
	XtSetArg (args[n], XmNrightAttachment, XmATTACH_POSITION); n++;
	XtSetArg (args[n], XmNrightPosition, 8); n++;
	w = XmCreatePushButton (fo_w, motif_str("List"), args, n);
	wtip (w, "List fields L of all logbook entries matching requirements selected with < > *, sorted by K");
	XtAddCallback (w, XmNactivateCallback, ol_list_cb, 0);
	XtManageChild (w);

	n = 0;
	XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_POSITION); n++;
	XtSetArg (args[n], XmNleftPosition, 9); n++;
	XtSetArg (args[n], XmNrightAttachment, XmATTACH_POSITION); n++;
	XtSetArg (args[n], XmNrightPosition, 12); n++;
	w = XmCreatePushButton (fo_w, motif_str("Add"), args, n);
	wtip (w, "Add above fields as a new entry in the log book");
	XtAddCallback (w, XmNactivateCallback, ol_add_cb, 0);
	XtManageChild (w);

	n = 0;
	XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_POSITION); n++;
	XtSetArg (args[n], XmNleftPosition, 13); n++;
	XtSetArg (args[n], XmNrightAttachment, XmATTACH_POSITION); n++;
	XtSetArg (args[n], XmNrightPosition, 16); n++;
	w = XmCreatePushButton (fo_w, motif_str("Help"), args, n);
	wtip (w, "Get more info about this window.");
	XtAddCallback (w, XmNactivateCallback, ol_help_cb, 0);
	XtManageChild (w);

	n = 0;
	XtSetArg (args[n], XmNbottomAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNbottomWidget, w); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNrightAttachment, XmATTACH_FORM); n++;
	sep_w = XmCreateSeparator (fo_w, motif_str("LS"), args, n);
	XtManageChild (sep_w);

	/* rc for the tags */

	n = 0;
	XtSetArg (args[n], XmNtopAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNrightAttachment, XmATTACH_FORM); n++;
	rc_w = XmCreateRowColumn (fo_w, motif_str("LRC"), args, n);
	XtManageChild (rc_w);

	    for (i = 0; i < (int)NFLDS; i++)
		ol1row (rc_w, &logfields[i], &logrows[i]);

	/* notes entry expands into remaining area between sep and rc */

	n =0;
	XtSetArg (args[n], XmNtopAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNtopWidget, rc_w); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_FORM); n++;
	w = XmCreateLabel (fo_w, motif_str("Notes"), args, n);
	set_xmstring (w, XmNlabelString, "Notes:");
	XtManageChild (w);

	n = 0;
	XtSetArg (args[n], XmNtopAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNtopWidget, rc_w); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNleftWidget, w); n++;
	XtSetArg (args[n], XmNleftOffset, 5); n++;
	XtSetArg (args[n], XmNmarginHeight, 0); n++;
	XtSetArg (args[n], XmNmarginTop, 0); n++;
	XtSetArg (args[n], XmNmarginBottom, 0); n++;
	XtSetArg (args[n], XmNmarginWidth, 0); n++;
	XtSetArg (args[n], XmNmarginLeft, 0); n++;
	XtSetArg (args[n], XmNmarginRight, 0); n++;
	notesltb_w = XmCreateToggleButton (fo_w, motif_str("L"), args, n);
	wtip (notesltb_w, "Include Notes in list");
	XtManageChild (notesltb_w);

	n = 0;
	XtSetArg (args[n], XmNtopAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNtopWidget, rc_w); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNleftWidget, notesltb_w); n++;
	XtSetArg (args[n], XmNleftOffset, 5); n++;
	XtSetArg (args[n], XmNmarginHeight, 0); n++;
	XtSetArg (args[n], XmNmarginTop, 0); n++;
	XtSetArg (args[n], XmNmarginBottom, 0); n++;
	XtSetArg (args[n], XmNmarginWidth, 0); n++;
	XtSetArg (args[n], XmNmarginLeft, 0); n++;
	XtSetArg (args[n], XmNmarginRight, 0); n++;
	notesstb_w = XmCreateToggleButton (fo_w, motif_str("S"), args, n);
	wtip (notesstb_w, "Match notes against given glob pattern");
	XtManageChild (notesstb_w);

	n =0;
	XtSetArg (args[n], XmNtopAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNtopWidget, notesltb_w); n++;
	XtSetArg (args[n], XmNbottomAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNbottomWidget, sep_w); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNrightAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNeditMode, XmMULTI_LINE_EDIT); n++;
	XtSetArg (args[n], XmNeditable, True); n++;
	XtSetArg (args[n], XmNrows, TFROW); n++;
	notes_w = XmCreateScrolledText (fo_w, motif_str("Value"), args, n);
	XtManageChild (notes_w);
}

/* build up one row */
static void
ol1row (Widget rc_w, const LogField *lp, LogRow *rp)
{
	Widget w, fo_w;
	Arg args[20];
	int n;

	/* main form for this row */
	n = 0;
	fo_w = XmCreateForm (rc_w, motif_str("LRF"), args, n);
	XtManageChild (fo_w);

	/* sort key TB, unless just label */
	if (!lp->justlabel) {
	    n = 0;
	    XtSetArg (args[n], XmNleftAttachment, XmATTACH_POSITION); n++;
	    XtSetArg (args[n], XmNleftPosition, KTBPOS); n++;
	    XtSetArg (args[n], XmNtopAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNmarginHeight, 0); n++;
	    XtSetArg (args[n], XmNmarginTop, 0); n++;
	    XtSetArg (args[n], XmNmarginBottom, 0); n++;
	    XtSetArg (args[n], XmNmarginWidth, 0); n++;
	    XtSetArg (args[n], XmNmarginLeft, 0); n++;
	    XtSetArg (args[n], XmNindicatorType, XmONE_OF_MANY); n++;
	    XtSetArg (args[n], XmNmarginRight, 0); n++;
	    w = XmCreateToggleButton (fo_w, motif_str("KTB"), args, n);
	    XtAddCallback (w, XmNvalueChangedCallback, ol_key_cb, NULL);
	    set_xmstring (w, XmNlabelString, " ");
	    XtManageChild (w);
	    rp->ktb = w;
	}

	/* list TB, unless just label */
	if (!lp->justlabel) {
	    n = 0;
	    XtSetArg (args[n], XmNleftAttachment, XmATTACH_POSITION); n++;
	    XtSetArg (args[n], XmNleftPosition, LTBPOS); n++;
	    XtSetArg (args[n], XmNtopAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNmarginHeight, 0); n++;
	    XtSetArg (args[n], XmNmarginTop, 0); n++;
	    XtSetArg (args[n], XmNmarginBottom, 0); n++;
	    XtSetArg (args[n], XmNmarginWidth, 0); n++;
	    XtSetArg (args[n], XmNmarginLeft, 0); n++;
	    XtSetArg (args[n], XmNmarginRight, 0); n++;
	    w = XmCreateToggleButton (fo_w, motif_str(lp->tag()), args, n);
	    set_xmstring (w, XmNlabelString, " ");
	    XtManageChild (w);
	    rp->ltb = w;
	    sr_reg (w, NULL, olcategory, 1);
	}

	/* search TB, if desired */
	if (!lp->justlabel) {
	    n = 0;
	    XtSetArg (args[n], XmNleftAttachment, XmATTACH_POSITION); n++;
	    XtSetArg (args[n], XmNleftPosition, STBPOS); n++;
	    XtSetArg (args[n], XmNtopAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNmarginHeight, 0); n++;
	    XtSetArg (args[n], XmNmarginTop, 0); n++;
	    XtSetArg (args[n], XmNmarginBottom, 0); n++;
	    XtSetArg (args[n], XmNmarginWidth, 0); n++;
	    XtSetArg (args[n], XmNmarginLeft, 0); n++;
	    XtSetArg (args[n], XmNmarginRight, 0); n++;
	    w = XmCreateToggleButton (fo_w, motif_str("WTB"), args, n);
	    set_xmstring (w, XmNlabelString, " ");
	    XtManageChild (w);
	    rp->stb = w;
	}

	/* field name */
	n = 0;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_POSITION); n++;
	XtSetArg (args[n], XmNleftPosition, lp->justlabel ? 0 : LPOS); n++;
	XtSetArg (args[n], XmNtopAttachment, XmATTACH_FORM); n++;
	w = XmCreateLabel (fo_w, motif_str("LRL"), args, n);
	set_xmstring (w, XmNlabelString, lp->label);
	XtManageChild (w);

	if (lp->justlabel) {
	    n = 0;
	    XtSetArg (args[n], XmNleftAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNtopAttachment, XmATTACH_WIDGET); n++;
	    XtSetArg (args[n], XmNtopWidget, w); n++;
	    XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
	    w = XmCreateLabel (fo_w, motif_str("K"), args, n);
	    wtip (w, "Select one field as the sort key for listings");
	    XtManageChild (w);

	    n = 0;
	    XtSetArg (args[n], XmNleftAttachment, XmATTACH_POSITION); n++;
	    XtSetArg (args[n], XmNleftPosition, LTBPOS); n++;
	    XtSetArg (args[n], XmNtopAttachment, XmATTACH_OPPOSITE_WIDGET); n++;
	    XtSetArg (args[n], XmNtopWidget, w); n++;
	    XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
	    w = XmCreateLabel (fo_w, motif_str("L"), args, n);
	    wtip (w, "Select the fields to be listed in a search result.");
	    XtManageChild (w);

	    n = 0;
	    XtSetArg (args[n], XmNleftAttachment, XmATTACH_POSITION); n++;
	    XtSetArg (args[n], XmNleftPosition, STBPOS); n++;
	    XtSetArg (args[n], XmNtopAttachment, XmATTACH_OPPOSITE_WIDGET); n++;
	    XtSetArg (args[n], XmNtopWidget, w); n++;
	    XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
	    w = XmCreateLabel (fo_w, motif_str("S"), args, n);
	    set_xmstring (w, XmNlabelString, "S");
	    wtip (w, "Select the fields to match for searching. Prefix numerical fields with < or >, other fields can use glob patterns");
	    XtManageChild (w);

	}

	/* text field, unless just a label */
	if (!lp->justlabel) {
	    n = 0;
	    XtSetArg (args[n], XmNleftAttachment, XmATTACH_POSITION); n++;
	    XtSetArg (args[n], XmNleftPosition, LTFPOS); n++;
	    XtSetArg (args[n], XmNrightAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNtopAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNmarginTop, 0); n++;
	    XtSetArg (args[n], XmNmarginBottom, 0); n++;
	    XtSetArg (args[n], XmNcolumns, TFCOL); n++;
	    XtSetArg (args[n], XmNeditable, True); n++;
	    XtSetArg (args[n], XmNcursorPositionVisible, True); n++;
	    w = XmCreateTextField (fo_w, motif_str("LRTF"), args, n);
	    fixTextCursor(w);
	    XtManageChild (w);
	    rp->tfw = w;
	}
}

/* called when a K key toggles */
/* ARGSUSED */
static void
ol_key_cb (Widget w, XtPointer client, XtPointer call)
{
	int i;

	/* do nothing when turning off */
	if (!XmToggleButtonGetState(w))
	    return;

	/* turn all others off, and turn on list for ths entry as a convenice */
	for (i = 0; i < (int)NFLDS; i++) {
	    LogRow *lfp = &logrows[i];
	    if (lfp->ktb) {
		if (lfp->ktb == w)
		    XmToggleButtonSetState (lfp->ltb, True, True);
		else
		    XmToggleButtonSetState (lfp->ktb, False, True);
	    }
	}
}

/* callback from the overall Help button.
 */
/* ARGSUSED */
static void
ol_help_cb (Widget w, XtPointer client, XtPointer call)
{
	static const char *msg[] = {
	    "Save observing notes",
	};

	hlp_dialog ("ObsLog", msg, sizeof(msg)/sizeof(msg[0]));
}

/* callback from the Close PB */
/* ARGSUSED */
static void
ol_close_cb (Widget w, XtPointer client, XtPointer call)
{
	XtPopdown (olshell_w);
}   

/* callback from the List PB */
/* ARGSUSED */
static void
ol_list_cb (Widget w, XtPointer client, XtPointer call)
{
	/* fill in results */
	ol_listLB();

	/* display */
	XtPopup (ollshell_w, XtGrabNone);
	set_something (ollshell_w, XmNiconic, (XtArgVal)False);
}   

/* callback from the Add PB */
/* ARGSUSED */
static void
ol_add_cb (Widget w, XtPointer client, XtPointer call)
{
	ol_writeLB();
}   

/* what the window says, for data/obslog.cpp */
static void
ol_fetch()
{
	char *str;
	int i;

	for (i = 0; i < (int)NFLDS; i++) {
	    LogRow *rp = &logrows[i];
	    if (!rp->tfw)
		continue;
	    str = XmTextFieldGetString (rp->tfw);
	    olog.value[i] = str;
	    XtFree (str);
	    olog.key[i] = XmToggleButtonGetState(rp->ktb);
	    olog.listed[i] = XmToggleButtonGetState(rp->ltb);
	    olog.search[i] = XmToggleButtonGetState(rp->stb);
	}
	str = XmTextGetString (notes_w);
	olog.notes = str;
	XtFree (str);
	olog.listnotes = XmToggleButtonGetState(notesltb_w);
	olog.searchnotes = XmToggleButtonGetState(notesstb_w);
}

/* read the existing log book and list all entries matching the selected fields.
 */
static void
ol_listLB()
{
	std::string txt, msg;

	ol_fetch();
	if (olog.list (txt, msg))
	    XmTextSetString (ollst_w, motif_str(txt.c_str()));
	else
	    xe_msg (1, "%s", msg.c_str());
}

/* add the current logbook settings to logbook in the private dir */
static void
ol_writeLB()
{
	std::string msg;

	ol_fetch();
	(void) olog.add (msg);
	xe_msg (1, "%s", msg.c_str());
}

/* create the observer log list window */
static void
oll_create()
{
	Widget w, fo_w;
	Arg args[20];
	int n;

	/* create the shell and form */

	n = 0;
	XtSetArg (args[n], XmNallowShellResize, True); n++;
	XtSetArg (args[n], XmNcolormap, xe_cm); n++;
	XtSetArg (args[n], XmNtitle, "xephem Observer's log list"); n++;
	XtSetArg (args[n], XmNiconName, "Log list"); n++;
	XtSetArg (args[n], XmNdeleteResponse, XmUNMAP); n++;
	ollshell_w = XtCreatePopupShell ("LogList", topLevelShellWidgetClass,
							toplevel_w, args, n);
	setup_icon (ollshell_w);
	set_something (olshell_w, XmNcolormap, (XtArgVal)xe_cm);
	sr_reg (ollshell_w, "XEphem*LogList.x", olcategory, 0);
	sr_reg (ollshell_w, "XEphem*LogList.y", olcategory, 0);
	sr_reg (ollshell_w, "XEphem*LogList.width", olcategory, 0);
	sr_reg (ollshell_w, "XEphem*LogList.height", olcategory, 0);

	n = 0;
	XtSetArg (args[n], XmNverticalSpacing, 10); n++;
	XtSetArg (args[n], XmNmarginHeight, 10); n++;
	XtSetArg (args[n], XmNmarginWidth, 10); n++;
	fo_w = XmCreateForm (ollshell_w, motif_str("LL"), args, n);
	XtManageChild (fo_w);

	/* controls attached across the bottom */

	n = 0;
	XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_POSITION); n++;
	XtSetArg (args[n], XmNleftPosition, 10); n++;
	w = XmCreatePushButton (fo_w, motif_str("OLS"), args, n);
	set_xmstring (w, XmNlabelString, "Save:");
	XtAddCallback (w, XmNactivateCallback, oll_save_cb, NULL);
	XtManageChild (w);

	n = 0;
	XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNleftWidget, w); n++;
	XtSetArg (args[n], XmNleftOffset, 10); n++;
	XtSetArg (args[n], XmNrightAttachment, XmATTACH_POSITION); n++;
	XtSetArg (args[n], XmNrightPosition, 75); n++;
	ollstf_w = XmCreateTextField (fo_w, motif_str("filename"), args, n);
	XtAddCallback (ollstf_w, XmNactivateCallback, oll_save_cb, NULL);
	XtManageChild (ollstf_w);
	sr_reg (ollstf_w, NULL, olcategory, 1);

	n = 0;
	XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNrightAttachment, XmATTACH_POSITION); n++;
	XtSetArg (args[n], XmNrightPosition, 90); n++;
	w = XmCreatePushButton (fo_w, motif_str("OLS"), args, n);
	set_xmstring (w, XmNlabelString, "Close");
	XtAddCallback (w, XmNactivateCallback, oll_close_cb, NULL);
	XtManageChild (w);

	/* scrolled text */

	n = 0;
	XtSetArg (args[n], XmNtopAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNbottomAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNbottomWidget, ollstf_w); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNrightAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNrows, 24); n++;
	XtSetArg (args[n], XmNcolumns, 82); n++;
	XtSetArg (args[n], XmNeditable, False); n++;
	XtSetArg (args[n], XmNeditMode, XmMULTI_LINE_EDIT); n++;
	XtSetArg (args[n], XmNcursorPositionVisible, False); n++;
	XtSetArg (args[n], XmNblinkRate, 0); n++;
	ollst_w = XmCreateScrolledText (fo_w, motif_str("OLST"), args, n);
	XtAddEventHandler (ollst_w, ButtonPressMask, False, oll_info_eh, 0);
	XtManageChild (ollst_w);
}

/* save the list text in file named in ollstf_w
 * N.B. don't use call, this is called by a PB and a TF
 */
/* ARGSUSED */
static void
oll_save_cb (Widget w, XtPointer client, XtPointer call)
{
	char *fn;

	/* get fn */
	fn = XmTextFieldGetString (ollstf_w);
	if (strlen (fn) == 0) {
	    xe_msg (1, "Please enter a file name");
	    XtFree (fn);
	    return;
	}

	/* go, perhaps cautiously */
	if (existd (fn,NULL) == 0 && confirm()) {
	    char buf[1024];
	    (void) sprintf (buf, "%s exists:\nOverwrite?", fn);
	    query (ollshell_w, buf, "Yes - overwrite", "No - cancel", NULL,
							oll_save, NULL, NULL);
	} else
	    oll_save();	/* just hammer it */

	/* done with name */
	XtFree (fn);
}

/* write ollst_w to file named in ollstf_w */
static void
oll_save()
{
	char *fn = XmTextFieldGetString (ollstf_w);
	FILE *fp = fopend (fn, NULL, "w");
	char *txt = XmTextGetString (ollst_w);
	/* [patched] 67: fopend has said why not (BUGFIXES 52) */
	if (fp) {
	    fprintf (fp, "%s", txt);
	    if (ferror(fp))
		xe_msg (1, "%s:\n%s", fn, syserrstr());
	    else
		xe_msg (1, "Wrote %s", fn);
	    fclose (fp);
	}
	XtFree (txt);
	XtFree (fn);
}

/* callback from the Close PB in the list window */
/* ARGSUSED */
static void
oll_close_cb (Widget w, XtPointer client, XtPointer call)
{
	XtPopdown (ollshell_w);
}   

/* extra ButtonPress handler added to scrolled text.
 * used to provide few more options based on text under pointer.
 */
static void
oll_info_eh (Widget w, XtPointer client, XEvent *ev, Boolean *c_to_dispatch)
{
	char *txt;
	Obj o;
	int pos;
	int r;

	/* only care about button3 press */
	if (!(ev->type == ButtonPress && ev->xbutton.button == Button3))
	    return;

	/* where are we? */
	pos = XmTextXYToPos (w, ev->xbutton.x, ev->xbutton.y);
	if (pos < 0)
	    return;

	/* find row number */
	txt = XmTextGetString (w);
	for (r = 0; pos > 0; --pos)
	    if (txt[pos] == '\n')
		r++;
	XtFree (txt);

	/* the place in the sky of that entry */
	if (!olog.at (r, mm_get_now(), o))
	    return;
	sv_point(&o);
}

