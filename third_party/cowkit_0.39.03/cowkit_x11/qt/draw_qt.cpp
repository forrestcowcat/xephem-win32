/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_x11: libX11 for programs that link against X, with no X server: windows, drawing and
 * input through a backend (Qt 6 in cowkit_x11/qt; Win32 in cowkit_x11/win32). Written from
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
// draw_qt.cpp -- cowkit_x11's Qt drawing half (core/backend_draw.h): surfaces are QImages, X
// drawing is QPainter drawing without antialiasing (GC functions as QPainter composition modes and
// raster operations, as CowKit's GC_qt does for GXcopy and GXxor), X text is the misc-fixed fonts made
// into TrueType fonts.  [patched] CowKit 0.37.11 (tier 3a-M1), requested by Forrest Cowcat: moved here, unchanged, from
// backend_qt.cpp (which keeps the Qt window half), so a Win32 window half (win32/backend_win32.cpp,
// tier 3a's stepping stone) can draw with it too.  Only Qt headers here.
#include "../core/backend_draw.h"
#include "surf_qt.h"

#include "../core/backend.h"
#include "../core/scenetap.h"   // 0.37.35.17
#include "rhipresent_qt.h"

#include <QAbstractEventDispatcher>
#include <QBackingStore>
#include <QBrush>
#include <QClipboard>
#include <QColor>
#include <QCursor>
#include <QElapsedTimer>
#include <QEnterEvent>
#include <QEventLoop>
#include <QFocusEvent>
#include <QGuiApplication>
#ifdef COWKIT_X11_QT_WIDGET   // [patched] 0.37.42.00: X windows are QWidgets (backend_widget_qt.cpp)
#include <QApplication>
#endif
#include <QHash>
#include <QImage>
#include <QKeyEvent>
#include <QMimeData>
#include <QMouseEvent>
#include <QPaintEvent>
#include <QPainter>
#include <QPainterPath>
#include <QPen>
#include <QPixmap>
#include <QPolygon>
#include <QRegion>
#include <QScreen>
#include <QString>
#include <QTimer>
#include <QWheelEvent>
#include <QWindow>
#include <QtGlobal>
#include <QtMath>

#include <cstdio>
#include <cstdlib>   // std::atexit (qt3b_m45_05)

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>   // MessageBeep
// [patched] qt3b_m1_03 (requested by Forrest Cowcat): winuser.h makes PaintState a macro (for its
// DrawStateA / DrawStateW); backend.h's be::PaintState would turn into DrawStateW below this line
#undef PaintState
#endif

// ([patched] 0.37.17, requested by Forrest Cowcat: the fonts are not Qt resources any more -- core/fonts.cpp)

namespace cowx11 {
namespace be {
// [patched] CowKit 0.37.14: this file's own drawing functions by a name that is not ambiguous when
// they are in be::qtdraw (be:: declares the same names in backend.h)
#ifdef COWKIT_X11_DRAW_QT_INNER
// 0.37.35.17: drawn into the surface's Scene too (core/scenetap.h), as draw_gdi_only.cpp; here the bridge does it
#define COWKIT_X11_DRAW_SELF qtdraw::
#define COWKIT_X11_SCENE(x) (void)0
#else
#define COWKIT_X11_DRAW_SELF
#define COWKIT_X11_SCENE(x) x
#endif
#ifdef COWKIT_X11_DRAW_QT_INNER
// [patched] CowKit 0.37.12 (tier 3a-M2), requested by Forrest Cowcat: built under the GDI drawing (COWKIT_X11_WIN32_DRAW=GDI_QPAINTER), this
// file's drawing half goes into be::qtdraw, and qt/draw_bridge_qt.cpp is the drawing half: GDI where
// win32/draw_gdi.cpp can draw a call, these functions (on the same pixels) where it cannot yet
namespace qtdraw {
#endif

static QGuiApplication* ownApp = nullptr;   // the application object, if cowkit_x11 made it

// [patched] qt3b_m45_05 (requested by Forrest Cowcat): X programs end with exit() (Consed does,
// so do the Motif tests), often without XCloseDisplay, and the QGuiApplication made below was
// then never deleted.  Qt frees the main thread's QThreadStorage data only when the application
// object goes, so on Windows its storage objects went at DLL unload with data still set:
// "QThreadStorage: entry N destroyed before end of thread".  At exit, before the DLLs are
// unloaded, the top-level windows go first, then the application object (only one cowkit_x11
// made itself).  exit() does not return, so it does not matter that this may run from inside
// an event that one of these windows is handling.
// Windows only: there the program's atexit handlers run before any DLL is unloaded, so Qt's own
// global objects are all still there.  Elsewhere (Linux: shared libraries' statics end in the same
// list as atexit, last made first gone) Qt's font cache storage, made after this handler was
// registered, would already be gone, and deleting the application object crashed in
// QFontDatabase (seen on Linux); there the message is not printed anyway.
#ifdef Q_OS_WIN
static void cleanUpAtExit()
{
    if (!ownApp)
        return;
    const QWindowList tops = QGuiApplication::topLevelWindows();
    for (QWindow* w : tops)
        delete w;   // cowkit_x11's TopWindows (each frees its surface)
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    delete ownApp;
    ownApp = nullptr;
}
#endif


// [patched] CowKit 0.37.11 (tier 3a-M1), requested by Forrest Cowcat: the application object and the
// exit clean-up, from backend_qt.cpp's init().  (0.37.17: no fonts here any more; with Win32 windows the
// application object is still made -- Qt's own platform, no window -- as QPainter's surroundings.)
void drawInit()
{
    if (!QGuiApplication::instance()) {
        static int argc = 1;
        static char name[] = "cowkit_x11";
        static char* argv[] = { name, nullptr };
#if defined(Q_OS_LINUX) && !defined(Q_OS_ANDROID)
        // [patched] 0.37.23.02, requested by Forrest Cowcat (XEphem on WSLg, 2026-12-19 20:46-20:49): where both
        // Wayland and X are there (WSLg, most desktops), Qt 6 takes Wayland, and Wayland gives a program neither
        // its windows' places on the screen nor pointer grabs outside popups ("This plugin supports grabbing the
        // mouse only for popup windows"): Motif's menus came up anywhere on the screen.  X programs need both,
        // so with a DISPLAY and no QT_QPA_PLATFORM of the user's own, Qt goes through X (xcb).
        if (qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM") && !qEnvironmentVariableIsEmpty("DISPLAY"))
            qputenv("QT_QPA_PLATFORM", "xcb");
#endif
#ifdef COWKIT_X11_QT_WIDGET
        ownApp = new QApplication(argc, argv);
#else
        ownApp = new QGuiApplication(argc, argv);
#endif
        QGuiApplication::setQuitOnLastWindowClosed(false);
#ifdef Q_OS_WIN
        std::atexit(cleanUpAtExit);   // qt3b_m45_05, see cleanUpAtExit
#endif
    }
}

void drawShutdown()
{
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    delete ownApp;
    ownApp = nullptr;
}

void drawIdle()
{
    QCoreApplication::sendPostedEvents();
}

// ---- surfaces

Surface newSurface(int w, int h, int depth)
{
    Surf* s = new Surf;
    s->img = QImage(w > 0 ? w : 1, h > 0 ? h : 1, QImage::Format_RGB32);
    s->img.fill(rgbOf(0));
    s->depth = depth;
    if (depth == 1)
        COWKIT_X11_SCENE(scene::plain(s));   // 0.37.35.17
    return s;
}

void freeSurface(Surface s)
{
    COWKIT_X11_SCENE(scene::gone(s));
    delete static_cast<Surf*>(s);
}

void resizeSurface(Surface sp, int w, int h, uint32_t fillPixel)
{
    Surf* s = static_cast<Surf*>(sp);
    if (s->img.width() == w && s->img.height() == h)
        return;
    COWKIT_X11_SCENE(scene::resized(sp));
    QImage n(w > 0 ? w : 1, h > 0 ? h : 1, QImage::Format_RGB32);
    n.fill(rgbOf(fillPixel));
    QPainter p(&n);
    p.setCompositionMode(QPainter::CompositionMode_Source);
    p.drawImage(0, 0, s->img);
    p.end();
    s->img = n;
}

int surfaceWidth(Surface s) { return static_cast<Surf*>(s)->img.width(); }
int surfaceHeight(Surface s) { return static_cast<Surf*>(s)->img.height(); }

// [patched] CowKit 0.37.11 (tier 3a-M1), requested by Forrest Cowcat: for a window half that shows the QImage itself
SurfaceBits surfaceBits(Surface sp)
{
    const Surf* s = static_cast<const Surf*>(sp);
    SurfaceBits b;
    b.pixels = reinterpret_cast<const uint32_t*>(s->img.constBits());
    b.width = s->img.width();
    b.height = s->img.height();
    b.stride = (int)(s->img.bytesPerLine() / 4);
    return b;
}

// ---- drawing

// the depth-1 pixels that are 1, as a region (a clip mask), offset by (dx, dy); only the top-left
// maxW x maxH pixels when given ([patched] 0.37.17, requested by Forrest Cowcat: for the text mask; and the
// rows are handed to the region at once -- y-x banded, one pixel high, not overlapping -- instead of
// one rectangle at a time)
static QRegion regionOfOnes(const Surf* m, int dx, int dy, int maxW = -1, int maxH = -1)
{
    const QImage& img = m->img;
    const int W = maxW >= 0 && maxW < img.width() ? maxW : img.width();
    const int H = maxH >= 0 && maxH < img.height() ? maxH : img.height();
    QList<QRect> rects;
    for (int y = 0; y < H; ++y) {
        const QRgb* line = reinterpret_cast<const QRgb*>(img.constScanLine(y));
        int x = 0;
        while (x < W) {
            while (x < W && !(line[x] & 1))
                ++x;
            int start = x;
            while (x < W && (line[x] & 1))
                ++x;
            if (x > start)
                rects.append(QRect(start + dx, y + dy, x - start, 1));
        }
    }
    QRegion r;
    if (!rects.isEmpty())
        r.setRects(rects.constData(), (int)rects.size());
    return r;
}

// X's GC function as the painter's composition mode or raster operation; false: GXnoop (draw nothing)
static bool setFunction(QPainter& p, int function)
{
    QPainter::CompositionMode m = QPainter::CompositionMode_SourceOver;
    switch (function) {
    case xGXclear: m = QPainter::RasterOp_ClearDestination; break;
    case xGXand: m = QPainter::RasterOp_SourceAndDestination; break;
    case xGXandReverse: m = QPainter::RasterOp_SourceAndNotDestination; break;
    case xGXcopy: m = QPainter::CompositionMode_SourceOver; break;
    case xGXandInverted: m = QPainter::RasterOp_NotSourceAndDestination; break;
    case xGXnoop: return false;
    case xGXxor: m = QPainter::RasterOp_SourceXorDestination; break;
    case xGXor: m = QPainter::RasterOp_SourceOrDestination; break;
    case xGXnor: m = QPainter::RasterOp_NotSourceAndNotDestination; break;
    case xGXequiv: m = QPainter::RasterOp_NotSourceXorDestination; break;
    case xGXinvert: m = QPainter::RasterOp_NotDestination; break;
    case xGXorReverse: m = QPainter::RasterOp_SourceOrNotDestination; break;
    case xGXcopyInverted: m = QPainter::RasterOp_NotSource; break;
    case xGXorInverted: m = QPainter::RasterOp_NotSourceOrDestination; break;
    case xGXnand: m = QPainter::RasterOp_NotSourceOrNotDestination; break;
    case xGXset: m = QPainter::RasterOp_SetDestination; break;
    default: break;
    }
    p.setCompositionMode(m);
    return true;
}

// the GC's fill: a colour, a tile, or a stipple in the foreground (and background) colour
static QBrush fillBrush(const PaintState& st)
{
    switch (st.fillStyle) {
    case xFillTiled:
        if (st.tile)
            return QBrush(static_cast<Surf*>(st.tile)->img);
        break;
    case xFillStippled:
    case xFillOpaqueStippled:
        if (st.stipple) {
            const QImage& s = static_cast<Surf*>(st.stipple)->img;
            QImage b(s.size(), QImage::Format_ARGB32);
            bool opaque = st.fillStyle == xFillOpaqueStippled;
            for (int y = 0; y < s.height(); ++y) {
                const QRgb* in = reinterpret_cast<const QRgb*>(s.constScanLine(y));
                QRgb* out = reinterpret_cast<QRgb*>(b.scanLine(y));
                for (int x = 0; x < s.width(); ++x)
                    out[x] = (in[x] & 1) ? rgbOf(st.fg) : opaque ? rgbOf(st.bg) : 0u;
            }
            return QBrush(b);
        }
        break;
    default:
        break;
    }
    return QBrush(QColor::fromRgb(rgbOf(st.fg)));
}

// Paint on a surface as a PaintState says: clipped, through the GC function, in the drawable's
// coordinates; with a plane mask that leaves planes alone, the untouched planes are put back after.
template <class F> static void paint(const PaintState& st, F f)
{
    if (!st.surface || st.clipAll)
        return;
    Surf* s = static_cast<Surf*>(st.surface);
    uint32_t all = s->depth == 1 ? 1u : 0xffffffu;
    bool masked = (st.planeMask & all) != all;
    QImage before;
    if (masked)
        before = s->img.copy();
    {
        QPainter p(&s->img);
        p.setRenderHint(QPainter::Antialiasing, false);
        p.setRenderHint(QPainter::TextAntialiasing, false);
        if (!setFunction(p, st.function))
            return;
        QRegion clip;
        bool clipped = false;
        if (!st.noClip) {
            for (const Rect& r : st.clip)
                clip += QRect(r.x, r.y, r.w, r.h);
            clipped = true;
        }
        if (st.clipMask) {
            QRegion m = regionOfOnes(static_cast<Surf*>(st.clipMask), st.clipMaskX, st.clipMaskY);
            clip = clipped ? clip.intersected(m) : m;
            clipped = true;
        }
        if (st.textMask) {   // [patched] 0.37.17: text (core/text.cpp) -- the glyphs' 1 pixels only
            QRegion m = regionOfOnes(static_cast<Surf*>(st.textMask), st.textMaskX, st.textMaskY, st.textMaskW, st.textMaskH);
            clip = clipped ? clip.intersected(m) : m;
            clipped = true;
        }
        if (clipped) {
            if (clip.isEmpty())
                return;
            p.setClipRegion(clip);
        }
        p.translate(st.ox, st.oy);
        p.setBrushOrigin(st.tsx, st.tsy);
        f(p);
    }
    if (masked) {
        uint32_t pm = st.planeMask & all;
        for (int y = 0; y < s->img.height(); ++y) {
            QRgb* now = reinterpret_cast<QRgb*>(s->img.scanLine(y));
            const QRgb* old = reinterpret_cast<const QRgb*>(before.constScanLine(y));
            for (int x = 0; x < s->img.width(); ++x)
                now[x] = 0xff000000u | (now[x] & pm) | (old[x] & ~pm & 0xffffffu);
        }
    }
}

// [patched] CowKit 0.37.14, requested by Forrest Cowcat: FillStippled with a GC function for which a stipple's 0
// bits are not "leave the pixel alone".  QPainter gives a transparent stipple's 0 bits as source pixels
// of value 0, and the raster operation still runs on them: GXand, GXclear, GXset, GXinvert ... changed
// pixels X leaves alone (found by tests/xfilltest.c: 66 of 672 cases, all of them FillStippled with one
// of these 11 functions).  X's rule: only the stipple's 1 bits are drawn, with the foreground.  So the
// call is drawn with FillSolid, and every pixel under a 0 bit of the stipple (tiled from the GC's
// origin) is put back as it was.  Copy, andInverted, noop, xor and or leave a pixel alone for a
// source 0, so those keep QPainter's own stipple brush.
template <class G> static bool viaSolidStipple(const PaintState& st, G g)
{
    if (st.fillStyle != xFillStippled || !st.stipple || !st.surface || st.clipAll)
        return false;
    switch (st.function) {
    case xGXcopy: case xGXandInverted: case xGXnoop: case xGXxor: case xGXor:
        return false;
    default:
        break;
    }
    Surf* s = static_cast<Surf*>(st.surface);
    const QImage& stip = static_cast<Surf*>(st.stipple)->img;
    if (stip.width() <= 0 || stip.height() <= 0)
        return false;
    const QImage before = s->img.copy();
    PaintState solid = st;
    solid.fillStyle = xFillSolid;
    solid.stipple = nullptr;
    g(solid);
    const int ox = st.ox + st.tsx, oy = st.oy + st.tsy, sw = stip.width(), sh = stip.height();
    for (int y = 0; y < s->img.height(); ++y) {
        QRgb* now = reinterpret_cast<QRgb*>(s->img.scanLine(y));
        const QRgb* old = reinterpret_cast<const QRgb*>(before.constScanLine(y));
        const QRgb* sl = reinterpret_cast<const QRgb*>(stip.constScanLine(((y - oy) % sh + sh) % sh));
        for (int x = 0; x < s->img.width(); ++x)
            if (!(sl[((x - ox) % sw + sw) % sw] & 1))
                now[x] = old[x];
    }
    return true;
}

void fillRects(const PaintState& st, const Rect* r, int n)
{
    COWKIT_X11_SCENE(scene::Tap tap(st));
    COWKIT_X11_SCENE(tap.rects(r, n));
    if (viaSolidStipple(st, [&](const PaintState& sp) { COWKIT_X11_DRAW_SELF fillRects(sp, r, n); }))   // 0.37.14
        return;
    paint(st, [&](QPainter& p) {
        QBrush b = fillBrush(st);
        for (int i = 0; i < n; ++i)
            if (r[i].w > 0 && r[i].h > 0)
                p.fillRect(QRect(r[i].x, r[i].y, r[i].w, r[i].h), b);
    });
}

// [patched] CowKit 0.37.16 (tier 3a-M5), requested by Forrest Cowcat: drawRects, drawPoints, drawLines,
// drawSegments, drawArcs, fillArcs and fillPolygon (QPainter's own lines, arcs and polygons, with linePen /
// strokeLines) are gone from the backend: every line, arc and polygon is now the X server's rasterizer
// in core/ (xraster.cpp, midraw.cpp + core/mi), which only asks the backend to fill rectangles.

// ---- fonts and text: ([patched] 0.37.17, requested by Forrest Cowcat) not here any more -- core/fonts.cpp has
// the X fonts' own bitmaps, core/text.cpp fills through them (PaintState::textMask, in paint() above).  The
// TrueType copies and QPainter's drawText are gone, and with them the last thing only Qt could draw.

// ---- pixels

void copyArea(const PaintState& st, Surface src, int srcOx, int srcOy, int sx, int sy, int w, int h, int dx, int dy)
{
    if (w <= 0 || h <= 0)
        return;
    COWKIT_X11_SCENE(scene::Tap tap(st));
    COWKIT_X11_SCENE(tap.copy(src, srcOx + sx, srcOy + sy, w, h, dx, dy));
    QImage part = static_cast<Surf*>(src)->img.copy(srcOx + sx, srcOy + sy, w, h);   // a copy: the source may be the destination
    paint(st, [&](QPainter& p) { p.drawImage(dx, dy, part); });
}

void copyPlane(const PaintState& st, Surface src, int srcOx, int srcOy, int sx, int sy, int w, int h, int dx, int dy, uint32_t plane)
{
    if (w <= 0 || h <= 0)
        return;
    COWKIT_X11_SCENE(scene::Tap tap(st));
    COWKIT_X11_SCENE(tap.pixels(dx, dy, w, h));
    QImage part = static_cast<Surf*>(src)->img.copy(srcOx + sx, srcOy + sy, w, h);
    for (int y = 0; y < part.height(); ++y) {
        QRgb* line = reinterpret_cast<QRgb*>(part.scanLine(y));
        for (int x = 0; x < part.width(); ++x)
            line[x] = rgbOf((line[x] & plane) ? st.fg : st.bg);
    }
    paint(st, [&](QPainter& p) { p.drawImage(dx, dy, part); });
}

void getPixels(Surface sp, int x, int y, int w, int h, uint32_t* out)
{
    const QImage& img = static_cast<Surf*>(sp)->img;
    for (int j = 0; j < h; ++j)
        for (int i = 0; i < w; ++i) {
            int px = x + i, py = y + j;
            out[(size_t)j * (size_t)w + (size_t)i] =
                (px >= 0 && py >= 0 && px < img.width() && py < img.height()) ? (img.pixel(px, py) & 0xffffffu) : 0u;
        }
}

void putPixels(const PaintState& st, int dx, int dy, int w, int h, const uint32_t* in)
{
    if (w <= 0 || h <= 0)
        return;
    COWKIT_X11_SCENE(scene::Tap tap(st));
    COWKIT_X11_SCENE(tap.picture(dx, dy, w, h, in));
    QImage part(w, h, QImage::Format_RGB32);
    for (int j = 0; j < h; ++j) {
        QRgb* line = reinterpret_cast<QRgb*>(part.scanLine(j));
        for (int i = 0; i < w; ++i)
            line[i] = rgbOf(in[(size_t)j * (size_t)w + (size_t)i]);
    }
    paint(st, [&](QPainter& p) { p.drawImage(dx, dy, part); });
}

// [patched] CowKit 0.37.12 (tier 3a-M2), requested by Forrest Cowcat: how this drawing half draws, for presentInfo()
const char* drawInfo()
{
    return "QPainter";
}

#ifdef COWKIT_X11_DRAW_QT_INNER
}  // namespace qtdraw
#endif
}  // namespace be
}  // namespace cowx11
