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
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cwchar>
#include <string>
#include <windows.h>
#define CHECK(x)                                                                                             \
    do {                                                                                                     \
        if (!(x)) {                                                                                          \
            std::fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #x);                                        \
            return 1;                                                                                        \
        }                                                                                                    \
    } while (0)
static bool same(RECT r, int a, int b, int c, int d) { return r.left == a && r.top == b && r.right == c && r.bottom == d; }
static int left_;
static LRESULT CALLBACK host(HWND h, UINT m, WPARAM a, LPARAM b) {
    if (m == WM_MOUSELEAVE)
        ++left_;
    return DefWindowProcW(h, m, a, b);
}
static BOOL CALLBACK count(HWND h, LPARAM p) {
    wchar_t cls[40]{};
    GetClassNameW(h, cls, 40);
    *reinterpret_cast<int *>(p) += !lstrcmpiW(cls, L"yourssystemtest");
    return TRUE;
}
int main(int, char **) {
    // ---- strings
    const char cat[] = "\xe5\xa5\xb6\xe7\x89\x9b\xe7\x8c\xab Vaco";
    wchar_t w[40]{};
    char u[40]{};
    CHECK(MultiByteToWideChar(CP_UTF8, 0, cat, -1, nullptr, 0) == 9);
    CHECK(MultiByteToWideChar(CP_UTF8, 0, cat, -1, w, 40) == 9 && !std::wcscmp(w, L"\x5976\x725b\x732b Vaco"));
    CHECK(WideCharToMultiByte(CP_UTF8, 0, w, -1, nullptr, 0, nullptr, nullptr) == 15);
    CHECK(WideCharToMultiByte(CP_UTF8, 0, w, -1, u, 40, nullptr, nullptr) == 15 && !std::strcmp(u, cat));
    CHECK(WideCharToMultiByte(CP_UTF8, 0, w, 3, u, 40, nullptr, nullptr) == 9);
    CHECK(!WideCharToMultiByte(CP_UTF8, 0, w, -1, u, 5, nullptr, nullptr) && GetLastError() == ERROR_INSUFFICIENT_BUFFER);
    CHECK(MultiByteToWideChar(CP_UTF8, 0, "a\xff" "b", 3, w, 40) == 3 && w[1] == 0xfffd && w[2] == L'b');
    CHECK(MultiByteToWideChar(28591, 0, "\xe9", 1, w, 40) == 1 && w[0] == 0xe9);
    CHECK(!lstrcmpiW(L"Betelgeuse", L"BETELGEUSE") && lstrcmpiW(L"Rigel", L"Vega") < 0 && lstrlenW(nullptr) == 0);
    lstrcpynW(w, L"Aldebaran", 5);
    CHECK(!std::wcscmp(w, L"Alde"));
    CHECK(MulDiv(7, 3, 2) == 11 && MulDiv(-7, 3, 2) == -11 && MulDiv(1, 1, 0) == -1 && MulDiv(2000000000, 3, 4) == 1500000000);
    std::puts("strings OK");
    // ---- names
    wchar_t full[MAX_PATH]{}, *last = nullptr;
    DWORD n = GetFullPathNameW(L"one/../two.txt", MAX_PATH, full, &last);
    CHECK(n && n == DWORD(lstrlenW(full)) && last && !std::wcscmp(last, L"two.txt") && !std::wcsstr(full, L"one"));
    CHECK(GetFullPathNameW(L"two.txt", 3, w, nullptr) == n + 1);
    std::wstring dir = L"yours_dir_" + std::to_wstring(GetTickCount());
    CHECK(CreateDirectoryW(dir.c_str(), nullptr) && !CreateDirectoryW(dir.c_str(), nullptr) && GetLastError() == ERROR_ALREADY_EXISTS);
    CHECK(!CreateDirectoryW((L"no_such_" + dir + L"/x").c_str(), nullptr) && GetLastError() == ERROR_PATH_NOT_FOUND);
    CHECK(!LoadLibraryW(L"no_such_library.dll") && GetLastError() == ERROR_MOD_NOT_FOUND);
#ifdef _WIN32
    RemoveDirectoryW(dir.c_str());
#else
    char name[80]{};
    WideCharToMultiByte(CP_UTF8, 0, dir.c_str(), -1, name, 80, nullptr, nullptr);
    std::remove(name);
#endif
    CRITICAL_SECTION cs;
    InitializeCriticalSection(&cs);
    EnterCriticalSection(&cs);
    EnterCriticalSection(&cs); // twice by one thread
    LeaveCriticalSection(&cs);
    LeaveCriticalSection(&cs);
    DeleteCriticalSection(&cs);
    LARGE_INTEGER f{}, t0{}, t1{};
    CHECK(QueryPerformanceFrequency(&f) && QueryPerformanceCounter(&t0));
    Sleep(20);
    CHECK(QueryPerformanceCounter(&t1) && t1.QuadPart - t0.QuadPart > f.QuadPart / 100);
    std::puts("names, locks, clock OK");
    // ---- rectangles
    RECT r{}, a{0, 0, 10, 10}, b{5, 5, 20, 20}, c{10, 0, 20, 10};
    SetRect(&r, 1, 2, 3, 4);
    InflateRect(&r, 2, 1);
    CHECK(same(r, -1, 1, 5, 5));
    OffsetRect(&r, 10, -1);
    CHECK(same(r, 9, 0, 15, 4) && IntersectRect(&r, &a, &b) && same(r, 5, 5, 10, 10));
    CHECK(!IntersectRect(&r, &a, &c) && same(r, 0, 0, 0, 0) && IsRectEmpty(&r));
    CHECK(PtInRect(&a, {9, 9}) && !PtInRect(&a, {10, 9}));
    // ---- the screen
    CHECK(GetSystemMetrics(SM_CXSCREEN) >= 200 && GetSystemMetrics(SM_CYSCREEN) >= 200 && GetSystemMetrics(SM_CXVSCROLL) >= 15);
    MONITORINFO mi{};
    mi.cbSize = sizeof mi;
    CHECK(GetMonitorInfoW(MonitorFromPoint({5, 5}, MONITOR_DEFAULTTONEAREST), &mi) && mi.rcWork.right > mi.rcWork.left);
    CHECK((mi.dwFlags & MONITORINFOF_PRIMARY) && mi.rcMonitor.right - mi.rcMonitor.left == GetSystemMetrics(SM_CXSCREEN));
    NONCLIENTMETRICSW nm{};
    nm.cbSize = sizeof nm;
    CHECK(SystemParametersInfoW(SPI_GETNONCLIENTMETRICS, sizeof nm, &nm, 0) && nm.lfMessageFont.lfHeight < 0);
    CHECK(SystemParametersInfoW(SPI_GETWORKAREA, 0, &r, 0) && r.right > r.left);
    std::puts("rectangles, screen OK");
    // ---- the screen's DC and what is drawn with it
    auto d = GetDC(nullptr);
    CHECK(d && GetDeviceCaps(d, LOGPIXELSX) >= 96 && GetDeviceCaps(d, BITSPIXEL) == 32);
    SIZE z{};
    CHECK(GetTextExtentPoint32W(d, L"Saturn", 6, &z) && z.cx > 10 && z.cy > 5);
    BITMAPINFO bi{};
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = 40;
    bi.bmiHeader.biHeight = -20;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    static uint32_t bits[800];
    for (auto &p : bits)
        p = 0x204060;
    auto bmp = CreateDIBitmap(d, &bi.bmiHeader, CBM_INIT, bits, &bi, DIB_RGB_COLORS);
    CHECK(bmp && ReleaseDC(nullptr, d));
    auto m = CreateCompatibleDC(nullptr);
    auto old = SelectObject(m, bmp);
    CHECK(old && GetPixel(m, 39, 19) == RGB(0x20, 0x40, 0x60));
    RECT whole{0, 0, 40, 20}, part{0, 0, 5, 20};
    SetBkColor(m, RGB(255, 255, 255));
    CHECK(ExtTextOutW(m, 0, 0, ETO_OPAQUE, &whole, L"", 0, nullptr) && GetPixel(m, 39, 19) == RGB(255, 255, 255));
    SetTextColor(m, 0);
    SetBkMode(m, TRANSPARENT);
    CHECK(ExtTextOutW(m, 0, 0, ETO_CLIPPED, &part, L"MMMM", 4, nullptr));
    int inside = 0, outside = 0;
    for (int y = 0; y < 20; ++y)
        for (int x = 0; x < 40; ++x)
            (x < 5 ? inside : outside) += GetPixel(m, x, y) != RGB(255, 255, 255);
    CHECK(inside && !outside);
    RECT edge = whole;
    CHECK(DrawEdge(m, &edge, BDR_RAISEDINNER, BF_RECT | BF_ADJUST) && same(edge, 1, 1, 39, 19) && GetPixel(m, 0, 5) != GetPixel(m, 39, 5));
    SelectObject(m, old);
    DeleteObject(bmp);
    DeleteDC(m);
    std::puts("screen DC, text, edge OK");
    // ---- windows
    WNDCLASSW wc{};
    wc.lpfnWndProc = host;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpszClassName = L"YoursSystemTest";
    CHECK(RegisterClassW(&wc));
    WNDCLASSEXW cx{};
    cx.cbSize = sizeof cx;
    CHECK(GetClassInfoExW(wc.hInstance, L"yourssystemtest", &cx) && cx.lpfnWndProc == host);
    CHECK(!GetClassInfoExW(wc.hInstance, L"NoSuchClass", &cx));
    RECT want{0, 0, 200, 120}, got{};
    AdjustWindowRectEx(&want, WS_OVERLAPPEDWINDOW, FALSE, 0);
    auto h = CreateWindowExW(0, L"YoursSystemTest", L"YOURS W8", WS_OVERLAPPEDWINDOW, 80, 80, want.right - want.left,
                             want.bottom - want.top, nullptr, nullptr, wc.hInstance, nullptr);
    CHECK(h && GetClientRect(h, &got) && got.right == 200 && got.bottom == 120);
    auto kid = CreateWindowExW(0, L"YoursSystemTest", L"", WS_CHILD | WS_VISIBLE, 0, 0, 10, 10, h, nullptr, wc.hInstance, nullptr);
    auto owned = CreateWindowExW(0, L"YoursSystemTest", L"", WS_POPUP, 0, 0, 10, 10, h, nullptr, wc.hInstance, nullptr);
    CHECK(GetWindow(owned, GW_OWNER) == h && !GetWindow(h, GW_OWNER));
    int windows = 0;
    EnumThreadWindows(GetCurrentThreadId(), count, LPARAM(&windows));
    CHECK(windows == 2);
    SetWindowLongW(kid, GWL_STYLE, GetWindowLongW(kid, GWL_STYLE) | LONG(WS_TABSTOP));
    CHECK(GetWindowLongW(kid, GWL_STYLE) & WS_TABSTOP);
    auto defer = BeginDeferWindowPos(2);
    defer = DeferWindowPos(defer, kid, nullptr, 20, 30, 40, 50, SWP_NOZORDER);
    CHECK(defer && EndDeferWindowPos(defer) && GetWindowRect(kid, &got));
    MapWindowPoints(HWND_DESKTOP, h, reinterpret_cast<POINT *>(&got), 2);
    CHECK(same(got, 20, 30, 60, 80));
    ShowWindow(h, SW_SHOW);
    CHECK(SetForegroundWindow(h) && !IsIconic(h) && !IsZoomed(h));
    CHECK(RegisterWindowMessageW(L"YOURS.test") >= 0xc000 && RegisterWindowMessageW(L"YOURS.test") == RegisterWindowMessageW(L"YOURS.test"));
    InvalidateRect(kid, nullptr, FALSE);
    CHECK(ValidateRect(kid, nullptr) && LoadIconW(nullptr, IDI_WARNING));
    DestroyWindow(h);
    std::puts("PASS system_test");
    return 0;
}
