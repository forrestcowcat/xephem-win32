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
// Exercise only the public Win32RHI interface.
#include "../win32rhi.h"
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
    std::unique_ptr<Presenter> first(createPresenter(a.h, why));
    if (!first) return false;
    uint32_t pixels[] = {0x00ff0000, 0x0000ff00, 0x000000ff, 0, 0x00ffffff, 0xa51d7bc9u, 0xffffff00, 0};
    const Image image{pixels, 3, 2, 4};
    constexpr uint32_t fill = 0x00417712;
    {
        Window b(240);
        std::unique_ptr<Presenter> second(createPresenter(b.h, why));
        if (!second) return false;
        settle();
        for (auto* view : {first.get(), second.get()})
            if (view->present(image, 96, 64, nullptr, -1, fill) != Result::Ok) return false;
        // Force a host repaint after presentation: it must not erase the GL child.
        if ((started() == Api::OpenGL || started() == Api::OpenGLES) &&
            !RedrawWindow(a.h, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_UPDATENOW | RDW_NOCHILDREN))
            return false;
        settle();
        if (!check(a.h, 16, 16, RGB(255,0,0)) || !check(a.h, 48, 16, RGB(0,255,0)) ||
            !check(a.h, 48, 48, RGB(29,123,201)) || !check(a.h, 80, 48, RGB(255,255,0)) || !check(a.h, 112, 80, RGB(65,119,18)) ||
            !check(b.h, 80, 16, RGB(0,0,255))) return false;
        Image bad = image;
        bad.stride = 2;
        if (first->present(bad, 96, 64, nullptr, -1, fill) != Result::Failed ||
            first->present(image, 96, 64, nullptr, 1, fill) != Result::Failed) {
            why = "invalid frame accepted";
            return false;
        }
        pixels[0] = 0;
        pixels[1] = 0; // outside the dirty rect: must stay green until a full upload
        const Rect dirty[]={{-1, -1, 2, 2}, {0,0,1,1}};
        if (first->present(image, 96, 64, dirty, 2, fill) != Result::Ok) return false;
        settle();
        if (!check(a.h, 16, 16, RGB(0,0,0)) || !check(a.h, 48, 16, RGB(0,255,0)) ||
            !check(b.h, 16, 16, RGB(255,0,0))) return false;
    }
    if (!SetWindowPos(a.h, nullptr, 0, 0, 160, 110, SWP_NOMOVE | SWP_NOZORDER)) return false;
    settle();
    if (first->present(image, 96, 64, nullptr, 0, fill) != Result::Ok) return false;
    settle();
    if (!check(a.h, 48, 16, RGB(0,0,0)) || !check(a.h, 144, 96, RGB(65,119,18))) return false;
    {
        // 192x64 extends past the right edge. Keep original sampling and the bottom fill.
        if (first->present(image,192,64,nullptr,0,0x417712)!=Result::Ok) return false;
        settle();
        if (!check(a.h,120,16,RGB(0,0,0)) || !check(a.h,144,16,RGB(0,0,255)) ||
            !check(a.h,144,96,RGB(65,119,18))) return false;
        if (first->present(image,96,128,nullptr,0,fill)!=Result::Ok) return false;
        settle();
        if (!check(a.h,16,60,RGB(0,0,0)) || !check(a.h,16,80,RGB(255,255,255)) ||
            !check(a.h,144,96,RGB(65,119,18))) return false;
    }
    // A missing frame invalidates the old baseline even without a resize.
    if (first->present(Image{},96,64,nullptr,0,fill)!=Result::Ok) return false;
    pixels[1]=0x6ae34219u;
    if (first->present(image,96,64,nullptr,0,fill)!=Result::Ok) return false;
    settle();
    return check(a.h,48,16,RGB(227,66,25));
}
bool restartFrame(std::string& why) {
    Window window(64);
    std::unique_ptr<Presenter> view(createPresenter(window.h,why));
    if (!view) return false;
    settle();
    uint32_t pixel=0x391d7bc9u;
    const Image img{&pixel,1,1,1};
    if (view->present(img,96,64,nullptr,0,0x00417712)!=Result::Ok) return false;
    settle();
    return check(window.h,16,16,RGB(29,123,201)) && check(window.h,112,80,RGB(65,119,18));
}
// 0.37.35.55.06: setVsync (requested by Forrest Cowcat). Off by default; on, frames still come out right and
// sixty of them take at least most of a second's worth of refreshes on a 60-240 Hz screen (> 200 ms); off again.
bool vsyncFrames(std::string& why) {
    if (vsync()) { why="vsync on by default"; return false; }
    Window window(64);
    std::unique_ptr<Presenter> view(createPresenter(window.h,why));
    if (!view) return false;
    settle();
    uint32_t pixel=0x1f8a3cu;
    const Image img{&pixel,1,1,1};
    setVsync(true);
    const DWORD begin=GetTickCount();
    bool ok=true;
    for (int i=0;i<60 && ok;++i) { pixel^=0x000100u; ok=view->present(img,96,64,nullptr,-1,0x00417712)==Result::Ok; }
    const DWORD took=GetTickCount()-begin;
    setVsync(false);
    if (!ok) { why="present with vsync failed"; return false; }
    std::printf("60 frames with vsync: %lu ms\n",static_cast<unsigned long>(took));
    if (took<200) { why="vsync did not wait"; return false; }
    if (view->present(img,96,64,nullptr,-1,0x00417712)!=Result::Ok) return false;
    settle();
    return !vsync() && check(window.h,16,16,RGB(31,138,60)) && check(window.h,112,80,RGB(65,119,18));
}
}
int main(int argc, char** argv)
{
    using namespace win32rhi;
    if (argc != 2) return 2;
    const Api api = apiOfKey(argv[1]);
    if (api == Api::None || std::string(key(api)) != argv[1]) return 2;
    std::string why;
    if (!start(api, false, why)) {
        std::printf("%s FAIL: %s\n", argv[1], why.c_str());
        return 1;
    }
    std::puts(info());
    std::string duplicate;
    bool ok = started()==api && !start(api,false,duplicate) && started()==api && run(why);
    stop();
    if (ok) {
        std::puts("Restarting backend and checking first frame");
        ok = started()==Api::None && start(api,false,why) && started()==api && restartFrame(why) &&
             vsyncFrames(why);
        stop();
    }
    const bool passed = ok && started()==Api::None;
    std::printf("Win32RHI %s %s %s\n", key(api), passed ? "PASS" : "FAIL", why.c_str());
    return passed ? 0 : 1;
}
