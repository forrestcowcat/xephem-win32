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
// To the screen.  Win32RHI's Vulkan first; where it can not (no libvulkan, no graphics card, a remote X server),
// XPutImage.  YOURS_RHI=off: XPutImage; YOURS_RHI=software: also a Vulkan made of software (for tests).
#include "platform.h"
#include "../../win32rhi/win32rhi.h"
#include <cstdlib>
#include <cstring>
namespace yours::platform {
namespace {
enum { Unknown, Card, Plain } way = Unknown;
std::string label = "XPutImage";
bool startCard() {
    if (way == Unknown) {
        auto env = std::getenv("YOURS_RHI");
        std::string want = env ? env : "", why;
        way = Plain;
        if (want == "off")
            return false;
        if (win32rhi::start(win32rhi::Api::Vulkan, want == "software", why)) {
            way = Card;
            label = win32rhi::info();
            if (env)
                std::fprintf(stderr, "YOURS: %s\n", label.c_str());
        } else
            std::fprintf(stderr, "YOURS: no Vulkan (%s), XPutImage\n", why.c_str());
    }
    return way == Card;
}
} // namespace
struct Shown {
    xcb_connection_t *c;
    xcb_screen_t *screen;
    xcb_window_t w;
    xcb_gcontext_t gc{};
    std::unique_ptr<win32rhi::Presenter> card{};
};
const char *screenWay() { return label.c_str(); }
Shown *openScreen(xcb_connection_t *c, xcb_screen_t *screen, xcb_window_t w) {
    auto s = new Shown{c, screen, w};
    if (startCard()) {
        win32rhi::NativeXcb target{c, w};
        std::string why;
        s->card.reset(win32rhi::createPresenter(&target, why));
        if (!s->card)
            std::fprintf(stderr, "YOURS: no Vulkan window (%s), XPutImage\n", why.c_str());
    }
    return s;
}
void closeScreen(Shown *s) {
    if (!s)
        return;
    s->card.reset();
    if (s->gc)
        xcb_free_gc(s->c, s->gc);
    delete s;
}
void stopScreen() {
    if (way == Card)
        win32rhi::stop();
    way = Unknown;
    label = "XPutImage";
}
static void put(Shown &s, const Bitmap &b) {
    if (s.screen->root_depth != 24 && s.screen->root_depth != 32) {
        missing("X server without 24-bit colour");
        return;
    }
    if (!s.gc) {
        s.gc = xcb_generate_id(s.c);
        xcb_create_gc(s.c, s.gc, s.w, 0, nullptr);
    }
    bool swap = xcb_get_setup(s.c)->image_byte_order != XCB_IMAGE_ORDER_LSB_FIRST;
    // xcb counts the largest request in 4-byte units: one pixel each here
    size_t most = xcb_get_maximum_request_length(s.c) - 16;
    int rows = std::max(1, int(std::min<size_t>(most / size_t(b.w), 65535)));
    std::vector<uint32_t> turned;
    for (int y = 0; y < b.h; y += rows) {
        int n = std::min(rows, b.h - y);
        auto from = b.pixels.data() + size_t(y) * b.w;
        if (swap) {
            turned.assign(from, from + size_t(n) * b.w);
            for (auto &v : turned)
                v = __builtin_bswap32(v);
            from = turned.data();
        }
        xcb_put_image(s.c, XCB_IMAGE_FORMAT_Z_PIXMAP, s.w, s.gc, uint16_t(b.w), uint16_t(n), 0, int16_t(y), 0,
                      s.screen->root_depth, uint32_t(size_t(n) * b.w * 4), reinterpret_cast<const uint8_t *>(from));
    }
    xcb_flush(s.c);
}
void show(Shown *s, const Bitmap &b) {
    if (!s || b.w <= 0 || b.h <= 0)
        return;
    if (s->card) {
        xcb_flush(s->c);
        win32rhi::Image image{b.pixels.data(), b.w, b.h, b.w};
        if (s->card->present(image, b.w, b.h, nullptr, -1, 0xd4d0c8) == win32rhi::Result::Ok)
            return;
        std::fprintf(stderr, "YOURS: Vulkan failed on a window, XPutImage from now on\n");
        s->card.reset();
    }
    put(*s, b);
}
} // namespace yours::platform
