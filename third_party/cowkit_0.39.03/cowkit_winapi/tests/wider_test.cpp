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
// CowKit 0.38.08: threads and messages from them, events, WSAAsyncSelect, DIBs, paths, the hook after a message, the order
// of children, bars at a window's edge as WM_NC messages, the smallest size, the status bar, Windows' own answers for all
// of them (the same file runs on Windows).
#ifdef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#endif
#include <windows.h>
#include <commctrl.h>
#ifndef _WIN32
#include <winsock2.h>
#include <ws2tcpip.h>
#endif
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cwchar>
#include <string>
#include <vector>
#define CHECK(x)                                                                                             \
    do {                                                                                                     \
        if (!(x)) {                                                                                          \
            std::fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #x);                                        \
            return 1;                                                                                        \
        }                                                                                                    \
    } while (0)
static std::string seen;
static int fromThread, order_, hookCount;
static UINT netEvent;
static int wheels;
static int netAccept, netRead, netClose, netConnect;
static SOCKET lastSocket;
static bool eatHit;
static LRESULT CALLBACK host(HWND h, UINT m, WPARAM a, LPARAM b) {
    char t[80];
    switch (m) {
    case WM_APP + 1:
        if (int(a) == order_)
            ++order_;
        fromThread += int(b);
        return 0;
    case WM_APP + 2:
        ++*(WSAGETSELECTEVENT(b) == FD_ACCEPT ? &netAccept : WSAGETSELECTEVENT(b) == FD_READ ? &netRead :
            WSAGETSELECTEVENT(b) == FD_CLOSE ? &netClose : &netConnect);
        netEvent = WSAGETSELECTERROR(b);
        lastSocket = SOCKET(a);
        return 0;
    case WM_NCHITTEST:
        if (eatHit)
            return HTCLIENT;
        break;
    case WM_NCMOUSEMOVE: case WM_NCLBUTTONDOWN: case WM_LBUTTONDOWN:
        std::snprintf(t, sizeof t, "%s%d ", m == WM_NCMOUSEMOVE ? "ncmove" : m == WM_LBUTTONDOWN ? "down" : "ncdown", int(m == WM_LBUTTONDOWN ? 0 : a));
        seen += t;
        if (m == WM_NCLBUTTONDOWN)
            return 0; // no drag of our own in a test
        break;
    case WM_MOUSEWHEEL:
        wheels += short(HIWORD(a));
        return 0;
    case WM_STYLECHANGED:
        seen += a == WPARAM(GWL_STYLE) ? "style " : "exstyle ";
        break;
    case WM_CONTEXTMENU:
        std::snprintf(t, sizeof t, "context%d,%d ", int(short(LOWORD(b))), int(short(HIWORD(b))));
        seen += t;
        return 0;
    case WM_GETMINMAXINFO:
        reinterpret_cast<MINMAXINFO *>(b)->ptMinTrackSize = {300, 200};
        return 0;
    }
    return DefWindowProcW(h, m, a, b);
}
static DWORD WINAPI worker(LPVOID p) {
    for (int i = 0; i < 1000; ++i)
        PostMessageW(HWND(p), WM_APP + 1, WPARAM(i), 1);
    return 77;
}
static DWORD WINAPI waiter(LPVOID p) {
    auto e = static_cast<HANDLE *>(p);
    auto r = WaitForMultipleObjects(2, e, FALSE, 5000);
    SetEvent(e[2]);
    return r;
}
static LRESULT CALLBACK after(int code, WPARAM a, LPARAM b) {
    auto p = reinterpret_cast<CWPRETSTRUCT *>(b);
    if (code >= 0 && p->message == WM_APP + 1)
        hookCount += 1 + int(p->wParam) * 0;
    return CallNextHookEx(nullptr, code, a, b);
}
static void pump(int ms, bool (*done)()) {
    const DWORD t = GetTickCount();
    MSG m;
    while (!done() && GetTickCount() - t < DWORD(ms)) {
        while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&m);
            DispatchMessageW(&m);
        }
        Sleep(2);
    }
}
int main(int, char **) {
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof wc;
    wc.lpszClassName = L"YoursWiderTest";
    wc.lpfnWndProc = host;
    wc.hInstance = GetModuleHandleW(nullptr);
    CHECK(RegisterClassExW(&wc));
    auto top = CreateWindowExW(0, wc.lpszClassName, L"0.38.08", WS_OVERLAPPEDWINDOW, 60, 60, 420, 320, nullptr, nullptr, wc.hInstance, nullptr);
    CHECK(top);
    ShowWindow(top, SW_SHOW);
    UpdateWindow(top);

    // ---- threads
    DWORD id = 0, code = 0;
    auto hook = SetWindowsHookExW(WH_CALLWNDPROCRET, after, nullptr, GetCurrentThreadId());
    CHECK(hook);
    auto t = CreateThread(nullptr, 0, worker, top, 0, &id);
    CHECK(t);
    pump(5000, [] { return fromThread == 1000; });
    CHECK(fromThread == 1000 && order_ == 1000);
    CHECK(WaitForSingleObject(t, 5000) == WAIT_OBJECT_0 && GetExitCodeThread(t, &code) && code == 77 && CloseHandle(t));
    SendMessageW(top, WM_APP + 1, 0, 0); // the hook hears of sent ones only
    CHECK(hookCount == 1 && UnhookWindowsHookEx(hook));
    SendMessageW(top, WM_APP + 1, 0, 0);
    CHECK(hookCount == 1);
    auto e = CreateEventW(nullptr, FALSE, FALSE, nullptr), f = CreateEventW(nullptr, TRUE, TRUE, nullptr);
    CHECK(WaitForSingleObject(e, 20) == WAIT_TIMEOUT && SetEvent(e) && WaitForSingleObject(e, 0) == WAIT_OBJECT_0);
    CHECK(WaitForSingleObject(e, 0) == WAIT_TIMEOUT); // it resets itself
    CHECK(WaitForSingleObject(f, 0) == WAIT_OBJECT_0 && WaitForSingleObject(f, 0) == WAIT_OBJECT_0 && ResetEvent(f));
    HANDLE three[3]{e, f, CreateEventW(nullptr, TRUE, FALSE, nullptr)};
    t = CreateThread(nullptr, 0, waiter, three, 0, nullptr);
    Sleep(20);
    SetEvent(f);
    CHECK(WaitForSingleObject(three[2], 5000) == WAIT_OBJECT_0 && WaitForSingleObject(t, 5000) == WAIT_OBJECT_0);
    CHECK(GetExitCodeThread(t, &code) && code == WAIT_OBJECT_0 + 1);
    CloseHandle(t);
    for (auto h : three)
        CloseHandle(h);
    std::puts("threads OK");

    // ---- sockets as messages
    WSADATA wsa;
    CHECK(!WSAStartup(MAKEWORD(2, 2), &wsa));
    auto l = socket(AF_INET, SOCK_STREAM, 0);
    sockaddr_in at{};
    at.sin_family = AF_INET;
    at.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    CHECK(!bind(l, reinterpret_cast<sockaddr *>(&at), sizeof at) && !listen(l, 4));
    socklen_t size = sizeof at;
    CHECK(!getsockname(l, reinterpret_cast<sockaddr *>(&at), &size));
    CHECK(!WSAAsyncSelect(l, top, WM_APP + 2, FD_ACCEPT));
    auto c = socket(AF_INET, SOCK_STREAM, 0);
    CHECK(!connect(c, reinterpret_cast<sockaddr *>(&at), sizeof at));
    pump(3000, [] { return netAccept > 0; });
    CHECK(netAccept == 1 && lastSocket == SOCKET(l) && !netEvent);
    auto s = accept(l, nullptr, nullptr);
    CHECK(s != INVALID_SOCKET && !WSAAsyncSelect(s, top, WM_APP + 2, FD_READ | FD_CLOSE));
    CHECK(send(c, "RA:1\n", 5, 0) == 5);
    pump(3000, [] { return netRead > 0; });
    char buf[20]{};
    CHECK(netRead == 1 && lastSocket == SOCKET(s) && recv(s, buf, 20, 0) == 5 && !std::strcmp(buf, "RA:1\n"));
    CHECK(send(c, "Dec:2", 5, 0) == 5);
    pump(3000, [] { return netRead > 1; });
    CHECK(netRead == 2 && recv(s, buf, 20, 0) == 5);
    closesocket(c);
    pump(3000, [] { return netClose > 0; });
    CHECK(netClose == 1);
    WSAAsyncSelect(s, top, 0, 0);
    closesocket(s);
    closesocket(l);
    std::puts("sockets OK");

    // ---- DIBs
    auto child = CreateWindowExW(0, L"Static", L"", WS_CHILD | WS_VISIBLE, 0, 0, 60, 60, top, nullptr, nullptr, nullptr);
    UpdateWindow(child);
    auto screen = GetDC(child);
    BITMAPINFO bi{};
    bi.bmiHeader.biSize = sizeof bi.bmiHeader;
    bi.bmiHeader.biWidth = 40;
    bi.bmiHeader.biHeight = 40;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    void *own = nullptr;
    auto image = CreateDIBSection(nullptr, &bi, DIB_RGB_COLORS, &own, nullptr, 0);
    auto dc = CreateCompatibleDC(nullptr);
    auto was = SelectObject(dc, image);
    uint32_t px[16];
    for (int i = 0; i < 16; ++i)
        px[i] = 0x102000u + uint32_t(i);
    auto blue = [](HDC d, int x, int y) { return int(GetBValue(GetPixel(d, x, y))); };
    for (auto d : {dc, screen}) {
        bi.bmiHeader.biWidth = 4;
        bi.bmiHeader.biHeight = -4;
        CHECK(SetDIBitsToDevice(d, 2, 3, 4, 4, 0, 0, 0, 4, px, &bi, DIB_RGB_COLORS) == 4);
        CHECK(blue(d, 2, 3) == 0 && blue(d, 5, 3) == 3 && blue(d, 2, 6) == 12 && blue(d, 5, 6) == 15 && GetRValue(GetPixel(d, 2, 3)) == 0x10);
        CHECK(StretchDIBits(d, 10, 10, 8, 8, 0, 0, 4, 4, px, &bi, DIB_RGB_COLORS, SRCCOPY));
        CHECK(blue(d, 10, 10) == 0 && blue(d, 17, 10) == 3 && blue(d, 17, 17) == 15 && blue(d, 12, 14) == 9);
        bi.bmiHeader.biHeight = 4; // rows from the bottom up
        CHECK(SetDIBitsToDevice(d, 20, 3, 4, 4, 0, 0, 0, 4, px, &bi, DIB_RGB_COLORS) == 4);
        CHECK(blue(d, 20, 3) == 12 && blue(d, 23, 6) == 3);
        CHECK(StretchDIBits(d, 20, 20, 2, 2, 1, 1, 2, 2, px, &bi, DIB_RGB_COLORS, SRCCOPY));
        CHECK(blue(d, 20, 20) == 9 && blue(d, 21, 21) == 6);
    }
    std::puts("DIBs OK");

    // ---- paths
    RECT all{0, 0, 40, 40};
    FillRect(dc, &all, HBRUSH(GetStockObject(WHITE_BRUSH)));
    auto red = CreateSolidBrush(0xff);
    auto oldBrush = SelectObject(dc, red);
    CHECK(BeginPath(dc) && MoveToEx(dc, 5, 5, nullptr) && LineTo(dc, 35, 5) && LineTo(dc, 35, 35) && LineTo(dc, 5, 35) && CloseFigure(dc));
    MoveToEx(dc, 12, 12, nullptr);
    LineTo(dc, 28, 12);
    LineTo(dc, 28, 28);
    LineTo(dc, 12, 28);
    CloseFigure(dc);
    CHECK(EndPath(dc) && GetPixel(dc, 5, 5) == 0xffffff);
    SetPolyFillMode(dc, ALTERNATE);
    CHECK(FillPath(dc) && GetPixel(dc, 8, 8) == 0xff && GetPixel(dc, 20, 20) == 0xffffff && GetPixel(dc, 2, 2) == 0xffffff);
    CHECK(!FillPath(dc)); // it was used up
    SelectObject(dc, oldBrush);
    DeleteObject(red);
    SelectObject(dc, was);
    DeleteDC(dc);
    DeleteObject(image);
    ReleaseDC(child, screen);
    std::puts("paths OK");

    // ---- which child is above
    auto low = CreateWindowExW(0, L"Button", L"box", WS_CHILD | WS_VISIBLE | BS_GROUPBOX, 0, 0, 60, 60, top, nullptr, nullptr, nullptr);
    CHECK(GetWindow(top, GW_CHILD) == child && GetWindow(child, GW_HWNDNEXT) == low && GetWindow(low, GW_HWNDPREV) == child);
    CHECK(SetWindowPos(low, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE) && GetWindow(top, GW_CHILD) == low);
    CHECK(SetWindowPos(low, child, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE) && GetWindow(top, GW_CHILD) == child);

    // ---- bars at the edge
    auto bars = CreateWindowExW(0, wc.lpszClassName, L"", WS_CHILD | WS_VISIBLE | WS_VSCROLL | WS_HSCROLL, 80, 20, 120, 100, top, nullptr, wc.hInstance, nullptr);
    SCROLLINFO si{sizeof si, SIF_ALL, 0, 99, 10, 20, 0};
    SetScrollInfo(bars, SB_VERT, &si, TRUE);
    SetScrollInfo(bars, SB_HORZ, &si, TRUE);
    SCROLLBARINFO b{};
    b.cbSize = sizeof b;
    RECT w{};
    GetWindowRect(bars, &w);
    CHECK(GetScrollBarInfo(bars, OBJID_VSCROLL, &b) && b.rcScrollBar.right == w.right && b.rcScrollBar.top == w.top && !b.rgstate[0]);
    CHECK(std::abs(int(b.rcScrollBar.bottom - b.rcScrollBar.top) - 100 + GetSystemMetrics(SM_CYHSCROLL)) <= 1); // Wine: one more
#ifndef _WIN32 // Wine leaves them 0 until the bar has been painted
    CHECK(b.xyThumbTop > b.dxyLineButton && b.xyThumbBottom > b.xyThumbTop);
#endif
    CHECK(GetScrollBarInfo(top, OBJID_VSCROLL, &b) && (b.rgstate[0] & STATE_SYSTEM_INVISIBLE));
    const LPARAM right = MAKELPARAM(w.right - 4, w.top + 40), foot = MAKELPARAM(w.left + 40, w.bottom - 4), in = MAKELPARAM(w.left + 10, w.top + 10);
    CHECK(SendMessageW(bars, WM_NCHITTEST, 0, right) == HTVSCROLL && SendMessageW(bars, WM_NCHITTEST, 0, foot) == HTHSCROLL);
    CHECK(SendMessageW(bars, WM_NCHITTEST, 0, in) == HTCLIENT && SendMessageW(bars, WM_NCHITTEST, 0, MAKELPARAM(w.left - 50, w.top)) == HTNOWHERE);
    seen.clear();
    SetWindowLongPtrW(bars, GWL_STYLE, GetWindowLongPtrW(bars, GWL_STYLE) | WS_TABSTOP);
    CHECK(seen == "style ");
#ifndef _WIN32 // on Windows the mouse alone makes these
    seen.clear();
    SendMessageW(bars, WM_MOUSEMOVE, 0, MAKELPARAM(116, 40));
    SendMessageW(bars, WM_LBUTTONDOWN, 0, MAKELPARAM(40, 96));
    CHECK(seen == "ncmove7 ncdown6 ");
    eatHit = true;
    seen.clear();
    SendMessageW(bars, WM_LBUTTONDOWN, 0, MAKELPARAM(40, 96));
    CHECK(seen == "down0 ");
    eatHit = false;
#endif
    seen.clear();
    POINT p{3, 4};
    ClientToScreen(child, &p);
    SendMessageW(child, WM_RBUTTONUP, 0, MAKELPARAM(3, 4));
    CHECK(seen == "context" + std::to_string(p.x) + "," + std::to_string(p.y) + " ");
    SendMessageW(child, WM_MOUSEWHEEL, MAKEWPARAM(0, 120), MAKELPARAM(p.x, p.y)); // a label does not want it: its parent
    CHECK(wheels == 120);
    std::puts("edges OK");

    // ---- the smallest size
    SetWindowPos(top, nullptr, 0, 0, 100, 100, SWP_NOMOVE | SWP_NOZORDER);
    GetWindowRect(top, &w);
    CHECK(w.right - w.left == 300 && w.bottom - w.top == 200);

    // ---- the status bar
#ifdef _WIN32
    INITCOMMONCONTROLSEX cc{sizeof cc, ICC_BAR_CLASSES};
    InitCommonControlsEx(&cc);
#endif
    auto status = CreateWindowExW(0, STATUSCLASSNAMEW, L"ready", WS_CHILD | WS_VISIBLE, 0, 0, 0, 0, top, HMENU(9), nullptr, nullptr);
    RECT client{}, r{};
    GetClientRect(top, &client);
    GetWindowRect(status, &r);
    MapWindowPoints(nullptr, top, reinterpret_cast<POINT *>(&r), 2);
    CHECK(r.left == 0 && r.right == client.right && r.bottom == client.bottom && r.bottom - r.top > 12);
    wchar_t text[60]{};
    CHECK(LOWORD(SendMessageW(status, SB_GETTEXTLENGTHW, 0, 0)) == 5 && SendMessageW(status, SB_GETTEXTW, 0, LPARAM(text)) && !std::wcscmp(text, L"ready"));
    int ends[]{100, 200, -1};
    CHECK(SendMessageW(status, SB_SETPARTS, 3, LPARAM(ends)) && SendMessageW(status, SB_GETPARTS, 0, 0) == 3);
    CHECK(SendMessageW(status, SB_SETTEXTW, 2, LPARAM(L"third")) && SendMessageW(status, SB_GETTEXTW, 2, LPARAM(text)) && !std::wcscmp(text, L"third"));
    CHECK(GetWindowTextW(status, text, 60) == 5 && !std::wcscmp(text, L"ready"));
    CHECK(SendMessageW(status, SB_GETRECT, 1, LPARAM(&r)) && r.left >= 100 && r.right <= 200);
    SetWindowPos(top, nullptr, 0, 0, 500, 400, SWP_NOMOVE | SWP_NOZORDER);
    SendMessageW(status, WM_SIZE, 0, 0);
    GetClientRect(top, &client);
    GetWindowRect(status, &r);
    MapWindowPoints(nullptr, top, reinterpret_cast<POINT *>(&r), 2);
    CHECK(r.right == client.right && r.bottom == client.bottom);
    std::puts("status bar OK");

    // ---- a button of three states
    auto three3 = CreateWindowExW(0, L"Button", L"3", WS_CHILD | WS_VISIBLE | BS_AUTO3STATE, 0, 100, 60, 20, top, HMENU(8), nullptr, nullptr);
    for (int want : {BST_CHECKED, BST_INDETERMINATE, BST_UNCHECKED}) {
        SendMessageW(three3, BM_CLICK, 0, 0);
        CHECK(SendMessageW(three3, BM_GETCHECK, 0, 0) == want);
    }
    wchar_t exe[MAX_PATH]{};
    CHECK(GetModuleFileNameW(nullptr, exe, MAX_PATH) > 5 && !(GetFileAttributesW(exe) & FILE_ATTRIBUTE_DIRECTORY));
    CHECK(GetFileAttributesW(L"no/such/file") == INVALID_FILE_ATTRIBUTES && (GetFileAttributesW(L".") & FILE_ATTRIBUTE_DIRECTORY));
    DestroyWindow(top);
    WSACleanup();
    std::puts("WIDER_TEST RESULT: PASS");
    return 0;
}
