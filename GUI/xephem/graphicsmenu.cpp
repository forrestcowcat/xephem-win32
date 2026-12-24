/*
 * C++17 port portions Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * Based on XEphem 4.3.0, Copyright (c) 1990-2025 Elwood Charles Downey, MIT License.
 * Third-party libraries in this tree (libjpeg, libpng, zlib, the AIPS WCS code in libip,
 * liblilxml) keep their own licenses.
 *
 * 如果我是dj 你会爱我吗
 * If I were a DJ, would you love me?
 *
 * @forrestcowcat
 * https://open.spotify.com/artist/3eb84Zpkfx3p3G3XPa1Gjz
 * https://www.youtube.com/watch?v=rkD7QUqlqDw
 * "To John Ioannidis, your code fire burns forever in this repository."
 */
/* graphicsmenu.cpp: Preferences > Graphics Settings, Consed's graphics options for XEphem's views: graphics
 * API, performance display, HDR, shadows, anti-aliasing, vertical sync.  58, requested by Forrest Cowcat.
 *
 * CowKit's cowkit_x11 does the work (include/cowkit_x11.h, graphics/); it lies between the X picture and the
 * screen, so only builds on it have the menu: with the system's Motif the X server shows the windows.
 * Everything is off by default: the picture is the original's, pixel for pixel.  The choices are kept in
 * the user's resource file at once:
 *   XEphem.GraphicsAPI          auto, off, d3d11, d3d12, vulkan, opengl ... (for the next start)
 *   XEphem.PerformanceDisplay   False
 *   XEphem.HDR                  False
 *   XEphem.GraphicsShadows      True
 *   XEphem.VerticalSync         True
 *   XEphem.DrawnBy              cpu, or gpu: the graphics card draws the shapes (60)
 *   XEphem.MSAA                 4, or off, 2, 8: samples a pixel then
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <string>
#include <vector>

#include <Xm/Xm.h>
#include <Xm/CascadeB.h>
#include <Xm/Label.h>
#include <Xm/PushB.h>
#include <Xm/RowColumn.h>
#include <Xm/Separator.h>
#include <Xm/ToggleB.h>

#include "xephem.h"
#include "resfile.h"

#ifdef XEPHEM_ON_COWKIT_X11

#include <cowkit_x11.h>

extern Widget toplevel_w;

static const struct Opt {
    const char *res, *name, *def;
    bool onoff;
} opts[] = {
    {"GraphicsAPI", "api", "auto", false},
    {"PerformanceDisplay", "hud", "False", true},
    {"HDR", "hdrswitch", "False", true},
    {"GraphicsShadows", "shadows", "True", true},
    {"VerticalSync", "vsync", "True", true},
    {"DrawnBy", "draw", "cpu", false},
    {"MSAA", "msaa", "4", false},
};

static bool
canDraw (void)
{
	return (!strcmp (CowkitX11GraphicsOption ("candraw"), "on"));
}

/* the toggles of Preferences > Graphics Settings, to show what is set; and the radio boxes' */
struct Tog {
    Widget w;
    std::string name, value;
};
static std::vector<Tog> togs, putogs;	/* the pulldown's; the popup's */
static Widget pu_w;			/* the popup, made anew each time */
static Widget puda_w;			/* the view it is for */

/* the choice into the user's resource file, as sr_setcowcat() */
static void
keep (const char *name, const char *value)
{
	for (const Opt &o : opts) {
	    char msg[1024];
	    int nrepl, nnew;

	    if (strcmp (o.name, name))
		continue;
	    std::string fb = std::string (myclass) + "." + o.res + ": " + o.def;
	    RFEntry e;
	    e.fb = fb.c_str();
	    e.val = !o.onoff ? (value[0] ? value : "auto") : !strcmp (value, "on") ? "True" : "False";
	    e.save = 1;
	    XrmDatabase db = XrmGetDatabase (XtDisplay(toplevel_w));
	    std::string line = std::string (myclass) + "." + o.res + ": " + e.val;
	    XrmPutLineResource (&db, line.c_str());
	    if (rf_save (userResFile(), myclass, &e, 1, &nrepl, &nnew, msg, (int)sizeof(msg)) < 0)
		xe_msg (1, "%s", msg);
	}
	if (!strcmp (name, "draw"))	/* the views again, the other way */
	    redraw_screen (1);
}

static bool
isSet (const std::string &name, const std::string &value)
{
	std::string v = CowkitX11GraphicsOption (name.c_str());

	return (value == (name == "api" && v.empty() ? "auto" : v));
}

static void
show (const std::vector<Tog> &t)
{
	for (const Tog &x : t) {
	    XmToggleButtonSetState (x.w, isSet (x.name, x.value), False);
	    if ((x.name == "draw" || x.name == "msaa") && !CowkitX11GraphicsOptionForced (x.name.c_str()))
		XtSetSensitive (x.w, canDraw() && (x.name == "draw" || isSet ("draw", "gpu")) ? True : False);
	}
}

/* a toggle or radio item was chosen */
/* ARGSUSED */
static void
opt_cb (Widget w, XtPointer client, XtPointer call)
{
	bool popup = client != NULL;

	for (const Tog &x : popup ? putogs : togs)
	    if (x.w == w) {
		if (x.name == "draw")
		    CowkitX11ChangeGraphicsOption ("draw", XmToggleButtonGetState (w) ? "gpu" : "cpu");
		else if (x.name == "api" || x.name == "msaa")
		    CowkitX11ChangeGraphicsOption (x.name.c_str(), x.value.c_str());
		else
		    CowkitX11ChangeGraphicsOption (x.name.c_str(), XmToggleButtonGetState (w) ? "on" : "off");
		break;
	    }
	show (togs);
}

/* the menu came up: what is set may have been changed in the other one */
/* ARGSUSED */
static void
map_cb (Widget w, XtPointer client, XtPointer call)
{
	show (togs);
}

/* an item for this view alone; client: "hide", "float", "column", "hdr" */
/* ARGSUSED */
static void
here_cb (Widget w, XtPointer client, XtPointer call)
{
	if (puda_w && XtIsRealized (puda_w))
	    CowkitX11GraphicsDo (XtWindow (puda_w), (const char *)client);
}

static void
sep (Widget pd)
{
	XtManageChild (XmCreateSeparator (pd, motif_str("Sep"), NULL, 0));
}

static void
toggle (Widget pd, const char *label, const char *tip, const char *name, const char *value, bool popup)
{
	Arg args[4];
	int n = 0;

	XtSetArg (args[n], XmNvisibleWhenOff, True); n++;
	XtSetArg (args[n], XmNset, isSet (name, value) ? True : False); n++;
	Widget w = XmCreateToggleButton (pd, motif_str(name), args, n);
	XtAddCallback (w, XmNvalueChangedCallback, opt_cb, (XtPointer)(intptr_t)popup);
	set_xmstring (w, XmNlabelString, label);
	wtip (w, tip);
	if (CowkitX11GraphicsOptionForced (name))
	    XtSetSensitive (w, False);	/* an environment variable says */
	XtManageChild (w);
	(popup ? putogs : togs).push_back (Tog {w, name, value});
}

static Widget
submenu (Widget pd, const char *name, const char *label, const char *tip)
{
	Arg args[4];
	int n = 0;

	XtSetArg (args[n], XmNradioBehavior, True); n++;
	Widget sub = XmCreatePulldownMenu (pd, motif_str(name), args, n);
	n = 0;
	XtSetArg (args[n], XmNsubMenuId, sub); n++;
	Widget cb = XmCreateCascadeButton (pd, motif_str("GraphicsCB"), args, n);
	set_xmstring (cb, XmNlabelString, label);
	wtip (cb, tip);
	XtManageChild (cb);
	return (sub);
}

static const char *
apiName (const std::string &k)
{
	return (k == "auto" ? "Automatic" : k == "off" ? "Off (draw with the CPU)" : k == "d3d11" ? "Direct3D 11" :
	    k == "d3d12" ? "Direct3D 12" : k == "d3d9" ? "Direct3D 9" : k == "vulkan" ? "Vulkan" : k == "opengl" ?
	    "OpenGL" : k == "gles" ? "OpenGL ES" : k == "metal" ? "Metal" : k.c_str());
}

static void
fill (Widget pd, bool popup)
{
	Widget sub = submenu (pd, "GraphicsAPI", "Graphics API", "How the windows reach the screen, from the next start on");
	std::string keys = std::string ("auto ") + CowkitX11PresenterKeys() + " off ", k;

	for (char c : keys) {
	    if (c != ' ')
		k += c;
	    else if (!k.empty()) {
		toggle (sub, apiName (k), "Used when XEphem starts again", "api", k.c_str(), popup);
		k.clear();
	    }
	}
	sep (sub);
	Widget l = XmCreateLabel (sub, motif_str("Now"), NULL, 0);
	std::string now = CowkitX11PresentInfo();
	set_xmstring (l, XmNlabelString, ("Now: " + now.substr (0, now.find (" ("))).c_str());
	XtManageChild (l);

	/* 60, requested by Forrest Cowcat: smooth lines, where the graphics API can (Win32RHI: Direct3D 11; 70: QRhi, all of them) */
	toggle (pd, "Drawn by the GPU", "The graphics card draws the lines and shapes: smooth, not pixel for pixel as the original",
									    "draw", "gpu", popup);
	sub = submenu (pd, "MSAA", "Anti-aliasing", "How smooth the edges are when the GPU draws");
	toggle (sub, "Off", "No anti-aliasing", "msaa", "off", popup);
	toggle (sub, "MSAA 2x", "Two samples a pixel", "msaa", "2", popup);
	toggle (sub, "MSAA 4x", "Four samples a pixel", "msaa", "4", popup);
	toggle (sub, "MSAA 8x", "Eight samples a pixel", "msaa", "8", popup);

	sep (pd);
	toggle (pd, "Performance display in every window", "Graphics API, HDR, frames per second and GPU load on each view",
									    "hud", "on", popup);
	toggle (pd, "HDR in every window", "Colors brighter than white, on an HDR display; its switch is in each view's corners",
									    "hdrswitch", "on", popup);
	sep (pd);
	toggle (pd, "Shadows", "Under the performance display and the HDR switch", "shadows", "on", popup);
	toggle (pd, "Vertical sync", "While something moves: one frame per screen refresh; off: as many as possible", "vsync", "on", popup);
}

/* a right click on a view's performance display */
/* ARGSUSED */
static void
menu_eh (Widget da, XtPointer client, XEvent *ev, Boolean *cont)
{
	static Atom menu;

	if (!menu)
	    menu = XInternAtom (XtDisplay (da), "COWKIT_GRAPHICS_MENU", False);
	if (ev->type != ClientMessage || ev->xclient.message_type != menu)
	    return;

	if (pu_w)
	    XtDestroyWidget (XtParent (pu_w));
	putogs.clear();
	puda_w = da;
	pu_w = XmCreatePopupMenu (da, motif_str("GraphicsPopup"), NULL, 0);

	int st = CowkitX11GraphicsState (XtWindow (da));
	struct Here {const char *label, *what;} here[] = {
	    {st & COWKIT_X11_GRAPHICS_FLOATING ? NULL : st & COWKIT_X11_GRAPHICS_SHOWN ? "Hide performance display" :
		"Show performance display", "hide"},
	    {st & COWKIT_X11_GRAPHICS_FLOATING ? "Dock performance display" : "Float performance display", "float"},
	    {!(st & (COWKIT_X11_GRAPHICS_SHOWN | COWKIT_X11_GRAPHICS_FLOATING)) ? NULL : st & COWKIT_X11_GRAPHICS_NARROW ?
		"Both columns" : "One column", "column"},
	    {!isSet ("hdrswitch", "on") ? NULL : st & COWKIT_X11_GRAPHICS_HDR_ON ? "Turn HDR off here" : "Turn HDR on here", "hdr"},
	};
	for (const Here &h : here) {
	    if (!h.label)
		continue;
	    Widget w = XmCreatePushButton (pu_w, motif_str(h.what), NULL, 0);
	    set_xmstring (w, XmNlabelString, h.label);
	    XtAddCallback (w, XmNactivateCallback, here_cb, (XtPointer)h.what);
	    XtManageChild (w);
	}
	sep (pu_w);
	fill (pu_w, true);
	show (putogs);

	XButtonPressedEvent b;
	memset (&b, 0, sizeof(b));
	b.type = ButtonPress;
	b.display = XtDisplay (da);
	b.window = XtWindow (da);
	b.root = RootWindowOfScreen (XtScreen (da));
	b.time = (Time)ev->xclient.data.l[2];
	b.button = Button3;
	b.x_root = (int)ev->xclient.data.l[0];
	b.y_root = (int)ev->xclient.data.l[1];
	XmMenuPosition (pu_w, &b);
	XtManageChild (pu_w);
}

/* the view's window is there */
/* ARGSUSED */
static void
map_eh (Widget da, XtPointer client, XEvent *ev, Boolean *cont)
{
	if (ev->type == MapNotify && ev->xmap.window == XtWindow (da))
	    CowkitX11GraphicsView (XtWindow (da), client ? COWKIT_X11_GRAPHICS_CENTER : COWKIT_X11_GRAPHICS_RIGHT);
}

/* a view's drawing area: the options are for it.  center: the display goes to the top center, not to
 * the right corner.  Call it when the widget is made. */
void
gfx_view (Widget da, int center)
{
	XtAddEventHandler (da, StructureNotifyMask, False, map_eh, (XtPointer)(intptr_t)center);
	XtAddEventHandler (da, NoEventMask, True, menu_eh, NULL);
}

/* the graphics API must be known before the first window, the splash: read from the user's resource file
 * directly (-resfile file, else ~/.xephem/XEphem) */
void
gfx_api (int argc, char *argv[])
{
	const char *home = getenv ("HOME");
	std::string fn = std::string (home ? home : ".") + "/.xephem/" + myclass;
	std::string key = std::string (myclass) + ".GraphicsAPI:";
	char buf[1024];

	for (int i = 1; i < argc-1; i++)
	    if (!strcmp (argv[i], "-resfile"))
		fn = argv[i+1];
	FILE *fp = fopen (fn.c_str(), "r");
	if (!fp)
	    return;
	while (fgets (buf, sizeof(buf), fp))
	    if (!strncmp (buf, key.c_str(), key.size())) {
		std::string v = buf + key.size();
		v.erase (0, v.find_first_not_of (" \t"));
		v.erase (v.find_last_not_of (" \t\r\n") + 1);
		CowkitX11SetGraphicsOption ("api", v.c_str());
	    }
	fclose (fp);
}

/* 73: the title bars go with the theme, as in the Win32 program: dark ones for Cowcat Blue and night mode (on
 * Windows only); bg NULL: Windows' own, for the original colors */
void
gfx_titles (const char *bg, const char *fg)
{
	Display *dsp = XtDisplay(toplevel_w);
	Colormap cm = DefaultColormap (dsp, DefaultScreen(dsp));
	XColor b, f;

	if (bg && fg && XParseColor (dsp, cm, bg, &b) && XParseColor (dsp, cm, fg, &f)) {
	    auto rgb = [] (const XColor &c) { return ((c.red >> 8 << 16) | (c.green >> 8 << 8) | (unsigned long)(c.blue >> 8)); };
	    CowkitX11SetTitleColors (1, rgb (b), rgb (f));
	} else
	    CowkitX11SetTitleColors (0, 0, 0);
}

/* add Graphics Settings to the Preferences pulldown; the resources are there now */
void
gfx_menu (Widget pd)
{
	CowkitX11SetProgramName ("XEphem");
	for (const Opt &o : opts)
	    CowkitX11SetGraphicsOption (o.name, getXRes (o.res, o.def));
	CowkitX11SetGraphicsKeeper (keep);
	/* 72: the performance display in the Sky View's colours: the Sun's, those of M objects, the Milky Way's edge */
	Pixel sun, m, mw;
	(void) get_color_resource (toplevel_w, "sunColor", &sun);
	(void) get_color_resource (toplevel_w, "otherObjColor", &m);
	(void) get_color_resource (toplevel_w, "SkyMWColor", &mw);
	CowkitX11SetGraphicsColors (sun, m, mw);

	Widget sub = XmCreatePulldownMenu (pd, motif_str("Graphics"), NULL, 0);
	XtAddCallback (sub, XmNmapCallback, map_cb, NULL);
	fill (sub, false);

	Arg args[2];
	int n = 0;
	XtSetArg (args[n], XmNsubMenuId, sub); n++;
	Widget cb = XmCreateCascadeButton (pd, motif_str("GraphicsCB"), args, n);
	set_xmstring (cb, XmNlabelString, "Graphics Settings");
	wtip (cb, "Performance display, HDR, anti-aliasing; kept for the next start");
	XtManageChild (cb);
}

#else /* the system's X11 and Motif: the X server shows the windows */

/* ARGSUSED */
void
gfx_view (Widget, int)
{
}

/* ARGSUSED */
void
gfx_api (int, char *[])
{
}

/* ARGSUSED */
void
gfx_menu (Widget)
{
}

/* ARGSUSED */
void
gfx_titles (const char *, const char *)
{
}

#endif
