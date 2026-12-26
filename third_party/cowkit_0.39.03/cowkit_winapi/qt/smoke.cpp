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
#include <commctrl.h>
#include <QClipboard>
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
HWND clicked{}, wheelTarget{}, capturedBy{}, cancelDestroy{};
int cancelled{}, captureLost{}, showCalls{};

int wheel{}, paints{}, right{};
HWND watchErase{};
int erases{};
bool pendingErase{};
int menuCommands{};
int listChanges{}, listDoubles{};
int buttonNotices{}, labelNotices{}, scrollSteps{}, scrollEnds{};
LRESULT CALLBACK proc(HWND h, UINT m, WPARAM a, LPARAM b) {
    if (m==WM_COMMAND && !b && LOWORD(a)==914) ++menuCommands;
    if (m==WM_VSCROLL && !b) {
        if (LOWORD(a)==SB_LINEUP) ++scrollSteps;
        if (LOWORD(a)==SB_ENDSCROLL) ++scrollEnds;
    }
    if (m==WM_COMMAND && b && HWND(b)==GetDlgItem(h,LOWORD(a))) {
        if (LOWORD(a)==43 && HIWORD(a)==LBN_SELCHANGE) ++listChanges;
        if (LOWORD(a)==43 && HIWORD(a)==LBN_DBLCLK) ++listDoubles;
        if (LOWORD(a)==41 && HIWORD(a)==BN_CLICKED) ++buttonNotices;
        if (LOWORD(a)==42 && HIWORD(a)==STN_CLICKED) ++labelNotices;
    }
    if (m == WM_SHOWWINDOW && a && ++showCalls == 1)
        ShowWindow(h, SW_SHOW);
    if (h == watchErase && m == WM_ERASEBKGND) {
        ++erases;
        return 0;
    }
    if (m == WM_PAINT) {
        PAINTSTRUCT ps{};
        auto d = BeginPaint(h, &ps);
        if (h == watchErase)
            pendingErase = ps.fErase;
        RECT r{};
        GetClientRect(h, &r);
        auto brush = CreateSolidBrush(GetParent(h) ? RGB(0, 60, 120) : RGB(212, 208, 200));
        FillRect(d, &r, brush);
        DeleteObject(brush);
        EndPaint(h, &ps);
        ++paints;
        return 0;
    }
    if(m==WM_CAPTURECHANGED){
        ++captureLost;
        capturedBy=HWND(b);
    }
    if(m==WM_CANCELMODE){
        ++cancelled;
        if(h==cancelDestroy){DestroyWindow(h);return 0;}
    }
    if (m == WM_LBUTTONDOWN)
        clicked = h;
    if (m == WM_RBUTTONDOWN)
        ++right;
    if (m == WM_MOUSEWHEEL){ wheelTarget=h; wheel += short(HIWORD(a));}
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
    CHECK(showCalls == 1);
    ShowWindow(b, SW_SHOW);
    watchErase = a;
    ShowWindow(child, SW_SHOW);
    CHECK(erases == 1);
    CHECK(UpdateWindow(a) && erases == 1 && pendingErase);
    watchErase = nullptr;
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
    RECT beforeChild{0, 0, 3, 3}, afterChild{40, 40, 45, 45};
    InvalidateRect(a, &beforeChild, TRUE);
    InvalidateRect(a, &afterChild, TRUE);
    drain();
    CHECK(sample(10) == blue);
    POINT pair[2] = {{-3, -2}, {10, 11}};
    CHECK(MapWindowPoints(child, a, pair, 2) == MAKELONG(5, 5));
    CHECK(pair[0].x == 2 && pair[0].y == 3 && pair[1].x == 15 && pair[1].y == 16);
    MapWindowPoints(a, HWND_DESKTOP, pair, 2);
    MapWindowPoints(HWND_DESKTOP, child, pair, 2);
    CHECK(pair[0].x == -3 && pair[0].y == -2 && pair[1].x == 10 && pair[1].y == 11);
    SetLastError(0);
    CHECK(!MapWindowPoints(a, a, pair, 2) && !GetLastError());
    std::puts("PASS merged paint and client coordinate mapping");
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
    CHECK(wheel == 120 && wheelTarget==a);
    SetFocus(child);
    CHECK(GetFocus()==child);
    QApplication::sendEvent(wb,&scroll);
    drain();CHECK(wheelTarget==b); // since 0.38.08 the pointer's window, not the focus's: Windows 10's way
    SetCapture(child);
    CHECK(GetCapture()==child);
    drain();
    // Queue two moves before reading either. MSG.pt must preserve each position.
    POINT first{-13,-9},second{11,17};
    CHECK(ClientToScreen(child,&first)&&ClientToScreen(child,&second));
    for(auto point:{first,second}){
        POINT local=point;
        CHECK(ScreenToClient(b,&local));
        QPointF q(local.x,local.y);
        QMouseEvent move(QEvent::MouseMove,q,QPointF(point.x,point.y),Qt::NoButton,Qt::LeftButton,Qt::NoModifier);
        QApplication::sendEvent(wb,&move);
    }
    MSG msg{};POINT latest{};
    CHECK(GetCursorPos(&latest)&&latest.x==second.x&&latest.y==second.y);
    CHECK(PeekMessageW(&msg,child,WM_MOUSEMOVE,WM_MOUSEMOVE,PM_REMOVE));
    CHECK(msg.pt.x==first.x&&msg.pt.y==first.y&&(msg.wParam&MK_LBUTTON));
    CHECK(short(LOWORD(msg.lParam))==-13&&short(HIWORD(msg.lParam))==-9);
    CHECK(PeekMessageW(&msg,child,WM_MOUSEMOVE,WM_MOUSEMOVE,PM_REMOVE));
    CHECK(msg.pt.x==second.x&&msg.pt.y==second.y);
    int prior=captureLost;
    CHECK(SetCapture(b)==child&&GetCapture()==b&&capturedBy==b&&captureLost==prior+1);
    QEvent lost(QEvent::UngrabMouse);QApplication::sendEvent(wb,&lost);
    CHECK(!GetCapture()&&!capturedBy&&captureLost==prior+2);
    SetFocus(child);SetCapture(child);
    int before=cancelled;
    CHECK(!EnableWindow(a,FALSE));
    CHECK(cancelled==before+1&&!GetCapture()&&GetFocus()!=child&&IsWindowEnabled(child));
    SetFocus(child);
    CHECK(GetFocus()!=child);
    CHECK(EnableWindow(a,TRUE)&&IsWindowEnabled(child));
    cancelDestroy=make(a,15,L"D");
    CHECK(cancelDestroy);
    EnableWindow(cancelDestroy,FALSE);
    CHECK(!IsWindow(cancelDestroy));
    SetFocus(a);drain();
    CHECK(GetFocus()==a);
    std::puts("PASS capture transfer, queued coordinates, disable and callback destruction");
    auto toggle=CreateWindowExW(0,L"BUTTON",L"Grid",WS_CHILD|WS_VISIBLE|BS_AUTOCHECKBOX,
                                40,40,75,25,a,HMENU(41),nullptr,nullptr);
    auto caption=CreateWindowExW(0,L"STATIC",L"Time",WS_CHILD|WS_VISIBLE|SS_NOTIFY,
                                 75,75,75,25,a,HMENU(42),nullptr,nullptr);
    CHECK(toggle && caption);
    auto tap = [&](int pos) { click(pos,Qt::LeftButton); };
    tap(50);
    CHECK(buttonNotices==1 && SendMessageW(toggle,BM_GETCHECK,0,0)==BST_CHECKED);
    CHECK(GetFocus()==toggle && !GetCapture());
    tap(85);
    CHECK(labelNotices==1 && GetFocus()==toggle);
    CHECK(DestroyWindow(caption) && DestroyWindow(toggle));
    CHECK(ShowScrollBar(a,SB_VERT,TRUE));
    RECT reduced{};
    CHECK(GetClientRect(a,&reduced));
    int barX=reduced.right+5;
    drain();
    QPointF barPoint(barX,6);
    QMouseEvent pressBar(QEvent::MouseButtonPress,barPoint,wa->mapToGlobal(barPoint),
                         Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);
    QMouseEvent releaseBar(QEvent::MouseButtonRelease,barPoint,wa->mapToGlobal(barPoint),
                           Qt::LeftButton,Qt::NoButton,Qt::NoModifier);
    QApplication::sendEvent(wa,&pressBar);
    QApplication::sendEvent(wa,&releaseBar);
    drain();
    CHECK(scrollSteps==1 && scrollEnds==1 && !GetCapture());
    CHECK(ShowScrollBar(a,SB_VERT,FALSE));
    std::puts("PASS W4a host scrollbar click and end");
    auto lb=CreateWindowExW(0,L"LISTBOX",L"",WS_CHILD|WS_VISIBLE|LBS_NOTIFY|LBS_NOINTEGRALHEIGHT,
                            48,48,100,52,a,HMENU(43),nullptr,nullptr);
    CHECK(lb && SendMessageW(lb,LB_ADDSTRING,0,LPARAM(L"Altair"))==0);
    click(55, Qt::LeftButton);
    CHECK(GetFocus()==lb && listChanges==1 && SendMessageW(lb,LB_GETCURSEL,0,0)==0);
    click(55, Qt::LeftButton);
    CHECK(listDoubles==1 && listChanges==1);
    CHECK(DestroyWindow(lb));
    std::puts("PASS W4b host list click and double click");
    auto bar=CreateMenu();
    CHECK(AppendMenuW(bar,MF_STRING,914,L"Test") && SetMenu(a,bar));
    tap(9);
    CHECK(menuCommands==1);
    clicked=nullptr;
    tap(31);
    CHECK(clicked==child);
    CHECK(SetMenu(a,nullptr) && DestroyMenu(bar));
    std::puts("PASS W5 menu click and child offset");
    // W6: an edit control and a drop-down list under a hand, the phone's keyboard, Qt's clipboard
    auto field = CreateWindowExW(0, L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL, 45, 45, 120, 24, a,
                                 HMENU(51), nullptr, nullptr);
    CHECK(field && !wa->inputMethodQuery(Qt::ImEnabled).toBool());
    tap(55);
    CHECK(GetFocus() == field && !GetCapture() && wa->inputMethodQuery(Qt::ImEnabled).toBool());
    CHECK(wa->inputMethodQuery(Qt::ImCursorRectangle).toRect().top() >= 45);
    auto typed = [&] {
        wchar_t s[80]{};
        GetWindowTextW(field, s, 80);
        return std::wstring(s);
    };
    auto stroke = [&](int key, Qt::KeyboardModifiers m, const QString &t) {
        QKeyEvent down(QEvent::KeyPress, key, m, t), up(QEvent::KeyRelease, key, m);
        QApplication::sendEvent(wa, &down);
        QApplication::sendEvent(wa, &up);
        drain();
    };
    stroke(Qt::Key_H, Qt::NoModifier, "h");
    stroke(Qt::Key_Backspace, Qt::NoModifier, "\b");
    QInputMethodEvent words;
    words.setCommitString(QStringLiteral("Hush 猫"));
    QApplication::sendEvent(wa, &words);
    drain();
    CHECK(typed() == L"Hush 猫");
    stroke(Qt::Key_A, Qt::ControlModifier, "\x01");
    stroke(Qt::Key_X, Qt::ControlModifier, "\x18");
    CHECK(typed().empty() && QGuiApplication::clipboard()->text() == QStringLiteral("Hush 猫"));
    QGuiApplication::clipboard()->setText(QStringLiteral("Vaco"));
    stroke(Qt::Key_V, Qt::ControlModifier, "\x16");
    CHECK(typed() == L"Vaco");
    SendMessageW(field, EM_SETREADONLY, TRUE, 0);
    CHECK(!wa->inputMethodQuery(Qt::ImEnabled).toBool());
    CHECK(DestroyWindow(field));
    auto box = CreateWindowExW(0, L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST, 40, 40, 100, 100, a, HMENU(52),
                               nullptr, nullptr);
    for (auto s : {L"Altair", L"Deneb", L"Vega"})
        SendMessageW(box, CB_ADDSTRING, 0, LPARAM(s));
    RECT shut{};
    GetWindowRect(box, &shut);
    int line = 40 + int(shut.bottom - shut.top) + 30;
    for (int y : {50, line})
        for (auto t : {QEvent::MouseButtonPress, QEvent::MouseButtonRelease}) {
            QMouseEvent e(t, QPointF(60, y), wa->mapToGlobal(QPointF(60, y)), Qt::LeftButton,
                          t == QEvent::MouseButtonPress ? Qt::LeftButton : Qt::NoButton, Qt::NoModifier);
            QApplication::sendEvent(wa, &e);
        }
    drain();
    CHECK(SendMessageW(box, CB_GETCURSEL, 0, 0) == 1 && !SendMessageW(box, CB_GETDROPPEDSTATE, 0, 0) && !GetCapture());
    CHECK(DestroyWindow(box));
    SetFocus(a);
    std::puts("PASS W6 typing, drop-down list, clipboard");
    auto mouse = [&](QEvent::Type t, int px, int py, bool held) {
        QMouseEvent e(t, QPointF(px, py), wa->mapToGlobal(QPointF(px, py)),
                      t == QEvent::MouseMove ? Qt::NoButton : Qt::LeftButton, held ? Qt::LeftButton : Qt::NoButton, Qt::NoModifier);
        QApplication::sendEvent(wa, &e);
        drain();
    };
    auto sweep = [&](int px, int py) { mouse(QEvent::MouseMove, px, py, false); };
    auto hand = [&](int px, int py) {
        mouse(QEvent::MouseButtonPress, px, py, true);
        mouse(QEvent::MouseButtonRelease, px, py, false);
    };
    auto drag = [&](int from, int py, int to) {
        mouse(QEvent::MouseButtonPress, from, py, true);
        mouse(QEvent::MouseMove, to, py, true);
        mouse(QEvent::MouseButtonRelease, to, py, false);
    };
    auto waitFor = [](int ms) {
        for (auto end = GetTickCount64() + uint64_t(ms); GetTickCount64() < end; Sleep(10))
            drain();
    };
    // W7: a list under a hand, its header's edge, a tool tip in a window of its own
    auto table = CreateWindowExW(0, WC_LISTVIEWW, L"", WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SINGLESEL, 40, 40, 150, 100, a,
                                 HMENU(61), nullptr, nullptr);
    CHECK(table);
    SendMessageW(table, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, LVS_EX_FULLROWSELECT | LVS_EX_CHECKBOXES);
    wchar_t star[] = L"Vega";
    LVCOLUMNW column{};
    column.mask = LVCF_WIDTH | LVCF_TEXT;
    column.cx = 90;
    column.pszText = star;
    SendMessageW(table, LVM_INSERTCOLUMNW, 0, LPARAM(&column));
    LVITEMW entry{};
    entry.mask = LVIF_TEXT;
    entry.pszText = star;
    for (int i = 0; i < 30; ++i)
        SendMessageW(table, LVM_INSERTITEMW, 0, LPARAM(&entry));
    RECT cell{};
    SendMessageW(table, LVM_GETITEMRECT, 1, LPARAM(&cell));
    int rowY = 40 + int(cell.top + cell.bottom) / 2;
    hand(100, rowY);
    CHECK(GetFocus() == table && SendMessageW(table, LVM_GETNEXTITEM, WPARAM(-1), LVNI_SELECTED) == 1);
    hand(48, rowY);
    CHECK((SendMessageW(table, LVM_GETITEMSTATE, 1, LVIS_STATEIMAGEMASK) >> 12) == 2 && !GetCapture());
    drag(130, 48, 150);
    CHECK(SendMessageW(table, LVM_GETCOLUMNWIDTH, 0, 0) == 110 && !GetCapture());
    auto tip = CreateWindowExW(WS_EX_TOPMOST, TOOLTIPS_CLASSW, nullptr, WS_POPUP | TTS_ALWAYSTIP, 0, 0, 0, 0, table, nullptr,
                               nullptr, nullptr);
    wchar_t hint[] = L"What is up tonight";
    TOOLINFOW info{};
    info.cbSize = TTTOOLINFOW_V1_SIZE;
    info.uFlags = TTF_IDISHWND | TTF_SUBCLASS;
    info.hwnd = table;
    info.uId = UINT_PTR(table);
    info.lpszText = hint;
    CHECK(SendMessageW(tip, TTM_ADDTOOLW, 0, LPARAM(&info)));
    sweep(110, rowY);
    waitFor(250);
    CHECK(!IsWindowVisible(tip));
    waitFor(500);
    RECT seen{};
    CHECK(IsWindowVisible(tip) && GetWindowRect(tip, &seen) && seen.right - seen.left > 40 && seen.bottom - seen.top > 10);
    CHECK(GetFocus() == table); // it does not take the keyboard
    hand(110, rowY);
    CHECK(!IsWindowVisible(tip));
    CHECK(DestroyWindow(table) && !IsWindow(tip));
    SetFocus(a);
    std::puts("PASS W7 list, header, tool tip");
    // Alt down, then another program: Alt must not stay down here
    SetFocus(a);
    QKeyEvent alt(QEvent::KeyPress, Qt::Key_Alt, Qt::AltModifier);
    QApplication::sendEvent(wa, &alt);
    drain();
    CHECK(GetKeyState(VK_MENU) < 0);
    QFocusEvent away(QEvent::FocusOut), back(QEvent::FocusIn);
    QApplication::sendEvent(wa, &away);
    CHECK(GetKeyState(VK_MENU) == 0);
    QApplication::sendEvent(wa, &back);
    drain();
    SetFocus(a);
    std::puts("PASS W4 host input, checkbox, notifying label and focus");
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
    CHECK(!MapWindowPoints(a, b, pair, 2) && GetLastError() == 1400);
    CHECK(pair[0].x == -3 && pair[1].y == 11);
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
