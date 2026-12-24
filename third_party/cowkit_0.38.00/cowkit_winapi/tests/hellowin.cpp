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
#include <windows.h>
#ifdef _WIN32
#include <uxtheme.h>
#endif
#include <cstdio>
#include <string>
namespace {
HWND first;
int opened, clicks, alt, wheel;
std::wstring text;
LRESULT CALLBACK proc(HWND h, UINT m, WPARAM a, LPARAM b) {
    switch (m) {
    case WM_CREATE:
        ++opened;
#ifdef _WIN32
        SetWindowTheme(h, L"", L"");
#endif
        return 0;
    case WM_DESTROY:
        if (!--opened)
            PostQuitMessage(0);
        return 0;
    case WM_LBUTTONDOWN:
        ++clicks;
        SetFocus(h);
        break;
    case WM_RBUTTONDOWN:
        ++alt;
        break;
    case WM_MOUSEWHEEL:
        wheel += short(HIWORD(a));
        break;
    case WM_CHAR:
        if (h == first) {
            if (a == 8) {
                if (!text.empty())
                    text.pop_back();
            } else if (a >= 32 && text.size() < 120)
                text += wchar_t(a);
        }
        break;
    case WM_PAINT: {
        PAINTSTRUCT ps{};
        auto d = BeginPaint(h, &ps);
        if (!d)
            return 0;
        RECT r{};
        GetClientRect(h, &r);
        auto fill = CreateSolidBrush(RGB(212, 208, 200));
        FillRect(d, &r, fill);
        DeleteObject(fill);
        SetBkMode(d, TRANSPARENT);
        auto line = [&](int y, const std::wstring &s) { TextOutW(d, 14, y, s.c_str(), int(s.size())); };
        SetTextColor(d, RGB(0, 0, 128));
        line(14, h == first ? L"YOURS  /  A    Click and type" : L"YOURS  /  B    Click or scroll");
        SetTextColor(d, RGB(0, 0, 0));
        line(46, L"Left " + std::to_wstring(clicks) + L"   Right " + std::to_wstring(alt) + L"   Wheel " +
                     std::to_wstring(wheel));
        line(78, h == first ? L"> " + text : L"Drag my title bar over A.");
        EndPaint(h, &ps);
        return 0;
    }
    default:
        return DefWindowProcW(h, m, a, b);
    }
    InvalidateRect(h, nullptr, FALSE);
    return 0;
}
} // namespace
int main(int, char **) {
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = proc;
    wc.lpszClassName = L"YoursHello";
#ifdef _WIN32
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
#endif
    if (!RegisterClassExW(&wc))
        return 1;
    auto make = [&](int x, int y, LPCWSTR n) {
        return CreateWindowExW(0, wc.lpszClassName, n, WS_OVERLAPPEDWINDOW, x, y, 342, 166, nullptr, nullptr,
                               wc.hInstance, nullptr);
    };
    first = make(25, 35, L"YOURS A - Keyboard");
    auto second = make(189, 147, L"YOURS B - Pointer");
    if (!first || !second || !SetPropW(first, L"YOURS.WantsText", first))
        return 2;
    ShowWindow(first, SW_SHOW);
    ShowWindow(second, SW_SHOW);
    MSG m{};
    int n;
    while ((n = GetMessageW(&m, nullptr, 0, 0)) > 0) {
        TranslateMessage(&m);
        DispatchMessageW(&m);
    }
    return n < 0 ? 3 : int(m.wParam);
}
