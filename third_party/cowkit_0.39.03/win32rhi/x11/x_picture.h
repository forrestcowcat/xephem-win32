/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * Win32RHI, requested by Forrest Cowcat.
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
// x_picture.h -- a picture to an X window without a graphics card (CowKit 0.38.12, was in cowkit_winapi/xcb/screen.cpp): through
// memory shared with the server (MIT-SHM 1.2, the memory goes over as a file descriptor, so the server may be in another container,
// as WSLg's is), else as PutImage requests.  Used by YOURS' windows and by the OpenGL presenter where the card cannot show.
#ifndef COWKIT_WIN32RHI_X_PICTURE_H
#define COWKIT_WIN32RHI_X_PICTURE_H
#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>
#include <sys/mman.h>
#include <sys/socket.h>
#include <sys/uio.h>
#include <unistd.h>
#include <vector>
#include <xcb/xcb.h>
#include <xcb/xcbext.h>
namespace win32rhi {
namespace x11 {
inline unsigned send(xcb_connection_t *c, void *request, size_t bytes, int flags, int fd = -1) {
    iovec parts[3]{}; // xcb wants two free ones in front
    parts[2].iov_base = request;
    parts[2].iov_len = bytes;
    const xcb_protocol_request_t what{1, nullptr, 0, uint8_t(flags & XCB_REQUEST_REPLY_FDS ? 0 : 1)};
    flags |= XCB_REQUEST_RAW; // major and minor are already in it
    int fds[1]{fd};
    return fd < 0 ? xcb_send_request(c, flags, parts + 2, &what) : xcb_send_request_with_fds(c, flags, parts + 2, &what, 1, fds);
}
inline uint8_t extension(xcb_connection_t *c, const char *name) { // its major opcode; 0: not there
    uint8_t major = 0;
    if (auto e = xcb_query_extension_reply(c, xcb_query_extension(c, uint16_t(std::strlen(name)), name), nullptr)) {
        major = e->present ? e->major_opcode : 0;
        std::free(e);
    }
    return major;
}
inline bool farAway(xcb_connection_t *c) { // over a network, not over this machine's own socket
    sockaddr_storage a{};
    socklen_t n = sizeof a;
    return c && !getsockname(xcb_get_file_descriptor(c), reinterpret_cast<sockaddr *>(&a), &n) && a.ss_family != AF_UNIX;
}
// Does the server take pictures straight from a graphics card?  DRI3 with a device behind it, or NVIDIA's own way.  Without
// (WSLg, Xvfb, a network) each picture comes back from the card and goes to the server as any other.
inline bool takesFromCard(xcb_connection_t *c) {
    if (farAway(c))
        return false;
    if (extension(c, "NV-GLX"))
        return true;
    const uint8_t major = extension(c, "DRI3");
    if (!major)
        return false;
    struct { uint8_t major, minor; uint16_t length; uint32_t drawable, provider; } open{major, 1, 3, xcb_setup_roots_iterator(xcb_get_setup(c)).data->root, 0};
    xcb_generic_error_t *error = nullptr;
    auto answer = static_cast<xcb_generic_reply_t *>(xcb_wait_for_reply(c, send(c, &open, sizeof open, XCB_REQUEST_CHECKED | XCB_REQUEST_REPLY_FDS), &error));
    std::free(error);
    if (!answer)
        return false;
    const bool ok = answer->pad0 == 1; // how many descriptors
    if (ok)
        close(xcb_get_reply_fds(c, answer, sizeof(xcb_generic_reply_t) + 24)[0]);
    std::free(answer);
    return ok;
}
class XPicture { // for one window
public:
    XPicture(xcb_connection_t *c, xcb_window_t w) : c(c), w(w) {}
    XPicture(const XPicture &) = delete;
    XPicture &operator=(const XPicture &) = delete;
    ~XPicture() {
        if (asked)
            xcb_discard_reply(c, asked);
        drop();
        if (gc)
            xcb_free_gc(c, gc);
    }
    static bool can(int depth) { return depth == 24 || depth == 32; }
    bool shared() const { return at != nullptr; }
    bool busy() { // the server has not finished with the last picture
        if (!asked)
            return false;
        void *answer = nullptr;
        xcb_generic_error_t *error = nullptr;
        if (!xcb_poll_for_reply(c, asked, &answer, &error))
            return true;
        std::free(answer);
        std::free(error);
        asked = 0;
        return false;
    }
    // pixels: 0xAARRGGBB, `wide` a row; the part left, top, right, bottom goes
    void put(const uint32_t *pixels, int wide, int high, int depth, int left, int top, int right, int bottom) {
        if (left >= right || top >= bottom)
            return;
        if (asked) { // who did not ask busy() waits here
            std::free(xcb_wait_for_reply(c, asked, nullptr));
            asked = 0;
        }
        if (!gc) {
            gc = xcb_generate_id(c);
            xcb_create_gc(c, gc, w, 0, nullptr);
        }
        const bool swap = xcb_get_setup(c)->image_byte_order != XCB_IMAGE_ORDER_LSB_FIRST;
        const size_t row = size_t(right - left);
        if (!swap && memory(size_t(wide) * size_t(high) * 4)) {
            for (int y = top; y < bottom; ++y)
                std::memcpy(at + size_t(y) * size_t(wide) + left, pixels + size_t(y) * size_t(wide) + left, row * 4);
            struct {
                uint8_t major, minor;
                uint16_t length;
                uint32_t window, gc;
                uint16_t width, height, x, y, w, h;
                int16_t toX, toY;
                uint8_t depth, format, event, pad;
                uint32_t segment, offset;
            } picture{major, 3, 10, w, gc, uint16_t(wide), uint16_t(high), uint16_t(left), uint16_t(top), uint16_t(row), uint16_t(bottom - top),
                      int16_t(left), int16_t(top), uint8_t(depth), XCB_IMAGE_FORMAT_Z_PIXMAP, 0, 0, id, 0};
            static_assert(sizeof picture == 40, "MIT-SHM PutImage");
            send(c, &picture, sizeof picture, 0);
        } else {
            // xcb counts the largest request in 4-byte units: one pixel each here
            size_t most = xcb_get_maximum_request_length(c) - 16;
            if (farAway(c))
                most = std::min<size_t>(most, 16000); // 64 KB: no big requests
            most = std::max(most, row);
            const int rows = int(std::min<size_t>(most / row, 65535));
            std::vector<uint32_t> piece;
            for (int y = top; y < bottom; y += rows) {
                const int n = std::min(rows, bottom - y);
                piece.clear();
                for (int k = y; k < y + n; ++k) {
                    auto from = pixels + size_t(k) * size_t(wide) + left;
                    piece.insert(piece.end(), from, from + row);
                }
                if (swap)
                    for (auto &v : piece)
                        v = __builtin_bswap32(v);
                xcb_put_image(c, XCB_IMAGE_FORMAT_Z_PIXMAP, w, gc, uint16_t(row), uint16_t(n), int16_t(left), int16_t(y), 0, uint8_t(depth),
                              uint32_t(piece.size() * 4), reinterpret_cast<const uint8_t *>(piece.data()));
            }
        }
        asked = xcb_get_input_focus(c).sequence; // its answer: the server is done with the picture
        xcb_flush(c);
    }
private:
    void drop() {
        if (!at)
            return;
        struct { uint8_t major, minor; uint16_t length; uint32_t segment; } detach{major, 2, 2, id};
        send(c, &detach, sizeof detach, 0);
        munmap(at, bytes);
        at = nullptr;
        bytes = 0;
    }
    bool memory(size_t want) {
        if (at && bytes >= want)
            return true;
        if (without)
            return false;
        if (!major) {
            const auto env = std::getenv("YOURS_SHM");
            if ((env && std::string(env) == "off") || farAway(c) || !(major = extension(c, "MIT-SHM"))) {
                without = true;
                return false;
            }
        }
        drop();
        want += want / 4; // a window being made larger does not start again at every step
        const int fd = memfd_create("cowkit", MFD_CLOEXEC);
        void *p = fd >= 0 && !ftruncate(fd, off_t(want)) ? mmap(nullptr, want, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0) : MAP_FAILED;
        if (p == MAP_FAILED) {
            if (fd >= 0)
                ::close(fd);
            without = true;
            return false;
        }
        id = xcb_generate_id(c);
        struct { uint8_t major, minor; uint16_t length; uint32_t segment; uint8_t readOnly, pad[3]; } attach{major, 6, 3, id, 1, {}};
        const xcb_void_cookie_t k{send(c, &attach, sizeof attach, XCB_REQUEST_CHECKED, fd)}; // xcb closes fd
        if (auto e = xcb_request_check(c, k)) { // a server that has only the old kind, or cannot take descriptors
            std::free(e);
            munmap(p, want);
            without = true;
            return false;
        }
        at = static_cast<uint32_t *>(p);
        bytes = want;
        return true;
    }
    xcb_connection_t *c;
    xcb_window_t w;
    xcb_gcontext_t gc = 0;
    unsigned asked = 0;
    bool without = false;
    uint8_t major = 0;
    uint32_t id = 0, *at = nullptr;
    size_t bytes = 0;
};
} // namespace x11
} // namespace win32rhi
#endif
