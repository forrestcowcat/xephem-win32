/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * Win32RHI: CowKit's own graphics layer for Windows, with no Qt -- one small interface over the GPU APIs,
 * in the spirit of Qt's QRhi.  Written from scratch (Forrest Cowcat, 2026-12-18: "那就自己写 开始").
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
// rhi_look.cpp -- [patched] CowKit 0.37.38, requested by Forrest Cowcat (2026-12-22 20:51, Consed's Win32 GUI: "HDR、
// MSAA 4x、FXAA").  The Look of the Direct3D 11 presenter (win32rhi.h: FXAA, HDR), checked on what the presenter drew
// (Presenter::lastFrame), not on the screen: so it says the same on a display without HDR, in a remote session and
// under Wine.  HDR is tried with the Look's test values (a display taken to have HDR on with a given SDR white and
// peak); the last lines print what the real display says, which is information, not a check.
//   rhi_look           all of it; exit code 0: every check passed
#include "../win32rhi.h"
#include <windows.h>
#include <cmath>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

namespace {
using namespace win32rhi;

const int W = 64, H = 48;
int failures = 0, checks = 0;

void say(bool ok, const char* what, const std::string& more = std::string())
{
    ++checks;
    if (!ok)
        ++failures;
    std::printf("%s  %s%s%s\n", ok ? "ok  " : "FAIL", what, more.empty() ? "" : ": ", more.c_str());
    std::fflush(stdout);
}

struct Window {
    HWND h;
    Window() : h(CreateWindowExW(WS_EX_TOPMOST, L"STATIC", L"", WS_POPUP | WS_VISIBLE, 64, 80, W, H, nullptr, nullptr,
                                 GetModuleHandleW(nullptr), nullptr)) {}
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
    } while (GetTickCount() - start < 100);
}

// The picture.  Top half: a black / white staircase (x > y: white) -- left as drawn, right the same staircase with
// every pixel marked MarkSharp.  Bottom half, four patches 16 wide: red, a green, a gray, red marked MarkUi.
uint32_t pictureAt(int x, int y)
{
    if (y < 24) {
        const int lx = x < 32 ? x : x - 32;
        const uint32_t c = lx > y ? 0x00ffffffu : 0x00000000u;
        return x < 32 ? c : (c | MarkSharp);
    }
    if (x < 16) return 0x00ff0000u;
    if (x < 32) return 0x0000c000u;
    if (x < 48) return 0x00c0c0c0u;
    return 0x00ff0000u | MarkUi;
}

struct Frame {
    std::vector<float> v;
    int w = 0, h = 0;
    const float* at(int x, int y) const { return &v[(static_cast<size_t>(y) * static_cast<size_t>(w) + static_cast<size_t>(x)) * 4u]; }
};

bool show(Presenter* p, const std::vector<uint32_t>& pixels, Frame& f)
{
    const Image image{pixels.data(), W, H, W};
    if (p->present(image, W, H, nullptr, -1, 0x00417712u) != Result::Ok)
        return false;
    settle();
    return p->lastFrame(f.v, f.w, f.h) && f.w == W && f.h == H;
}

float channel(uint32_t pixel, int k) { return static_cast<float>((pixel >> (16 - 8 * k)) & 0xffu) / 255.0f; }
float toLinear(float c) { return c <= 0.04045f ? c / 12.92f : std::pow((c + 0.055f) / 1.055f, 2.4f); }
float toSrgb(float c) { return c <= 0.0031308f ? c * 12.92f : 1.055f * std::pow(c, 1.0f / 2.4f) - 0.055f; }

// every pixel of the frame is the picture's, to the last bit of an 8-bit target
int differing(const Frame& f, int x0, int y0, int x1, int y1)
{
    int n = 0;
    for (int y = y0; y < y1; ++y)
        for (int x = x0; x < x1; ++x)
            for (int k = 0; k < 3; ++k)
                if (std::fabs(f.at(x, y)[k] - channel(pictureAt(x, y), k)) > 0.5f / 255.0f) {
                    ++n;
                    break;
                }
    return n;
}

std::string num(double d)
{
    char b[48];
    std::snprintf(b, sizeof b, "%.4f", d);
    return b;
}

// a patch's middle pixel in an scRGB frame against the linear value expected
void patch(const Frame& f, int x, const char* what, float r, float g, float b)
{
    const float* p = f.at(x, 36);
    const bool ok = std::fabs(p[0] - r) < 0.02f * (1.0f + r) && std::fabs(p[1] - g) < 0.02f * (1.0f + g) &&
                    std::fabs(p[2] - b) < 0.02f * (1.0f + b);
    say(ok, what, "drawn " + num(p[0]) + " " + num(p[1]) + " " + num(p[2]) + ", expected " + num(r) + " " + num(g) + " " + num(b));
}

int run()
{
    std::string why;
    if (!start(Api::D3D11, true, why)) {
        std::printf("Direct3D 11 does not start here: %s\n", why.c_str());
        return 2;
    }
    std::printf("%s\n", info());
    say(supports(Feature::Fxaa), "the started API has FXAA");
    std::printf("HDR: %s, %s\n", compiledWith(Feature::Hdr) ? "in this build" : "not in this build",
                supports(Feature::Hdr) ? "the started API has it" : "the started API does not have it");

    Window window;
    std::unique_ptr<Presenter> p(createPresenter(window.h, why));
    if (!p) {
        std::printf("no presenter: %s\n", why.c_str());
        stop();
        return 2;
    }
    settle();
    std::vector<uint32_t> pixels(static_cast<size_t>(W) * H);
    for (int y = 0; y < H; ++y)
        for (int x = 0; x < W; ++x)
            pixels[static_cast<size_t>(y) * W + x] = pictureAt(x, y);

    Frame f;
    Look l;
    l.keepFrame = true;

    // 1. nothing on: the picture, the marks not looked at
    setLook(l);
    say(show(p.get(), pixels, f), "a frame is kept (Look::keepFrame)");
    if (f.v.empty()) {
        p.reset();
        stop();
        return 1;
    }
    say(differing(f, 0, 0, W, H) == 0, "Look off: every pixel as drawn", std::to_string(differing(f, 0, 0, W, H)) + " differ");
    say(!p->hdrState().on, "Look off: HDR not on", p->hdrState().why);

    // 2. FXAA
    l.fxaa = true;
    setLook(l);
    say(show(p.get(), pixels, f), "FXAA: a frame");
    {
        const int stair = differing(f, 2, 2, 30, 22);
        say(stair >= 20, "FXAA: the staircase is smoothed", std::to_string(stair) + " pixels changed");
        int between = 0, changed = 0;
        for (int y = 2; y < 22; ++y)
            for (int x = 2; x < 30; ++x) {
                const float v = f.at(x, y)[0];
                if (std::fabs(v - channel(pictureAt(x, y), 0)) > 0.5f / 255.0f) {
                    ++changed;
                    if (v > 0.02f && v < 0.98f)
                        ++between;
                }
            }
        say(changed > 0 && between == changed, "FXAA: the changed pixels are grays between black and white",
            std::to_string(between) + " of " + std::to_string(changed));
        say(differing(f, 32, 0, W, 24) == 0, "FXAA: pixels marked MarkSharp stay as drawn",
            std::to_string(differing(f, 32, 0, W, 24)) + " differ");
        say(differing(f, 31, 0, 32, 24) == 0, "FXAA: so do the pixels next to them", std::to_string(differing(f, 31, 0, 32, 24)) + " differ");
        const int flat = differing(f, 2, 27, 14, 46) + differing(f, 18, 27, 30, 46) + differing(f, 34, 27, 46, 46) + differing(f, 50, 27, 62, 46);
        say(flat == 0, "FXAA: flat colours stay as drawn", std::to_string(flat) + " differ");
        int away = 0;   // far from the staircase: all white or all black around
        for (int y = 2; y < 22; ++y)
            for (int x = 2; x < 30; ++x)
                if (std::abs(x - y) > 6 && std::fabs(f.at(x, y)[0] - channel(pictureAt(x, y), 0)) > 0.5f / 255.0f)
                    ++away;
        say(away == 0, "FXAA: nothing changes away from an edge", std::to_string(away) + " changed");
    }
    l.fxaa = false;

    // 3. HDR on a display taken to have it on
    if (!supports(Feature::Hdr)) {
        std::printf("HDR is not checked: %s\n", compiledWith(Feature::Hdr) ? "the started API does not have it" : "not in this build (COWKIT_WIN32RHI_HDR=0)");
    } else {
        l.hdr = true;
        l.testWhite = 80.0f;
        l.testPeak = 80.0f;
        setLook(l);
        const bool shown = show(p.get(), pixels, f);
        const HdrState st = p->hdrState();
        if (!st.on) {
            // a swap chain that cannot be scRGB (a flip model is needed: Windows 10): nothing to check, and said
            std::printf("HDR is not checked: %s\n", st.why.c_str());
            say(shown && differing(f, 0, 0, W, H) == 0, "HDR refused: every pixel as drawn");
        } else {
            say(shown, "HDR, white 80 peak 80: a frame");
            int off = 0;
            for (int y = 0; y < H; ++y)
                for (int x = 0; x < W; ++x)
                    for (int k = 0; k < 3; ++k)
                        if (std::fabs(toSrgb(f.at(x, y)[k]) - channel(pictureAt(x, y), k)) > 2.0f / 255.0f) {
                            ++off;
                            break;
                        }
            say(off == 0, "HDR, white 80 peak 80: the picture is the one without HDR (within 2 / 255)", std::to_string(off) + " pixels off");

            l.testPeak = 1000.0f;   // colours up to 1.5 x white
            setLook(l);
            say(show(p.get(), pixels, f), "HDR, white 80 peak 1000: a frame");
            const float green = toLinear(192.0f / 255.0f), gray = toLinear(192.0f / 255.0f);
            patch(f, 8, "white 80 peak 1000: red is 1.5 x white", 1.5f, 0.0f, 0.0f);
            patch(f, 24, "white 80 peak 1000: the green is 1.5 x its value", 0.0f, green * 1.5f, 0.0f);
            patch(f, 40, "white 80 peak 1000: gray stays", gray, gray, gray);
            patch(f, 56, "white 80 peak 1000: red marked MarkUi stays at white", 1.0f, 0.0f, 0.0f);
            say(std::fabs(f.at(20, 2)[0] - 1.0f) < 0.02f && std::fabs(f.at(2, 20)[0]) < 0.02f, "white 80 peak 1000: white and black stay");

            l.testWhite = 240.0f;   // the SDR white slider up: everything 3 x, colours 4.5 x
            setLook(l);
            say(show(p.get(), pixels, f), "HDR, white 240 peak 1000: a frame");
            patch(f, 8, "white 240 peak 1000: red at 360 nits", 4.5f, 0.0f, 0.0f);
            patch(f, 40, "white 240 peak 1000: gray at white", gray * 3.0f, gray * 3.0f, gray * 3.0f);
            patch(f, 56, "white 240 peak 1000: red marked MarkUi at white", 3.0f, 0.0f, 0.0f);

            l.testPeak = 300.0f;    // a dim display: the peak is the cap
            setLook(l);
            say(show(p.get(), pixels, f), "HDR, white 240 peak 300: a frame");
            patch(f, 8, "white 240 peak 300: red at the peak, not above", 3.75f, 0.0f, 0.0f);

            l.boost = 1.0f;         // no boost: colours at white too
            setLook(l);
            say(show(p.get(), pixels, f), "HDR, boost 1: a frame");
            patch(f, 8, "boost 1: red at white", 3.0f, 0.0f, 0.0f);
            l.boost = 1.5f;

            l.fxaa = true;          // both
            l.testWhite = 80.0f;
            l.testPeak = 80.0f;
            setLook(l);
            say(show(p.get(), pixels, f), "HDR and FXAA: a frame");
            int grays = 0;
            for (int y = 2; y < 22; ++y)
                for (int x = 2; x < 30; ++x)
                    if (f.at(x, y)[0] > 0.02f && f.at(x, y)[0] < 0.98f)
                        ++grays;
            say(grays >= 20, "HDR and FXAA: the staircase is smoothed", std::to_string(grays) + " grays");
            l.fxaa = false;
        }
        // 4. and off again: the 8-bit picture
        l.hdr = false;
        l.testWhite = l.testPeak = 0.0f;
        setLook(l);
        say(show(p.get(), pixels, f) && differing(f, 0, 0, W, H) == 0, "HDR off again: every pixel as drawn");
        say(!p->hdrState().on, "HDR off again: not on");

        // 5. the real display (information)
        l.hdr = true;
        setLook(l);
        const bool changed = p->refreshHdr();
        const HdrState real = p->hdrState();
        if (real.on)
            std::printf("this display: HDR on, SDR white %.0f nits, peak %.0f nits%s\n", real.white, real.peak, changed ? "" : " (as before)");
        else
            std::printf("this display: no HDR -- %s\n", real.why.c_str());
        say(!real.on || (real.white > 0.0f && real.peak >= real.white), "the display's answer makes sense");
        say(show(p.get(), pixels, f), "a frame on the real display's answer");
        l.hdr = false;
    }
    // 6. [patched] CowKit 0.37.39.00 (the XEphem line joins the trunk): the other way to HDR, setHdr() of 0.37.35.08,
    // next to the Look.  Its marks are the top byte as a whole: 255, brighter the more saturated; 0, at SDR white.
    // The caller says what the display does, so no HDR display is needed; the swap chain must take scRGB though
    // (Windows 10; Wine 9 does not, and then this part says so and checks only that nothing changed).
    {
        l = Look();
        l.keepFrame = true;
        setLook(l);
        std::vector<uint32_t> marked(pixels.size());
        for (int y = 0; y < H; ++y)
            for (int x = 0; x < W; ++x) {
                const uint32_t c = pictureAt(x, y) & 0x00ffffffu;
                marked[static_cast<size_t>(y) * W + x] = (y >= 24 && x < 48) ? (c | 0xff000000u) : c;   // red, green, gray: bright
            }
        Hdr h;
        h.on = true;
        h.sdrWhite = 3.0f;    // 240 nits
        h.peak = 12.0f;       // 960 nits
        if (!p->setHdr(h)) {
            std::printf("setHdr() is not checked: this swap chain does not take scRGB\n");
            say(show(p.get(), pixels, f) && differing(f, 0, 0, W, H) == 0, "setHdr() refused: every pixel as drawn");
        } else {
            say(show(p.get(), marked, f), "setHdr(white 3, peak 12): a frame");
            const float gray = toLinear(192.0f / 255.0f);
            patch(f, 8, "setHdr: red with top byte 255 at the peak", 12.0f, 0.0f, 0.0f);
            patch(f, 40, "setHdr: gray with top byte 255 at SDR white", gray * 3.0f, gray * 3.0f, gray * 3.0f);
            patch(f, 56, "setHdr: red with top byte 0 at SDR white", 3.0f, 0.0f, 0.0f);
            say(std::fabs(f.at(20, 2)[0] - 3.0f) < 0.08f && std::fabs(f.at(2, 20)[0]) < 0.02f, "setHdr: white at SDR white, black stays");
            l.fxaa = true;        // the Look is not applied while the caller's setHdr() is on
            setLook(l);
            say(show(p.get(), marked, f), "setHdr on and the Look's FXAA: a frame");
            int grays = 0;
            for (int y = 2; y < 22; ++y)
                for (int x = 2; x < 30; ++x)
                    if (f.at(x, y)[0] > 0.06f && f.at(x, y)[0] < 2.9f)
                        ++grays;
            say(grays == 0, "setHdr on: the Look leaves the picture alone", std::to_string(grays) + " pixels smoothed");
            l.fxaa = false;
            setLook(l);
            say(p->setHdr(Hdr()), "setHdr off");
            say(show(p.get(), pixels, f) && differing(f, 0, 0, W, H) == 0, "setHdr off: every pixel as drawn");
        }
    }
    // 7. [patched] CowKit 0.37.40.00 (the Nestopia line joins the trunk): setVsync() of 0.37.35.55.06 next to the rest.
    // Off by default; on, a present still draws the picture right (what the presenter drew, not the screen); off
    // again.  How long 30 presents take is printed: on a screen with a vertical blank about 30 refreshes, in a
    // session without one (Wine, Remote Desktop) next to nothing -- information here, rhi_smoke's vsyncFrames is
    // the check of the time.
    {
        l = Look();
        l.keepFrame = true;
        setLook(l);
        say(!vsync(), "setVsync: off by default");
        setVsync(true);
        const Image image{pixels.data(), W, H, W};
        const DWORD begin = GetTickCount();
        bool presented = true;
        for (int i = 0; i < 30 && presented; ++i)
            presented = p->present(image, W, H, nullptr, -1, 0x00417712u) == Result::Ok;
        std::printf("30 presents with setVsync(true): %lu ms\n", static_cast<unsigned long>(GetTickCount() - begin));
        say(presented && vsync() && show(p.get(), pixels, f) && differing(f, 0, 0, W, H) == 0, "setVsync(true): every pixel as drawn");
        setVsync(false);
        say(!vsync() && show(p.get(), pixels, f) && differing(f, 0, 0, W, H) == 0, "setVsync(false) again: every pixel as drawn");
    }
    l = Look();
    setLook(l);
    {
        const Image image{pixels.data(), W, H, W};
        say(p->present(image, W, H, nullptr, -1, 0) == Result::Ok, "Look() again: a present");
        std::vector<float> v;
        int w = 0, h = 0;
        say(!p->lastFrame(v, w, h), "without keepFrame nothing is kept");
    }
    p.reset();
    stop();
    return failures ? 1 : 0;
}
}  // namespace

int main()
{
    const int r = run();
    std::printf("Win32RHI look %s (%d checks, %d failed)\n", r == 0 ? "PASS" : r == 2 ? "NOT RUN" : "FAIL", checks, failures);
    return r;
}
