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
// backend_widget_qt.cpp -- [patched] CowKit 0.37.42.00, requested by Forrest Cowcat (2026-12-23 17:50 "安卓端 motif 我想要 两种 ... 另一种就是
// qt6rhi"): cowkit_x11's second Qt window half (backend.h), COWKIT_X11_QT_WINDOWS=WIDGET: a top-level X window is a
// QWidget (backend_qt.cpp: a QWindow).
//
// Why: Android has no window manager.  CowKit's desktop for it (cowkit_originals/android) takes a
// program's top-level QWidgets, gives them frames, a touchpad pointer, zoom, a keyboard; it knows only
// QWidgets.  With this half an X program's windows are QWidgets, and the whole of that layer works
// on them without knowing about X.  It runs on any system Qt Widgets runs on.
//
// The same as backend_qt.cpp: the X side, the drawing (draw_qt.cpp), the clipboard, keys, cursors
// (backend_common_qt.cpp).  Different:
//   - the picture gets on the screen as any widget's: paintEvent into Qt Widgets' backing store, which Qt sends
//     there through QRhi (rhiForWidgets(), rhipresent_qt.h) or as pixels;
//   - a window may be somebody's child (a desktop's frame has taken it): its place is where it is on the
//     screen, and it can move without a move event of its own (its frame moved);
//   - an X pointer grab is an event filter on the application: while there is one, mouse events of
//     every other widget (a frame, the desktop, its menu bar) go to the X side, as X has it.
// [patched] 0.37.43.00, requested by Forrest Cowcat: the performance display and its shadows are laid over a window here
// too (graphics_qt.h).  NOT PORTED YET here: HDR, "drawn by the GPU" and vertical sync on / off -- the backing store
// is Qt's own, 8 bits a channel, at Qt's pace.
// [patched] 0.37.44.00, requested by Forrest Cowcat: a screen keyboard comes up by itself at a click in a text field
// (wantsText; Keyboard > Show Keyboard brings it anywhere).
// Only Qt headers here.
#include "../core/backend.h"
#include "../core/backend_draw.h"
#include "../core/scenetap.h"
#include "../graphics/gfxfeed.h"
#include "backend_common_qt.h"
#include "graphics_qt.h"   // [patched] 0.37.43.00
#include "rhipresent_qt.h"
#include "surf_qt.h"

#include <QApplication>
#include <QCloseEvent>
#include <QCursor>
#include <QEnterEvent>
#include <QFocusEvent>
#include <QImage>
#include <QInputMethodEvent>
#include <QKeyEvent>
#include <QMdiSubWindow>
#include <QMouseEvent>
#include <QPaintEvent>
#include <QPainter>
#include <QPointer>
#include <QTimer>
#include <QWheelEvent>
#include <QWidget>
#include <QtMath>

#include <algorithm>
#include <cstring>
#include <memory>
#include <vector>

namespace cowx11 {
namespace be {

class TopWidget;
static TopWidget* pointerGrabber = nullptr;    // the window holding the X pointer grab
static TopWidget* delivering = nullptr;        // the window whose event is being handed to the X side
static std::vector<TopWidget*> allTops;

class TopWidget : public QWidget {
public:
    TopWidget(unsigned long xid, bool bypassWm) : xid_(xid)
    {
        // override-redirect (menus, tool tips): a frameless window that takes no focus.  Qt::ToolTip, not Qt::Tool: a
        // desktop that takes the program's windows leaves these alone
        if (bypassWm)
            setWindowFlags(Qt::ToolTip | Qt::FramelessWindowHint | Qt::WindowStaysOnTopHint | Qt::WindowDoesNotAcceptFocus |
                           Qt::BypassWindowManagerHint | Qt::NoDropShadowWindowHint);
        else
            setWindowFlags(Qt::Window);
        setObjectName(bypassWm ? QStringLiteral("cowkitX11Popup") : QStringLiteral("cowkitX11Top"));
        setAttribute(Qt::WA_OpaquePaintEvent);
        setAttribute(Qt::WA_NoSystemBackground);
        setMouseTracking(true);
        if (bypassWm) {
            setAttribute(Qt::WA_ShowWithoutActivating);
            setFocusPolicy(Qt::NoFocus);
        } else {
            setFocusPolicy(Qt::StrongFocus);
            // a screen keyboard's text comes as input method events
            setAttribute(Qt::WA_InputMethodEnabled);
            setInputMethodHints(Qt::ImhNoPredictiveText | Qt::ImhNoAutoUppercase | Qt::ImhSensitiveData);
        }
        allTops.push_back(this);
    }
    ~TopWidget() override
    {
        allTops.erase(std::remove(allTops.begin(), allTops.end(), this), allTops.end());
        delete surf_;
    }
    Surf* surf_ = nullptr;

    // where the window's inside is on the screen, in a frame or not
    QRect place() const { return QRect(mapToGlobal(QPoint(0, 0)), size()); }

    // tell the X side where it is, if that changed
    void configured()
    {
        // a desktop (cowkit_originals/android) has this window and takes it into a frame in a moment; until then the
        // size is what the platform made of it (Android: the whole screen), not anybody's wish
        if (isWindow() && property("cowkitAndroidDesktopPending_qt").toBool())
            return;
        const QRect g = place();
        if (g == told_)
            return;
        told_ = g;
        Event ev = base(Ev::Configure);
        ev.x = g.x(); ev.y = g.y();
        ev.w = g.width(); ev.h = g.height();
        deliver(ev);
    }

    // a mouse event of another widget while this one holds the X grab
    void grabbed(QEvent* e)
    {
        TopWidget* outer = delivering;
        delivering = this;
        switch (e->type()) {
        case QEvent::MouseButtonPress: button(static_cast<QMouseEvent*>(e), true); break;
        case QEvent::MouseButtonRelease: button(static_cast<QMouseEvent*>(e), false); break;
        case QEvent::MouseMove: motion(static_cast<QMouseEvent*>(e)); break;
        default: break;
        }
        delivering = outer;
    }

protected:
    void paintEvent(QPaintEvent* e) override
    {
        if (!surf_)
            return;
        // [patched] 0.37.43.00: with the graphics options over it
        const bool drawn = pictureChanged_;
        pictureChanged_ = false;
        std::vector<cowkit::graphics::Placed> at;
        const bool laid = lay(at, e->region());
        const QImage img = laid ? graphics_->picture() : surf_->img;
        {
            QPainter p(this);
            p.setCompositionMode(QPainter::CompositionMode_Source);
            for (const QRect& r : e->region())
                p.drawImage(r, img, r);   // (a scaled screen: whole pixels, no smoothing)
        }
        if (graphics_) {
            rest(laid, e->region());
            graphics_->presented(at, drawn);
        }
    }
    void hideEvent(QHideEvent* e) override
    {
        QWidget::hideEvent(e);
        if (graphics_)
            graphics_->hideFloats();   // until it is shown again
    }
    void moveEvent(QMoveEvent* e) override { QWidget::moveEvent(e); configured(); }
    void resizeEvent(QResizeEvent* e) override { QWidget::resizeEvent(e); configured(); }
    void showEvent(QShowEvent* e) override { QWidget::showEvent(e); configured(); }
    void closeEvent(QCloseEvent* e) override
    {
        e->ignore();   // the X side decides (WM_DELETE_WINDOW)
        Event ev = base(Ev::Close);
        deliver(ev);
    }
    void focusInEvent(QFocusEvent*) override { Event ev = base(Ev::FocusGot); deliver(ev); }
    void focusOutEvent(QFocusEvent*) override { Event ev = base(Ev::FocusLost); deliver(ev); }
    bool focusNextPrevChild(bool) override { return false; }   // Tab is a key like others
    bool event(QEvent* e) override
    {
        // every key is the X program's: none is a shortcut of a menu around it
        if (e->type() == QEvent::ShortcutOverride) {
            e->accept();
            return true;
        }
        TopWidget* outer = delivering;
        delivering = this;
        const bool r = QWidget::event(e);
        delivering = outer;
        return r;
    }
    void enterEvent(QEnterEvent* e) override
    {
        Event ev = pointer(Ev::PointerIn, e->globalPosition(), QApplication::mouseButtons(), QApplication::keyboardModifiers());
        deliver(ev);
    }
    void leaveEvent(QEvent*) override
    {
        Event ev = pointer(Ev::PointerOut, QCursor::pos(), QApplication::mouseButtons(), QApplication::keyboardModifiers());
        deliver(ev);
    }
    void mousePressEvent(QMouseEvent* e) override { button(e, true); }
    void mouseReleaseEvent(QMouseEvent* e) override { button(e, false); }
    // QWidget gives the second click of a double click as this event INSTEAD of a press (QWindow: as well as one,
    // backend_qt.cpp): it is the second press, from which Xt and Motif find the double click themselves
    void mouseDoubleClickEvent(QMouseEvent* e) override { button(e, true); }
    void mouseMoveEvent(QMouseEvent* e) override { motion(e); }
    void wheelEvent(QWheelEvent* e) override
    {
        // a wheel step is a press and release of button 4 (up) or 5 (down), as on X
        wheelAccum_ += e->angleDelta().y();
        while (wheelAccum_ >= 120 || wheelAccum_ <= -120) {
            const int b = wheelAccum_ > 0 ? 4 : 5;
            wheelAccum_ += wheelAccum_ > 0 ? -120 : 120;
            Event ev = pointer(Ev::Press, e->globalPosition(), e->buttons(), e->modifiers());
            ev.button = b;
            deliver(ev);
            ev.type = Ev::Release;
            deliver(ev);
        }
        e->accept();
    }
    void keyPressEvent(QKeyEvent* e) override { key(e, true); }
    void keyReleaseEvent(QKeyEvent* e) override { key(e, false); }

    // a screen keyboard: its text as keys going down and up.  Behind the cursor there is always one character for it
    // (surroundingText): a keyboard that finds none sends no Backspace
    QVariant inputMethodQuery(Qt::InputMethodQuery q) const override
    {
        switch (q) {
        case Qt::ImReadOnly: return !wantsText(xid_);   // [patched] 0.37.44.00: by itself only at a click in a text field
        case Qt::ImSurroundingText: return QStringLiteral(" ");
        case Qt::ImCursorPosition: case Qt::ImAnchorPosition: return 1;
        default: return QWidget::inputMethodQuery(q);
        }
    }
    void inputMethodEvent(QInputMethodEvent* e) override
    {
        QPointer<TopWidget> self(this);   // a key may close this window
        for (int n = e->replacementLength(); n > 0 && self; --n)
            typed(0xff08, false);         // XK_BackSpace
        const QString text = e->commitString();
        for (qsizetype i = 0; i < text.size() && self; ++i) {
            const char32_t c = text[i].unicode();
            if (c == '\n' || c == '\r')
                typed(0xff0d, false);     // XK_Return
            else if (c == '\t')
                typed(0xff09, false);     // XK_Tab
            else if (c >= 'A' && c <= 'Z')
                typed((unsigned long)(c - 'A' + 'a'), true);
            else if (c >= 0x20 && c <= 0x7e)
                typed((unsigned long)c, std::strchr("~!@#$%^&*()_+{}|:\"<>?", (int)c) != nullptr);
            else if (c >= 0xa0 && c <= 0xff)
                typed((unsigned long)c, false);
            // NOT PORTED YET: other scripts (X's core fonts here are Latin-1)
        }
        if (self)
            e->accept();
    }

public:
    // [patched] 0.37.43.00, requested by Forrest Cowcat: the graphics options over it (graphics_qt.h).
    // Something of a display changed (not the X picture): in a moment, what differs is painted
    void again()
    {
        if (againComing_)
            return;
        againComing_ = true;
        QTimer::singleShot(0, this, [this] {
            againComing_ = false;
            tick();
        });
    }
    void tick()
    {
        if (!surf_ || !isVisible())
            return;
        std::vector<cowkit::graphics::Placed> at;
        const bool laid = lay(at, QRegion());
        if (graphics_) {
            rest(laid, QRegion());
            graphics_->presented(at, false);
        }
    }
    void floating(cowkit::graphics::View* v, bool on, int x, int y)
    {
        if (on)
            graphics()->openFloat(v, x, y);
        else if (graphics_)
            graphics_->closeFloat(v);
        again();
    }
    bool pictureChanged_ = true;   // the X side drew since the last paint

private:
    std::unique_ptr<WindowGraphicsQt> graphics_;
    bool laid_ = false, againComing_ = false;
    WindowGraphicsQt* graphics()
    {
        if (!graphics_)
            graphics_ = std::make_unique<WindowGraphicsQt>(this, [this] {
                if (isVisible())
                    tick();
                else
                    graphics_->hideFloats();
            });
        return graphics_.get();
    }
    // the displays over the X picture, of which region is new; false: there are none
    bool lay(std::vector<cowkit::graphics::Placed>& at, const QRegion& region)
    {
        if (windowType() == Qt::ToolTip)
            return false;   // a menu
        graphicsViews(xid_, at);
        if (at.empty() && !graphics_)
            return false;
        return graphics()->prepare(at, rhiPresenting() ? rhiApiName() : std::string("QPainter"), false, surf_->img, region & rect());
    }
    // what a paint of region leaves over: a display also changed elsewhere, or is gone
    void rest(bool laid, const QRegion& region)
    {
        const QRegion left = ((laid ? graphics_->changed() : laid_ ? QRegion(rect()) : QRegion()) & rect()) - region;
        laid_ = laid;
        if (!left.isEmpty())
            QTimer::singleShot(0, this, [this, left] { update(left); });
    }

    unsigned long xid_;
    int wheelAccum_ = 0;
    QRect told_;   // the place the X side knows

    Event base(Ev t)
    {
        Event ev;
        ev.type = t;
        ev.top = xid_;
        ev.time = timeNow();
        return ev;
    }
    Event pointer(Ev t, QPointF global, Qt::MouseButtons b, Qt::KeyboardModifiers m)
    {
        configured();   // the frame around it may have moved without a word
        Event ev = base(t);
        const QPointF pos = mapFromGlobal(global);
        ev.x = (int)qFloor(pos.x());
        ev.y = (int)qFloor(pos.y());
        ev.rootX = (int)qFloor(global.x());
        ev.rootY = (int)qFloor(global.y());
        ev.state = modState(m) | buttonState(b);
        return ev;
    }
    void motion(QMouseEvent* e)
    {
        Event ev = pointer(Ev::Motion, e->globalPosition(), e->buttons(), e->modifiers());
        deliver(ev);
        e->accept();
    }
    void button(QMouseEvent* e, bool press)
    {
        const int b = e->button() == Qt::LeftButton ? 1 : e->button() == Qt::MiddleButton ? 2 : e->button() == Qt::RightButton ? 3 : 0;
        e->accept();
        if (!b)
            return;
        // X's state is from before the event: a press without its own button, a release with it
        Qt::MouseButtons before = e->buttons();
        if (press) before &= ~e->button(); else before |= e->button();
        Event ev = pointer(press ? Ev::Press : Ev::Release, e->globalPosition(), before, e->modifiers());
        ev.button = b;
        deliver(ev);
    }
    void place(Event& ev)   // a key event's pointer position
    {
        const QPoint gp = QCursor::pos();
        const QPoint lp = mapFromGlobal(gp);
        ev.x = lp.x(); ev.y = lp.y();
        ev.rootX = gp.x(); ev.rootY = gp.y();
    }
    void key(QKeyEvent* e, bool press)
    {
        const unsigned long ks = keysymOf(e);
        if (!ks) {
            e->ignore();
            return;   // NOT PORTED YET: keys with no X keysym here (input methods, other scripts)
        }
        Event ev = base(press ? Ev::KeyDown : Ev::KeyUp);
        place(ev);
        ev.state = modState(e->modifiers()) | buttonState(QApplication::mouseButtons());
        // X's state is from before the event: a modifier key's own bit is not in its press, is in its release
        const unsigned int own = ks == 0xffe1 ? xShiftMask : ks == 0xffe3 ? xControlMask : ks == 0xffe9 ? xMod1Mask : ks == 0xffeb ? xMod4Mask : 0;
        if (press) ev.state &= ~own; else ev.state |= own;
        const QString t = e->text();
        if (t.size() == 1 && t[0].unicode() >= 0xc0 && t[0].unicode() <= 0xde && t[0].unicode() != 0xd7)
            ev.state |= xShiftMask;   // a capital Latin-1 letter
        ev.keysym = ks;
        deliver(ev);
    }
    void typed(unsigned long keysym, bool shift)
    {
        QPointer<TopWidget> self(this);
        Event ev = base(Ev::KeyDown);
        place(ev);
        ev.state = shift ? xShiftMask : 0;
        ev.keysym = keysym;
        deliver(ev);
        if (!self)
            return;
        ev.type = Ev::KeyUp;
        ev.time = timeNow();
        deliver(ev);
    }
};

// on the application: the X pointer grab, and frames that move with an X window in them
class AppWatch : public QObject {
public:
    bool eventFilter(QObject* o, QEvent* e) override
    {
        switch (e->type()) {
        case QEvent::MouseButtonDblClick:   // (as the press it follows: a widget outside X)
        case QEvent::MouseButtonPress:
        case QEvent::MouseButtonRelease:
        case QEvent::MouseMove:
            if (pointerGrabber && o->isWidgetType() &&
                std::find(allTops.begin(), allTops.end(), static_cast<QWidget*>(o)) == allTops.end()) {
                pointerGrabber->grabbed(e);
                e->accept();
                return true;
            }
            return false;
        case QEvent::Move:
            if (o->isWidgetType()) {
                QWidget* w = static_cast<QWidget*>(o);
                const std::vector<TopWidget*> tops = allTops;
                for (TopWidget* t : tops)
                    if (w != t && w->isAncestorOf(t)) {
                        QPointer<TopWidget> later(t);   // after the move has happened
                        QTimer::singleShot(0, qApp, [later] { if (later) later->configured(); });
                    }
            }
            return false;
        default:
            return false;
        }
    }
};

void beforeWidgets()
{
    rhiForWidgets();
}

static void watchApp()
{
    static AppWatch* watch = nullptr;
    if (watch)
        return;
    // [patched] 0.37.43.00: what the backing store can not do (see the top)
    cowkit::graphics::setGpuCapable(false);
    cowkit::graphics::setVsyncCapable(false);
    watch = new AppWatch;
    qApp->installEventFilter(watch);
}

// the frame a desktop has put it in, or none
static QMdiSubWindow* frameOf(QWidget* t)
{
    for (QWidget* w = t->parentWidget(); w; w = w->parentWidget())
        if (QMdiSubWindow* f = qobject_cast<QMdiSubWindow*>(w))
            return f;
    return nullptr;
}

Top newTop(unsigned long xid, int x, int y, int w, int h, bool bypassWm, bool usePosition)
{
    beforeWidgets();
    watchApp();
    TopWidget* t = new TopWidget(xid, bypassWm);
    t->surf_ = static_cast<Surf*>(newSurface(w, h, 24));
    scene::plain(static_cast<Surface>(t->surf_));
    if (usePosition)
        t->setGeometry(x, y, w, h);
    else
        t->resize(w, h);
    return t;
}

void freeTop(Top t)
{
    TopWidget* tw = static_cast<TopWidget*>(t);
    if (tw == pointerGrabber)
        pointerGrabber = nullptr;
    tw->hide();
    if (tw == delivering)
        tw->deleteLater();   // destroyed from its own event (WM_DELETE_WINDOW not taken): after it
    else
        delete tw;
}

Surface topSurface(Top t) { return static_cast<TopWidget*>(t)->surf_; }
void showTop(Top t, bool show) { static_cast<TopWidget*>(t)->setVisible(show); }
void titleColors(bool, uint32_t, uint32_t) {}   // the frames are the desktop's
void setTopTitle(Top t, const char* utf8) { static_cast<TopWidget*>(t)->setWindowTitle(QString::fromUtf8(utf8)); }

void setTopGeometry(Top t, int x, int y, int w, int h)
{
    TopWidget* tw = static_cast<TopWidget*>(t);
    if (tw->isWindow()) {
        tw->setGeometry(x, y, w, h);
        return;
    }
    // in a frame: the frame is moved so that the inside comes to x, y; the size is the window's own (the desktop fits
    // its frame to it)
    const QRect now = tw->place();
    if (now.size() != QSize(w, h))
        tw->resize(w, h);
    if (QMdiSubWindow* f = frameOf(tw))
        if (now.topLeft() != QPoint(x, y) && !f->isMaximized() && !f->isMinimized())
            f->move(f->pos() + QPoint(x, y) - now.topLeft());
}

// [patched] 0.37.43.00, requested by Forrest Cowcat: the graphics options
void graphicsFrame(Top t)
{
    static_cast<TopWidget*>(t)->again();
}
void graphicsFloat(Top t, cowkit::graphics::View* v, bool on, int x, int y)
{
    static_cast<TopWidget*>(t)->floating(v, on, x, y);
}

void raiseTop(Top t) { static_cast<TopWidget*>(t)->raise(); }

void topPosition(Top t, int& x, int& y)
{
    const QPoint p = static_cast<TopWidget*>(t)->place().topLeft();
    x = p.x();
    y = p.y();
}

void updateTop(Top t, const Rect& r)
{
    static_cast<TopWidget*>(t)->pictureChanged_ = true;
    static_cast<TopWidget*>(t)->update(QRect(r.x, r.y, r.w, r.h));
}

void setTopCursor(Top t, int glyph)
{
    TopWidget* tw = static_cast<TopWidget*>(t);
    if (glyph < 0)
        tw->unsetCursor();
    else
        tw->setCursor(QCursor(cursorShapeOf(glyph)));
}

void grabPointer(Top t)
{
    pointerGrabber = static_cast<TopWidget*>(t);
}

void activateTop(Top t)
{
    TopWidget* tw = static_cast<TopWidget*>(t);
    if (!tw->isVisible())
        return;
    if (tw->isWindow())
        tw->activateWindow();
    tw->setFocus(Qt::OtherFocusReason);
}

void setTopMinMax(Top t, int minW, int minH, int maxW, int maxH)
{
    TopWidget* tw = static_cast<TopWidget*>(t);
    tw->setMinimumSize(minW > 0 ? minW : 0, minH > 0 ? minH : 0);
    tw->setMaximumSize(maxW > 0 ? std::min(maxW, QWIDGETSIZE_MAX) : QWIDGETSIZE_MAX,
                       maxH > 0 ? std::min(maxH, QWIDGETSIZE_MAX) : QWIDGETSIZE_MAX);
}

}  // namespace be
}  // namespace cowx11
