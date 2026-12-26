/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_x11: libX11 for programs that link against X, with no X server: windows, drawing and
 * input through a backend (Qt 6 in cowkit_x11/qt; a Win32 GDI one is planned). Written from
 * scratch; the libX11 source files that do not talk to an X server are compiled as they are, and
 * these files take the place of the ones that do, one file each, under the same names.
 * Its first use: porting Consed to Windows with its own Motif code unchanged (the Consed 29 Motif
 * line, tier 3b). Consed was written by David Gordon in Phil Green's group at the University of
 * Washington (Department of Genome Sciences). With thanks to the University of Washington, and
 * to Phil Green, David Gordon and Brent Ewing, whose permission to port Consed made all of this
 * possible. Consed first came to its author in Gerard McNeil's bioinformatics course at York
 * College, City University of New York -- a course its author then dropped.
 *
 * 如果我是dj 你会爱我吗
 * If I were a DJ, would you love me?
 *
 * @forrestcowcat | Spotify: ... | ASOT 1251: ...
 * https://open.spotify.com/artist/3eb84Zpkfx3p3G3XPa1Gjz
 * https://www.youtube.com/watch?v=rkD7QUqlqDw
 * "To John Ioannidis, your code fire burns forever in this repository."
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy of this software
 * and associated documentation files, to deal in the software without restriction, subject to
 * the conditions in LICENSE. THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND.
 */
// cowkit_x11.h -- cowkit_x11's own functions, the ones that are not Xlib's: for libraries above
// Xlib that waited on the X connection (Xt) and, later, for programs that want something X has no
// call for. C linkage; no X or Qt headers needed.
#ifndef COWKIT_X11_COWKIT_X11_H
#define COWKIT_X11_COWKIT_X11_H

#ifdef __cplusplus
extern "C" {
#endif

/* Wait until the windowing system has something (input, a window to repaint, a timer of its own)
   or timeout_ms milliseconds have passed; -1: no limit, 0: only take what is there. What comes
   in is handled: X events are queued (XPending / XEventsQueued see them). For Xt's wait
   (libXt NextEvent.c, _XtWaitForSomething, [patched] for 3b-M2), which has no socket to select on. */
void CowkitX11WaitForEvents(int timeout_ms);

/* (3b-M3) Input as if the user gave it, for tests (tests/xmmenutest.c): it goes in where the
   windowing system's input does, so pointer grabs, focus and propagation are X's as usual; only
   the windowing system itself (Qt's mouse routing) is left out. Screen coordinates.
   CowkitX11TestMotion: the pointer moves to root_x, root_y.
   CowkitX11TestButton: button 1-5 goes down (press 1) or up (press 0) where the pointer is.
   CowkitX11TestKey: an X keysym (XK_Return, XK_a ...; letters unshifted) goes down or up, with the
   modifiers in state (ShiftMask, ControlMask, Mod1Mask for Alt).
   From the first call on, the windowing system's own pointer and key input is ignored (the real
   cursor would move the test's pointer). */
void CowkitX11TestMotion(int root_x, int root_y);
void CowkitX11TestButton(int button, int press);
void CowkitX11TestKey(unsigned long keysym, unsigned int state, int press);
/* the test is over: the windowing system's own input counts again (to try the program by hand) */
void CowkitX11TestEnd(void);

/* (CowKit 0.37.5, requested by Forrest Cowcat) A test driver inside the program: hook is called
   about every interval_ms milliseconds from the program's own event loop (from
   CowkitX11WaitForEvents, i.e. while Xt waits for input), never from inside an X call, with the
   first display (a Display *) and closure.  There it may use Xlib, Xt, Motif and the
   CowkitX11Test* input above as the program itself would.  The program's code stays unchanged: a
   test build adds one file whose static initializer calls this before main() (the Consed Motif
   tree's consed_autotest).  hook NULL: no driver.  Not called again while it runs. */
typedef void (*CowkitX11TestHook)(void *display, void *closure);
void CowkitX11SetTestHook(CowkitX11TestHook hook, void *closure, int interval_ms);

/* (CowKit 0.37.7, 3b-M6, requested by Forrest Cowcat) How top-level windows reach the screen, as
   one line for a log or a version window: "QRhi: Direct3D 11 on <device>" (also Direct3D 12,
   Vulkan, OpenGL, Metal) or "QPainter (<why not QRhi>)".  Chosen once, before the first window:
   built with COWKIT_X11_RHI (the default), QRhi when it works; the environment variable
   COWKIT_X11_RHI = auto | off | d3d11 | d3d12 | vulkan | opengl | metal chooses; a software renderer
   is not taken unless COWKIT_X11_RHI_SOFTWARE=1.  X drawing itself is the same either way. */
const char *CowkitX11PresentInfo(void);

/* (CowKit 0.37.42.00, requested by Forrest Cowcat) For a program that has Qt windows of its own before it opens the
   display (on Android: CowKit's desktop, cowkit_originals/android, with cowkit_x11 built with
   COWKIT_X11_QT_WINDOWS=WIDGET): after its QApplication is made and before its first window, so that
   the graphics API is the one CowkitX11SetSettings / COWKIT_X11_RHI say.  Nothing in the other builds. */
void CowkitX11BeforeWidgets(void);

/* (CowKit 0.37.10, 3b-M6, requested by Forrest Cowcat) The user's choice of how windows are
   presented, kept for the next start, as the Consed Qt 6 line's Options > Graphics Settings >
   Graphics API: the program names where it keeps its settings (before its first window; on the Qt
   backend: QSettings(organization, application) -- the registry under HKCU\Software\<organization>
   \<application> on Windows, ~/.config/<organization>/<application>.conf on Linux), key
   "rhiBackend", values "" (automatic), "off" (QPainter), "d3d11", "d3d12", "vulkan", "opengl",
   "metal".  Order at the start: the environment variable COWKIT_X11_RHI (forced), then the saved
   choice (not forced: an API that is not usable gives the platform's default API, then QPainter),
   then automatic.  COWKIT_X11_SETTINGS_INI=<file> keeps it in that ini file instead (tests).
   Win32RHI (0.37.31.02, requested by Forrest Cowcat): d3d11, d3d12, opengl, d3d9, vulkan, gles; off selects GDI.
   CowkitX11PresenterKeys: the APIs this build can use, separated by spaces (e.g. "d3d11 d3d12
   vulkan opengl"); "" when built without COWKIT_X11_RHI.  Without CowkitX11SetSettings (and
   without COWKIT_X11_SETTINGS_INI) nothing is saved or read. */
void CowkitX11SetSettings(const char *organization, const char *application);
const char *CowkitX11SavedPresenter(void);
void CowkitX11SetSavedPresenter(const char *key);
const char *CowkitX11PresenterKeys(void);

/* (CowKit 0.37.35.08, requested by Forrest Cowcat) The graphics options of his Qt port of Consed, for an X
   program: a performance display (graphics API, HDR, frames per second, 1% low, GPU load), an HDR
   switch, shadows of both and vertical sync, laid over chosen windows on their way to the
   screen; the X pictures (XGetImage) stay as drawn.  All off until the program turns them on.
   CowkitX11GraphicsView: window (its drawing area) has them (its display top right, or top center) or not.
   0: no such window.
   Options, by name: "api" (for the next start: "" or "auto", "off", "d3d11" ... as CowkitX11PresenterKeys; before the
   first window it is this start's), "hud", "hdrswitch", "hdr", "shadows", "vsync" ("on" / "off").
   (0.37.35.10) "draw": "cpu", X's pixels; "gpu", the graphics card draws the shapes of the windows given to
   CowkitX11GraphicsView, smoothly and not pixel for pixel as X (what the program draws from then on: have it draw
   again after a change); "msaa": "off", "2", "4", "8" samples a pixel then.  "candraw", to read only: "off", this
   build or graphics API can not (Direct3D 11 with Win32RHI can).
   CowkitX11SetGraphicsOption sets one (0: no such name or value); CowkitX11ChangeGraphicsOption is the user's
   choice in a menu: it is also given to the keeper, which keeps it for the next start.  An environment
   variable (COWKIT_GRAPHICS_HUD, _HDRSWITCH, _HDR, _SHADOWS, _VSYNC, _DRAW, _MSAA) wins: ...Forced says so.
   The menu: a right click on a display sends its window a ClientMessage of type "COWKIT_GRAPHICS_MENU",
   format 32, data.l[0], [1] the place on the screen, [2] the time.  Its items for this window:
   CowkitX11GraphicsState, and CowkitX11GraphicsDo with "hide" (or show), "float" (or dock), "column" (one, or both: 0.37.35.09), "hdr" (on, off, or why
   not).  CowkitX11SetProgramName: for the HDR notice. */
#define COWKIT_X11_GRAPHICS_NONE 0
#define COWKIT_X11_GRAPHICS_RIGHT 1
#define COWKIT_X11_GRAPHICS_CENTER 2
#define COWKIT_X11_GRAPHICS_BOTTOM 3   /* [patched] 0.37.43.00, requested by Forrest Cowcat: bottom right */
int CowkitX11GraphicsView(unsigned long window, int mode);
/* [patched] 0.37.43.00, requested by Forrest Cowcat: the window's performance display in two lines without a plate, in a
   place the program keeps for them (Consed's Aligned Reads: over the read names, left of the bases): x, y, w, h in the
   window; the lower line's baseline and where that line may begin; the lines' colours, 0xRRGGBB.  May be called at
   every drawing.  0: the window has none (CowkitX11GraphicsView first) */
int CowkitX11GraphicsSpot(unsigned long window, int x, int y, int w, int h, int baseline, int left, unsigned long rgb1, unsigned long rgb2);
const char *CowkitX11GraphicsOption(const char *name);
int CowkitX11SetGraphicsOption(const char *name, const char *value);
void CowkitX11ChangeGraphicsOption(const char *name, const char *value);
int CowkitX11GraphicsOptionForced(const char *name);
void CowkitX11SetGraphicsKeeper(void (*keep)(const char *name, const char *value));
void CowkitX11SetProgramName(const char *name);
/* [patched] 0.37.44.00, requested by Forrest Cowcat (2026-12-23 23:38 "你把hud的字体跟碱基用的字体弄成同款呗 仅在consed里"): the performance
   displays' font: one of the program's X fonts (XFontStruct's fid); 0: 7x13 bold as before.  0: no such font */
int CowkitX11SetGraphicsFont(unsigned long font);
/* [patched] 0.37.44.00, requested by Forrest Cowcat: a screen keyboard (Android) comes up by itself at a click in a text
   field.  X does not know what a text field is: the program says whether the keyboard focus in top (a top-level
   window) is in one now.  Without this: only the desktop's Keyboard menu brings it.  QWidget windows
   (COWKIT_X11_QT_WINDOWS=WIDGET) */
void CowkitX11SetWantsText(int (*wants)(unsigned long top));
/* (0.37.35.19) the display's colours, 0xRRGGBB: the API and HDR, the frame rates, the GPU */
void CowkitX11SetGraphicsColors(unsigned long api, unsigned long rates, unsigned long gpu);
/* (0.37.35.20) on Windows: every window's title bar dark (on Windows 11 in these colours, 0xRRGGBB), or, with
   dark 0, as Windows has it.  A program that never calls this keeps Windows' title bars */
void CowkitX11SetTitleColors(int dark, unsigned long caption, unsigned long text);
#define COWKIT_X11_GRAPHICS_VIEW 1
#define COWKIT_X11_GRAPHICS_SHOWN 2
#define COWKIT_X11_GRAPHICS_FLOATING 4
#define COWKIT_X11_GRAPHICS_HDR_ON 8
#define COWKIT_X11_GRAPHICS_NARROW 16
/* [patched] 0.37.43.00, requested by Forrest Cowcat: this window can show HDR now (known once it was shown with the HDR
   switch on); CowkitX11GraphicsOption("canvsync"), to read only: "off", "vsync" changes nothing here */
#define COWKIT_X11_GRAPHICS_HDR_POSSIBLE 32
int CowkitX11GraphicsState(unsigned long window);
void CowkitX11GraphicsDo(unsigned long window, const char *what);

/* (0.37.7, tests/xpresenttest.c) What the screen really shows at x, y (screen coordinates), w x h:
   out gets w * h pixels 0xRRGGBB, each the screen's pixel at that pixel's centre (a scaled screen,
   125 %, still compares).  0 when the platform cannot grab (offscreen); 1 otherwise. */
int CowkitX11TestGrabScreen(int x, int y, int w, int h, unsigned int *out);

/* (3b-M4) The system clipboard, for tests (tests/xcliptest.c). CowkitX11TestSetSystemClipboard puts
   UTF-8 text there as if another program had copied it (it replaces what the user had copied).
   CowkitX11TestGetSystemClipboard returns its text as UTF-8, or NULL if it holds no text; free
   it with free(). */
void CowkitX11TestSetSystemClipboard(const char *utf8);
char *CowkitX11TestGetSystemClipboard(void);

#ifdef __cplusplus
}
#endif

#endif
