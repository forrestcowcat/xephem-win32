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
// backend.h -- cowkit_x11's backend interface: what the X side (Xlib/*.cpp) asks of the
// windowing system, and the events it gets back. Only plain C++ types here -- no X and no Qt
// headers -- so X's macros (None, Bool, Status ...) never meet Qt's headers. The Qt backend is
// cowkit_x11/qt/backend_qt.cpp; a Win32 GDI one (tier 3a) would implement the same functions.
//
// Pixels are X pixel values of cowkit_x11's one visual: 24-bit TrueColor, pixel = 0xRRGGBB.
// Depth-1 pixmaps (bitmaps, stipples, masks) are surfaces too and hold 0 or 1 in those 24 bits.
#ifndef COWKIT_X11_CORE_BACKEND_H
#define COWKIT_X11_CORE_BACKEND_H

#include <cstdint>
#include <string>
#include <vector>

namespace cowkit { namespace graphics { class View; struct Placed; } }   // [patched] 0.37.35.08: ../graphics/gfxhud.h

namespace cowx11 {
namespace be {

struct Rect { int x, y, w, h; };
struct Point { int x, y; };
struct Seg { int x1, y1, x2, y2; };
struct Arc { int x, y, w, h, angle1, angle2; };   // X's arc: angles in 1/64 degree

typedef void* Surface;   // a drawable's pixels (window backing store or pixmap)
typedef void* Top;       // a top-level window of the windowing system
typedef void* Font;      // ([patched] 0.37.17) core's own font (core/fonts.cpp); a backend never looks inside

// [patched] qt3b_m1_04 (requested by Forrest Cowcat): was "DrawState", which winuser.h makes a
// macro (DrawStateA / DrawStateW) wherever windows.h is included -- libX11's headers include it on
// Windows, the Qt side did not, and the two halves no longer agreed on the functions' names.
// Everything a drawing call needs from the X side, worked out already: where the drawable's
// (0,0) is on the surface, which surface pixels may be touched (X's clipping: window, parents,
// siblings on top, children, GC clip rectangles), and the GC's state.
struct PaintState {
    Surface surface = nullptr;
    int ox = 0, oy = 0;                 // drawable origin on the surface
    std::vector<Rect> clip;             // surface coordinates; empty with clipAll = nothing visible
    bool clipAll = false;               // nothing may be drawn
    bool noClip = false;                // the whole surface (pixmaps, no clip rectangles)
    uint32_t fg = 0, bg = 0xffffff;
    int function = 3;                   // GXcopy
    uint32_t planeMask = 0xffffffff;
    int lineWidth = 0, lineStyle = 0, capStyle = 1, joinStyle = 0;
    int fillStyle = 0, fillRule = 0, arcMode = 1;
    Surface tile = nullptr, stipple = nullptr;
    int tsx = 0, tsy = 0;               // tile / stipple origin (drawable coordinates)
    Surface clipMask = nullptr;         // a depth-1 pixmap: only its 1 pixels may be drawn
    int clipMaskX = 0, clipMaskY = 0;   // where its (0,0) is, surface coordinates
    // ([patched] 0.37.17 (tier 3a-M6), requested by Forrest Cowcat) text: a depth-1 surface holding the
    // glyphs (core/text.cpp); with it fillRects draws only where its 1 pixels are -- like a second clip
    // mask, on top of clipMask and the stipple.  Only its top-left textMaskW x textMaskH pixels count
    // (the rest is 0); textMaskX / Y: where its (0,0) is, surface coordinates.
    Surface textMask = nullptr;
    int textMaskX = 0, textMaskY = 0, textMaskW = 0, textMaskH = 0;
    Font font = nullptr;
    int dashLength = 4;                 // the GC's dashes (one value: on and off alike)
    int dashOffset = 0;
};

// --- application, screen
void init();                                     // once, from XOpenDisplay
void shutdown();                                 // XCloseDisplay: the windowing system's side goes
void screenSize(int& w, int& h, int& mmw, int& mmh);
void pump(bool wait);                            // handle the windowing system's events (wait: until one came)
void wait(int timeoutMs);                        // as pump(true), but at most timeoutMs (-1: no limit, 0: pump(false))
void wake();                                     // make a waiting pump() return
void bell(int percent);
std::string programDir();                        // the folder the program is in, in the C library's 8-bit encoding (3b-M3)

// --- surfaces
Surface newSurface(int w, int h, int depth);
void freeSurface(Surface);
void resizeSurface(Surface, int w, int h, uint32_t fillPixel);
int surfaceWidth(Surface);
int surfaceHeight(Surface);

// --- top-level windows (each has its own surface, the X window's backing store). bypassWm: an
// override-redirect window (menus, tooltips): no frame, not in the task bar, never activated.
// usePosition: put it at x, y (screen coordinates of its inside); false: where the windowing system
// puts new windows (an X program that asked for no position, as a window manager would place it).
Top newTop(unsigned long xid, int x, int y, int w, int h, bool bypassWm, bool usePosition);
void freeTop(Top);
Surface topSurface(Top);
void showTop(Top, bool show);
void setTopTitle(Top, const char* utf8);
void titleColors(bool dark, uint32_t caption, uint32_t text);  // (0.37.35.20) every top's title bar, now and later
void setTopGeometry(Top, int x, int y, int w, int h);      // client area, screen coordinates
void topPosition(Top, int& x, int& y);                      // client area's top left on the screen
void updateTop(Top, const Rect& r);                         // surface rectangle changed: show it
// (0.37.7) how windows reach the screen, one line: "QRhi: Direct3D 11 on <device>" or "QPainter (<why>)"
const char* presentInfo();
void beforeWidgets();   // (0.37.42.00) CowkitX11BeforeWidgets; nothing but where X windows are QWidgets
// ([patched] 0.37.17, requested by Forrest Cowcat) the window system, for XServerVendor: "Qt 6" or "Win32"
const char* windowSystemName();
// (0.37.10) the user's saved choice of how windows are presented (cowkit_x11.h, CowkitX11SetSettings)
void setSettings(const char* organization, const char* application);
std::string savedPresenter();
void setSavedPresenter(const char* key);
// [patched] 0.37.35.08, requested by Forrest Cowcat: before the first window -- the program keeps the choice itself
// ("d3d11", "off" ...); "": the saved one
void preferPresenter(const char* key);
const char* presenterKeys();
// (0.37.7, tests) what the screen shows at x, y (w x h, screen coordinates): out gets w * h pixels
// 0xRRGGBB, each the screen pixel at that pixel's centre (so a scaled screen still compares);
// false when the platform cannot grab (offscreen)
bool grabScreen(int x, int y, int w, int h, uint32_t* out);
void raiseTop(Top);
void setTopMinMax(Top, int minW, int minH, int maxW, int maxH);
// the pointer's shape over a top-level window: an X cursor-font glyph (X11/cursorfont.h, XC_watch
// = 150 ...), or -1 for the default arrow (3b-M3)
void setTopCursor(Top, int glyph);
// (3b-M3) an X pointer grab (XGrabPointer) as the windowing system's: every mouse event goes to
// this top-level window, also outside the program's windows (a click beside an open menu closes
// it); nullptr lets go. Only one at a time.
void grabPointer(Top);
// (3b-M3) XSetInputFocus to a window in another top-level window: make that one the window the
// keys go to (activate it). Never called for override-redirect windows.
void activateTop(Top);

// --- drawing (coordinates relative to the drawable; PaintState gives origin and clipping)
void fillRects(const PaintState&, const Rect*, int n);
// ([patched] 0.37.16, requested by Forrest Cowcat: drawRects / drawPoints / drawLines / drawSegments / drawArcs /
// fillArcs / fillPolygon removed -- lines, arcs and polygons are the X server's rasterizers in core/, made of
// fillRects calls; a backend draws no shapes of its own)
// ([patched] 0.37.17: drawText / drawText16 removed -- core/text.cpp draws text with fillRects)
void copyArea(const PaintState& dst, Surface src, int srcOx, int srcOy, int sx, int sy, int w, int h, int dx, int dy);
void copyPlane(const PaintState& dst, Surface src, int srcOx, int srcOy, int sx, int sy, int w, int h, int dx, int dy, uint32_t plane);
// pixels out / in (0xRRGGBB, or 0/1 for depth 1), row by row, w * h values
void getPixels(Surface, int x, int y, int w, int h, uint32_t* out);
void putPixels(const PaintState&, int dx, int dy, int w, int h, const uint32_t* in);

// --- the system clipboard (3b-M4): text only, UTF-8. which: 0 the clipboard (Ctrl+C / Ctrl+V; X's
// CLIPBOARD), 1 the selection clipboard of X11 / Wayland desktops (X's PRIMARY; Windows has none).
// Ev::ClipboardChanged comes when another program changes it, never for this program's own setClipboardText.
bool clipboardHasSelection();
bool clipboardText(int which, std::string& utf8);           // false: no text there
void setClipboardText(int which, const std::string& utf8);
void setClipboardTextAsOther(int which, const std::string& utf8);   // tests: as another program would (Ev::ClipboardChanged follows)

// --- fonts: ([patched] 0.37.17, requested by Forrest Cowcat) none in the backend any more: X's bitmap
// fonts are core's (core/fonts.cpp, core/fontdata.inc), and text is a fillRects through PaintState::textMask

// --- events the backend hands to the X side (cowkit_x11/core/events.cpp)
// (names apart from X.h's event macros, which the X side has defined)
enum class Ev { Exposure, Configure, Close, Press, Release, Motion, KeyDown, KeyUp,
                PointerIn, PointerOut, FocusGot, FocusLost,
                ClipboardChanged };   // (3b-M4) another program changed the system clipboard: x = which (below)
struct Event {
    Ev type;
    unsigned long top;        // the top-level X window it happened in
    int x = 0, y = 0;         // top-level coordinates (Expose: rectangle; Configure: new size in w, h)
    int w = 0, h = 0;
    int rootX = 0, rootY = 0;
    int button = 0;           // 1 left, 2 middle, 3 right, 4/5 wheel
    unsigned int state = 0;   // X modifier and button state before the event
    unsigned long keysym = 0; // the key as an X keysym (unshifted for letters: XK_a); keymap.cpp gives the keycode
    unsigned long time = 0;   // milliseconds
    bool test = false;        // made by CowkitX11Test* (core/api.cpp), not by the windowing system
};
void deliver(const Event&);   // implemented by the X side (core/events.cpp)
bool wantsText(unsigned long top);   // [patched] 0.37.44.00: the X side's (core/api.cpp): is the focus in a text field

// --- [patched] 0.37.35.08, requested by Forrest Cowcat: the graphics options (graphics/gfxhud.h; core/graphics.cpp)
// the X side's: the views in a top-level window, surface coordinates; a view's menu asked for at x, y
// (screen, X pixels) in its floating window
void graphicsViews(unsigned long top, std::vector<cowkit::graphics::Placed>& out);
void graphicsMenu(cowkit::graphics::View*, int x, int y);
// the backend's: show the window again, a view changed; open (at x, y) / close a view's floating window
void graphicsFrame(Top);
void graphicsFloat(Top, cowkit::graphics::View*, bool on, int x, int y);
unsigned long timeNow();      // milliseconds, the clock events are stamped with

}  // namespace be
}  // namespace cowx11

#endif
