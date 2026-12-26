/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_x11/graphics (0.37.35.08): the graphics options of Forrest Cowcat's Qt port of Consed
 * (performance display, HDR switch, shadows, anti-aliasing, vertical sync) for windows shown by
 * cowkit_x11 or by cowkit_motif's XPresenter. His design; no Consed code is used. No Qt, no X.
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
// graphics_qt.cpp: see graphics_qt.h.  CowKit 0.37.35.08, requested by Forrest Cowcat.
#include "graphics_qt.h"

#include <QCloseEvent>
#include <QElapsedTimer>
#include <QGuiApplication>
#include <QMouseEvent>
#include <QPainter>
#include <QRasterWindow>
#include <QScreen>
#include <QTimer>
#ifdef COWKIT_X11_QT_WIDGET
#include <QWidget>
#endif

#include <algorithm>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#undef PaintState
#include "../graphics/gfxwin_win32.h"
#endif

#include "../core/backend.h"

namespace gfx = cowkit::graphics;

namespace cowx11 {
namespace be {

// ---- the display in a small window of its own

// [patched] 0.37.43.00, requested by Forrest Cowcat (2026-12-23 22:43 "motif的hud写了吗？"): the Android desktop (cowkit_originals/android) knows only
// QWidgets; where it has taken the X window into a frame, this small window gets one too (it is moved by it)
#ifdef COWKIT_X11_QT_WIDGET
typedef QWidget FloatBase;
#else
typedef QRasterWindow FloatBase;
#endif

class WindowGraphicsQt::Float : public FloatBase {
public:
    Float(gfx::View* v, GraphicsHostQt* owner, int x, int y) : view_(v)
    {
#ifdef COWKIT_X11_QT_WIDGET
        setWindowFlags(owner->isWindow() ? Qt::Tool | Qt::FramelessWindowHint | Qt::WindowDoesNotAcceptFocus : Qt::Window);
        setWindowTitle(QStringLiteral("Performance"));
        setAttribute(Qt::WA_OpaquePaintEvent);
        setAttribute(Qt::WA_ShowWithoutActivating);
        setFocusPolicy(Qt::NoFocus);
        setMouseTracking(true);
        const gfx::Image& im = view_->floatImage();
        setFixedSize(std::max(im.w, 1), std::max(im.h, 1));
        move(x, y);
        show();
    }
#else
        setFlags(Qt::Tool | Qt::FramelessWindowHint | Qt::WindowDoesNotAcceptFocus);
        setTitle(QStringLiteral("Performance"));
        setTransientParent(owner);
        const gfx::Image& im = view_->floatImage();
        setGeometry(x, y, std::max(im.w, 1), std::max(im.h, 1));
        show();
    }
#endif
    gfx::View* view() const { return view_; }
    void drop() { view_ = nullptr; }   // the view may go before this window does
    void refresh()
    {
        if (!view_->running() && drawn_.isValid() && drawn_.elapsed() < 250)
            return;
        const gfx::Image& im = view_->floatImage();
        if (im.w > 0 && QSize(im.w, im.h) != size()) {
#ifdef COWKIT_X11_QT_WIDGET
            if (isWindow())
                move(x() + width() - im.w, y());
            setFixedSize(im.w, im.h);
#else
            setGeometry(x() + width() - im.w, y(), im.w, im.h);   // its right edge stays
#endif
        }
        if (!isVisible())
            show();
        update();
    }

protected:
    void paintEvent(QPaintEvent*) override
    {
        if (!view_)
            return;   // closed: only waits to be deleted (0.37.35.13)
        const gfx::Image& im = view_->floatImage();
        QPainter p(this);
        p.setCompositionMode(QPainter::CompositionMode_Source);
        if (im.w > 0)
            p.drawImage(0, 0, QImage(reinterpret_cast<const uchar*>(im.px.data()), im.w, im.h, im.w * 4, QImage::Format_RGB32));
        drawn_.start();
    }
    void mousePressEvent(QMouseEvent* e) override
    {
        if (!view_)
            return;   // closed: only waits to be deleted (0.37.35.13)
        if (e->button() == Qt::LeftButton) {
            if (view_->onFloatArrow(static_cast<int>(e->position().x()), static_cast<int>(e->position().y()))) {
                view_->narrowOrWiden();
                return;
            }
            grab_ = e->position().toPoint();
            dragging_ = true;
        } else if (e->button() == Qt::RightButton) {
            const QPoint g = e->globalPosition().toPoint();
            graphicsMenu(view_, g.x(), g.y());
        }
    }
    void mouseReleaseEvent(QMouseEvent*) override { dragging_ = false; }
    void mouseDoubleClickEvent(QMouseEvent* e) override
    {
        if (!view_)
            return;   // closed: only waits to be deleted (0.37.35.13)
        dragging_ = false;
        const int x = static_cast<int>(e->position().x()), y = static_cast<int>(e->position().y());
        if (e->button() == Qt::LeftButton && view_->onFloatArrow(x, y))
            view_->narrowOrWiden();
        else if (e->button() == Qt::LeftButton)
            view_->floatOrDock();   // (this window goes: closeFloat, later)
    }
    void mouseMoveEvent(QMouseEvent* e) override
    {
        if (!view_)
            return;   // closed: only waits to be deleted (0.37.35.13)
        if (dragging_)
            moveTo(e->globalPosition().toPoint() - grab_);
        else
            hover(view_->onFloatTriangle(static_cast<int>(e->position().x()), static_cast<int>(e->position().y())),
                  view_->onFloatArrow(static_cast<int>(e->position().x()), static_cast<int>(e->position().y())));
    }
    bool event(QEvent* e) override
    {
        if (e->type() == QEvent::Leave)
            hover(false, false);
        return FloatBase::event(e);
    }
#ifdef COWKIT_X11_QT_WIDGET
    void closeEvent(QCloseEvent* e) override   // its frame's close box: back over the window
    {
        e->ignore();
        if (view_)
            view_->floatOrDock();
    }
#endif

private:
    void moveTo(QPoint at)
    {
#ifdef COWKIT_X11_QT_WIDGET
        if (isWindow())   // (in a frame: by the frame)
            move(at);
#else
        setPosition(at);
#endif
    }
    void hover(bool on, bool arrow)
    {
        if (!view_)
            return;   // closed: only waits to be deleted (0.37.35.13)
        if (arrow != arrow_) {
            arrow_ = arrow;
            view_->setFloatArrow(arrow);
            update();
        }
        if (on != hover_) {
            hover_ = on;
            view_->setFloatHover(on);
            update();
        }
    }
    gfx::View* view_;
    QElapsedTimer drawn_;
    QPoint grab_;
    bool dragging_ = false, hover_ = false, arrow_ = false;
};

// ---- a frame at every screen refresh, for the windows whose views run; twice a second for the others with a display

class WindowGraphicsQt::Pacer {
public:
    static Pacer& one()
    {
        static Pacer* p = new Pacer;   // never deleted: the program may end in any order
        return *p;
    }
    void run(WindowGraphicsQt* g, bool on, bool slow = false)
    {
        const auto j = std::find(slow_.begin(), slow_.end(), g);
        if (slow && !on && j == slow_.end())
            slow_.push_back(g);
        else if ((!slow || on) && j != slow_.end())
            slow_.erase(j);
        if (slow_.empty())
            seldom_.stop();
        else if (!seldom_.isActive())
            seldom_.start(500);
        const auto i = std::find(who_.begin(), who_.end(), g);
        if (on && i == who_.end())
            who_.push_back(g);
        else if (!on && i != who_.end())
            who_.erase(i);
        if (who_.empty()) {
            timer_.stop();
            return;
        }
        int ms = 0;
        if (gfx::options().vsync) {
            const QScreen* s = g->window_->screen();
            const double hz = s && s->refreshRate() > 1.0 ? s->refreshRate() : 60.0;
            ms = std::max(1, static_cast<int>(1000.0 / hz));
        }
        if (!timer_.isActive() || timer_.interval() != ms)
            timer_.start(ms);
    }

private:
    Pacer()
    {
        timer_.setTimerType(Qt::PreciseTimer);
        QObject::connect(&timer_, &QTimer::timeout, [this] { all(who_); });
        QObject::connect(&seldom_, &QTimer::timeout, [this] { all(slow_); });
    }
    static void all(const std::vector<WindowGraphicsQt*>& who)
    {
        const std::vector<WindowGraphicsQt*> now = who;
        for (WindowGraphicsQt* g : now)
            if (std::find(who.begin(), who.end(), g) != who.end())
                g->again_();
    }
    std::vector<WindowGraphicsQt*> who_, slow_;
    QTimer timer_, seldom_;
};

// ---- one window

WindowGraphicsQt::WindowGraphicsQt(GraphicsHostQt* w, std::function<void()> again) : window_(w), again_(std::move(again)) {}

WindowGraphicsQt::~WindowGraphicsQt()
{
    Pacer::one().run(this, false);
    for (Float* f : floats_)
        delete f;
}

#ifdef _WIN32
#ifdef COWKIT_X11_QT_WIDGET
static WId topId(QWidget* w) { return w->window()->winId(); }   // (a child widget is given no window of its own)
#else
static WId topId(QWindow* w) { return w->winId(); }
#endif
#endif

// what the views want, and whether this window can
void WindowGraphicsQt::ask(const std::vector<gfx::Placed>& views, const std::string& api, bool capable, bool& any)
{
    bool wanted = false, on = false;
    any = false;
    std::string why;
#ifdef _WIN32
    gfx::DisplayHdr d;
    if (gfx::options().hdrSwitch && !views.empty())
        d = gfx::displayHdr(reinterpret_cast<HWND>(topId(window_)));
    on = capable && d.on;
    why = gfx::whyNoHdr(capable, api, d);
    white_ = d.sdrWhite;
    peak_ = d.peak;
#else
    (void)capable;
    why = "HDR needs Windows, with Direct3D 11 or 12 and an HDR display that is turned on. " + std::string(gfx::productName()) +
          " is drawing with " + api + " here.";
#endif
    for (const gfx::Placed& p : views) {
        p.view->setSize(p.at.w, p.at.h);
        p.view->setApi(api);
        p.view->setHdrState(on, why);
        any = any || p.view->visible();
        wanted = wanted || p.view->hdrOn();
    }
    hdr_ = wanted;
}

bool WindowGraphicsQt::prepare(const std::vector<gfx::Placed>& views, const std::string& api, bool capable, const QImage& img,
                               const QRegion& region)
{
    bool any = false;
    ask(views, api, capable, any);
    if (drawn_) {
        drawn_ = composed_ = false;
        composer_.reset();
    }
    if ((!any && !hdr_) || img.format() != QImage::Format_RGB32) {
        if (composed_)
            composer_.reset();
        composed_ = hdr_ = false;
        return false;
    }
    std::vector<gfx::Rect> dirty;
    for (const QRect& r : region)
        dirty.push_back({ r.x(), r.y(), r.width(), r.height() });
    w_ = img.width();
    h_ = img.height();
    pixels_ = composer_.compose(reinterpret_cast<const uint32_t*>(img.constBits()), w_, h_, static_cast<int>(img.bytesPerLine() / 4),
                                dirty.data(), composed_ ? static_cast<int>(dirty.size()) : -1, views, hdr_);
    composed_ = true;
    return true;
}

bool WindowGraphicsQt::prepareDrawn(const std::vector<gfx::Placed>& views, const std::vector<const gfx::Scene*>& scenes,
                                    const std::string& api, bool capable, const QImage& img, const QRegion& region, gfx::GpuFrame& f)
{
    if (img.format() != QImage::Format_RGB32)
        return false;
    for (const gfx::Scene* s : scenes)
        if (!s || !s->ok())
            return false;
    bool any = false;
    ask(views, api, capable, any);
    if (!gfx::gpuFrame(views, scenes, hdr_, nullptr, f))
        return false;
    std::vector<gfx::Rect> dirty;
    for (const QRect& r : region)
        dirty.push_back({ r.x(), r.y(), r.width(), r.height() });
    w_ = img.width();
    h_ = img.height();
    // (the picture below: its own pixels, in HDR with their marks)
    pixels_ = composer_.compose(reinterpret_cast<const uint32_t*>(img.constBits()), w_, h_, static_cast<int>(img.bytesPerLine() / 4),
                                dirty.data(), drawn_ ? static_cast<int>(dirty.size()) : -1, {}, hdr_);
    drawn_ = true;
    composed_ = false;
    return true;
}

QImage WindowGraphicsQt::picture() const
{
    return QImage(reinterpret_cast<const uchar*>(pixels_), w_, h_, w_ * 4, QImage::Format_RGB32);
}

QRegion WindowGraphicsQt::changed() const
{
    if (composer_.all())
        return QRect(0, 0, w_, h_);
    QRegion r;
    for (const gfx::Rect& c : composer_.changed())
        r += QRect(c.x, c.y, c.w, c.h);
    return r;
}

void WindowGraphicsQt::presented(const std::vector<gfx::Placed>& views, bool drawn)
{
    bool run = false, slow = false;
    for (const gfx::Placed& p : views)
        if (p.view->visible()) {
            p.view->frame(drawn);
            run = run || p.view->running();
            slow = slow || p.view->ticking();
        }
    Pacer::one().run(this, run, slow);
    for (Float* f : floats_) {
        bool here = false;
        for (const gfx::Placed& p : views)
            here = here || p.view == f->view();
        if (here)
            f->refresh();
        else if (f->isVisible())
            f->hide();
    }
}

void WindowGraphicsQt::openFloat(gfx::View* v, int x, int y)
{
    closeFloat(v);
    floats_.push_back(new Float(v, window_, x, y));
}

void WindowGraphicsQt::closeFloat(gfx::View* v)
{
    for (size_t i = 0; i < floats_.size(); ++i)
        if (floats_[i]->view() == v) {
            Float* f = floats_[i];
            floats_.erase(floats_.begin() + static_cast<long>(i));
            f->drop();
            f->hide();
            f->deleteLater();   // this may be its own double click
            return;
        }
}

void WindowGraphicsQt::hideFloats()
{
    Pacer::one().run(this, false);
    for (Float* f : floats_)
        f->hide();
}

}  // namespace be
}  // namespace cowx11
