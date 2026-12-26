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
// cowx11.h -- cowkit_x11's own state, shared by core/*.cpp and Xlib/*.cpp: the one Display, its
// windows, pixmaps, fonts, atoms and properties, and the helpers the Xlib functions are built from.
// The X side only: it includes libX11's headers and never Qt's (see backend.h).
#ifndef COWKIT_X11_CORE_COWX11_H
#define COWKIT_X11_CORE_COWX11_H

// the standard headers first: Xlibint.h defines min() and max() as macros
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <unordered_map>
#include <vector>

#include <X11/Xlibint.h>
#include <X11/Xutil.h>
#include <X11/Xatom.h>
#include <X11/Xregion.h>
#undef min
#undef max

#include "backend.h"

// cowkit_x11's VendorRelease(): 0.1.0 (3b-M1)
#define COWKIT_X11_VENDOR_RELEASE 100

namespace cowx11 {

// ---- "NOT PORTED YET": an Xlib function cowkit_x11 does not do yet says so once, on stderr
void notPortedYet(const char* szFunction);
#define COWX11_NOT_PORTED_YET(name) ::cowx11::notPortedYet(name)

// ---- resources
struct Prop {
    Atom type = None;
    int format = 8;                       // 8, 16 or 32
    std::vector<unsigned char> data;      // in the client's format: char, short or long per item
    size_t itemSize() const { return format == 8 ? 1 : format == 16 ? sizeof(short) : sizeof(long); }
    size_t nItems() const { return data.size() / itemSize(); }
};

enum BgKind { BgNone, BgPixel, BgPixmap, BgParentRelative };

struct Win {
    Window id = None;
    Window parent = None;                 // None for the root
    std::vector<Window> kids;             // stacking order, bottom first
    int x = 0, y = 0, w = 1, h = 1, bw = 0;
    int depth = 24;
    Visual* visual = nullptr;
    bool inputOnly = false;
    bool mapped = false;
    bool overrideRedirect = false;
    BgKind bgKind = BgNone;
    unsigned long bgPixel = 0;
    Pixmap bgPixmap = None;
    unsigned long borderPixel = 0;
    Pixmap borderPixmap = None;
    long eventMask = 0;
    long dontPropagate = 0;
    int bitGravity = ForgetGravity, winGravity = NorthWestGravity;
    int backingStore = NotUseful;
    bool saveUnder = false;
    Colormap cmap = None;
    Cursor cursor = None;
    std::map<Atom, Prop> props;
    be::Top top = nullptr;                // top-level windows (children of the root), once mapped
};

struct Pix {
    Pixmap id = None;
    be::Surface surface = nullptr;
    int w = 0, h = 0, depth = 24;
};

// ([patched] 0.37.17 (tier 3a-M6), requested by Forrest Cowcat) X's misc-fixed bitmap fonts, from their
// ISO 8859-1 BDFs (cowkit_x11/fonts, turned into core/fontdata.inc by fonts/bdf2glyphs.py): the X
// server's glyphs and metrics, drawn by core/text.cpp -- no font file, no rasterizer, no backend.
struct GlyphInfo {
    unsigned char exists;                 // 0: the font has no such character (X: the default character is drawn)
    signed char width;                    // advance (BDF DWIDTH)
    unsigned char w, h;                   // bitmap size (BDF BBX)
    signed char xoff, yoff;               // bitmap's lower left from the origin (BDF BBX; yoff up from the baseline)
    unsigned short offset;                // first row in the font's bits; rows of (w + 7) / 8 bytes, MSB first
};
struct GlyphFontData {
    const char* xlfd;                     // lower case
    int ascent, descent;                  // FONT_ASCENT / FONT_DESCENT
    int defaultChar;                      // DEFAULT_CHAR (-1: none)
    const GlyphInfo* glyphs;              // characters 0 .. 255
    const unsigned char* bits;
};
struct FontMetrics {                      // (was be::FontMetrics) what XQueryFont gives
    int ascent = 0, descent = 0;          // pixels
    int minWidth = 0, maxWidth = 0;       // advance widths
    int firstChar = 0, lastChar = 0;      // characters the font has (Latin-1)
    int defaultChar = -1;
    bool allCharsExist = true;
    std::vector<int> widths;              // advance of firstChar .. lastChar
    std::vector<int> lbearings, rbearings, ascents, descents;   // per character box
};

struct FontRec {
    Font fid = None;
    be::Font font = nullptr;              // a const GlyphFontData*; nullptr: the cursor font (no glyphs drawn)
    FontMetrics metrics;
    std::string name;                     // the full XLFD name it was found under
    int refs = 0;
};

struct GCExtra {                          // what Xlib's GC struct does not keep
    std::vector<XRectangle> clipRects;    // XSetClipRectangles (gc->rects)
};

struct Grab {                             // XGrabPointer / XGrabKeyboard / an implicit button grab
    Window w = None;
    Cursor cursor = None;                 // XGrabPointer's cursor: shown while the grab lasts
    bool ownerEvents = false;
    long mask = 0;
    bool active = false;
    bool implicitGrab = false;
    unsigned int passiveKey = 0;          // keyboard grab made by this key's XGrabKey: ends when it goes up (3b-M3)
};

struct PassiveKeyGrab { Window w; unsigned int keycode; unsigned int modifiers; bool ownerEvents; };   // XGrabKey (3b-M3)
struct PassiveGrab { Window w; unsigned int button; unsigned int modifiers; bool ownerEvents; long mask; Window confineTo; Cursor cursor; };

struct State {
    Display* dpy = nullptr;               // the first display: every event is queued on it
    int displays = 0;                     // open displays (a second one: OpenDis.cpp)
    Window root = None;
    Visual visual;
    Colormap defaultCmap = None;
    std::unordered_map<XID, Win*> wins;
    std::unordered_map<XID, Pix*> pixmaps;
    std::unordered_map<XID, FontRec*> fonts;
    std::map<std::string, FontRec*> fontsByName;
    std::map<GC, GCExtra> gcExtras;
    std::map<XID, GC> gcsById;            // [patched] 0.37.23.01 (xephem): a GContext (XGContextFromGC) back to its GC
    std::vector<std::string> atomNames;   // index = atom
    std::map<std::string, Atom> atoms;
    struct Sel { Window owner = None; Time time = CurrentTime; };
    std::map<Atom, Sel> selections;
    XID nextId = 0;
    // input
    Window focus = PointerRoot;
    int revertTo = RevertToPointerRoot;
    bool focusInSent = false;             // the focus window has had its FocusIn and not yet its FocusOut (3b-M3)
    Window activeTop = None;              // the top-level window the windowing system gives the keys to (3b-M3)
    Window pointerWin = None;             // deepest window under the pointer
    int rootX = 0, rootY = 0;
    unsigned int buttonState = 0;         // Button1Mask ...
    unsigned int modState = 0;            // ShiftMask, ControlMask, Mod1Mask
    Grab pointerGrab, keyboardGrab;
    std::vector<PassiveGrab> buttonGrabs;
    std::vector<PassiveKeyGrab> keyGrabs;
    std::map<Cursor, int> cursorGlyphs;   // cursor -> cursor-font glyph; -2: a pixmap cursor (shown as the arrow)
    Time lastTime = 0;
    bool testInput = false;               // CowkitX11Test* in use: the windowing system's own pointer and keys are left out (3b-M3)
    int (*errorHandler)(Display*, XErrorEvent*) = nullptr;
};
extern State g;

// ---- the environment, files (core/state.cpp; MSVC's own calls, no C4996)
std::string environmentValue(const char* name);   // "" if not set
bool fileReadable(const char* path);

// ---- ids, lookups
XID newId();
Win* win(XID);                            // nullptr if not a window
Pix* pix(XID);
FontRec* fontRec(XID);
bool isTopLevel(const Win*);
Win* topOf(Win*);                         // the top-level window a window is in (nullptr for the root)
bool viewable(const Win*);
void originOnSurface(const Win*, int& x, int& y);   // the window's (0,0) on its top-level's surface
void rootPosition(const Win*, int& x, int& y);      // the window's (0,0) on the screen
Region visibleRegion(const Win*, bool includeInferiors, bool withBorder);  // surface coordinates; caller destroys
void error(unsigned char code, XID resource, unsigned char majorCode);

// ---- drawing
// The state for a drawing call on a drawable through a GC; false: nothing can be drawn.
// top: the top-level window whose surface it is (to show what changed), or nullptr for a pixmap.
bool drawState(Drawable d, GC gc, be::PaintState& st, Win** top, be::Rect* changed);
void showChanged(Win* top, const be::Rect& r);
void paintBackground(Win* w, int x, int y, int width, int height);   // window coordinates, clipped by children
void paintBorder(Win* w);
bool sourceOf(Drawable src, be::Surface& s, int& ox, int& oy);   // XCopyArea's source: surface and origin
void noExpose(Drawable dest, GC gc, int majorCode);              // after XCopyArea / XCopyPlane

// ---- X's own pixel rules (core/xraster.cpp, 3b-M4.5): zero-width lines, rectangle outlines, polygons
void drawZeroWidthLines(const be::PaintState& st, const be::Point* p, int n);     // a polyline
void drawZeroWidthSegments(const be::PaintState& st, const be::Seg* s, int n);
bool drawRectangleOutlines(const be::PaintState& st, const be::Rect* r, int n);   // false: the backend's lines
void fillPolygonSpans(const be::PaintState& st, const be::Point* p, int n);
// ([patched] 0.37.15 (tier 3a-M4), requested by Forrest Cowcat) the X server's mi rasterizers, core/midraw.cpp + core/mi
void miLines(const be::PaintState& st, const be::Point* p, int n);          // a wide polyline (lineWidth > 0)
void miSegments(const be::PaintState& st, const be::Seg* s, int n);         // wide segments
void miRectangles(const be::PaintState& st, const be::Rect* r, int n);      // wide rectangle outlines
void miFillArcs(const be::PaintState& st, const be::Arc* a, int n);         // XFillArc(s)
void miArcs(const be::PaintState& st, const be::Arc* a, int n);             // XDrawArc(s), any width (0.37.16: miarc.c)
// XCopyArea / XCopyPlane: the parts of the source rectangle there are to copy (a pixmap's inside; a
// window's visible part, by the GC's subwindow mode), source coordinates; the caller destroys it
Region copySourceRegion(Drawable src, GC gc, int sx, int sy, int w, int h);
// GraphicsExpose for the destination areas whose source was not there (dest coordinates), or NoExpose
void copyExposures(Drawable dest, GC gc, Region missing, int majorCode);

// Draw f(state) on a drawable through a GC, and show what changed
template <class F> inline void draw(Drawable d, GC gc, F f)
{
    be::PaintState st;
    Win* top = nullptr;
    be::Rect changed = { 0, 0, 0, 0 };
    if (!drawState(d, gc, st, &top, &changed))
        return;
    f(st);
    if (top)
        showChanged(top, changed);
}

// ---- windows (core/windows.cpp)
Win* createWindow(Win* parent, int x, int y, int w, int h, int bw, int depth, bool inputOnly, Visual* v);
void applyAttributes(Win* w, unsigned long mask, XSetWindowAttributes* a);
void mapWindow(Win* w);
void unmapWindow(Win* w);
void destroyWindow(Win* w);
void configureWindow(Win* w, unsigned int mask, XWindowChanges* c);
void reparentWindow(Win* w, Win* newParent, int x, int y);
void exposeTree(Win* w);                  // paint and send Expose to a window and its mapped inferiors
void exposeArea(Win* w, int x, int y, int width, int height);   // a window's area became visible
void topConfigured(Win* top, int x, int y, int w, int h);       // the windowing system moved / resized it
void propertyChanged(Win* w, Atom prop);  // WM_NAME, WM_NORMAL_HINTS ... reach the top-level window

// ---- events (core/events.cpp)
void enqueue(XEvent& ev);                 // fills serial and display
bool selects(const Win* w, long mask);
void sendStructure(Win* w, XEvent& ev);   // StructureNotify on w, SubstructureNotify on its parent
void pump(bool wait);
Time now();
void dropWindowFromInput(Win* w);         // a window going away: grabs and focus let go of it
void unlinkEvent(_XQEvent* prev, _XQEvent* q);   // take q (after prev, or the head) out of the queue
bool eventMatchesMask(const XEvent* ev, long mask);   // as XCheckMaskEvent matches
void setFocus(Window focus, int revertTo);       // XSetInputFocus, with FocusOut / FocusIn
void updatePointerShape();                       // the cursor of the grab or of the window under the pointer
                                                 // (and the windowing system's pointer grab, 3b-M3)
Win* topAtRoot(int rx, int ry);                  // the top-level window at a screen point (3b-M3)
void pointerShapeChanged();                      // [patched] 0.37.35.08: the backend was given another shape than updatePointerShape's

// ---- the graphics options ([patched] 0.37.35.08, core/graphics.cpp)
bool graphicsMouse(const be::Event& e, Win* under);   // true: it was for a performance display or HDR switch, not for X
void graphicsGone(Win* w);                       // a window is destroyed
void graphicsTopGone(Win* top);                  // its place in the windowing system goes (be::freeTop)

// ---- GCs and the display (Xlib/CrGC.cpp, Xlib/OpenDis.cpp)
void applyGCValues(GC gc, unsigned long mask, XGCValues* values);
void closeDisplayStruct(Display* dpy);

// ---- atoms and properties (core/props.cpp)
Atom internAtom(const char* name, bool onlyIfExists);
const char* atomName(Atom);
void changeProperty(Win* w, Atom prop, Atom type, int format, int mode, const unsigned char* data, int nItems);
bool deleteProperty(Win* w, Atom prop);
void ownerGone(Window w);                 // selections owned by a destroyed window
void setSelectionOwner(Atom selection, Window owner, Time time);   // XSetSelectionOwner, with SelectionClear (3b-M4)

// ---- the system clipboard (core/clipboard.cpp, 3b-M4)
void clipboardInit();                     // XOpenDisplay (first): the bridge window; text already on the system clipboard
Window clipboardBridgeWindow();
void clipboardOwnerSet(Atom selection, Window owner);   // a selection got a new owner
void systemClipboardChanged(int which);  // another program put text there (0 the clipboard, 1 the selection)
bool clipboardEvent(const XEvent& ev);    // enqueue: true = the bridge's own event, not queued
void clipboardPropertyChanged(Win* w, Atom prop);
void clipboardWork();                     // each look for events: what waits for the other side
bool clipboardConvert(Atom selection, Atom target, Atom property, Window requestor, Time time);   // the bridge owns it: answered

// ---- fonts (core/fonts.cpp)
FontRec* openFont(const char* name);      // nullptr: no font of that name
void closeFont(FontRec*);
std::vector<std::string> listFonts(const char* pattern, int maxNames);
XFontStruct* makeFontStruct(FontRec*, bool withPerChar);
be::Font defaultFont();                   // "fixed", for a GC with no font set
FontRec* queryFontRec(XID);               // [patched] 0.37.23.01 (xephem): a font, or a GContext's font (X allows both); nullptr: neither
// ([patched] 0.37.17) text (core/text.cpp): XDrawString(16) / XDrawImageString(16); codes are the characters
// (byte1 << 8 | byte2 for the 16-bit calls)
void drawText(const be::PaintState& st, int x, int y, const uint16_t* codes, int n, bool imageText);
void textShutdown();                      // XCloseDisplay: the glyph surface goes

// ---- colours (core/colors.cpp)
bool parseColor(const char* spec, XColor* c);   // red, green, blue (16 bit) and flags; no pixel
unsigned long pixelOf(unsigned short r, unsigned short g, unsigned short b);
void colorOf(unsigned long pixel, XColor* c);

// ---- keyboard (core/keymap.cpp)
unsigned int keycodeOf(unsigned long keysym, bool& shifted);
void keyboardMapping(int first, int count, int& perCode, std::vector<KeySym>& out);
XModifierKeymap* modifierMapping();

}  // namespace cowx11

#endif
