/* this file glues XEphem to INDI.
 */

#include <stdio.h>
#include <math.h>
#include <string.h>
#include <stdlib.h>
#include <signal.h>
#include <fcntl.h>
#include <time.h>
#include <errno.h>
#include <unistd.h>
#include <sys/wait.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/time.h>


#include <Xm/Xm.h>
#include <Xm/Form.h>
#include <Xm/Label.h>
#include <Xm/RowColumn.h>
#include <Xm/Separator.h>
#include <Xm/Scale.h>
#include <Xm/SelectioB.h>
#include <Xm/ToggleB.h>
#include <Xm/PushB.h>
#include <Xm/TextF.h>

#include "telescope.h"	/* [patched] 68: what is sent and received, data/telescope.cpp */
#include "xephem.h"


static void sc_create_w (void);
static void sc_help_cb (Widget w, XtPointer client, XtPointer call);
static void oneConfigRow (Widget rc_w, Widget *tb_wp, XtCallbackProc cb,
    const char *savereg, const char *prompt, const char *name, Widget *v_wp, Widget *m_wp,
    Widget *b_wp);

static void jd_cb (Widget w, XtPointer client, XtPointer call);
static void posixtm_cb (Widget w, XtPointer client, XtPointer call);
static void ll_cb (Widget w, XtPointer client, XtPointer call);
static void wx_cb (Widget w, XtPointer client, XtPointer call);
static void marker_cb (Widget w, XtPointer client, XtPointer call);
static void marker_tcb (XtPointer client, XtIntervalId *id);
static void close_cb (Widget w, XtPointer client, XtPointer call);

static Widget scopeshell_w;	/* overall shell */
static Widget host_w;		/* INDI tcp/ip host TF */
static Widget port_w;		/* INDI tcp/ip port TF */
static Widget jdv_w;		/* INDI JD value */
static Widget jdm_w;		/* INDI JD slope */
static Widget jdb_w;		/* INDI JD offset */
static Widget posixtmv_w;	/* INDI POSIX time value */
static Widget latv_w;		/* INDI latitude value */
static Widget latm_w;		/* INDI latitude slope */
static Widget latb_w;		/* INDI latitude offset */
static Widget lngv_w;		/* INDI longitude value */
static Widget lngm_w;		/* INDI longitude slope */
static Widget lngb_w;		/* INDI longitude offset */
static Widget tempv_w;		/* INDI temperature value */
static Widget tempm_w;		/* INDI temperature slope */
static Widget tempb_w;		/* INDI temperature offset */
static Widget presv_w;		/* INDI pressure value */
static Widget presm_w;		/* INDI pressure slope */
static Widget presb_w;		/* INDI pressure offset */
static Widget rav_w;		/* INDI ra value */
static Widget ram_w;		/* INDI ra slope */
static Widget rab_w;		/* INDI ra offset */
static Widget decv_w;		/* INDI dec value */
static Widget decm_w;		/* INDI dec slope */
static Widget decb_w;		/* INDI dec offset */
static Widget edbv_w;		/* INDI edb value */
static Widget gotorav_w;	/* INDI goto ra value */
static Widget gotoram_w;	/* INDI goto ra slope */
static Widget gotorab_w;	/* INDI goto ra offset */
static Widget gotodecv_w;	/* INDI goto dec value */
static Widget gotodecm_w;	/* INDI goto dec slope */
static Widget gotodecb_w;	/* INDI goto dec offset */

static Widget edbon_w;		/* TB whether edb GOTO is on */
static Widget rdon_w;		/* TB whether ra/dec GOTO is on */
static Widget teleod_w;		/* TB whether ra/dec sent as EOD else J2000 */
static Widget markeron_w;	/* TB whether skyview marker is on */

static XtIntervalId marker_tid;	/* timer to display sky marker */
#define	MARK_INT	TEL_MARK_INT	/* marker update interval, ms */

static char scopecategory[] = "INDI Configuration";

void 
sc_manage()
{
	if (!scopeshell_w)
	    sc_create_w();

	XtPopup (scopeshell_w, XtGrabNone);
	set_something (scopeshell_w, XmNiconic, (XtArgVal)False);
}

void 
sc_unmanage()
{
	if (scopeshell_w)
	    XtPopdown (scopeshell_w);
}

/* return malloced name of host and port to connect to INDI services.
 * N.B. caller must XtFree() each
 */
void
sc_gethost (char **host, char **port)
{
	if (!host_w)
	    sc_create_w();
	*host = XmTextFieldGetString (host_w);
	*port = XmTextFieldGetString (port_w);
}

/* return whether we are sending goto commands */
int
sc_isGotoOn()
{
	if (!scopeshell_w)
	    sc_create_w();
	return (XmToggleButtonGetState(edbon_w) ||
						XmToggleButtonGetState(rdon_w));
}

/* what is typed in the row of the given name */
static TelField
scField (const char *name)
{
	const struct {
	    const char *name;
	    Widget v, m, b;
	} rows[] = {
	    {"JD", jdv_w, jdm_w, jdb_w},
	    {"POSIXTM", posixtmv_w, NULL, NULL},
	    {"Latitude", latv_w, latm_w, latb_w},
	    {"Longitude", lngv_w, lngm_w, lngb_w},
	    {"Temperature", tempv_w, tempm_w, tempb_w},
	    {"Pressure", presv_w, presm_w, presb_w},
	    {"EDB", edbv_w, NULL, NULL},
	    {"GotoRA", gotorav_w, gotoram_w, gotorab_w},
	    {"GotoDec", gotodecv_w, gotodecm_w, gotodecb_w},
	    {"SkyRA", rav_w, ram_w, rab_w},
	    {"SkyDec", decv_w, decm_w, decb_w},
	};
	TelField f;

	for (const auto &r : rows)
	    if (strcmp (r.name, name) == 0) {
		const Widget w[] = {r.v, r.m, r.b};
		std::string *to[] = {&f.value, &f.slope, &f.offset};
		for (int i = 0; i < 3; i++)
		    if (w[i]) {
			char *txt = XmTextFieldGetString (w[i]);
			*to[i] = txt;
			XtFree (txt);
		    }
	    }
	return (f);
}

static Widget
scToggle (const char *name)
{
	return (strcmp (name, "EnableEDB") == 0 ? edbon_w : strcmp (name, "EnableRADec") == 0 ? rdon_w :
					    strcmp (name, "TelEOD") == 0 ? teleod_w : markeron_w);
}

/* data/telescope.cpp, looking at our widgets */
static Telescope &
tel ()
{
	static Telescope *t;

	if (!scopeshell_w)
	    sc_create_w();
	if (!t) {
	    t = new Telescope (indi_props());
	    t->field = scField;
	    t->on = [] (const char *name) { return (XmToggleButtonGetState (scToggle (name)) != False); };
	    t->off = [] (const char *name) { XmToggleButtonSetState (scToggle (name), False, True); };
	}
	return (*t);
}

/* send the given object to INDI if On.
 */
void
sc_goto (Obj * op)
{
	/* check whether enabled */
	if (!sc_isGotoOn())
	    return;

	/* assert */
	if (!op) {
	    printf ("sc_goto called with no op\n");
	    abort();
	}

	tel().point (mm_get_now(), op);
}

/* called to put up or remove the watch cursor.  */
void
sc_cursor (Cursor c)
{
	Window win;

	if (scopeshell_w && (win = XtWindow(scopeshell_w)) != 0) {
	    Display *dsp = XtDisplay(scopeshell_w);
	    if (c)
		XDefineCursor (dsp, win, c);
	    else
		XUndefineCursor (dsp, win);
	}
}

/* create the main scope dialog.
 * init Running TB according to whether process is already running.
 */
static void
sc_create_w()
{
	Widget rc_w, f_w, sep_w;
	Widget scopef_w;
	Widget w;
	Arg args[20];
	int n;

	/* create shell and form */

	n = 0;
	XtSetArg (args[n], XmNallowShellResize, True); n++;
	XtSetArg (args[n], XmNcolormap, xe_cm); n++;
	XtSetArg (args[n], XmNtitle, "xephem INDI configuration"); n++;
	XtSetArg (args[n], XmNiconName, "INDI conf"); n++;
        XtSetArg (args[n], XmNdeleteResponse, XmUNMAP); n++;
	scopeshell_w = XtCreatePopupShell ("INDIConfig",
				topLevelShellWidgetClass, toplevel_w, args, n);
	setup_icon (scopeshell_w);
	set_something (scopeshell_w, XmNcolormap, (XtArgVal)xe_cm);
	sr_reg (scopeshell_w, "XEphem*INDIConfig.x", scopecategory, 0);
	sr_reg (scopeshell_w, "XEphem*INDIConfig.y", scopecategory, 0);

	n = 0;
	XtSetArg (args[n], XmNverticalSpacing, 5); n++;
	XtSetArg (args[n], XmNmarginHeight, 10); n++;
	XtSetArg (args[n], XmNmarginWidth, 10); n++;
	scopef_w = XmCreateForm (scopeshell_w, motif_str("ScF"), args, n);
	XtAddCallback (scopef_w, XmNhelpCallback, sc_help_cb, 0);
	XtManageChild (scopef_w);

	/* big vertical RC */

	n = 0;
	XtSetArg (args[n], XmNtopAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNrightAttachment, XmATTACH_FORM); n++;
	rc_w = XmCreateRowColumn (scopef_w, motif_str("SRC"), args, n);
	XtManageChild (rc_w);

	/* host/port form */

	n = 0;
	f_w = XmCreateForm (rc_w, motif_str("SHPF"), args, n);
	XtManageChild (f_w);

	    n = 0;
	    XtSetArg (args[n], XmNtopAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNleftAttachment, XmATTACH_FORM); n++;
	    w = XmCreateLabel (f_w, motif_str("SHL"), args, n);
	    set_xmstring (w, XmNlabelString, "Host:");
	    XtManageChild (w);

	    n = 0;
	    XtSetArg (args[n], XmNtopAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNleftAttachment, XmATTACH_WIDGET); n++;
	    XtSetArg (args[n], XmNleftWidget, w); n++;
	    XtSetArg (args[n], XmNrightAttachment, XmATTACH_POSITION); n++;
	    XtSetArg (args[n], XmNrightPosition, 70); n++;
	    host_w = XmCreateTextField (f_w, motif_str("Host"), args, n);
	    wtip (host_w, "Network host for connecting to INDI server");
	    fixTextCursor (host_w);
	    sr_reg (host_w, NULL, scopecategory, 1);
	    XtManageChild (host_w);

	    n = 0;
	    XtSetArg (args[n], XmNtopAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNleftAttachment, XmATTACH_WIDGET); n++;
	    XtSetArg (args[n], XmNleftWidget, host_w); n++;
	    XtSetArg (args[n], XmNleftOffset, 5); n++;
	    w = XmCreateLabel (f_w, motif_str("SPL"), args, n);
	    set_xmstring (w, XmNlabelString, "Port:");
	    XtManageChild (w);

	    n = 0;
	    XtSetArg (args[n], XmNtopAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNleftAttachment, XmATTACH_WIDGET); n++;
	    XtSetArg (args[n], XmNleftWidget, w); n++;
	    XtSetArg (args[n], XmNrightAttachment, XmATTACH_FORM); n++;
	    port_w = XmCreateTextField (f_w, motif_str("Port"), args, n);
	    wtip (port_w, "Network port number for connecting to INDI server");
	    fixTextCursor (port_w);
	    sr_reg (port_w, NULL, scopecategory, 1);
	    XtManageChild (port_w);

	n = 0;
	w = XmCreateLabel (rc_w, motif_str("SGap"), args, n);
	set_xmstring (w, XmNlabelString, " ");
	XtManageChild (w);

	/* config entries */

	oneConfigRow (rc_w, NULL, jd_cb, NULL,
				    "Send computer time as JD once to",
				    "JD", &jdv_w, &jdm_w, &jdb_w);
	oneConfigRow (rc_w, NULL, posixtm_cb, NULL,
				    "Send computer time as POSIX once to",
				    "POSIXTM", &posixtmv_w, NULL, NULL);
	oneConfigRow (rc_w, NULL, ll_cb, NULL,
				    "Send lat and long once to",
				    "Latitude", &latv_w, &latm_w, &latb_w);
	oneConfigRow (rc_w, NULL, NULL, NULL, NULL,
				    "Longitude", &lngv_w, &lngm_w, &lngb_w);
	oneConfigRow (rc_w, NULL, wx_cb, NULL,
				    "Get temp and pressure once from",
				    "Temperature", &tempv_w, &tempm_w,&tempb_w);
	oneConfigRow (rc_w, NULL, NULL, NULL, NULL,
				    "Pressure", &presv_w,&presm_w,&presb_w);
	oneConfigRow (rc_w, &edbon_w, NULL, "EnableEDB",
				    "Enable sending edb target to",
				    "EDB", &edbv_w, NULL, NULL);
	oneConfigRow (rc_w, &rdon_w, NULL, "EnableRADec",
				    "Enable sending RA/Dec goto to",
				    "GotoRA", &gotorav_w, &gotoram_w, &gotorab_w);
	oneConfigRow (rc_w, &teleod_w, NULL, "TelEOD",
                                    "Tel uses EOD, else J2000",
                                    "GotoDec", &gotodecv_w, &gotodecm_w, &gotodecb_w);
	oneConfigRow (rc_w, &markeron_w, marker_cb, "SkyMarker",
				    "Enable Sky marker from",
				    "SkyRA", &rav_w, &ram_w, &rab_w);
	oneConfigRow (rc_w, NULL, NULL, NULL, NULL,
				    "SkyDec", &decv_w, &decm_w, &decb_w);

	/* start listening right away if default for sky marker is On.
	 * also manage keep-vis option in skyview
	 */
	if (XmToggleButtonGetState (markeron_w)) {
	    marker_tid = XtAppAddTimeOut (xe_app, MARK_INT, marker_tcb, 0);
	    sv_showkeeptelvis (1);
	}


	/* bottom controls */

	n = 0;
	f_w = XmCreateForm (rc_w, motif_str("SHPF"), args, n);
	XtManageChild (f_w);

	    n = 0;
	    XtSetArg (args[n], XmNtopAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNtopOffset, 5); n++;
	    XtSetArg (args[n], XmNleftAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNrightAttachment, XmATTACH_FORM); n++;
	    sep_w = XmCreateSeparator (f_w, motif_str("Sep"), args, n);
	    XtManageChild (sep_w);

	    n = 0;
	    XtSetArg (args[n], XmNtopAttachment, XmATTACH_WIDGET); n++;
	    XtSetArg (args[n], XmNtopWidget, sep_w); n++;
	    XtSetArg (args[n], XmNtopOffset, 10); n++;
	    XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNbottomOffset, 5); n++;
	    XtSetArg (args[n], XmNleftAttachment, XmATTACH_POSITION); n++;
	    XtSetArg (args[n], XmNleftPosition, 25); n++;
	    XtSetArg (args[n], XmNrightAttachment, XmATTACH_POSITION); n++;
	    XtSetArg (args[n], XmNrightPosition, 35); n++;
	    w = XmCreatePushButton (f_w, motif_str("Close"), args, n);
	    XtAddCallback (w, XmNactivateCallback, close_cb, NULL);
	    XtManageChild (w);

	    n = 0;
	    XtSetArg (args[n], XmNtopAttachment, XmATTACH_WIDGET); n++;
	    XtSetArg (args[n], XmNtopWidget, sep_w); n++;
	    XtSetArg (args[n], XmNtopOffset, 10); n++;
	    XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNbottomOffset, 5); n++;
	    XtSetArg (args[n], XmNleftAttachment, XmATTACH_POSITION); n++;
	    XtSetArg (args[n], XmNleftPosition, 65); n++;
	    XtSetArg (args[n], XmNrightAttachment, XmATTACH_POSITION); n++;
	    XtSetArg (args[n], XmNrightPosition, 75); n++;
	    w = XmCreatePushButton (f_w, motif_str("Help"), args, n);
	    XtAddCallback (w, XmNactivateCallback, sc_help_cb, NULL);
	    XtManageChild (w);
}

/* add a row to the configuration table.
 */
static void
oneConfigRow (
Widget rc_w,		/* table RC */
Widget *tb_wp,		/* TB widget, or NULL */
XtCallbackProc cb,	/* tb callback, or NULL */
const char *savereg,		/* name of persisent TB, or NULL */
const char *prompt,		/* tb label, or NULL */
const char *name,		/* base of widget names */
Widget *v_wp,		/* indi property value TF widget */
Widget *m_wp,		/* slope TF widget, or NULL */
Widget *b_wp)		/* intercept TF widget, or NULL */
{
	Widget w, f_w;
	Arg args[20];
	char tfname[64];
	int n;

	/* main form */
	n = 0;
	f_w = XmCreateForm (rc_w, motif_str("SRCF"), args, n);
	XtManageChild (f_w);

	/* toggle button on left, if we have prompt */
	if (prompt) {
	    n = 0;
	    XtSetArg (args[n], XmNtopAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNleftAttachment, XmATTACH_FORM); n++;
	    w = XmCreateToggleButton (f_w, motif_str(savereg?savereg:"SFTB"), args, n);
	    if (cb)
		XtAddCallback (w, XmNvalueChangedCallback, cb, NULL);
	    set_xmstring (w, XmNlabelString, prompt);
	    XtManageChild (w);
	    if (tb_wp)
		*tb_wp = w;
	    if (savereg)
		sr_reg (w, NULL, scopecategory, 1);
	}

	/* value and optional slope and intercept TFs */

	n = 0;
	XtSetArg (args[n], XmNtopAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
	XtSetArg (args[n], XmNleftAttachment, XmATTACH_POSITION); n++;
	XtSetArg (args[n], XmNleftPosition, 40); n++;
	XtSetArg (args[n], XmNcolumns, 40); n++;
	sprintf (tfname, "%sValue", name);
	*v_wp = XmCreateTextField (f_w, tfname, args, n);
	fixTextCursor (*v_wp);
	sr_reg (*v_wp, NULL, scopecategory, 1);
	wtip (*v_wp, "INDI Device.Property.Element for this quantity");
	XtManageChild (*v_wp);

	if (m_wp && b_wp) {
	    n = 0;
	    XtSetArg (args[n], XmNtopAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNleftAttachment, XmATTACH_WIDGET); n++;
	    XtSetArg (args[n], XmNleftWidget, *v_wp); n++;
	    w = XmCreateLabel (f_w, motif_str("SM"), args, n);
	    set_xmstring (w, XmNlabelString, " x ");
	    XtManageChild (w);

	    n = 0;
	    XtSetArg (args[n], XmNtopAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNleftAttachment, XmATTACH_WIDGET); n++;
	    XtSetArg (args[n], XmNleftWidget, w); n++;
	    XtSetArg (args[n], XmNcolumns, 8); n++;
	    sprintf (tfname, "%sSlope", name);
	    *m_wp = XmCreateTextField (f_w, tfname, args, n);
	    sr_reg (*m_wp, NULL, scopecategory, 1);
	    fixTextCursor (*m_wp);
	    wtip (*m_wp, "Scale multiplier applied to INDI value");
	    XtManageChild (*m_wp);

	    n = 0;
	    XtSetArg (args[n], XmNtopAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNleftAttachment, XmATTACH_WIDGET); n++;
	    XtSetArg (args[n], XmNleftWidget, *m_wp); n++;
	    w = XmCreateLabel (f_w, motif_str("SL"), args, n);
	    set_xmstring (w, XmNlabelString, " + ");
	    XtManageChild (w);

	    n = 0;
	    XtSetArg (args[n], XmNtopAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNbottomAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNleftAttachment, XmATTACH_WIDGET); n++;
	    XtSetArg (args[n], XmNleftWidget, w); n++;
	    XtSetArg (args[n], XmNrightAttachment, XmATTACH_FORM); n++;
	    XtSetArg (args[n], XmNcolumns, 8); n++;
	    sprintf (tfname, "%sOffset", name);
	    *b_wp = XmCreateTextField (f_w, tfname, args, n);
	    sr_reg (*b_wp, NULL, scopecategory, 1);
	    fixTextCursor (*b_wp);
	    wtip (*b_wp, "Offset added to INDI value");
	    XtManageChild (*b_wp);
	}
}

/* called when the help button is hit */
/* ARGSUSED */
static void
sc_help_cb (Widget w, XtPointer client, XtPointer call)
{
	static const char *msg[] = {
	    "Configure how INDI services connect with XEphem."
	};

	hlp_dialog ("SkyView_telescope", msg, sizeof(msg)/sizeof(msg[0]));

}

/* callback to send JD */
static void
jd_cb (Widget w, XtPointer client, XtPointer call)
{
	/* act like a pushbutton */
	if (!XmToggleButtonGetState(w))
	    return;
	XmToggleButtonSetState (w, False, True);

	tel().sendJD();
}

/* callback to send time in POSIX format */
static void
posixtm_cb (Widget w, XtPointer client, XtPointer call)
{
	/* act like a pushbutton */
	if (!XmToggleButtonGetState(w))
	    return;
	XmToggleButtonSetState (w, False, True);

	tel().sendPosix();
}

/* callback to send lat/long */
static void
ll_cb (Widget w, XtPointer client, XtPointer call)
{
	/* act like a pushbutton */
	if (!XmToggleButtonGetState(w))
	    return;
	XmToggleButtonSetState (w, False, True);

	tel().sendPlace (mm_get_now());
}

/* set our temp/pres from INDI */
static void
wx_cb (Widget w, XtPointer client, XtPointer call)
{
	/* act like a pushbutton */
	if (!XmToggleButtonGetState(w))
	    return;
	XmToggleButtonSetState (w, False, True);

	if (tel().getWeather (mm_get_now()))
	    redraw_screen (1);
}

static void
close_cb (Widget w, XtPointer client, XtPointer call)
{
	XtPopdown (scopeshell_w);
}

/* toggle whether to display the sky marker */
static void
marker_cb (Widget w, XtPointer client, XtPointer call)
{
	int on = XmToggleButtonGetState (w);

	/* always remove any old timer */
	if (marker_tid) {
	    XtRemoveTimeOut (marker_tid);
	    marker_tid = (XtIntervalId)0;
	}

	/* start fresh if turning on */
	if (on)
	    marker_tid = XtAppAddTimeOut (xe_app, MARK_INT, marker_tcb, 0);

	/* only show keep-vis in skyview is marker is on */
	sv_showkeeptelvis(on);
}

/* timer callback to put up the sky marker.
 * ok if properties not available now
 */
static void
marker_tcb (XtPointer client, XtIntervalId *id)
{
	Obj o;
	int ok = tel().marker (mm_get_now(), &o);

	/* mark, on screen */
	if (ok > 0)
	    sv_scopeMark (&o);

	/* repeat if ok */
	if (ok >= 0)
	    marker_tid = XtAppAddTimeOut (xe_app, MARK_INT, marker_tcb, 0);
	else {
	    marker_tid = (XtIntervalId)0;
	    XmToggleButtonSetState (markeron_w, False, True);
	}
}

/* For RCS Only -- Do Not Edit */
static const char *rcsid[2] = {(char *)rcsid, "@(#) $RCSfile: scope.c,v $ $Date: 2021/12/14 19:10:55 $ $Revision: 1.29 $ $Name:  $"};
