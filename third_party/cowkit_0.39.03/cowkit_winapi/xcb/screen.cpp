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
// CowKit 0.38.06, requested by Forrest Cowcat ("弄成可以接x11 server"): over a network (DISPLAY=host:0, VcXsrv and Xming from
// WSL) no Vulkan, only the rows and columns that have changed, and in small requests: Xming breaks the connection at large ones.
// To the screen.  Win32RHI's Vulkan first, then its OpenGL (CowKit 0.38.11, requested by Forrest Cowcat); where neither can (no
// graphics card, a remote X server), XPutImage.  YOURS_RHI=off: XPutImage; vulkan, opengl: only that one; software: also one
// made of software (for tests), alone or behind the name: YOURS_RHI=opengl,software.
// CowKit 0.38.11, requested by Forrest Cowcat (menus were slow to answer on WSLg while a game ran): the picture goes through memory
// shared with the server where that can be (MIT-SHM 1.2, a file descriptor: it also works between two containers), and no picture
// goes out while the server has not finished the one before: what the program draws meanwhile is shown together afterwards, and
// neither the program nor a click waits.  Menus and tips never go to the graphics card: starting it for each costs more than they.
// YOURS_SHM=off: without shared memory.  YOURS_REPORT=1: how many pictures and what they cost, every two seconds.
#include "platform.h"
#include "../../win32rhi/win32rhi.h"
#include "../../win32rhi/x11/x_picture.h"
#include <cstdlib>
#include <cstring>
#include <chrono>
namespace yours::platform {
namespace {
enum { Unknown, Card, Plain } way = Unknown;
std::string label = "XPutImage";
const char *shortLabel = "X11";
bool startCard() {
    if (way == Unknown) {
        auto env = std::getenv("YOURS_RHI");
        std::string want = env ? env : "", why;
        way = Plain;
        if (want == "off")
            return false;
        if (want.empty() && farAway()) { // this machine's graphics card is not the one at the other end
            label = "XPutImage, over the network";
            return false;
        }
        const bool software = want.find("software") != want.npos;
        std::string all;
        for (auto api : {win32rhi::Api::Vulkan, win32rhi::Api::OpenGL}) {
            const std::string name = win32rhi::key(api);
            // CowKit 0.38.12 (Forrest Cowcat's WSLg: black windows): where the server takes nothing from a graphics card, the picture
            // would go to the card and come back, only to be sent like any other.  By name it is done all the same
            if (api == win32rhi::Api::OpenGL && want.empty() && !win32rhi::x11::takesFromCard(link().c)) {
                all += (all.empty() ? "no " : "; no ") + std::string("OpenGL (this X server takes no pictures from a graphics card; YOURS_RHI=opengl uses it all the same)");
                continue;
            }
            if ((want.find("vulkan") != want.npos || want.find("opengl") != want.npos) && want.find(name) == want.npos)
                continue;
            if (win32rhi::start(api, software, why)) {
                way = Card;
                label = win32rhi::info();
                break;
            }
            all += (all.empty() ? "no " : "; no ") + std::string(win32rhi::displayName(api)) + " (" + why + ")";
        }
        std::fprintf(stderr, "YOURS: %s%s%s\n", way == Card ? label.c_str() : all.c_str(), way == Card && !all.empty() ? "; " : "",
                     way == Card ? all.c_str() : ", XPutImage");
    }
    return way == Card;
}
} // namespace
struct Cost { // YOURS_REPORT
    using Clock = std::chrono::steady_clock;
    bool on = std::getenv("YOURS_REPORT") != nullptr;
    unsigned pictures = 0, busy = 0;
    double ms = 0, most = 0;
    Clock::time_point since = Clock::now();
    void add(double t) {
        ++pictures;
        ms += t;
        most = std::max(most, t);
        const auto now = Clock::now();
        const double s = std::chrono::duration<double>(now - since).count();
        if (on && s >= 2) {
            std::fprintf(stderr, "YOURS: %.1f pictures a second, %.2f ms each, %.1f ms at most, put off %u times (%s)\n", pictures / s,
                         ms / pictures, most, busy, screenWay());
            pictures = busy = 0;
            ms = most = 0;
            since = now;
        }
    }
};
struct Shown {
    xcb_connection_t *c;
    xcb_screen_t *screen;
    xcb_window_t w;
    win32rhi::x11::XPicture plain{c, w};
    std::unique_ptr<win32rhi::Presenter> card{};
    std::vector<uint32_t> sent{}; // what the server's window shows, by rows
    int width{}, height{};
    Cost cost{};
    unsigned slow{};
};
const char *shortWay() { return shortLabel; }
const char *screenWay() { return label.c_str(); }
Shown *openScreen(xcb_connection_t *c, xcb_screen_t *screen, xcb_window_t w, bool small) {
    auto s = new Shown{c, screen, w};
    if (startCard() && !small) {
        win32rhi::NativeXcb target{c, w};
        std::string why;
        s->card.reset(win32rhi::createPresenter(&target, why));
        if (!s->card)
            std::fprintf(stderr, "YOURS: no %s window (%s), XPutImage\n", win32rhi::displayName(win32rhi::started()), why.c_str());
    }
    return s;
}
void closeScreen(Shown *s) {
    if (!s)
        return;
    s->card.reset();
    delete s;
}
void stopScreen() {
    if (way == Card)
        win32rhi::stop();
    way = Unknown;
    label = "XPutImage";
}
static void put(Shown &s, const Bitmap &b, bool whole) {
    if (!win32rhi::x11::XPicture::can(s.screen->root_depth)) {
        missing("X server without 24-bit colour");
        return;
    }
    RECT r{0, 0, b.w, b.h};
    if (!whole && s.width == b.w && s.height == b.h) {
        auto row = [&](const std::vector<uint32_t> &v, long y) { return v.data() + size_t(y) * size_t(b.w); };
        auto same = [&](long y) { return !std::memcmp(row(s.sent, y), row(b.pixels, y), size_t(b.w) * 4); };
        while (r.top < r.bottom && same(r.top))
            ++r.top;
        while (r.bottom > r.top && same(r.bottom - 1))
            --r.bottom;
        if (r.top == r.bottom)
            return;
        LONG left = b.w, right = 0;
        for (auto y = r.top; y < r.bottom; ++y) {
            auto was = row(s.sent, y), now = row(b.pixels, y);
            LONG x = 0;
            while (x < left && was[x] == now[x])
                ++x;
            left = std::min(left, x);
            x = b.w;
            while (x > right && was[x - 1] == now[x - 1])
                --x;
            right = std::max(right, x);
        }
        r.left = left;
        r.right = right;
    }
    s.plain.put(b.pixels.data(), b.w, b.h, s.screen->root_depth, r.left, r.top, r.right, r.bottom);
    s.sent = b.pixels;
    s.width = b.w;
    s.height = b.h;
}
bool show(Shown *s, const Bitmap &b, bool whole) {
    if (!s || b.w <= 0 || b.h <= 0)
        return true;
    if (s->plain.busy()) {
        ++s->cost.busy;
        return false;
    }
    const auto begin = Cost::Clock::now();
    auto took = [&] { return std::chrono::duration<double, std::milli>(Cost::Clock::now() - begin).count(); };
    if (s->card) {
        xcb_flush(s->c);
        win32rhi::Image image{b.pixels.data(), b.w, b.h, b.w};
        if (s->card->present(image, b.w, b.h, nullptr, -1, 0xd4d0c8) == win32rhi::Result::Ok) {
            const double ms = took();
            // A card behind a slow way to the window (WSLg: the picture may come back from the card and go to the server like any
            // other): if it holds the program up, picture after picture, the plain way is the faster one
            shortLabel = win32rhi::started() == win32rhi::Api::OpenGL ? "OpenGL" : "Vulkan";
            s->slow = ms > 9 ? s->slow + 1 : 0;
            if (s->slow < 40 || way != Card || std::getenv("YOURS_RHI")) {
                s->cost.add(ms);
                return true;
            }
            std::fprintf(stderr, "YOURS: %s takes %.0f ms a picture, XPutImage from now on for this window (YOURS_RHI=opengl keeps it)\n",
                         win32rhi::displayName(win32rhi::started()), ms);
        } else
            std::fprintf(stderr, "YOURS: %s failed on a window, XPutImage from now on\n", win32rhi::displayName(win32rhi::started()));
        s->card.reset();
        whole = true;
    }
    put(*s, b, whole);
    if (way != Card) // (a menu beside a card's window is not what is asked for)
        shortLabel = s->plain.shared() ? "X11 SHM" : "X11";
    s->cost.add(took());
    return true;
}
} // namespace yours::platform
