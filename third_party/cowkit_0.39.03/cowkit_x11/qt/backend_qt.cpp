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
// backend_qt.cpp -- cowkit_x11's Qt 6 window half (backend.h): a top-level X window is a QWindow
// showing its surface (0.37.7: through QRhi when built with COWKIT_X11_RHI and it works, else through
// its QBackingStore as QRasterWindow did -- rhipresent_qt.h), input, focus, cursors and the clipboard
// through Qt.  [patched] CowKit 0.37.11 (tier 3a-M1), requested by Forrest Cowcat: the drawing half (surfaces, X drawing,
// fonts) moved to draw_qt.cpp, unchanged, so the Win32 window half (tier 3a) can draw with it too;
// the X values and Surf moved to surf_qt.h.  Only Qt headers here.
#include "../core/backend.h"
#include "../core/backend_draw.h"
#include "backend_common_qt.h"   // [patched] 0.37.42.00: shared with backend_widget_qt.cpp
#include "surf_qt.h"

#include "../core/scenetap.h"         // [patched] 0.37.35.17
#include "../graphics/gfxfeed.h"
#include "graphics_qt.h"   // [patched] 0.37.35.08, requested by Forrest Cowcat: the graphics options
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
#include <QFont>
#include <QFontDatabase>
#include <QFontInfo>
#include <QFontMetrics>
#include <QGuiApplication>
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

#include <algorithm>   // std::find, std::remove (0.37.20)
#include <cstdio>
#include <cstdlib>   // std::atexit (qt3b_m45_05)
#include <memory>
#include <vector>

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
#include "../graphics/gfxwin_win32.h"   // [patched] 0.37.35.20
#endif

namespace cowx11 {
namespace be {

class TopWindow;
static TopWindow* pointerGrabber = nullptr;   // the window holding the pointer grab (3b-M3)

// ---- top-level windows

class TopWindow;
static TopWindow* delivering = nullptr;   // the window whose event is being handed to the X side
static std::vector<TopWindow*> allTops;   // [patched] 0.37.20: to switch them all to QPainter when QRhi stops
static void rhiStopped();

class TopWindow : public QWindow {
public:
    TopWindow(unsigned long xid, bool bypassWm) : xid_(xid), bypass_(bypassWm)
    {
        if (bypassWm)
            setFlags(Qt::Tool | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::WindowDoesNotAcceptFocus |
                     Qt::BypassWindowManagerHint);
        // [patched] CowKit 0.37.7 (3b-M6), requested by Forrest Cowcat: how the picture gets on the
        // screen -- QRhi when built and working (not for menus and tool tips), else QPainter
        if (!bypassWm && rhiPresenting()) {
            setSurfaceType(rhiSurfaceType());
            rhiPrepareWindow(this);
            presenter_ = new RhiPresenter(this);
            setRhiStoppedHandler(rhiStopped);
        } else {
            setSurfaceType(QSurface::RasterSurface);
        }
        allTops.push_back(this);
    }
    ~TopWindow() override
    {
        allTops.erase(std::remove(allTops.begin(), allTops.end(), this), allTops.end());
        graphics_.reset();   // [patched] 0.37.35.08
        delete presenter_;   // its swap chain before the native window goes
        delete backingStore_;
        delete surf_;
    }
    Surf* surf_ = nullptr;
    // [patched] 0.37.20, requested by Forrest Cowcat (as 3a's GDI fallback): QRhi stopped while running -- this window goes
    // on with QPainter.  A window's surface type is fixed when its native window is made, so the native
    // window is made again as a raster one (same geometry, same visibility; the X side sees nothing but
    // a new expose).  Called later from the event loop, never inside the failed present.
    void switchToQPainter()
    {
        if (!presenter_)
            return;
        delete presenter_;
        presenter_ = nullptr;
        cowkit::graphics::setGpuCapable(false);   // [patched] 0.37.35.17
        if (graphics_)
            graphics_->failed();
        const bool shown = isVisible();
        const QRect g = geometry();
        destroy();
        setSurfaceType(QSurface::RasterSurface);
        setGeometry(g);
        if (shown)
            setVisible(true);
        pending_ = QRect(QPoint(0, 0), size());
        requestUpdate();
    }
    // a rectangle of the surface changed: shown at the next frame (Qt's update request)
    void updateRegion(const QRegion& r)
    {
        pending_ += r;
        requestUpdate();
    }
    // [patched] 0.37.35.08, requested by Forrest Cowcat: the graphics options (graphics_qt.h)
    WindowGraphicsQt* graphics()
    {
        if (!graphics_)
            graphics_ = std::make_unique<WindowGraphicsQt>(this, [this] {
                if (isExposed()) {
                    const QRegion r = pending_;
                    pending_ = QRegion();
                    present(r);
                } else {
                    graphics_->hideFloats();   // until it is shown again
                }
            });
        return graphics_.get();
    }

    // [patched] 0.37.35.20, requested by Forrest Cowcat: the title bar's colours; nothing but on Windows
    void titleBar()
    {
#ifdef _WIN32
        if (!bypass_ && QWindow::handle())
            cowkit::graphics::titleBar(reinterpret_cast<HWND>(winId()));
#endif
    }

protected:
    // [patched] CowKit 0.37.7: what QRasterWindow's paintEvent did (QPainter onto the backing store,
    // Source mode), or the QRhi presenter
    void present(QRegion region)
    {
        if (!surf_)
            return;
        const QImage& surface = surf_->img;
        const bool drawn = !region.isEmpty();   // [patched] 0.37.35.09
        // [patched] 0.37.35.08: the graphics options over it, HDR when they say so
        std::vector<cowkit::graphics::Placed> at;
        if (!bypass_)
            graphicsViews(xid_, at);
        bool laid = false;
        const win32rhi::Drawn* drawing = nullptr;
        QImage composed;
        if (!at.empty() || graphics_) {
            const std::string api = presenter_ ? rhiApiName() : std::string("QPainter");
            drawing = drawnFrame(at, api, region);   // [patched] 0.37.35.17
            laid = drawing || graphics()->prepare(at, api, presenter_ && !noHdr_ && rhiCanHdr(), surface, region);
            if (presenter_) {
                presenter_->setVsync(at.empty() || cowkit::graphics::options().vsync);
                if (!presenter_->setHdr(laid && graphics_->hdr(), graphics_->sdrWhite(), graphics_->peak())) {
                    noHdr_ = true;   // not here after all: once more without
                    graphics_->failed();
                    drawing = nullptr;
                    laid = graphics_->prepare(at, api, false, surface, QRect(QPoint(0, 0), surface.size()));
                    presenter_->setHdr(false, 1.0f, 1.0f);
                }
            }
            if (laid) {
                composed = graphics_->picture();
                region = graphics_->changed();
            } else if (laid_) {
                region = QRect(QPoint(0, 0), surface.size());   // the screen still has them on it
            }
        }
        const QImage& img = laid ? composed : surface;
        if (show(img, region, drawing) && graphics_) {
            laid_ = laid;
            if (drawing)
                feeder_.shown();
            graphics_->presented(at, drawn);
        } else if (graphics_) {
            graphics_->failed();
            if (drawing) {                           // the device could not after all: the pixels, soon
                pending_ = QRect(QPoint(0, 0), size());
                requestUpdate();
            }
        }
    }
    // [patched] 0.37.35.17, requested by Forrest Cowcat: "drawn by the GPU" (graphics/gfxscene.h) through QRhi, as
    // win32/backend_win32.cpp does it through Win32RHI: the views' shapes; nullptr: show the pixels
    const win32rhi::Drawn* drawnFrame(const std::vector<cowkit::graphics::Placed>& at, const std::string& api, const QRegion& region)
    {
        if (bypass_)
            return nullptr;
        const bool can = presenter_ && RhiPresenter::canDraw();
        cowkit::graphics::setGpuCapable(can);
        if (!can || !scene::on() || at.empty())
            return nullptr;
        std::vector<const cowkit::graphics::Scene*> scenes;
        for (const cowkit::graphics::Placed& p : at)
            scenes.push_back(scene::of(static_cast<Surface>(surf_), p.view, Rect{ p.at.x, p.at.y, p.at.w, p.at.h }));
        cowkit::graphics::GpuFrame frame;
        if (!graphics()->prepareDrawn(at, scenes, api, !noHdr_ && rhiCanHdr(), surf_->img, region, frame))
            return nullptr;
        return feeder_.feed(frame);
    }
    // false: not this time
    bool show(const QImage& img, QRegion region, const win32rhi::Drawn* drawing = nullptr)
    {
        if (presenter_)
            return presenter_->present(img, region, drawing);
        if (!backingStore_)
            backingStore_ = new QBackingStore(this);
        if (backingStore_->size() != size()) {
            backingStore_->resize(size());
            region = QRect(QPoint(0, 0), size());
        }
        region &= QRect(QPoint(0, 0), size());
        if (region.isEmpty())
            return true;
        backingStore_->beginPaint(region);
        {
            QPainter p(backingStore_->paintDevice());
            p.setCompositionMode(QPainter::CompositionMode_Source);
            for (const QRect& r : region)
                p.drawImage(r, img, r);
        }
        backingStore_->endPaint();
        backingStore_->flush(region);
        return true;
    }
    void exposeEvent(QExposeEvent*) override
    {
        if (isExposed())
            present(QRect(QPoint(0, 0), size()));
        else if (graphics_)
            graphics_->hideFloats();   // [patched] 0.37.35.08
    }
    void moveEvent(QMoveEvent* e) override { QWindow::moveEvent(e); configured(); }
    void resizeEvent(QResizeEvent* e) override { QWindow::resizeEvent(e); configured(); }
    void closeEvent(QCloseEvent* e) override
    {
        e->ignore();   // the X side decides (WM_DELETE_WINDOW)
        Event ev = base(Ev::Close);
        deliver(ev);
    }
    void focusInEvent(QFocusEvent*) override { Event ev = base(Ev::FocusGot); deliver(ev); }
    void focusOutEvent(QFocusEvent*) override { Event ev = base(Ev::FocusLost); deliver(ev); }
    bool event(QEvent* e) override
    {
        TopWindow* outer = delivering;
        delivering = this;
        bool r = handle(e);
        delivering = outer;
        return r;
    }
    bool handle(QEvent* e)
    {
        if (e->type() == QEvent::PlatformSurface &&
            static_cast<QPlatformSurfaceEvent*>(e)->surfaceEventType() == QPlatformSurfaceEvent::SurfaceCreated)
            titleBar();   // each native window: Qt gives it Windows' own colours
        if (e->type() == QEvent::UpdateRequest) {
            QRegion r = pending_;
            pending_ = QRegion();
            if (isExposed())
                present(r);
            return true;
        }
        // QWindow has no enterEvent / leaveEvent of its own
        if (e->type() == QEvent::Enter) {
            QEnterEvent* ee = static_cast<QEnterEvent*>(e);
            Event ev = pointer(Ev::PointerIn, ee->position(), ee->globalPosition(), QGuiApplication::mouseButtons(),
                               QGuiApplication::keyboardModifiers());
            deliver(ev);
            return true;
        }
        if (e->type() == QEvent::Leave) {
            QPoint gp = QCursor::pos();
            Event ev = pointer(Ev::PointerOut, mapFromGlobal(gp), gp, QGuiApplication::mouseButtons(),
                               QGuiApplication::keyboardModifiers());
            deliver(ev);
            return true;
        }
        return QWindow::event(e);
    }
    void mousePressEvent(QMouseEvent* e) override { button(e, true); }
    void mouseReleaseEvent(QMouseEvent* e) override { button(e, false); }
    // [patched] qt3b_m5_02, requested by Forrest Cowcat: nothing here.  Qt gives the second click
    // of a double click as a press AND then a double-click event (checked: Press Release Press
    // DblClick Release), so turning the double-click event into a press too gave Motif two presses
    // with no release between them: Consed's contig list took a double click for single clicks and
    // opened the contig only on a triple click (Windows, 2026-12-17; the Qt 5 line had the same).
    // X has no double-click events; Xt / Motif find double clicks from the press times themselves.
    void mouseDoubleClickEvent(QMouseEvent* e) override { e->accept(); }
    void mouseMoveEvent(QMouseEvent* e) override
    {
        Event ev = pointer(Ev::Motion, e->position(), e->globalPosition(), e->buttons(), e->modifiers());
        deliver(ev);
    }
    void wheelEvent(QWheelEvent* e) override
    {
        // a wheel step is a press and release of button 4 (up) or 5 (down), as on X
        wheelAccum_ += e->angleDelta().y();
        while (wheelAccum_ >= 120 || wheelAccum_ <= -120) {
            int b = wheelAccum_ > 0 ? 4 : 5;
            wheelAccum_ += wheelAccum_ > 0 ? -120 : 120;
            Event ev = pointer(Ev::Press, e->position(), e->globalPosition(), e->buttons(), e->modifiers());
            ev.button = b;
            deliver(ev);
            ev.type = Ev::Release;
            deliver(ev);
        }
    }
    void keyPressEvent(QKeyEvent* e) override { key(e, true); }
    void keyReleaseEvent(QKeyEvent* e) override { key(e, false); }

private:
    unsigned long xid_;
    bool bypass_;
    int wheelAccum_ = 0;
    RhiPresenter* presenter_ = nullptr;     // 0.37.7: QRhi, or none (QPainter)
    QBackingStore* backingStore_ = nullptr;
    std::unique_ptr<WindowGraphicsQt> graphics_;   // [patched] 0.37.35.08
    bool laid_ = false, noHdr_ = false;
    cowkit::graphics::Feeder feeder_;              // [patched] 0.37.35.17
    QRegion pending_;                       // changed since the last frame

    Event base(Ev t)
    {
        Event ev;
        ev.type = t;
        ev.top = xid_;
        ev.time = timeNow();
        return ev;
    }
    Event pointer(Ev t, QPointF pos, QPointF global, Qt::MouseButtons b, Qt::KeyboardModifiers m)
    {
        Event ev = base(t);
        ev.x = (int)qFloor(pos.x());
        ev.y = (int)qFloor(pos.y());
        ev.rootX = (int)qFloor(global.x());
        ev.rootY = (int)qFloor(global.y());
        ev.state = modState(m) | buttonState(b);
        return ev;
    }
    void button(QMouseEvent* e, bool press)
    {
        int b = e->button() == Qt::LeftButton ? 1 : e->button() == Qt::MiddleButton ? 2 : e->button() == Qt::RightButton ? 3 : 0;
        if (!b)
            return;
        // X's state is from before the event: a press without its own button, a release with it
        Qt::MouseButtons before = e->buttons();
        if (press) before &= ~e->button(); else before |= e->button();
        Event ev = pointer(press ? Ev::Press : Ev::Release, e->position(), e->globalPosition(), before, e->modifiers());
        ev.button = b;
        deliver(ev);
    }
    void key(QKeyEvent* e, bool press);
    void configured()
    {
        QRect g = geometry();
        Event ev = base(Ev::Configure);
        ev.x = g.x(); ev.y = g.y();
        ev.w = g.width(); ev.h = g.height();
        deliver(ev);
    }
};

// [patched] 0.37.20, requested by Forrest Cowcat: QRhi stopped (rhipresent_qt.cpp) -- every window to QPainter, from the
// event loop (the call comes from inside a window's present)
static void rhiStopped()
{
    QTimer::singleShot(0, [] {
        const std::vector<TopWindow*> tops = allTops;
        for (TopWindow* t : tops)
            if (std::find(allTops.begin(), allTops.end(), t) != allTops.end())
                t->switchToQPainter();
    });
}

void TopWindow::key(QKeyEvent* e, bool press)
{
    unsigned long ks = keysymOf(e);
    if (!ks)
        return;   // NOT PORTED YET: keys with no X keysym here (input methods, other scripts)
    Event ev = base(press ? Ev::KeyDown : Ev::KeyUp);
    QPoint gp = QCursor::pos();
    QPoint lp = mapFromGlobal(gp);
    ev.x = lp.x(); ev.y = lp.y();
    ev.rootX = gp.x(); ev.rootY = gp.y();
    ev.state = modState(e->modifiers()) | buttonState(QGuiApplication::mouseButtons());
    // X's state is from before the event: a modifier key's own bit is not in its press, is in its release
    unsigned int own = ks == 0xffe1 ? xShiftMask : ks == 0xffe3 ? xControlMask : ks == 0xffe9 ? xMod1Mask : ks == 0xffeb ? xMod4Mask : 0;
    if (press) ev.state &= ~own; else ev.state |= own;
    QString t = e->text();
    if (t.size() == 1 && t[0].unicode() >= 0xc0 && t[0].unicode() <= 0xde && t[0].unicode() != 0xd7)
        ev.state |= xShiftMask;   // a capital Latin-1 letter
    ev.keysym = ks;
    deliver(ev);
}

Top newTop(unsigned long xid, int x, int y, int w, int h, bool bypassWm, bool usePosition)
{
    TopWindow* t = new TopWindow(xid, bypassWm);
    t->surf_ = static_cast<Surf*>(newSurface(w, h, 24));
    scene::plain(static_cast<Surface>(t->surf_));   // [patched] 0.37.35.17: its views have scenes, not the window
    if (usePosition)
        t->setGeometry(x, y, w, h);
    else
        t->resize(w, h);
    return t;
}


void freeTop(Top t)
{
    TopWindow* tw = static_cast<TopWindow*>(t);
    if (tw == pointerGrabber) {
        tw->setMouseGrabEnabled(false);
        pointerGrabber = nullptr;
    }
    tw->hide();
    if (tw == delivering)
        tw->deleteLater();   // destroyed from its own event (WM_DELETE_WINDOW not taken): after it
    else
        delete tw;
}

Surface topSurface(Top t) { return static_cast<TopWindow*>(t)->surf_; }
void beforeWidgets() {}   // [patched] 0.37.42.00
void showTop(Top t, bool show) { static_cast<TopWindow*>(t)->setVisible(show); }
void titleColors(bool dark, uint32_t caption, uint32_t text)   // [patched] 0.37.35.20
{
#ifdef _WIN32
    cowkit::graphics::setTitleColors(dark, caption, text);
    for (TopWindow* t : allTops)
        t->titleBar();
#else
    (void)dark;
    (void)caption;
    (void)text;
#endif
}
void setTopTitle(Top t, const char* utf8) { static_cast<TopWindow*>(t)->setTitle(QString::fromUtf8(utf8)); }
void setTopGeometry(Top t, int x, int y, int w, int h) { static_cast<TopWindow*>(t)->setGeometry(x, y, w, h); }
// [patched] 0.37.35.08, requested by Forrest Cowcat: the graphics options
void graphicsFrame(Top t)
{
    static_cast<TopWindow*>(t)->updateRegion(QRegion());
}

void graphicsFloat(Top t, cowkit::graphics::View* v, bool on, int x, int y)
{
    WindowGraphicsQt* g = static_cast<TopWindow*>(t)->graphics();
    if (on)
        g->openFloat(v, x, y);
    else
        g->closeFloat(v);
}

void raiseTop(Top t)
{
    if (platformGrabs())
        static_cast<TopWindow*>(t)->raise();
}

void topPosition(Top t, int& x, int& y)
{
    QRect g = static_cast<TopWindow*>(t)->geometry();
    x = g.x();
    y = g.y();
}

void updateTop(Top t, const Rect& r)
{
    static_cast<TopWindow*>(t)->updateRegion(QRect(r.x, r.y, r.w, r.h));
}

void setTopCursor(Top t, int glyph)
{
    TopWindow* tw = static_cast<TopWindow*>(t);
    if (glyph < 0)
        tw->unsetCursor();
    else
        tw->setCursor(QCursor(cursorShapeOf(glyph)));
}

// [patched] qt3b_m3_01 (requested by Forrest Cowcat): XGrabPointer as QWindow's mouse grab (on
// Windows SetCapture: the mouse comes to the window also outside it); the X side finds the window
// under the pointer from the screen position, so where Qt sends the event does not matter
void grabPointer(Top t)
{
    if (!platformGrabs())
        return;
    TopWindow* tw = static_cast<TopWindow*>(t);
    if (pointerGrabber && pointerGrabber != tw)
        pointerGrabber->setMouseGrabEnabled(false);
    pointerGrabber = tw;
    if (tw)
        tw->setMouseGrabEnabled(true);
}

// [patched] qt3b_m3_01 (requested by Forrest Cowcat): XSetInputFocus into another top-level window
void activateTop(Top t)
{
    TopWindow* tw = static_cast<TopWindow*>(t);
    if (tw->isVisible())
        tw->requestActivate();
}

void setTopMinMax(Top t, int minW, int minH, int maxW, int maxH)
{
    TopWindow* tw = static_cast<TopWindow*>(t);
    const int maxSize = (1 << 24) - 1;   // QWindow's own limit
    tw->setMinimumSize(QSize(minW > 0 ? minW : 0, minH > 0 ? minH : 0));
    tw->setMaximumSize(QSize(maxW > 0 ? maxW : maxSize, maxH > 0 ? maxH : maxSize));
}

}  // namespace be
}  // namespace cowx11
