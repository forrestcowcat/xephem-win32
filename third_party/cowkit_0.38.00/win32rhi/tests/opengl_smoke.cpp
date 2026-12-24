/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * Win32RHI: CowKit's own graphics layer for Windows, with no Qt -- one small interface over the GPU APIs
 * (Direct3D 11 first; Direct3D 12, Vulkan, Direct3D 9 later), in the spirit of Qt's QRhi.  Its first
 * user: cowkit_x11's Win32 windows (tier 3a, MINE), which it presents: GDI draws the X picture, Win32RHI
 * shows it, and when it cannot, GDI shows it itself.  Written from scratch (Forrest Cowcat, 2026-12-18:
 * "那就自己写 开始").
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
// Standalone OpenGL pixel test, requested by Forrest Cowcat (0.37.31.02).
#include "../opengl/rhi_opengl.h"
#include <windows.h>
#include <cstdio>
#include <memory>
#include <initializer_list>

namespace {
using namespace win32rhi;
struct Window {
    HWND h;
    explicit Window(int x) : h(CreateWindowExW(WS_EX_TOPMOST, L"STATIC", L"",
        WS_POPUP | WS_VISIBLE, x, 80, 128, 96, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr)) {}
    ~Window() { if (h) DestroyWindow(h); }
};
void settle()
{
    const DWORD start = GetTickCount();
    do {
        MSG m;
        while (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&m);
            DispatchMessageW(&m);
        }
        Sleep(10);
    } while (GetTickCount() - start < 200);
}
bool check(HWND h, int x, int y, COLORREF expected)
{
    POINT p{x, y};
    if (!ClientToScreen(h, &p)) return false;
    HDC dc = GetDC(nullptr);
    if (!dc) return false;
    const COLORREF got = GetPixel(dc, p.x, p.y);
    ReleaseDC(nullptr, dc);
    if (got == expected) return true;
    std::printf("(%d,%d) expected COLORREF %08lx got %08lx\n", x, y, expected, got);
    return false;
}
bool run(std::string& why)
{
    Window a(64);
    std::unique_ptr<Presenter> first(opengl::createPresenter(a.h, why));
    if (!first) return false;
    uint32_t pixels[] = {0x00ff0000, 0x0000ff00, 0x000000ff, 0, 0x00ffffff, 0, 0xffffff00, 0};
    const Image image{pixels, 3, 2, 4};
    constexpr uint32_t fill = 0xff00ff;
    {
        Window b(240);
        std::unique_ptr<Presenter> second(opengl::createPresenter(b.h, why));
        if (!second) return false;
        settle();
        for (auto* view : {first.get(), second.get()})
            if (view->present(image, 96, 64, nullptr, -1, fill) != Result::Ok) return false;
        // Force a host repaint after presentation: it must not erase the GL child.
        RedrawWindow(a.h, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_UPDATENOW | RDW_NOCHILDREN);
        settle();
        if (!check(a.h, 16, 16, RGB(255,0,0)) || !check(a.h, 48, 16, RGB(0,255,0)) ||
            !check(a.h, 80, 48, RGB(255,255,0)) || !check(a.h, 112, 80, RGB(255,0,255)) ||
            !check(b.h, 80, 16, RGB(0,0,255))) return false;
        pixels[0] = 0;
        pixels[1] = 0; // outside the dirty rect: must stay green until a full upload
        const Rect dirty{-1, -1, 2, 2};
        if (first->present(image, 96, 64, &dirty, 1, fill) != Result::Ok) return false;
        settle();
        if (!check(a.h, 16, 16, RGB(0,0,0)) || !check(a.h, 48, 16, RGB(0,255,0)) ||
            !check(b.h, 16, 16, RGB(255,0,0))) return false;
    }
    if (!SetWindowPos(a.h, nullptr, 0, 0, 160, 110, SWP_NOMOVE | SWP_NOZORDER)) return false;
    settle();
    if (first->present(image, 96, 64, nullptr, 0, fill) != Result::Ok) return false;
    settle();
    return check(a.h, 48, 16, RGB(0,0,0)) && check(a.h, 144, 96, RGB(255,0,255));
}
}
int main()
{
    std::string why;
    if (!win32rhi::opengl::start(false, why)) {
        std::printf("OpenGL FAIL: %s\n", why.c_str());
        return 1;
    }
    std::puts(win32rhi::opengl::info());
    const bool ok = run(why);
    win32rhi::opengl::stop();
    std::printf("OpenGL %s %s\n", ok ? "PASS" : "FAIL", why.c_str());
    return ok ? 0 : 1;
}
