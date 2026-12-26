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
#ifdef YOURS_DESKTOP
#include "../../cowkit_originals/android/androidDesktop_qt.h"
#include <QMdiArea>
#include <QMdiSubWindow>
#endif
#include <QApplication>
#include <QClipboard>
#include <QCloseEvent>
#include <QCursor>
#include <QDesktopServices>
#include <QDir>
#include <QFileDialog>
#include <QIcon>
#include <QEventLoop>
#include <QInputMethod>
#include <QMouseEvent>
#include <QPainter>
#include <QPointer>
#include <QScreen>
#include <QSocketNotifier>
#include <QTimer>
#include <QUrl>
#include <QWidget>
namespace yours::platform {
namespace {

UINT keys(Qt::MouseButtons b, Qt::KeyboardModifiers m) {
    return ((b & Qt::LeftButton) ? MK_LBUTTON : 0) | ((b & Qt::RightButton) ? MK_RBUTTON : 0) |
           ((b & Qt::MiddleButton) ? MK_MBUTTON : 0) | ((m & Qt::ShiftModifier) ? MK_SHIFT : 0) |
           ((m & Qt::ControlModifier) ? MK_CONTROL : 0);
}
UINT vk(int k) {
    if (k>=Qt::Key_F1 && k<=Qt::Key_F24) return VK_F1+k-Qt::Key_F1;
    if (k == 32 || (k >= '0' && k <= '9') || (k >= 'A' && k <= 'Z'))
        return k;
    static const char digits[] = ")!@#$%^&*("; // with Shift, an American keyboard's
    for (int i = 0; i < 10; ++i)
        if (k == digits[i])
            return '0' + i;
    switch (k) {
    case Qt::Key_Enter:
    case Qt::Key_Return:
        return VK_RETURN;
    case Qt::Key_Backspace:
        return 8;
    case Qt::Key_Alt: return VK_MENU;
    case Qt::Key_Backtab:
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
    case Qt::Key_Insert:
        return VK_INSERT;
    case Qt::Key_Delete:
        return VK_DELETE;
    case Qt::Key_PageUp:
        return VK_PRIOR;
    case Qt::Key_PageDown:
        return VK_NEXT;
    case Qt::Key_Home:
        return VK_HOME;
    case Qt::Key_End:
        return VK_END;
    case Qt::Key_Control:
        return VK_CONTROL;
    case Qt::Key_Shift:
        return VK_SHIFT;
    case Qt::Key_CapsLock: return VK_CAPITAL;
    case Qt::Key_NumLock: return VK_NUMLOCK;
    case Qt::Key_ScrollLock: return VK_SCROLL;
    case Qt::Key_Pause: return VK_PAUSE;
    case Qt::Key_Minus: case Qt::Key_Underscore: return VK_OEM_MINUS;
    case Qt::Key_Plus: case Qt::Key_Equal: return VK_OEM_PLUS;
    case Qt::Key_Comma: case Qt::Key_Less: return VK_OEM_COMMA;
    case Qt::Key_Period: case Qt::Key_Greater: return VK_OEM_PERIOD;
    case Qt::Key_Slash: case Qt::Key_Question: return VK_OEM_2;
    case Qt::Key_Semicolon: case Qt::Key_Colon: return VK_OEM_1;
    case Qt::Key_Apostrophe: case Qt::Key_QuoteDbl: return VK_OEM_7;
    case Qt::Key_BracketLeft: case Qt::Key_BraceLeft: return VK_OEM_4;
    case Qt::Key_BracketRight: case Qt::Key_BraceRight: return VK_OEM_6;
    case Qt::Key_Backslash: case Qt::Key_Bar: return VK_OEM_5;
    case Qt::Key_QuoteLeft: case Qt::Key_AsciiTilde: return VK_OEM_3;
    default:
        return 0;
    }
}
// Shift_R, Control_R, Alt_R as X11 and Wayland number them; Android's 60, 114, 58
bool right(QKeyEvent *e) {
#ifdef __ANDROID__
    const auto n = e->nativeVirtualKey();
    return n == 60 || n == 114 || n == 58;
#else
    const auto n = e->nativeVirtualKey();
    return n == 0xffe2 || n == 0xffe4 || n == 0xffea;
#endif
}
// with Alt, and F10: the messages for the menu
bool alt(QKeyEvent *e, int k) { return ((e->modifiers() & Qt::AltModifier) && !(e->modifiers() & Qt::ControlModifier)) || k == VK_F10; }
class Client final : public QWidget {
  public:
    HWND id;
    bool syncing = false, whole = false; // whole: over all of the screen
    explicit Client(HWND h) : id(h) {
        setObjectName(QStringLiteral("YOURS.client"));
        setFocusPolicy(Qt::StrongFocus);
        setMouseTracking(true);
        if (get(h) && get(h)->tip) { // as Qt's own tool tips: over the others (the phone's desktop leaves them alone too)
            setWindowFlags(Qt::ToolTip);
            setAttribute(Qt::WA_ShowWithoutActivating);
            setAttribute(Qt::WA_TransparentForMouseEvents);
        }
    }
    // a program may have made another window of its own active that is not to be seen: the keys are for that one
    HWND target() const { return focused && (GetAncestor(focused, GA_ROOT) == id || !reachable(id)) ? focused : id; }
    void input() {
        bool on = wantsText(target());
        // No guesses: each letter is the program's when it is typed, there is nowhere to show unfinished words
        setInputMethodHints(Qt::ImhNoPredictiveText);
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
        RECT r{};
        if (q == Qt::ImCursorRectangle && caretBox(target(), &r)) // what the phone's keyboard must not cover
            return QRect(r.left, r.top + inset(id), 1, r.bottom - r.top);
        return QWidget::inputMethodQuery(q);
    }
    void inputMethodEvent(QInputMethodEvent *e) override {
        if (testAttribute(Qt::WA_InputMethodEnabled) && focused && target()==focused && reachable(focused)) {
            for (auto c : e->commitString().toStdWString())
                PostMessageW(target(), WM_CHAR, c == L'\n' ? 13 : c, 1);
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
        const bool was = std::exchange(bySystem, true);
        if (!syncing && get(id) && !e->size().isEmpty())
            SetWindowPos(id, nullptr, 0, 0, width(), height(), SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
        bySystem = was;
        if (!syncing && isVisible())
            movedByUser(id);
    }
    void moveEvent(QMoveEvent *e) override {
        if (!syncing && isWindow() && get(id))
            SetWindowPos(id, nullptr, e->pos().x(), e->pos().y(), 0, 0,
                         SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE | SWP_NOREDRAW);
        if (!syncing && isVisible())
            movedByUser(id);
    }
    void closeEvent(QCloseEvent *e) override {
        e->ignore();
        PostMessageW(id, WM_CLOSE, 0, 0);
    }
    bool event(QEvent *e)override{
        if(e->type()==QEvent::UngrabMouse && captured && GetAncestor(captured,GA_ROOT)==id)ReleaseCapture();
        return QWidget::event(e);
    }
    void focusInEvent(QFocusEvent *) override {
        SetFocus(target());
        input();
    }
    void focusOutEvent(QFocusEvent *) override {
        releaseKeys();
        if (focused && GetAncestor(focused, GA_ROOT) == id)
            SetFocus(nullptr);
        if (testAttribute(Qt::WA_InputMethodEnabled))
            QGuiApplication::inputMethod()->hide();
    }
    void mouse(QMouseEvent *e, bool down, bool move) {
        auto q = e->position().toPoint();
        POINT p{q.x(), q.y()-inset(id)};
        auto h = captured ? captured : hitChild(id, p);
        if (!h)
            return;
        if(!ClientToScreen(id, &p))return;
        pointerAt(p, id);
        if(!ScreenToClient(h, &p)||!reachable(h))return;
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
                if (acceptsPointerFocus(h)) SetFocus(h);
                input();
            } else
                ++m;
        }
        PostMessageW(h, pointerMessage(h,m,p), keys(e->buttons(), e->modifiers()), MAKELPARAM(p.x, p.y));
    }
    void leaveEvent(QEvent *) override { pointerAway(); }
    void mouseMoveEvent(QMouseEvent *e) override { mouse(e, false, true); }
    void mousePressEvent(QMouseEvent *e) override { mouse(e, true, false); }
    void mouseReleaseEvent(QMouseEvent *e) override { mouse(e, false, false); }
    void wheelEvent(QWheelEvent *e) override {
        auto q = e->position().toPoint();
        POINT p{q.x(), q.y()-inset(id)};
        if(!ClientToScreen(id, &p))return;
        pointerAt(p, id);
        auto dest=wheelTarget(id,p);
        if(!dest)return;
        PostMessageW(dest, WM_MOUSEWHEEL,
                     MAKEWPARAM(keys(e->buttons(), e->modifiers()), e->angleDelta().y()),
                     MAKELPARAM(p.x, p.y));
    }
    bool focusNextPrevChild(bool) override { return false; }
    void keyPressEvent(QKeyEvent *e) override {
        if (auto k = vk(e->key()))
            physicalKey(k, true, right(e)); // GetAsyncKeyState and DirectInput hear of it whoever has the focus
        if(!reachable(target()))return;
        auto s = e->text().toStdWString();
        if (auto k = vk(e->key()))
            key(target(), alt(e, k) ? WM_SYSKEYDOWN : WM_KEYDOWN, k, s.size() == 1 ? s.front() : 0, right(e));
        else if (s.empty())
            missing("virtual key");
        if (!vk(e->key()) || s.size() > 1)
            for (auto c : s)
                PostMessageW(target(), WM_CHAR, c, 1);
    }
    void keyReleaseEvent(QKeyEvent *e) override {
        if (auto k = vk(e->key()))
            physicalKey(k, false, right(e));
        if(!reachable(target()))return;
        if (auto k = vk(e->key()))
            key(target(), alt(e, k) ? WM_SYSKEYUP : WM_KEYUP, k, 0, right(e));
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
    std::vector<std::unique_ptr<QSocketNotifier>> sockets; // they only have to end the wait: WSAAsyncSelect
    if (ms)
        for (int fd : socketFds())
            sockets.push_back(std::make_unique<QSocketNotifier>(fd, QSocketNotifier::Read));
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
namespace { std::map<int, QCursor> made; } // CreateCursor
void cursor(HWND h,int id) {
    if (auto c=view(h)) {
        if (made.count(id)) { c->setCursor(made[id]); return; }
        auto shape=id==32513 ? Qt::IBeamCursor : id==32644 ? Qt::SplitHCursor : id==32645 ? Qt::SplitVCursor : id==32514 ? Qt::WaitCursor : id==32515 ? Qt::CrossCursor :
            id==32646 ? Qt::SizeAllCursor : id==32649 ? Qt::PointingHandCursor :
            id==32651 ? Qt::WhatsThisCursor : id==0 ? Qt::BlankCursor : Qt::ArrowCursor;
        c->setCursor(shape);
    }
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
void wake() {
    if (auto app = QCoreApplication::instance())
        QMetaObject::invokeMethod(app, [] {}, Qt::QueuedConnection); // any thread may
}
void makeCursor(int id, int hotX, int hotY, int w, int h, const std::vector<unsigned char> &seen, const std::vector<unsigned char> &white) {
    boot();
    QImage i(w, h, QImage::Format_ARGB32);
    const size_t row = size_t(w + 7) / 8;
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            auto bit = [&](const std::vector<unsigned char> &v) { return v[size_t(y) * row + size_t(x) / 8] >> (7 - x % 8) & 1; };
            i.setPixel(x, y, bit(seen) ? bit(white) ? 0xffffffffu : 0xff000000u : 0);
        }
    made[id] = QCursor(QPixmap::fromImage(i), hotX, hotY);
}
Answer chooseFile(FileAsk &a, std::wstring &path) {
    boot();
    auto text = [](const std::wstring &s) { return QString::fromStdWString(s); };
    QFileDialog d(view(a.owner) ? view(a.owner)->window() : nullptr, text(a.title));
    d.setAcceptMode(a.save ? QFileDialog::AcceptSave : QFileDialog::AcceptOpen);
    d.setFileMode(a.directory ? QFileDialog::Directory : a.save ? QFileDialog::AnyFile : QFileDialog::ExistingFile);
    d.setOption(QFileDialog::DontConfirmOverwrite, !a.overwrite);
    if (!a.folder.empty())
        d.setDirectory(text(a.folder));
    if (!a.name.empty())
        d.selectFile(text(a.name));
    QStringList list;
    for (auto &f : a.filters) {
        auto name = text(f.first), what = text(f.second);
        if (auto k = name.indexOf('('); k > 0) // Qt puts the patterns there itself
            name.truncate(k);
        list += name.trimmed() + " (" + (what == "*.*" ? QStringLiteral("*") : what.replace(';', ' ')) + ")";
    }
    if (!list.isEmpty()) {
        d.setNameFilters(list);
        d.selectNameFilter(list.at(a.filter));
    }
    if (d.exec() != QDialog::Accepted || d.selectedFiles().isEmpty())
        return Answer::Cancelled;
    a.filter = std::max(0, int(list.indexOf(d.selectedNameFilter())));
    path = d.selectedFiles().constFirst().toStdWString();
    return Answer::Chosen;
}
bool openWith(const std::wstring &what) {
    boot();
    return QDesktopServices::openUrl(QUrl::fromUserInput(QString::fromStdWString(what), QDir::currentPath(), QUrl::AssumeLocalFile));
}
void copyText(const std::wstring &s) {
    boot();
    QGuiApplication::clipboard()->setText(QString::fromStdWString(s));
}
std::wstring pasteText() {
    boot();
    return QGuiApplication::clipboard()->text().toStdWString();
}
void raise(HWND h) {
    if (auto c = view(h)) {
        if (c->isWindow()) {
            if (c->isMinimized())
                c->showNormal();
            c->raise();
            c->activateWindow();
        }
#ifdef YOURS_DESKTOP
        else if (auto area = cowkit::originals::pAndroidDesktopArea_qt())
            for (auto frame : area->subWindowList())
                if (frame->isAncestorOf(c))
                    area->setActiveSubWindow(frame);
#endif
    }
}
void beep() {
    boot();
    QApplication::beep();
}
void setWindowState(HWND h, int state) {
    if (auto c = view(h); c && c->isWindow())
        state == 1 ? c->showMinimized() : state == 2 ? c->showMaximized() : c->showNormal();
}
void setIcon(HWND h, int w, int tall, const uint32_t *px) {
    if (auto c = view(h))
        c->setWindowIcon(QIcon(QPixmap::fromImage(QImage(reinterpret_cast<const uchar *>(px), w, tall, w * 4, QImage::Format_ARGB32).copy())));
}
RECT screenArea() {
    boot();
#ifdef YOURS_DESKTOP
    return workArea(nullptr); // the desktop is the programs' screen
#endif
    auto s = QGuiApplication::primaryScreen();
    auto g = s ? s->geometry() : QRect(0, 0, 1024, 768);
    return {g.left(), g.top(), g.left() + g.width(), g.top() + g.height()};
}
int refreshRate() {
    boot();
    auto s = QGuiApplication::primaryScreen();
    return s ? std::max(1, int(s->refreshRate() + 0.5)) : 60;
}
int windowState(HWND h) {
    auto c = view(h);
    return !c ? 0 : c->isMinimized() ? 1 : c->isMaximized() ? 2 : 0;
}
RECT workArea(HWND h) {
    boot();
#ifdef YOURS_DESKTOP
    // The windows live on it, not on the screen; before it has been laid out its size says nothing
    if (auto area = cowkit::originals::pAndroidDesktopArea_qt(); area && area->isVisible() && area->width() >= 200) {
        auto p = area->mapToGlobal(QPoint());
        return {p.x(), p.y(), p.x() + area->width(), p.y() + area->height()};
    }
#endif
    auto c = view(h);
    auto screen = c && c->screen() ? c->screen() : QGuiApplication::primaryScreen();
    auto r = screen->availableGeometry();
    return {r.left(), r.top(), r.left() + r.width(), r.top() + r.height()};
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
    if (c->isWindow()) {
        auto least = leastSize(h);
        const bool fixed = (w->style & WS_CAPTION) == WS_CAPTION && !(w->style & (WS_THICKFRAME | WS_MAXIMIZEBOX | WS_MAXIMIZE));
        c->setMaximumSize(fixed ? int(r.right - r.left) : QWIDGETSIZE_MAX, fixed ? int(r.bottom - r.top) : QWIDGETSIZE_MAX);
        c->setMinimumSize(fixed ? int(r.right - r.left) : least.x, fixed ? int(r.bottom - r.top) : least.y);
        c->move(r.left, r.top);
    }
    if (c->isWindow() && c->windowType() != Qt::ToolTip) { // a program's full screen: no title, over all of the screen
        const auto screenful = screenArea();
        const bool all = (w->style & WS_POPUP) && !(w->style & WS_CAPTION) && EqualRect(&r, &screenful);
        if (all != c->isFullScreen() && (all || c->whole)) {
            c->whole = all;
            c->setWindowState(all ? Qt::WindowFullScreen : Qt::WindowNoState);
        }
    }
    c->resize(r.right - r.left, r.bottom - r.top);
    c->input();
    if (c->isHidden())
        c->show();
    c->syncing = false;
}
} // namespace yours::platform
#include "../include/yours.h"
YoursReport yoursReport() { return {"Qt", 0}; }
