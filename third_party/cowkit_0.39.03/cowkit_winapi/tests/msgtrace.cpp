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
#include <cstdio>
#include <cstdlib>
#include <map>
#include <cstring>
#include <vector>
#include <windows.h>
// clang-format off
#include <uxtheme.h>
// clang-format on
#define CHECK(x)                                                                                             \
    do {                                                                                                     \
        if (!(x)) {                                                                                          \
            std::fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #x);                                        \
            std::exit(1);                                                                                    \
        }                                                                                                    \
    } while (0)
static int level, creating;
static std::map<HWND, int> ids;
static std::vector<int> death;
static RECT dirty;
static bool timerCalled = false;
static bool transitions = false;
static int timerEvents = 0;
static void CALLBACK tick(HWND, UINT, UINT_PTR, DWORD) { timerCalled = true; }
static LRESULT CALLBACK proc(HWND h, UINT m, WPARAM a, LPARAM b) {
    if (m == WM_NCCREATE)
        ids[h] = creating;
    int id = ids[h];
    const char *label = nullptr;
    switch (m) {
#define EVENT(n)                                                                                             \
    case n:                                                                                                  \
        label = #n;                                                                                          \
        break
        EVENT(WM_NCCREATE);
        EVENT(WM_NCCALCSIZE);
        EVENT(WM_CREATE);
        EVENT(WM_SHOWWINDOW);
        EVENT(WM_WINDOWPOSCHANGING);
        EVENT(WM_WINDOWPOSCHANGED);
        EVENT(WM_MOVE);
        EVENT(WM_SIZE);
        EVENT(WM_DESTROY);
        EVENT(WM_NCDESTROY);
        EVENT(WM_KILLFOCUS);
        EVENT(WM_SETFOCUS);
        EVENT(WM_CAPTURECHANGED);
        EVENT(WM_ENABLE);
        EVENT(WM_CANCELMODE);
        EVENT(WM_PAINT);
        EVENT(WM_ERASEBKGND);
        EVENT(WM_TIMER);
        EVENT(WM_APP);
        EVENT(WM_APP + 1);
        EVENT(WM_APP + 2);
    }
    if (!transitions && (m == WM_ENABLE || m == WM_CANCELMODE))
        label = nullptr;
    if (label) {
        long long w = static_cast<long long>(a), l = static_cast<long long>(b);
        if (m == WM_NCCREATE || m == WM_CREATE || m == WM_NCCALCSIZE || m == WM_TIMER)
            l = 0;
        if (m == WM_WINDOWPOSCHANGED || m == WM_WINDOWPOSCHANGING)
            l = reinterpret_cast<WINDOWPOS *>(b)->flags;
        if (m == WM_SETFOCUS || m == WM_KILLFOCUS)
            w = ids[HWND(a)];
        if (m == WM_CAPTURECHANGED)
            l = ids[HWND(b)];
        if (m == WM_ERASEBKGND)
            w = 0;
        std::printf("%d W%d %s %lld %lld\n", level, id, label, w, l);
    }
    struct Scope {
        Scope() { ++level; }
        ~Scope() { --level; }
    } scope;
    if (m == WM_NCCREATE && id == 3)
        return FALSE;
    if (m == WM_CREATE && id == 4)
        return -1;
    if (m == WM_APP)
        return SendMessageW(h, WM_APP + 1, 1, 2);
    if (m == WM_APP + 1)
        return 42;
    if (m == WM_APP + 2) {
        DestroyWindow(h);
        return 0;
    }
    if (m == WM_TIMER)
        ++timerEvents;
    if (m == WM_PAINT) {
        PAINTSTRUCT ps{};
        CHECK(BeginPaint(h, &ps));
        if (id == 2)
            dirty = ps.rcPaint;
        EndPaint(h, &ps);
        return 0;
    }
    if (m == WM_DESTROY || m == WM_NCDESTROY)
        death.push_back(m == WM_DESTROY ? id : -id);
    return DefWindowProcW(h, m, a, b);
}
// Keep the W1 sequence unchanged. This second run probes the window tree
// and queued messages using only application-defined window classes.
static int exercise(HWND parent, HWND child, HWND sibling) {
    CHECK(parent && child && sibling);
    SetWindowLongPtrW(child, GWLP_ID, 101);
    SetWindowLongPtrW(sibling, GWLP_ID, 102);
    CHECK(GetDlgItem(parent, 101) == child && GetDlgItem(parent, 102) == sibling);
    CHECK(!GetDlgItem(child, 102));
    ShowWindow(parent, SW_SHOW);
    ShowWindow(child, SW_SHOW);
    ShowWindow(sibling, SW_SHOW);
    SetFocus(child);
    CHECK(GetFocus() == child);
    SetCapture(child);
    CHECK(SetCapture(sibling) == child && GetCapture() == sibling);
    CHECK(ReleaseCapture());
    CHECK(!EnableWindow(child, FALSE));
    CHECK(!IsWindowEnabled(child));
    CHECK(EnableWindow(child, TRUE));
    CHECK(IsWindowEnabled(child));
    SetFocus(sibling);
    CHECK(GetFocus() == sibling);
    CHECK(PostMessageW(sibling, WM_APP + 1, 22, 23));
    CHECK(PostMessageW(child, WM_APP + 1, 11, 12));
    MSG m{};
    CHECK(PeekMessageW(&m, child, WM_APP, WM_APP + 2, PM_REMOVE) && m.hwnd == child);
    DispatchMessageW(&m);
    CHECK(PeekMessageW(&m, parent, WM_APP, WM_APP + 2, PM_REMOVE) && m.hwnd == sibling);
    DispatchMessageW(&m);
    // Replacing the same ID must also replace the callback. Killing a timer
    // must not retract a WM_TIMER already materialized by PM_NOREMOVE.
    CHECK(SetTimer(parent, 93, 60000, tick));
    CHECK(SetTimer(parent, 93, 10, nullptr));
    DWORD start = GetTickCount();
    while (!PeekMessageW(&m, parent, WM_TIMER, WM_TIMER, PM_NOREMOVE)) {
        CHECK(GetTickCount() - start < 3000);
        Sleep(1);
    }
    CHECK(m.hwnd == parent && m.wParam == 93 && !m.lParam);
    CHECK(KillTimer(parent, 93));
    CHECK(PeekMessageW(&m, parent, WM_TIMER, WM_TIMER, PM_REMOVE));
    DispatchMessageW(&m);
    CHECK(timerEvents == 1 && !timerCalled);
    CHECK(!PeekMessageW(&m, parent, WM_TIMER, WM_TIMER, PM_REMOVE));
    CHECK(DestroyWindow(sibling));
    CHECK(!GetDlgItem(parent, 102) && GetDlgItem(parent, 101) == child);
    CHECK(DestroyWindow(parent) && !IsWindow(child));
    std::puts("PASS msgtrace");
    return 0;
}
int main(int argc, char **argv) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    transitions = argc == 2 && !std::strcmp(argv[1], "--transitions");
    if (argc != 1 && !transitions)
        return 2;
    WNDCLASSEXW c{};
    c.cbSize = sizeof c;
    c.lpszClassName = L"YoursTrace";
    c.hInstance = GetModuleHandleW(nullptr);
    c.lpfnWndProc = proc;
    CHECK(RegisterClassExW(&c));
    auto make = [&](int i, HWND p = nullptr) {
        creating = i;
        auto h = CreateWindowExW(0, c.lpszClassName, L"Test", p ? WS_CHILD : WS_OVERLAPPEDWINDOW, 15, 22, 320,
                                 200, p, nullptr, c.hInstance, nullptr);
#ifdef _WIN32
        if (h)
            SetWindowTheme(h, L"", L"");
#endif
        return h;
    };
    if (transitions) {
        auto parent = make(1);
        auto child = make(2, parent);
        auto sibling = make(6, parent);
        return exercise(parent, child, sibling);
    }
    CHECK(!make(3));
    CHECK(!make(4));
    auto tmp = make(5);
    CHECK(tmp);
    SendMessageW(tmp, WM_APP + 2, 0, 0);
    CHECK(!IsWindow(tmp));
    death.clear();
    auto h = make(1);
    auto k = make(2, h);
    CHECK(h && k && IsChild(h, k) && GetParent(k) == h && !IsWindow(tmp));
    CHECK(SetPropW(h, L"child", k) && GetPropW(h, L"child") == k && RemovePropW(h, L"child") == k);
    ShowWindow(h, SW_SHOW);
    ShowWindow(k, SW_SHOW);
    UpdateWindow(h);
    UpdateWindow(k);
    CHECK(SetWindowPos(k, nullptr, 5, 6, 60, 50, SWP_NOZORDER | SWP_NOACTIVATE));
    // Drain the parent first. A pending parent repaint can defer child painting.
    UpdateWindow(h);
    UpdateWindow(k);
    SetFocus(k);
    CHECK(GetFocus() == k);
    SetCapture(k);
    CHECK(GetCapture() == k);
    ReleaseCapture();
    CHECK(PostMessageW(h, WM_APP + 1, 7, 9));
    CHECK(SendMessageW(h, WM_APP, 0, 0) == 42);
    MSG m{};
    CHECK(PeekMessageW(&m, h, WM_APP, WM_APP + 2, PM_NOREMOVE) && m.wParam == 7);
    CHECK(GetMessageW(&m, h, WM_APP, WM_APP + 2) == 1 && m.wParam == 7);
    DispatchMessageW(&m);
    RECT a{1, 2, 10, 15}, b{4, 5, 40, 41};
    std::fprintf(stderr, "stage: child invalidation\n");
    UpdateWindow(h);
    UpdateWindow(k);
    dirty = {};
    CHECK(InvalidateRect(k, &a, FALSE));
    CHECK(InvalidateRect(k, &b, FALSE));
    auto dispatchUntil = [&](HWND target, UINT message) {
        DWORD start = GetTickCount();
        while (GetTickCount() - start < 3000) {
            if (!PeekMessageW(&m, nullptr, message, message, PM_REMOVE)) {
                Sleep(1);
                continue;
            }
            CHECK(m.message == message);
            DispatchMessageW(&m);
            if (m.hwnd == target)
                return true;
        }
        std::fprintf(stderr, "timeout: W%d message=%u after 3000 ms\n", ids[target], message);
        return false;
    };
    CHECK(dispatchUntil(k, WM_PAINT));
    std::fprintf(stderr, "child rect: %d %d %d %d\n", int(dirty.left), int(dirty.top),
                 int(dirty.right), int(dirty.bottom));
    CHECK(dirty.left == 1 && dirty.top == 2 && dirty.right == 40 && dirty.bottom == 41);
    CHECK(SetTimer(h, 91, 10, tick));
    CHECK(dispatchUntil(h, WM_TIMER));
    CHECK(timerCalled && KillTimer(h, 91));
    CHECK(DestroyWindow(h));
    CHECK((death == std::vector<int>{1, 2, -2, -1}));
    CHECK(!IsWindow(k));
    PostQuitMessage(17);
    // A thread message posted after the quit request must still be drained.
    constexpr UINT marker = WM_APP + 37;
    CHECK(PostMessageW(nullptr, marker, 37, 0));
    bool drained = false;
    const DWORD start = GetTickCount();
    unsigned count = 0;
    for (;;) {
        CHECK(GetTickCount() - start < 3000);
        if (!PeekMessageW(&m, nullptr, 0, 0, PM_NOREMOVE)) {
            Sleep(1);
            continue;
        }
        const int rc = GetMessageW(&m, nullptr, 0, 0);
        CHECK(rc != -1);
        if (!rc) {
            if (m.message != WM_QUIT || m.wParam != 17 || !drained) {
                std::fprintf(stderr, "FAIL quit: message=%u code=%llu marker=%d\n", m.message,
                             static_cast<unsigned long long>(m.wParam), int(drained));
                return 1;
            }
            std::fprintf(stderr, "quit: code=17 drained=%u marker=ok\n", count);
            break;
        }
        if (++count <= 16)
            std::fprintf(stderr, "drain: message=%u\n", m.message);
        if (!m.hwnd && m.message == marker && m.wParam == 37)
            drained = true;
        else
            DispatchMessageW(&m);
    }
    std::puts("PASS msgtrace");
    return 0;
}
