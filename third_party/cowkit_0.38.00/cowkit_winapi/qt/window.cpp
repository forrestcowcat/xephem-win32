/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * YOURS (cowkit_winapi), requested by Forrest Cowcat. Source-level Win32 subset.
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
#include "../core/drawing.h"
#include <QApplication>
#include <QCloseEvent>
#include <QEventLoop>
#include <QInputMethod>
#include <QMouseEvent>
#include <QPainter>
#include <QPointer>
#include <QTimer>
#include <QWidget>
namespace yours::platform {
namespace {
HWND hit(HWND id, POINT p) {
    auto w = get(id);
    if (!w)
        return nullptr;
    for (auto child : w->children) {
        auto c = get(child);
        if (!c || !(c->style & WS_VISIBLE) || (c->style & WS_DISABLED))
            continue;
        auto r = c->area;
        if (p.x >= r.left && p.x < r.right && p.y >= r.top && p.y < r.bottom)
            return hit(child, {p.x - r.left, p.y - r.top});
    }
    return id;
}
UINT keys(Qt::MouseButtons b, Qt::KeyboardModifiers m) {
    return ((b & Qt::LeftButton) ? MK_LBUTTON : 0) | ((b & Qt::RightButton) ? MK_RBUTTON : 0) |
           ((b & Qt::MiddleButton) ? MK_MBUTTON : 0) | ((m & Qt::ShiftModifier) ? MK_SHIFT : 0) |
           ((m & Qt::ControlModifier) ? MK_CONTROL : 0);
}
UINT vk(int k) {
    if (k >= 32 && k <= 90)
        return k;
    switch (k) {
    case Qt::Key_Enter:
    case Qt::Key_Return:
        return VK_RETURN;
    case Qt::Key_Backspace:
        return 8;
    case Qt::Key_Tab:
        return 9;
    case Qt::Key_Escape:
        return 27;
    case Qt::Key_Left:
        return VK_LEFT;
    case Qt::Key_Right:
        return VK_RIGHT;
    case Qt::Key_Up:
        return VK_UP;
    case Qt::Key_Down:
        return VK_DOWN;
    case Qt::Key_Delete:
        return VK_DELETE;
    case Qt::Key_Home:
        return VK_HOME;
    case Qt::Key_End:
        return VK_END;
    case Qt::Key_Control:
        return VK_CONTROL;
    case Qt::Key_Shift:
        return VK_SHIFT;
    default:
        return 0;
    }
}
class Client final : public QWidget {
  public:
    HWND id;
    bool syncing = false;
    explicit Client(HWND h) : id(h) {
        setObjectName(QStringLiteral("YOURS.client"));
        setFocusPolicy(Qt::StrongFocus);
        setMouseTracking(true);
    }
    HWND target() const { return focused && GetAncestor(focused, GA_ROOT) == id ? focused : id; }
    void input() {
        bool on = GetPropW(target(), L"YOURS.WantsText") != nullptr;
        setAttribute(Qt::WA_InputMethodEnabled, on);
        if (hasFocus()) {
            auto im = QGuiApplication::inputMethod();
            im->update(Qt::ImQueryAll);
            if (on)
                im->show();
            else
                im->hide();
        }
    }
    QVariant inputMethodQuery(Qt::InputMethodQuery q) const override {
        if (q == Qt::ImReadOnly)
            return !testAttribute(Qt::WA_InputMethodEnabled);
        if (q == Qt::ImEnabled)
            return testAttribute(Qt::WA_InputMethodEnabled);
        return QWidget::inputMethodQuery(q);
    }
    void inputMethodEvent(QInputMethodEvent *e) override {
        if (testAttribute(Qt::WA_InputMethodEnabled)) {
            for (auto c : e->commitString().toStdWString())
                PostMessageW(target(), WM_CHAR, c, 1);
            e->accept();
        }
    }
    void paintEvent(QPaintEvent *) override {
        auto s = yours::screen(id);
        if (!s)
            return;
        QPainter p(this);
        p.drawImage(0, 0,
                    QImage(reinterpret_cast<const uchar *>(s->pixels.data()), s->w, s->h, s->w * 4,
                           QImage::Format_RGB32));
    }
    void resizeEvent(QResizeEvent *e) override {
        if (!syncing && get(id) && !e->size().isEmpty())
            SetWindowPos(id, nullptr, 0, 0, width(), height(), SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
    }
    void moveEvent(QMoveEvent *e) override {
        if (!syncing && isWindow() && get(id))
            SetWindowPos(id, nullptr, e->pos().x(), e->pos().y(), 0, 0,
                         SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOREDRAW);
    }
    void closeEvent(QCloseEvent *e) override {
        e->ignore();
        PostMessageW(id, WM_CLOSE, 0, 0);
    }
    void focusInEvent(QFocusEvent *) override {
        SetFocus(target());
        input();
    }
    void focusOutEvent(QFocusEvent *) override {
        if (focused && GetAncestor(focused, GA_ROOT) == id)
            SetFocus(nullptr);
        if (testAttribute(Qt::WA_InputMethodEnabled))
            QGuiApplication::inputMethod()->hide();
    }
    void mouse(QMouseEvent *e, bool down, bool move) {
        auto q = e->position().toPoint();
        POINT p{q.x(), q.y()};
        auto h = captured ? captured : hit(id, p);
        if (!h)
            return;
        ClientToScreen(id, &p);
        ScreenToClient(h, &p);
        UINT m = WM_MOUSEMOVE;
        if (!move) {
            switch (e->button()) {
            case Qt::LeftButton:
                m = WM_LBUTTONDOWN;
                break;
            case Qt::RightButton:
                m = WM_RBUTTONDOWN;
                break;
            case Qt::MiddleButton:
                m = WM_MBUTTONDOWN;
                break;
            default:
                return;
            }
            if (down) {
                SetFocus(h);
                input();
            } else
                ++m;
        }
        PostMessageW(h, m, keys(e->buttons(), e->modifiers()), MAKELPARAM(p.x, p.y));
    }
    void mouseMoveEvent(QMouseEvent *e) override { mouse(e, false, true); }
    void mousePressEvent(QMouseEvent *e) override { mouse(e, true, false); }
    void mouseReleaseEvent(QMouseEvent *e) override { mouse(e, false, false); }
    void wheelEvent(QWheelEvent *e) override {
        auto q = e->position().toPoint();
        POINT p{q.x(), q.y()};
        ClientToScreen(id, &p);
        PostMessageW(target(), WM_MOUSEWHEEL,
                     MAKEWPARAM(keys(e->buttons(), e->modifiers()), e->angleDelta().y()),
                     MAKELPARAM(p.x, p.y));
    }
    void keyPressEvent(QKeyEvent *e) override {
        auto s = e->text().toStdWString();
        if (auto k = vk(e->key()))
            key(target(), WM_KEYDOWN, k, s.size() == 1 ? s.front() : 0);
        else if (s.empty())
            missing("virtual key");
        if (!vk(e->key()) || s.size() > 1)
            for (auto c : s)
                PostMessageW(target(), WM_CHAR, c, 1);
    }
    void keyReleaseEvent(QKeyEvent *e) override {
        if (auto k = vk(e->key()))
            key(target(), WM_KEYUP, k, 0);
    }
};
std::map<HWND, QPointer<Client>> clients;
Client *view(HWND h) {
    auto i = clients.find(GetAncestor(h, GA_ROOT));
    return i == clients.end() ? nullptr : i->second.data();
}
} // namespace
void pump(int ms) {
    boot();
    QCoreApplication::sendPostedEvents(nullptr, QEvent::DeferredDelete);
    QTimer timer;
    timer.setSingleShot(true);
    if (ms > 0)
        timer.start(ms);
    QCoreApplication::processEvents(ms ? QEventLoop::WaitForMoreEvents : QEventLoop::AllEvents);
}
// The existing desktop can move/scroll a frame without moving its client QWidget.
POINT origin(HWND h, POINT fallback) {
    if (auto c = view(h); c && !c->isWindow()) {
        auto p = c->mapToGlobal(QPoint());
        return {p.x(), p.y()};
    }
    return fallback;
}
void present(HWND h) {
    if (auto c = view(h))
        c->update();
}
void capture(HWND h, bool on) {
    if (auto c = view(h)) {
        if (on)
            c->grabMouse();
        else
            c->releaseMouse();
    }
}
void focus(HWND h) {
    if (auto c = view(h)) {
        c->setFocus();
        c->input();
    }
}
void dispose(HWND h) {
    auto it = clients.find(h);
    if (it == clients.end())
        return;
    auto c = it->second;
    clients.erase(it);
    if (c) {
        c->hide();
        c->deleteLater();
    }
}
void sync(HWND h) {
    auto w = get(h);
    if (!w || w->parent || w->message)
        return;
    auto c = view(h);
    if (!(w->style & WS_VISIBLE)) {
        if (c)
            c->hide();
        return;
    }
    boot();
    if (!c) {
        c = new Client(h);
        clients[h] = c;
    }
    if (c->syncing)
        return;
    c->syncing = true;
    auto r = w->area;
    c->setWindowTitle(QString::fromStdWString(w->title));
    c->setEnabled(!(w->style & WS_DISABLED));
    if (c->isWindow())
        c->move(r.left, r.top);
    c->resize(r.right - r.left, r.bottom - r.top);
    c->input();
    if (c->isHidden())
        c->show();
    c->syncing = false;
}
} // namespace yours::platform
