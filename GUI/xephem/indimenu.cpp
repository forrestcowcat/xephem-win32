/* display and operate the GUI for INDI Server or Device.
 *
 * Overall GUI is one big RowColumn, devrc_w
 *   First entry is a ScrolledText for the common message area, msg_w
 *   Then follows for each Device:
 *     One Form, gd->f_w
 *       Light, TB to reveal/hide gd->grc_w, Name, label
 *     One RowColumn for all Groups, gd->grc_w, containing for each group:
 *       One Form (unless no group name, then group is not hideable)
 *         TB to reveal/hide gg->prc_w, name
 *       One RowColumn for each Group, gg->prc_w, containing for each property:
 *         Form
 *           Light, Name, label
 *         One H RowColumn for each vector member, each of which contains
 *           Form
 *             Name label, value Label for read and/or TextField for write
 *   
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <Xm/Xm.h>
#include <Xm/ArrowB.h>
#include <Xm/DrawingA.h>
#include <Xm/Form.h>
#include <Xm/Frame.h>
#include <Xm/Label.h>
#include <Xm/PushB.h>
#include <Xm/RowColumn.h>
#include <Xm/Separator.h>
#include <Xm/ScrolledW.h>
#include <Xm/PanedW.h>
#include <Xm/Scale.h>
#include <Xm/Text.h>
#include <Xm/TextF.h>
#include <Xm/ToggleB.h>

#include "xephem.h"
#include "indiprops.h"	/* [patched] 68: the devices, the properties and the XML, data/indiprops.cpp */

#define	MSGR		10		/* number of rows in the message TF */
#define	MSGC		60		/* number of columns in the message TF*/
#define LIGHTW           9     		/* overall light width, pixels */
#define LIGHTH           9     		/* overall light height, pixels */
#define	WFLPOS		35		/* left writable field position */
#define	WFRPOS		75		/* right writable field position */
#define	INDENT		12		/* indent */
#define	INDITWIDTH	500		/* overall width of INDI table, pixels*/

/* [patched] 68, requested by Forrest Cowcat: what is known of the devices, the XML from and to the server
 * and the images are data/indiprops.cpp's, which the Win32 front end uses too; only the widgets are here.
 * They hang from the aux pointers:
 *   IndiDevice: aux0 form for the controls row, aux1 RC for all groups for show/hide, aux2 status light
 *   IndiGroup: aux RC for the properties in this group
 *   each property: aux its status light
 *   INumber, IText: aux0 the value shown, aux1 the TF; ISwitch: aux the TB; ILight: aux the light
 *   IBLOB: aux0 Display TB, aux1 Save TB (NULL if write only), aux2 file name TF
 */
class PanelView : public IndiView
{
    public:
	void newDevice (IndiDevice *) override;
	void newGroup (IndiDevice *, IndiGroup *) override;
	void newVector (IndiDevice *, IndiGroup *, const IndiVec &) override;
	void clear (void) override;
	void lights (IndiDevice *) override;
	void showNumber (INumber *, const std::string &s, bool input) override;
	void showText (IText *, const std::string &s, bool input) override;
	void showSwitch (ISwitch *) override;
	std::string typed (INumber *) override;
	std::string typed (IText *) override;
	std::string file (IBLOB *) override;
	void setFile (IBLOB *, const std::string &fn) override;
	bool wantShow (IBLOB *) override;
	bool wantSave (IBLOB *) override;
	void saveOff (IBLOB *) override;
	void image (FImage *, const std::string &name) override;
	void log (const std::string &line) override;
};

static Widget createLt (Widget p_w, const char *name, Arg args[], int n);
static void closeCB (Widget w, XtPointer client, XtPointer call);
static void connectCB (Widget w, XtPointer client, XtPointer call);
static void eraseCB (Widget w, XtPointer client, XtPointer call);
static void devLtCB (Widget w, XtPointer client, XtPointer call);
static void getLtColors (void);
static void drawLt (Widget ltw, IPState s);
static void drawDevLt (IndiDevice *gd);
static void devTogCB (Widget w, XtPointer client, XtPointer call);
static void groupTogCB (Widget w, XtPointer client, XtPointer call);
static void indi_disconnect(void);
static void newBLOB_cb (Widget w, XtPointer client, XtPointer call);
static void newnum_cb (Widget w, XtPointer client, XtPointer call);
static void newnumdw_cb (Widget w, XtPointer client, XtPointer call);
static void newnumup_cb (Widget w, XtPointer client, XtPointer call);
static void newtext_cb (Widget w, XtPointer client, XtPointer call);
static void newswitch_cb (Widget w, XtPointer client, XtPointer call);
static void traceon_cb (Widget w, XtPointer client, XtPointer call);
static int indi_connect(void);
static void newGUIWrNumber (INumber *np, Widget p_w, int lpos);
static void traceMessage (const char *buf);
static void pushDisplay(void);
static void newGUINumberVector (INumberVectorProperty *nvp, IndiDevice *gd, IndiGroup *gg);
static void newGUITextVector (ITextVectorProperty *tvp, IndiDevice *gd, IndiGroup *gg);
static void newGUISwitchVector (ISwitchVectorProperty *svp, IndiDevice *gd, IndiGroup *gg);
static void newGUILightVector (ILightVectorProperty *lvp, IndiDevice *gd, IndiGroup *gg);
static void newGUIBLOBVector (IBLOBVectorProperty *bvp, IndiDevice *gd, IndiGroup *gg);
static void blobCB (Widget w, XtPointer client, XtPointer call);

static Pixmap opendev_pm;		/* icon to open a device section */
static Pixmap closedev_pm;		/* icon to close a device section */
static GC lt_gc;			/* GC for drawing lights */
static Pixel tshad_p, bshad_p;  	/* top bottom shadow colors */
static const char *state_r[] = {		/* resource names of color states */
    "INDIIdleColor",
    "INDIOkColor",
    "INDIBusyColor",
    "INDIAlertColor"
};
#define	NSTATES	XtNumber(state_r)	/* number of color states */
static Pixel state_p[NSTATES];		/* pixels to draw each state color */

static Widget indi_w;			/* main shell */
static Widget connect_w;		/* TB for connect/disconnect */
static Widget devrc_w;			/* main RC for msg window and all dev */
static Widget msg_w;			/* main message ST */
static Widget mttb_w;			/* message trace TB */
static Widget mttf_w;			/* message trace file name TF */

static PanelView view;
static IndiProps panel (view);	/* the devices, and the connection to the INDI device or server */
static XtInputId scbid;         /* socket callback id */

static char indicategory[] = "INDI Panel";	/* Save category */

/* the connection and the properties, for scope.cpp */
IndiProps &
indi_props ()
{
	return (panel);
}

/* bring up an INDI control panel */
void
indi_manage()
{
	/* create shell if first time */
	if (!indi_w)
	    indi_createShell ();

	/* just for testing, build GUI from test file if found */
	panel.testFile();

	/* up we go */
	XtPopup (indi_w, XtGrabNone);
	set_something (indi_w, XmNiconic, (XtArgVal)False);
}

/* called when saveres is changing colors.
 * only thing we need to do is change the pixmaps in the dev TBs.
 */
void
indi_newres()
{
	/* plagerize from saveres's + and - */ 
	sr_getDirPM (&opendev_pm, &closedev_pm);

	/* install in each device TB */
}


/* create the main INDI shell, indi_w and main rc, devrc_w */
void
indi_createShell ()
{
	Widget w, f_w, mf_w, sw_w, sep_w, pw_w;
	Arg args[20];
	int n;

	/* create shell */

	n = 0;
	XtSetArg (args[n], XmNallowShellResize, False); n++;
	XtSetArg (args[n], XmNcolormap, xe_cm); n++;
	XtSetArg (args[n], XmNtitle, "xephem INDI Control Panel"); n++;
	XtSetArg (args[n], XmNiconName, "INDI"); n++;
	XtSetArg (args[n], XmNdeleteResponse, XmUNMAP); n++;
	indi_w = XtCreatePopupShell ("INDI", topLevelShellWidgetClass,
							toplevel_w, args, n);
	setup_icon (indi_w);
	set_something (indi_w, XmNcolormap, (XtArgVal)xe_cm);
	sr_reg (indi_w, "XEphem*INDI.x", indicategory, 0);
	sr_reg (indi_w, "XEphem*INDI.y", indicategory, 0);
	sr_reg (indi_w, "XEphem*INDI.width", indicategory, 0);
	sr_reg (indi_w, "XEphem*INDI.height", indicategory, 0);

	/* everything in a form */

	n = 0;
	XtSetArg (args[n], XmNmarginHeight, 10); n++;
	XtSetArg (args[n], XmNmarginWidth, 10); n++;
	XtSetArg (args[n], XmNverticalSpacing, 10); n++;
	f_w = XmCreateForm (indi_w, motif_str("INDIF"), args, n);
	XtManageChild (f_w);

	/* controls across the bottom */

	n = 0;
	XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNrightAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNverticalSpacing, 10); n++;
	mf_w = XmCreateForm (f_w, motif_str("IMF"), args, n);
	XtManageChild (mf_w);

	    n = 0;
	    XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNleftAttachment, XmATTACH_POSITION); n++;
	    XtSetArg (args[n], XmNleftPosition, 5); n++;
	    XtSetArg (args[n], XmNrightAttachment, XmATTACH_POSITION); n++;
	    XtSetArg (args[n], XmNrightPosition, 20); n++;
	    w = XmCreatePushButton (mf_w, motif_str("Close"), args, n);
	    XtAddCallback (w, XmNactivateCallback, closeCB, NULL);
	    XtManageChild (w);

	    n = 0;
	    XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNleftAttachment, XmATTACH_POSITION); n++;
	    XtSetArg (args[n], XmNleftPosition, 30); n++;
	    connect_w = XmCreateToggleButton (mf_w, motif_str("Connect"), args, n);
	    wtip (connect_w,
		    "Connect and disconnect from the configured INDI server");
	    XtAddCallback (connect_w, XmNvalueChangedCallback, connectCB, NULL);
	    XtManageChild (connect_w);
	    sr_reg (connect_w, NULL, indicategory, 1);

	n = 0;
	XtSetArg (args[n], XmNbottomAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNbottomWidget, mf_w); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNrightAttachment, XmATTACH_FORM); n++;
	sep_w = XmCreateSeparator (f_w, motif_str("S"), args, n);
	XtManageChild (sep_w);

	/* top messages and bottom device area in a paned window */

	n = 0;
	XtSetArg (args[n], XmNtopAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNbottomAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNbottomWidget, sep_w); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNrightAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNsashHeight, 10); n++;
	XtSetArg (args[n], XmNspacing, 14); n++;
	pw_w = XmCreatePanedWindow (f_w, motif_str("IPW"), args, n);
	XtManageChild (pw_w);

	/* message area in a form in top of pw */

	n = 0;
	XtSetArg (args[n], XmNverticalSpacing, 10); n++;
	mf_w = XmCreateForm (pw_w, motif_str("IMF"), args, n);
	XtManageChild (mf_w);

	    /* erase */

	    n = 0;
	    XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNleftAttachment, XmATTACH_POSITION); n++;
	    XtSetArg (args[n], XmNleftPosition, 5); n++;
	    XtSetArg (args[n], XmNrightAttachment, XmATTACH_POSITION); n++;
	    XtSetArg (args[n], XmNrightPosition, 20); n++;
	    w = XmCreatePushButton (mf_w, motif_str("Erase"), args, n);
	    wtip (w, "Clear message area");
	    XtAddCallback (w, XmNactivateCallback, eraseCB, NULL);
	    XtManageChild (w);

	    /* save TB and TF */

	    n = 0;
	    XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNleftAttachment, XmATTACH_POSITION); n++;
	    XtSetArg (args[n], XmNleftPosition, 30); n++;
	    mttb_w = XmCreateToggleButton (mf_w, motif_str("traceOn"), args, n);
	    set_xmstring (mttb_w, XmNlabelString, "Trace to ");
	    XtAddCallback (mttb_w, XmNvalueChangedCallback, traceon_cb, NULL);
	    sr_reg (mttb_w, NULL, indicategory, 0);
	    wtip (mttb_w, "Whether to save messages to the file at right");
	    XtManageChild (mttb_w);

	    n = 0;
	    XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNleftAttachment, XmATTACH_WIDGET); n++;
	    XtSetArg (args[n], XmNleftWidget, mttb_w); n++;
	    XtSetArg (args[n], XmNrightAttachment, XmATTACH_POSITION); n++;
	    XtSetArg (args[n], XmNrightPosition, 95); n++;
	    mttf_w = XmCreateTextField (mf_w, motif_str("traceFile"), args, n);
	    defaultTextFN (mttf_w, 0, "inditrace.txt", NULL);
	    sr_reg (mttf_w, NULL, indicategory, 0);
	    wtip (mttf_w, "File in which to append messages, if on");
	    XtManageChild (mttf_w);

	    /* message window */

	    n = 0;
	    XtSetArg (args[n], XmNtopAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNbottomAttachment, XmATTACH_WIDGET); n++;
	    XtSetArg (args[n], XmNbottomWidget, mttf_w); n++;
	    XtSetArg (args[n], XmNleftAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNrightAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNrows, MSGR); n++;
	    XtSetArg (args[n], XmNcolumns, MSGC); n++;
	    XtSetArg (args[n], XmNeditable, False); n++;
	    XtSetArg (args[n], XmNeditMode, XmMULTI_LINE_EDIT); n++;
	    XtSetArg (args[n], XmNcursorPositionVisible, False); n++;
	    XtSetArg (args[n], XmNblinkRate, 0); n++;
	    msg_w = XmCreateScrolledText (mf_w, motif_str("INDIMsg"), args, n);
	    wtip (msg_w, "Messages from all INDI Devices");
	    XtManageChild (msg_w);

	/* main RC for all devices in a scrolled window */

	n = 0;
	XtSetArg (args[n], XmNscrollingPolicy, XmAUTOMATIC); n++;
	sw_w = XmCreateScrolledWindow (pw_w, motif_str("ISW"), args, n);
	XtManageChild (sw_w);

	    n = 0;
	    XtSetArg (args[n], XmNwidth, INDITWIDTH); n++;
	    XtSetArg (args[n], XmNresizeWidth, False); n++;
	    XtSetArg (args[n], XmNpacking, XmPACK_TIGHT); n++;
	    XtSetArg (args[n], XmNorientation, XmVERTICAL); n++;
	    XtSetArg (args[n], XmNisAligned, False); n++;
	    XtSetArg (args[n], XmNadjustMargin, False); n++;
	    devrc_w = XmCreateRowColumn (sw_w, motif_str("IMRC"), args, n);
	    XtManageChild (devrc_w);

	/* set up colors for lights and pixmaps for dev TB's */

	getLtColors ();
	indi_newres();

	/* start now if default Connect is On */
	if (XmToggleButtonGetState(connect_w))
	    if (indi_connect() < 0)
		XmToggleButtonSetState (connect_w, False, True);
}

/* using indi_w as a reference, set up various colors needed for our
 * home-made light.
 */
static void
getLtColors ()
{
	Pixel bg_p, fg_p, sel_p;
	Arg args[20];
	int n;

	if (lt_gc)
	    return;

	/* get motif shadow colors */
	n = 0;
	XtSetArg (args[n], XmNbackground, &bg_p); n++;
	XtGetValues (indi_w, args, n);
	XmGetColors (DefaultScreenOfDisplay(XtD), xe_cm, bg_p, &fg_p,
						    &tshad_p, &bshad_p, &sel_p);

	/* get INDI state colors */
	for (n = 0; n < (int)NSTATES; n++)
	    get_color_resource (indi_w, state_r[n], &state_p[n]);

	/* make a GC to use for everything */
	lt_gc = XCreateGC (XtD, RootWindow (XtD, DefaultScreen(XtD)), 0L, NULL);
}

/* called when user wants to close the INDI window */
static void
closeCB (Widget w, XtPointer client, XtPointer call)
{
	XtPopdown (indi_w);
}

static void
connectCB (Widget w, XtPointer client, XtPointer call)
{
	if (XmToggleButtonGetState(w)) {
	    if (indi_connect() < 0)
		XmToggleButtonSetState (w, False, True);
	} else
	    indi_disconnect();
}


/* called to change whether to save or display the BLOBs of the property given in client.
 * the actual saving and displaying is done when one arrives.
 */
static void
blobCB (Widget w, XtPointer client, XtPointer call)
{
	panel.enableBLOBs ((IBLOBVectorProperty *)client);
}

static void
eraseCB (Widget w, XtPointer client, XtPointer call)
{
	XmTextSetString (msg_w, motif_str(""));
}

/* draw the given light (aka drawing area) corresponding to state s */
static void
drawLt (Widget ltw, IPState s)
{
	Display *dsp = XtDisplay(ltw);
	Window win = XtWindow(ltw);
	Pixel p = state_p[s];
	Arg args[20];
	Dimension w, h;
	int x, y;
	int n;

	if (!win)
	    return;

	n = 0;
	XtSetArg(args[n], XmNwidth, (XtArgVal)&w); n++;
	XtSetArg(args[n], XmNheight, (XtArgVal)&h); n++;
	XtGetValues (ltw, args, n);

	x = (w - LIGHTW)/2;
	y = (h - LIGHTH)/2;

	XSetForeground (dsp, lt_gc, p);
	XFillRectangle (dsp, win, lt_gc, x+1, y+1, LIGHTW-2, LIGHTH-2);

	XSetForeground (dsp, lt_gc, BlackPixel(dsp, DefaultScreen(dsp)));
	XDrawRectangle (dsp, win, lt_gc, x, y, LIGHTW-1, LIGHTH-1);
}

/* process incoming INDI commands, disconnect if comm trouble */
static void
inputCB (XtPointer client, int *fdp, XtInputId *idp)
{
	if (!panel.input())
	    indi_disconnect();
}

/* try to contact an INDI server
 */
static int
indi_connect()
{
	char *host, *port;
	int ok;

	sc_gethost (&host, &port);
	ok = panel.connect (host, port);
	XtFree (host);
	XtFree (port);
	if (ok < 0)
	    return (-1);
	scbid = XtAppAddInput (xe_app, panel.link.socket(), (XtPointer)(intptr_t)XtInputReadMask,
								inputCB, NULL);
	return (0);
}

/* disconnect from INDI server, fine if not already */
static void
indi_disconnect()
{
	/* remove input */
	if (scbid) {
	    XtRemoveInput (scbid);
	    scbid = 0;
	}
	/* close the socket, destroy gui and device properties info */
	panel.disconnect();

	if (XmToggleButtonGetState(connect_w))
	    XmToggleButtonSetState (connect_w, False, False);
}

void
PanelView::clear ()
{
	for (IndiDevice *gd : panel.devices) {
	    XtDestroyWidget ((Widget)gd->aux0);
	    XtDestroyWidget ((Widget)gd->aux1);
	}
}

/* called to read the GUI and send the new values; client is the property.
 * N.B. do not use w or call; we are used for TF and PB
 */
static void
newnum_cb (Widget w, XtPointer client, XtPointer call)
{
	panel.send ((INumberVectorProperty *)client);
}

static void
newtext_cb (Widget w, XtPointer client, XtPointer call)
{
	panel.send ((ITextVectorProperty *)client);
}

static void
newBLOB_cb (Widget w, XtPointer client, XtPointer call)
{
	panel.send ((IBLOBVectorProperty *)client);
}

/* called by the up and down arrow buttons for a writeable INumber.
 * client is pointer to INumber.
 */
static void
newnumup_cb (Widget w, XtPointer client, XtPointer call)
{
	panel.step ((INumber *)client, 1);
}

static void
newnumdw_cb (Widget w, XtPointer client, XtPointer call)
{
	panel.step ((INumber *)client, -1);
}

/* called when the GUI TB for an ISwitch changes.
 * client is pointer to ISwitch.
 */
static void
newswitch_cb (Widget w, XtPointer client, XtPointer call)
{
	panel.toggled ((ISwitch *)client, XmToggleButtonGetState(w));
}

/* ---- what data/indiprops.cpp shows and asks ---- */

static std::string
tfText (void *w)
{
	char *txt = XmTextFieldGetString ((Widget)w);
	std::string s = txt;
	XtFree (txt);
	return (s);
}

static void
showValue (void *aux0, void *aux1, const std::string &s, bool input)
{
	std::string c = s;
	if (input && aux1)
	    XmTextFieldSetString ((Widget)aux1, &c[0]);
	else if (aux0)
	    set_xmstring ((Widget)aux0, XmNlabelString, &c[0]);
}

void
PanelView::showNumber (INumber *np, const std::string &s, bool input)
{
	showValue (np->aux0, np->aux1, s, input);
}

void
PanelView::showText (IText *tp, const std::string &s, bool input)
{
	showValue (tp->aux0, tp->aux1, s, input);
}

void
PanelView::showSwitch (ISwitch *sp)
{
	XmToggleButtonSetState ((Widget)sp->aux, sp->s==ISS_ON, 0);
}

std::string
PanelView::typed (INumber *np)
{
	return (tfText (np->aux1));
}

std::string
PanelView::typed (IText *tp)
{
	return (tfText (tp->aux1));
}

std::string
PanelView::file (IBLOB *bp)
{
	return (tfText (bp->aux2));
}

void
PanelView::setFile (IBLOB *bp, const std::string &fn)
{
	std::string c = fn;
	XmTextFieldSetString ((Widget)bp->aux2, &c[0]);
}

bool
PanelView::wantShow (IBLOB *bp)
{
	return (bp->aux0 && XmToggleButtonGetState ((Widget)bp->aux0));
}

bool
PanelView::wantSave (IBLOB *bp)
{
	return (bp->aux1 && XmToggleButtonGetState ((Widget)bp->aux1));
}

void
PanelView::saveOff (IBLOB *bp)
{
	XmToggleButtonSetState ((Widget)bp->aux1, False, True);
}

void
PanelView::image (FImage *fip, const std::string &name)
{
	sf_newFITS (fip, name.c_str(), 1);
}

void
PanelView::lights (IndiDevice *gd)
{
	drawDevLt (gd);
}

void
PanelView::newVector (IndiDevice *gd, IndiGroup *gg, const IndiVec &x)
{
	if (x.n)
	    newGUINumberVector (x.n, gd, gg);
	else if (x.t)
	    newGUITextVector (x.t, gd, gg);
	else if (x.s)
	    newGUISwitchVector (x.s, gd, gg);
	else if (x.l)
	    newGUILightVector (x.l, gd, gg);
	else
	    newGUIBLOBVector (x.b, gd, gg);
}

/* make a da for use as state indicator.
 * when exposed, it draws an indicator using its foreground color
 */
static Widget
createLt (Widget p_w, const char *name, Arg args[], int n)
{
	Widget da_w;

	XtSetArg (args[n], XmNwidth, LIGHTW); n++;
	XtSetArg (args[n], XmNheight, LIGHTH); n++;
	XtSetArg (args[n], XmNresizePolicy, XmRESIZE_NONE); n++;
	da_w = XmCreateDrawingArea (p_w, name, args, n);
	return (da_w);
}

/* called to expose or hide all the properties for a device.
 * client is the IndiDevice
 */
static void
devTogCB (Widget w, XtPointer client, XtPointer call)
{
	IndiDevice *gd = (IndiDevice *)client;

	if (XmToggleButtonGetState(w)) {
	    XtManageChild ((Widget)gd->aux1);
	    drawDevLt (gd);
	} else
	    XtUnmanageChild ((Widget)gd->aux1);
}

/* called to expose or hide the properties in a group.
 * client is IndiGroup to un/manage.
 */
static void
groupTogCB (Widget w, XtPointer client, XtPointer call)
{
	IndiGroup *gg = (IndiGroup *) client;

	if (XmToggleButtonGetState(w))
	    XtManageChild ((Widget)gg->aux);
	else
	    XtUnmanageChild ((Widget)gg->aux);
}

/* called when exposing a device status light. 
 * client is the IndiDevice
 */
static void
devLtCB (Widget w, XtPointer client, XtPointer call)
{
	IndiDevice *gd = (IndiDevice *)client;

	drawDevLt (gd);
}

/* create a new GUIDevice */
void
PanelView::newDevice (IndiDevice *gd)
{
	Widget w;
	Arg args[20];
	int n;

	n = 0;
	gd->aux0 = XmCreateForm (devrc_w, motif_str("Device"), args, n);
	XtManageChild ((Widget)gd->aux0);

	/* worst-property light */

	n = 0;
	XtSetArg (args[n], XmNtopAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_FORM); n++;
	gd->aux2 = createLt ((Widget)gd->aux0, "DL", args, n);
	XtAddCallback ((Widget)gd->aux2, XmNexposeCallback, devLtCB,
						gd);
	XtManageChild ((Widget)gd->aux2);

	/* open/close TB */

	n = 0; 
	XtSetArg (args[n], XmNtopAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNleftOffset, INDENT); n++;
	XtSetArg (args[n], XmNlabelType, XmPIXMAP); n++;
	XtSetArg (args[n], XmNlabelPixmap, opendev_pm); n++;
	XtSetArg (args[n], XmNselectPixmap, closedev_pm); n++;
	XtSetArg (args[n], XmNindicatorOn, False); n++;
	XtSetArg (args[n], XmNshadowThickness, 0); n++;
	w = XmCreateToggleButton ((Widget)gd->aux0, motif_str("DTB"), args, n);
	XtAddCallback (w, XmNvalueChangedCallback, devTogCB,
						    gd);
	XtManageChild (w);

	/* device name */

	n = 0; 
	XtSetArg (args[n], XmNtopAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_WIDGET); n++;
	XtSetArg (args[n], XmNleftWidget, w); n++;
	w = XmCreateLabel ((Widget)gd->aux0, motif_str("DL"), args, n);
	set_xmstring (w, XmNlabelString, gd->name.c_str());
	XtManageChild (w);

	/* RC for groups -- leave unmanaged initially */

	n = 0;
	gd->aux1 = XmCreateRowColumn (devrc_w, motif_str("DGRC"), args, n);
}

/* create a new GUIGroup within the GUIDevice.
 * if the group has a name, give it a control to show/hide and set it initially
 * hidden, otherwise it is always visible.
 */
void
PanelView::newGroup (IndiDevice *gd, IndiGroup *gg)
{
	int hideable = !gg->name.empty();
	Widget f_w = (Widget)0;		/* avoid compiler warning */
	Widget w;
	Arg args[20];
	int n;

	if (hideable) {
	    n = 0;
	    f_w = XmCreateForm ((Widget)gd->aux1, motif_str("Group"), args, n);
	    XtManageChild (f_w);
	}

	n = 0;
	gg->aux = XmCreateRowColumn ((Widget)gd->aux1, motif_str("PRC"), args, n);
	if (!hideable)
	    XtManageChild ((Widget)gg->aux);

	if (hideable) {
	    /* open/close TB */

	    n = 0; 
	    XtSetArg (args[n], XmNtopAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNleftAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNleftOffset, INDENT); n++;
	    XtSetArg (args[n], XmNlabelType, XmPIXMAP); n++;
	    XtSetArg (args[n], XmNlabelPixmap, opendev_pm); n++;
	    XtSetArg (args[n], XmNselectPixmap, closedev_pm); n++;
	    XtSetArg (args[n], XmNindicatorOn, False); n++;
	    XtSetArg (args[n], XmNshadowThickness, 0); n++;
	    w = XmCreateToggleButton (f_w, motif_str("GTB"), args, n);
	    XtAddCallback (w, XmNvalueChangedCallback, groupTogCB, gg);
	    XtManageChild (w);

	    /* device name */

	    n = 0; 
	    XtSetArg (args[n], XmNtopAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNleftAttachment, XmATTACH_WIDGET); n++;
	    XtSetArg (args[n], XmNleftWidget, w); n++;
	    w = XmCreateLabel (f_w, motif_str("GL"), args, n);
	    set_xmstring (w,XmNlabelString, gg->name.c_str());
	    XtManageChild (w);
	}
}

/* add the given number onto the given device list in the given group and
 * build its GUI.
 */
static void
newGUINumberVector (INumberVectorProperty *nvp, IndiDevice *gd, IndiGroup *gg)
{
	Widget nrc_w, set_w;
	Widget f_w, hrc_w, l_w;
	Arg args[20];
	int i;
	int n;

	/* master rc, works faster to delay managing until finished */

	n = 0;
	XtSetArg (args[n], XmNspacing, 0); n++;
	nrc_w = XmCreateRowColumn ((Widget)gg->aux, motif_str("NRC"), args, n);

	/* property rc */

	n = 0;
	XtSetArg (args[n], XmNorientation, XmHORIZONTAL); n++;
	XtSetArg (args[n], XmNmarginWidth, INDENT); n++;
	XtSetArg (args[n], XmNspacing, 3); n++;
	hrc_w = XmCreateRowColumn (nrc_w, motif_str("NPF"), args, n);
	XtManageChild (hrc_w);

	    /* property's status light */

	    n = 0;
	    nvp->aux = (void *) createLt (hrc_w, "NLT", args, n);
	    XtAddCallback ((Widget)nvp->aux, XmNexposeCallback, devLtCB,
						    gd);
	    XtManageChild ((Widget)nvp->aux);

	    /* set PB , unless RO */

	    if (nvp->p != IP_RO) {
		n = 0;
		set_w = XmCreatePushButton (hrc_w, motif_str("Set"), args, n);
		XtAddCallback (set_w, XmNactivateCallback, newnum_cb, nvp);
		XtManageChild (set_w);
	    }

	    /* label */

	    n = 0;
	    l_w = XmCreateLabel (hrc_w, motif_str("NL"), args, n);
	    set_xmstring (l_w, XmNlabelString, (char *) nvp->label);
	    XtManageChild (l_w);

	/* one row for each vector element */

	for (i = 0; i < nvp->nnp; i++) {
	    INumber *np = &nvp->np[i];
	    std::string val = indi_number (np->format, np->value);
	    char *buf = &val[0];

	    n = 0;
	    f_w = XmCreateForm (nrc_w, motif_str("NF"), args, n);
	    XtManageChild (f_w);

	    n = 0;
	    XtSetArg (args[n], XmNtopAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNleftAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNleftOffset, 2*INDENT); n++;
	    l_w = XmCreateLabel (f_w, motif_str("NL"), args, n);
	    set_xmstring (l_w, XmNlabelString, (char *) np->label);
	    XtManageChild (l_w);

	    switch (nvp->p) {
	    case IP_RO:

		n = 0;
		XtSetArg (args[n], XmNtopAttachment, XmATTACH_FORM); n++;
		XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
		XtSetArg (args[n], XmNrightAttachment, XmATTACH_POSITION); n++;
		XtSetArg (args[n], XmNrightPosition, 100); n++;
		XtSetArg (args[n], XmNalignment, XmALIGNMENT_END); n++;
		np->aux0 = (void *) XmCreateLabel (f_w, motif_str("NRO"), args, n);
		set_xmstring ((Widget) np->aux0, XmNlabelString, buf);
		XtManageChild ((Widget) np->aux0);
		break;

	    case IP_RW:

		n = 0;
		XtSetArg (args[n], XmNtopAttachment, XmATTACH_FORM); n++;
		XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
		XtSetArg (args[n], XmNleftAttachment, XmATTACH_POSITION); n++;
		XtSetArg (args[n], XmNleftPosition, WFLPOS); n++;
		XtSetArg (args[n], XmNrightAttachment, XmATTACH_POSITION); n++;
		XtSetArg (args[n], XmNrightPosition, WFRPOS-2); n++;
		XtSetArg (args[n], XmNalignment, XmALIGNMENT_END); n++;
		XtSetArg (args[n], XmNrecomputeSize, False); n++;
		np->aux0 = (void *) XmCreateLabel (f_w, motif_str("NRO"), args, n);
		set_xmstring ((Widget) np->aux0, XmNlabelString, buf);
		XtManageChild ((Widget) np->aux0);

		/* FALLTHRU */

	    case IP_WO:

		newGUIWrNumber (np, f_w, WFRPOS);
		XmTextFieldSetString ((Widget)np->aux1, buf);
		break;
	    }
	}

	drawDevLt (gd);

	XtManageChild (nrc_w);
	pushDisplay();
}

/* build a gui for the writable portion of an INumber */
static void
newGUIWrNumber (INumber *np, Widget p_w, int lpos)
{
	Arg args[20];
	int n;

	if (np->step) {
	    Widget up_w, dw_w;

	    n = 0;
	    XtSetArg (args[n], XmNtopAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNrightAttachment, XmATTACH_POSITION); n++;
	    XtSetArg (args[n], XmNrightPosition, 100); n++;
	    XtSetArg (args[n], XmNarrowDirection, XmARROW_UP); n++;
	    up_w = XmCreateArrowButton (p_w, motif_str("IDW"), args, n);
	    XtAddCallback (up_w, XmNactivateCallback, newnumup_cb, np);
	    XtManageChild (up_w);

	    n = 0;
	    XtSetArg (args[n], XmNtopAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNrightAttachment, XmATTACH_WIDGET); n++;
	    XtSetArg (args[n], XmNrightWidget, up_w); n++;
	    XtSetArg (args[n], XmNarrowDirection, XmARROW_DOWN); n++;
	    dw_w = XmCreateArrowButton (p_w, motif_str("IUP"), args, n);
	    XtAddCallback (dw_w, XmNactivateCallback, newnumdw_cb, np);
	    XtManageChild (dw_w);

	    n = 0;
	    XtSetArg (args[n], XmNrightAttachment, XmATTACH_WIDGET); n++;
	    XtSetArg (args[n], XmNrightWidget, dw_w); n++;

	} else {

	    n = 0;
	    XtSetArg (args[n], XmNrightAttachment, XmATTACH_POSITION); n++;
	    XtSetArg (args[n], XmNrightPosition, 100); n++;
	}

	XtSetArg (args[n], XmNtopAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_POSITION); n++;
	XtSetArg (args[n], XmNleftPosition, lpos); n++;
	XtSetArg (args[n], XmNcolumns, 10); n++;
	np->aux1 = (void *) XmCreateTextField (p_w, motif_str("NWO"), args, n);
	XtAddCallback ((Widget) np->aux1,XmNactivateCallback,newnum_cb,np->nvp);
	XtManageChild ((Widget) np->aux1);
}

/* add the given text onto the given device list in the given group and
 * build its GUI.
 */
static void
newGUITextVector (ITextVectorProperty *tvp, IndiDevice *gd, IndiGroup *gg)
{
	Widget set_w, trc_w;
	Widget hrc_w, f_w, l_w;
	Arg args[20];
	int i;
	int n;

	/* master rc, works faster to delay managing until finished */

	n = 0;
	XtSetArg (args[n], XmNspacing, 0); n++;
	trc_w = XmCreateRowColumn ((Widget)gg->aux, motif_str("TRC"), args, n);

	/* property rc */

	n = 0;
	XtSetArg (args[n], XmNorientation, XmHORIZONTAL); n++;
	XtSetArg (args[n], XmNmarginWidth, INDENT); n++;
	XtSetArg (args[n], XmNspacing, 3); n++;
	hrc_w = XmCreateRowColumn (trc_w, motif_str("TPF"), args, n);
	XtManageChild (hrc_w);

	    /* property's status light */

	    n = 0;
	    tvp->aux = (void *) createLt (hrc_w, "TLT", args, n);
	    XtAddCallback ((Widget)tvp->aux, XmNexposeCallback, devLtCB,
						    gd);
	    XtManageChild ((Widget)tvp->aux);

	    /* set PB, unless RO */

	    if (tvp->p != IP_RO) {
		n = 0;
		set_w = XmCreatePushButton (hrc_w, motif_str("Set"), args, n);
		XtAddCallback (set_w, XmNactivateCallback, newtext_cb, tvp);
		XtManageChild (set_w);
	    }

	    /* label */

	    n = 0;
	    l_w = XmCreateLabel (hrc_w, motif_str("TL"), args, n);
	    set_xmstring (l_w, XmNlabelString, (char *) tvp->label);
	    XtManageChild (l_w);

	/* one row for each vector element */

	for (i = 0; i < tvp->ntp; i++) {
	    IText *tp = &tvp->tp[i];

	    n = 0;
	    f_w = XmCreateForm (trc_w, motif_str("TF"), args, n);
	    XtManageChild (f_w);

	    n = 0;
	    XtSetArg (args[n], XmNtopAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNleftAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNleftOffset, 2*INDENT); n++;
	    l_w = XmCreateLabel (f_w, motif_str("TL"), args, n);
	    set_xmstring (l_w, XmNlabelString, (char *) tp->label);
	    XtManageChild (l_w);

	    switch (tvp->p) {

	    case IP_RO:

		n = 0;
		XtSetArg (args[n], XmNtopAttachment, XmATTACH_FORM); n++;
		XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
		XtSetArg (args[n], XmNrightAttachment, XmATTACH_POSITION); n++;
		XtSetArg (args[n], XmNrightPosition, 100); n++;
		XtSetArg (args[n], XmNalignment, XmALIGNMENT_END); n++;
		tp->aux0 = (void *) XmCreateLabel (f_w, motif_str("TRO"), args, n);
		set_xmstring ((Widget) tp->aux0, XmNlabelString, tp->text);
		XtManageChild ((Widget) tp->aux0);
		break;

	    case IP_RW:

		n = 0;
		XtSetArg (args[n], XmNtopAttachment, XmATTACH_FORM); n++;
		XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
		XtSetArg (args[n], XmNleftAttachment, XmATTACH_POSITION); n++;
		XtSetArg (args[n], XmNleftPosition, WFLPOS); n++;
		XtSetArg (args[n], XmNrightAttachment, XmATTACH_POSITION); n++;
		XtSetArg (args[n], XmNrightPosition, WFRPOS-2); n++;
		XtSetArg (args[n], XmNalignment, XmALIGNMENT_BEGINNING); n++;
		XtSetArg (args[n], XmNrecomputeSize, False); n++;
		tp->aux0 = (void *) XmCreateLabel (f_w, motif_str("TRO"), args, n);
		set_xmstring ((Widget) tp->aux0, XmNlabelString, tp->text);
		XtManageChild ((Widget) tp->aux0);

		/* FALLTHRU */

	    case IP_WO:

		n = 0;
		XtSetArg (args[n], XmNtopAttachment, XmATTACH_FORM); n++;
		XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
		XtSetArg (args[n], XmNleftAttachment, XmATTACH_POSITION); n++;
		XtSetArg (args[n], XmNleftPosition, WFRPOS); n++;
		XtSetArg (args[n], XmNrightAttachment, XmATTACH_POSITION); n++;
		XtSetArg (args[n], XmNrightPosition, 100); n++;
		XtSetArg (args[n], XmNcolumns, 10); n++;
		XtSetArg (args[n], XmNvalue, tp->text); n++;
		tp->aux1 = (void *) XmCreateTextField (f_w, motif_str("NWO"), args, n);
		XtAddCallback ((Widget) tp->aux1, XmNactivateCallback,
							    newtext_cb, tvp);
		XtManageChild ((Widget) tp->aux1);
		break;
	    }
	}

	drawDevLt (gd);

	XtManageChild (trc_w);
	pushDisplay();
}

/* add the given switch onto the given device list in the given group and
 * build its GUI.
 */
static void
newGUISwitchVector (ISwitchVectorProperty *svp, IndiDevice *gd, IndiGroup *gg)
{
	Widget w, l_w, hrc_w;
	Widget src_w;
	Arg args[20];
	int i;
	int n;

	/* master rc, work faster delay managing until finished */

	n = 0;
	XtSetArg (args[n], XmNspacing, 0); n++;
	src_w = XmCreateRowColumn ((Widget)gg->aux, motif_str("SRC"), args, n);

	/* property rc */

	n = 0;
	XtSetArg (args[n], XmNmarginWidth, INDENT); n++;
	XtSetArg (args[n], XmNorientation, XmHORIZONTAL); n++;
	hrc_w = XmCreateRowColumn (src_w, motif_str("SPF"), args, n);
	XtManageChild (hrc_w);

	    /* property's status light */

	    n = 0;
	    svp->aux = (void *) createLt (hrc_w, "NLS", args, n);
	    XtAddCallback ((Widget)svp->aux, XmNexposeCallback, devLtCB,
						    gd);
	    XtManageChild ((Widget)svp->aux);

	    /* label */

	    n = 0;
	    l_w = XmCreateLabel (hrc_w, motif_str("SL"), args, n);
	    set_xmstring (l_w, XmNlabelString, (char *) svp->label);
	    XtManageChild (l_w);

	/* each element in a RC */

	n = 0;
	XtSetArg (args[n], XmNspacing, 4); n++;
	XtSetArg (args[n], XmNmarginWidth, 2*INDENT); n++;
	XtSetArg (args[n], XmNpacking, XmPACK_COLUMN); n++;
	XtSetArg (args[n], XmNorientation, XmHORIZONTAL); n++;
	XtSetArg (args[n], XmNnumColumns, svp->nsp/5+1); n++;
	switch (svp->r) {
	    case ISR_1OFMANY:
		XtSetArg (args[n], XmNradioBehavior, 1); n++;
		XtSetArg (args[n], XmNradioAlwaysOne, 1); n++;
		break;
	    case ISR_ATMOST1:
		XtSetArg (args[n], XmNradioBehavior, 1); n++;
		XtSetArg (args[n], XmNradioAlwaysOne, 0); n++;
		break;
	    case ISR_NOFMANY:
		XtSetArg (args[n], XmNradioBehavior, 0); n++;
		XtSetArg (args[n], XmNradioAlwaysOne, 0); n++;
		break;
	}
	hrc_w = XmCreateRowColumn (src_w, motif_str("SRC"), args, n);
	XtManageChild (hrc_w);

	for (i = 0; i < svp->nsp; i++) {
	    ISwitch *sp = &svp->sp[i];

	    n = 0;
	    XtSetArg (args[n], XmNindicatorType, svp->r == ISR_NOFMANY ? 
					    XmN_OF_MANY : XmONE_OF_MANY); n++;
	    XtSetArg (args[n], XmNset, sp->s == ISS_ON); n++;
	    w = XmCreateToggleButton (hrc_w, motif_str("STB"), args, n);
	    XtAddCallback (w, XmNvalueChangedCallback, newswitch_cb, sp);
	    set_xmstring (w, XmNlabelString, sp->label);
	    XtManageChild (w);
	    sp->aux = (void *) w;
	}

	drawDevLt (gd);

	XtManageChild (src_w);
	pushDisplay();
}

/* add the given light onto the given device list in the given group and
 * build its GUI.
 */
static void
newGUILightVector (ILightVectorProperty *lvp, IndiDevice *gd, IndiGroup *gg)
{
	Widget lrc_w;
	Widget w, l_w, hrc_w;
	Arg args[20];
	int i;
	int n;

	/* master rc, works faster to delay managing until finished */

	n = 0;
	XtSetArg (args[n], XmNspacing, 0); n++;
	lrc_w = XmCreateRowColumn ((Widget)gg->aux, motif_str("LRC"), args, n);

	/* property rc */

	n = 0;
	XtSetArg (args[n], XmNmarginWidth, INDENT); n++;
	XtSetArg (args[n], XmNorientation, XmHORIZONTAL); n++;
	hrc_w = XmCreateRowColumn (lrc_w, motif_str("LPF"), args, n);
	XtManageChild (hrc_w);

	    /* property's status light */

	    n = 0;
	    lvp->aux = (void *) createLt (hrc_w, "NLL", args, n);
	    XtAddCallback ((Widget)lvp->aux, XmNexposeCallback, devLtCB,
						    gd);
	    XtManageChild ((Widget)lvp->aux);

	    /* label */

	    n = 0;
	    l_w = XmCreateLabel (hrc_w, motif_str("LL"), args, n);
	    set_xmstring (l_w, XmNlabelString, (char *) lvp->label);
	    XtManageChild (l_w);

	/* each element in a RC */

	n = 0;
	XtSetArg (args[n], XmNmarginWidth, 2*INDENT); n++;
	XtSetArg (args[n], XmNpacking, XmPACK_COLUMN); n++;
	XtSetArg (args[n], XmNnumColumns, lvp->nlp); n++;
	XtSetArg (args[n], XmNorientation, XmHORIZONTAL); n++;
	hrc_w = XmCreateRowColumn (lrc_w, motif_str("SRC"), args, n);
	XtManageChild (hrc_w);

	for (i = 0; i < lvp->nlp; i++) {
	    ILight *lp = &lvp->lp[i];
	    char buf[128];

	    n = 0;
	    w = createLt (hrc_w, "LLt", args, n);
	    XtManageChild (w);
	    lp->aux = (void *) w;

	    n = 0;
	    w = XmCreateLabel (hrc_w, motif_str("LL"), args, n);
	    sprintf (buf, "%s ", lp->label);
	    set_xmstring (w, XmNlabelString, buf);
	    XtManageChild (w);
	}

	drawDevLt (gd);

	XtManageChild (lrc_w);
	pushDisplay();
}

/* add the given BLOB onto the given device list in the given group and
 * build its GUI. set up display and saving callbacks to enable BLOBs on the
 * service channel.
 */
static void
newGUIBLOBVector (IBLOBVectorProperty *bvp, IndiDevice *gd, IndiGroup *gg)
{
	Widget set_w, brc_w;
	Widget w, hrc_w, f_w, l_w;
	Arg args[20];
	int i;
	int n;

	/* master rc, works faster to delay managing until finished */

	n = 0;
	XtSetArg (args[n], XmNspacing, 0); n++;
	brc_w = XmCreateRowColumn ((Widget)gg->aux, motif_str("BRC"), args, n);

	/* property rc */

	n = 0;
	XtSetArg (args[n], XmNorientation, XmHORIZONTAL); n++;
	XtSetArg (args[n], XmNmarginWidth, INDENT); n++;
	XtSetArg (args[n], XmNspacing, 3); n++;
	hrc_w = XmCreateRowColumn (brc_w, motif_str("BPF"), args, n);
	XtManageChild (hrc_w);

	    /* property's status light */

	    n = 0;
	    bvp->aux = (void *) createLt (hrc_w, "BLT", args, n);
	    XtAddCallback ((Widget)bvp->aux, XmNexposeCallback, devLtCB,
						    gd);
	    XtManageChild ((Widget)bvp->aux);

	    /* set PB, unless RO */

	    if (bvp->p != IP_RO) {
		n = 0;
		set_w = XmCreatePushButton (hrc_w, motif_str("Set"), args, n);
		XtAddCallback (set_w, XmNactivateCallback, newBLOB_cb, bvp);
		wtip (set_w, "Send the named file");
		XtManageChild (set_w);
	    }

	    /* label */

	    n = 0;
	    l_w = XmCreateLabel (hrc_w, motif_str("BVL"), args, n);
	    set_xmstring (l_w, XmNlabelString, (char *) bvp->label);
	    XtManageChild (l_w);

	/* one row for each vector element */

	for (i = 0; i < bvp->nbp; i++) {
	    IBLOB *bp = &bvp->bp[i];

	    /* TODO: this is really only correct for RO perm only */

	    n = 0;
	    f_w = XmCreateForm (brc_w, motif_str("BF"), args, n);
	    XtManageChild (f_w);

	    n = 0;
	    XtSetArg (args[n], XmNtopAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNleftAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNleftOffset, 2*INDENT); n++;
	    l_w = XmCreateLabel (f_w, motif_str("BL"), args, n);
	    set_xmstring (l_w, XmNlabelString, (char *) bp->label);
	    XtManageChild (l_w);

	    /* aux2 is filename T */

	    n = 0;
	    XtSetArg (args[n], XmNtopAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNrightAttachment, XmATTACH_POSITION); n++;
	    XtSetArg (args[n], XmNrightPosition, 100); n++;
	    XtSetArg (args[n], XmNcolumns, 23); n++;	/* ISO date + .fts */
	    w = XmCreateTextField (f_w, motif_str("BFN"), args, n);
	    switch (bvp->p) {
	    case IP_WO:
		wtip (w, "Name of file to send");
		XtAddCallback (w, XmNactivateCallback, newBLOB_cb, bvp);
		break;
	    case IP_RO:
		wtip (w, "Name of file to save");
		break;
	    case IP_RW:
		wtip (w, "Name of file to send or save");
		break;
	    }
	    XtManageChild (w);
	    bp->aux2 = w;

	    if (bvp->p != IP_WO) {

		/* aux1 is Save TB */

		n = 0;
		XtSetArg (args[n], XmNtopAttachment, XmATTACH_FORM); n++;
		XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
		XtSetArg (args[n], XmNrightAttachment, XmATTACH_WIDGET); n++;
		XtSetArg (args[n], XmNrightWidget, w); n++;
		XtSetArg (args[n], XmNrightOffset, 10); n++;
		w = XmCreateToggleButton (f_w, motif_str("Save"), args, n);
		wtip (w, "Automatically save each incoming image");
		set_xmstring (w, XmNlabelString, "Auto save to:");
		XtAddCallback (w, XmNvalueChangedCallback, blobCB, bvp);
		XtManageChild (w);
		bp->aux1 = w;

		/* aux0 is Display TB */

		n = 0;
		XtSetArg (args[n], XmNtopAttachment, XmATTACH_FORM); n++;
		XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
		XtSetArg (args[n], XmNrightAttachment, XmATTACH_WIDGET); n++;
		XtSetArg (args[n], XmNrightWidget, w); n++;
		XtSetArg (args[n], XmNrightOffset, 10); n++;
		w = XmCreateToggleButton (f_w, motif_str("Display"), args, n);
		wtip (w, "Automatically display each incoming FITS image");
		XtAddCallback (w, XmNvalueChangedCallback, blobCB, bvp);
		set_xmstring (w, XmNlabelString, "Auto display");
		XtManageChild (w);
		bp->aux0 = w;
	    }
	}

	drawDevLt (gd);

	XtManageChild (brc_w);
	pushDisplay();
}

/* append a message to the scrolled text and the trace file */
void
PanelView::log (const std::string &line)
{
	std::string c = line;
	char *msgnow;
	int msgnowl;

	/* append to scrolled text */
	msgnow = XmTextGetString (msg_w);
	msgnowl = (int)strlen(msgnow);
	XtFree (msgnow);
	XmTextReplace (msg_w, msgnowl, msgnowl, &c[0]);

	/* append to trace file, if on */
	if (XmToggleButtonGetState (mttb_w))
	    traceMessage (c.c_str());
}

/* append buf in the trace file */
static void
traceMessage (const char *buf)
{
	char *fn = XmTextFieldGetString (mttf_w);
	FILE *fp = fopend (fn, NULL, "a");
	if (fp) {
	    fputs (buf, fp);
	    fclose (fp);
	} else {
	    XmToggleButtonSetState (mttb_w, False, True);
	    xe_msg (1, "%s:\n%s", fn, syserrstr());
	}
	XtFree (fn);
}

/* called when tracing is turned on or off */
static void
traceon_cb (Widget w, XtPointer client, XtPointer call)
{
	if (XmToggleButtonGetState(w)) {
	    char *msgnow = XmTextGetString (msg_w);
	    traceMessage (msgnow);
	    XtFree (msgnow);
	}
}

/* draw the status light for the given property.
 * visit each property and draw its light, then draw the worst state for
 * device as a whole
 */
static void
drawDevLt (IndiDevice *gd)
{
	for (const IndiVec &x : gd->vecs) {
	    if (x.aux())
		drawLt ((Widget)x.aux(), x.state());
	    for (int i = 0; x.l && i < x.l->nlp; i++)
		if (x.l->lp[i].aux)
		    drawLt ((Widget)x.l->lp[i].aux, x.l->lp[i].s);
	}
	drawLt ((Widget)gd->aux2, gd->worst());
}

/* sometimes the indi window does not seem to finish its geo management, no
 * clue why. this hack just tries to goose things into action again. it helps
 * some, but still is not perfect.
 */
static void
pushDisplay()
{
	Dimension w;

	get_something (indi_w, XmNwidth, (XtArgVal)&w);
	w += 1;
	set_something (indi_w, XmNwidth, (XtArgVal)w);
	XmUpdateDisplay (indi_w);
}
