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
#include <QInputMethodEvent>
#include <QMdiArea>
#include <QMdiSubWindow>
#include <QMouseEvent>
#include <QWidget>
#ifdef YOURS_DESKTOP
#include "../../cowkit_originals/android/androidDesktop_qt.h"
#include "../../cowkit_originals/android/androidInput_qt.h"
#include <QMainWindow>
#include <QTemporaryDir>
#include <QTest>
#include <QWindow>
#endif
#define CHECK(x)                                                                                             \
    do {                                                                                                     \
        if (!(x)) {                                                                                          \
            std::fprintf(stderr, "FAIL %d %s\n", __LINE__, #x);                                              \
            return 1;                                                                                        \
        }                                                                                                    \
    } while (false)
namespace {
std::wstring chars;
HWND clicked{};
int wheel{}, paints{}, right{};
LRESULT CALLBACK proc(HWND h, UINT m, WPARAM a, LPARAM b) {
    if (m == WM_PAINT) {
        PAINTSTRUCT ps{};
        auto d = BeginPaint(h, &ps);
        RECT r{};
        GetClientRect(h, &r);
        auto brush = CreateSolidBrush(GetParent(h) ? RGB(0, 60, 120) : RGB(212, 208, 200));
        FillRect(d, &r, brush);
        DeleteObject(brush);
        EndPaint(h, &ps);
        ++paints;
        return 0;
    }
    if (m == WM_LBUTTONDOWN)
        clicked = h;
    if (m == WM_RBUTTONDOWN)
        ++right;
    if (m == WM_MOUSEWHEEL)
        wheel += short(HIWORD(a));
    if (m == WM_CHAR)
        chars += wchar_t(a);
    return DefWindowProcW(h, m, a, b);
}
void drain() {
    MSG m{};
    for (int i = 0; i < 40; ++i)
        if (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&m);
            DispatchMessageW(&m);
        }
}
} // namespace
int main(int, char **) {
#ifdef YOURS_DESKTOP
    QTemporaryDir settings;
    CHECK(settings.isValid());
    qputenv("XDG_CONFIG_HOME", settings.path().toUtf8());
#endif
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = proc;
    wc.lpszClassName = L"Probe";
    CHECK(RegisterClassExW(&wc));
    auto make = [&](HWND p, int x, LPCWSTR s) {
        return CreateWindowExW(0, wc.lpszClassName, s, p ? WS_CHILD : WS_OVERLAPPEDWINDOW, x, x, p ? 30 : 240,
                               p ? 30 : 145, p, nullptr, nullptr, nullptr);
    };
    auto a = make(nullptr, 20, L"A"), b = make(nullptr, 80, L"B"), child = make(a, 5, L"C");
    CHECK(a && b && child);
    SetPropW(a, L"YOURS.WantsText", a);
    ShowWindow(a, SW_SHOW);
    ShowWindow(b, SW_SHOW);
    ShowWindow(child, SW_SHOW);
    drain();
    QWidget *wa = nullptr, *wb = nullptr;
    int count = 0;
    for (auto w : QApplication::allWidgets())
        if (w->objectName() == "YOURS.client") {
            ++count;
            if (w->windowTitle() == "A")
                wa = w;
            else
                wb = w;
        }
    CHECK(count == 2 && wa && wb && paints >= 3);
#ifdef YOURS_DESKTOP
    auto area = cowkit::originals::pAndroidDesktopArea_qt();
    CHECK(area && area->subWindowList().size() == 2 && !wa->isWindow() && !wb->isWindow());
    auto desktop = cowkit::originals::pAndroidDesktop_qt();
    desktop->activateWindow();
    drain();
    auto list = area->subWindowList();
    list[0]->move(10, 10);
    list[1]->move(45, 45);
    drain();
    POINT pt{7, 8};
    auto global = wa->mapToGlobal(QPoint(12, 13));
    CHECK(ClientToScreen(child, &pt) && pt.x == global.x() && pt.y == global.y());
    RECT cr{};
    CHECK(GetWindowRect(child, &cr) && cr.left + 7 == pt.x && cr.top + 8 == pt.y);
    CHECK(ScreenToClient(child, &pt) && pt.x == 7 && pt.y == 8);
    CHECK(list[0]->geometry().intersects(list[1]->geometry()));
    for (auto w : list) {
        area->setActiveSubWindow(w);
        drain();
        CHECK(area->activeSubWindow() == w);
    }
#else
    CHECK(wa->isWindow() && wb->isWindow());
#endif
    auto blue = QColor(0, 60, 120);
    auto sample = [&](int x) {
        auto img = wa->grab().toImage();
        return img.pixelColor(qRound(x * img.devicePixelRatio()), qRound(x * img.devicePixelRatio()));
    };
    CHECK(sample(10) == blue);
    InvalidateRect(a, nullptr, TRUE);
    drain();
    CHECK(sample(10) == blue);
    auto click = [&](int x, Qt::MouseButton btn) {
        QPointF p(x, x);
        QMouseEvent e(QEvent::MouseButtonPress, p, wa->mapToGlobal(p), btn, btn, Qt::NoModifier);
        QApplication::sendEvent(wa, &e);
        QMouseEvent up(QEvent::MouseButtonRelease, p, wa->mapToGlobal(p), btn, Qt::NoButton, Qt::NoModifier);
        QApplication::sendEvent(wa, &up);
        drain();
    };
    click(10, Qt::LeftButton);
    CHECK(clicked == child);
    click(60, Qt::LeftButton);
    CHECK(clicked == a && GetFocus() == a);
    click(60, Qt::RightButton);
    CHECK(right == 1);
    QWheelEvent scroll(QPointF(70, 70), QPointF(70, 70), {}, QPoint(0, 120), Qt::NoButton, Qt::NoModifier,
                       Qt::NoScrollPhase, false);
    QApplication::sendEvent(wa, &scroll);
    drain();
    CHECK(wheel == 120);
    QKeyEvent k(QEvent::KeyPress, Qt::Key_A, Qt::NoModifier, "a");
    QApplication::sendEvent(wa, &k);
    drain();
    QInputMethodEvent im;
    im.setCommitString(QStringLiteral("猫"));
    QApplication::sendEvent(wa, &im);
    drain();
    CHECK(chars == L"a猫");
    auto rgb = QColor(212, 208, 200);
    CHECK(sample(60) == rgb);
    wa->hide();
    drain();
    wa->show();
    drain();
    CHECK(sample(60) == rgb);
    wa->resize(280, 180);
    drain();
    RECT r{};
    GetClientRect(a, &r);
    CHECK(r.right == 280 && r.bottom == 180);
    CHECK(sample(10) == blue);
#ifdef YOURS_DESKTOP
    for (auto frame : list)
        if (frame->isAncestorOf(wa))
            area->setActiveSubWindow(frame);
    desktop->activateWindow();
    drain();
    cowkit::originals::setAndroidTouchpadMode_qt(false);
    auto device = QTest::createTouchDevice();
    auto win = desktop->windowHandle();
    auto frameA = area->activeSubWindow();
    CHECK(frameA && frameA->isAncestorOf(wa));
    auto start = frameA->pos();
    auto title = win->mapFromGlobal(frameA->mapToGlobal(QPoint(65, 12)));
    QTest::touchEvent(win, device).press(0, title, win);
    for (int d : {16, 32, 48})
        QTest::touchEvent(win, device).move(0, title + QPoint(0, d), win);
    QTest::touchEvent(win, device).release(0, title + QPoint(0, 48), win);
    drain();
    CHECK(frameA->pos() != start);
    POINT moved{};
    CHECK(ClientToScreen(a, &moved));
    CHECK(QPoint(moved.x, moved.y) == wa->mapToGlobal(QPoint()));
    CHECK(sample(10) == blue);
    std::puts("PASS title drag + coordinates");
    auto p = win->mapFromGlobal(wa->mapToGlobal(QPoint(65, 65)));
    CHECK(wa->isVisible() && desktop->updatesEnabled());
    clicked = nullptr;
    QTest::touchEvent(win, device).press(0, p, win);
    QTest::touchEvent(win, device).release(0, p, win);
    drain();
    CHECK(clicked == a);
    auto oldRight = right;
    clicked = nullptr;
    QTest::touchEvent(win, device).press(0, p, win);
    QTest::qWait(650);
    QTest::touchEvent(win, device).release(0, p, win);
    drain();
    CHECK(right == oldRight + 1 && !clicked);
    std::puts("PASS direct touch tap + long press");
    cowkit::originals::setAndroidTouchpadMode_qt(true);
    auto oldWheel = wheel;
    QPoint q = p + QPoint(42, 0);
    QTest::touchEvent(win, device).press(0, p, win).press(1, q, win);
    p += QPoint(0, 32);
    q += QPoint(0, 32);
    QTest::touchEvent(win, device).move(0, p, win).move(1, q, win);
    QTest::touchEvent(win, device).release(0, p, win).release(1, q, win);
    drain();
    CHECK(wheel > oldWheel);
    std::puts("PASS touchpad two-finger wheel");

    for (auto frame : area->subWindowList())
        if (frame->isAncestorOf(wb))
            frame->close();
#else
    wb->close();
#endif
    drain();
    CHECK(!IsWindow(b) && IsWindow(a));
#ifdef YOURS_DESKTOP
    CHECK(area->subWindowList().size() == 1);
    frameA->close();
#else
    wa->close();
#endif
    drain();
    CHECK(!IsWindow(a) && !IsWindow(child));
    std::puts("PASS qt_smoke");
    return 0;
}
