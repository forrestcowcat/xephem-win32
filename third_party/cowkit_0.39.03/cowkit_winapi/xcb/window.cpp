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
// X windows and the X server's events.  One X window per top-level HWND; children are drawn and hit inside it,
// as in the Qt backend.  English keyboard; input methods (Chinese): NOT PORTED YET, put off by Forrest Cowcat.
#include "platform.h"
#include "../include/yours.h"
#include "../../win32rhi/x11/x_picture.h"
#include <cstdlib>
#include <cstring>
#include <deque>
#include <fcntl.h>
#include <chrono>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>
#include <utility>
namespace yours::platform {
static void askState(HWND h, bool on, const char *one, const char *two);
namespace {
xcb_connection_t *c{};
xcb_screen_t *screen{};
xcb_atom_t protocols, closing, name, utf, kind, kindDialog, kindNormal;
struct View {
    xcb_window_t x{};
    Shown *shown{};
    bool mapped{}, dirty{}, exposed{}, focus{}, whole{true};
    unsigned asked{}; // the sequence number of our last configure: older answers are about the size before it
    RECT area{};
    std::wstring title;
    POINT least{1, 1};
    bool menu{}, fixed{}, bare{}, all{}; // outside the window manager; one size only; no title and border; the whole screen
};
std::map<HWND, View> views;
xcb_get_keyboard_mapping_reply_t *keymap{};
bool syncing{};
int bell[2]{-1, -1}; // a pipe: another thread wakes this one up
std::map<int, xcb_cursor_t> made; // CreateCursor
xcb_timestamp_t lately{XCB_CURRENT_TIME}; // the last key's or button's time: what a selection is taken with
std::deque<xcb_generic_event_t *> later; // read while the clipboard waited for its answer
HWND holder{}; // the window the pointer is grabbed for
View *view(HWND h) {
    auto i = views.find(GetAncestor(h, GA_ROOT));
    return i == views.end() ? nullptr : &i->second;
}
HWND owner(xcb_window_t x) {
    for (auto &v : views)
        if (v.second.x == x)
            return v.first;
    return nullptr;
}
void readKeys() {
    std::free(keymap);
    auto s = xcb_get_setup(c);
    keymap = xcb_get_keyboard_mapping_reply(
        c, xcb_get_keyboard_mapping(c, s->min_keycode, uint8_t(s->max_keycode - s->min_keycode + 1)), nullptr);
}
uint32_t symbol(int code, int column) {
    int per = keymap ? keymap->keysyms_per_keycode : 0, i = (code - xcb_get_setup(c)->min_keycode) * per + column;
    if (column >= per || i < 0 || i >= xcb_get_keyboard_mapping_keysyms_length(keymap))
        return 0;
    return xcb_get_keyboard_mapping_keysyms(keymap)[i];
}
wchar_t letter(uint32_t s) {
    if ((s >= 32 && s < 127) || (s >= 0xa0 && s < 256))
        return wchar_t(s);
    if ((s & 0xff000000u) == 0x01000000u)
        return wchar_t(s & 0xffffff);
    if (s >= 0xffaa && s <= 0xffb9) // keypad * + , - . / 0-9
        return wchar_t(s - 0xff80);
    switch (s) {
    case 0xff08:
        return 8;
    case 0xff09:
    case 0xfe20:
        return 9;
    case 0xff0d:
    case 0xff8d:
        return 13;
    case 0xff1b:
        return 27;
    }
    return 0;
}
UINT virtualKey(uint32_t s, uint32_t digit) {
    if (digit >= 0xffb0 && digit <= 0xffb9) // the keypad, Num Lock on
        return 0x60 + digit - 0xffb0;
    if (s >= 'a' && s <= 'z')
        return s - 32;
    if ((s >= 'A' && s <= 'Z') || (s >= '0' && s <= '9') || s == ' ')
        return s;
    if (s >= 0xffbe && s <= 0xffd5) // F1..F24
        return 0x70 + s - 0xffbe;
    static const std::map<uint32_t, UINT> others{
        {0xff08, 8},    {0xff09, 9},    {0xfe20, 9},    {0xff0d, 13},   {0xff8d, 13},   {0xff13, 19},
        {0xff1b, 27},   {0xff50, 36},   {0xff51, 37},   {0xff52, 38},   {0xff53, 39},   {0xff54, 40},
        {0xff55, VK_PRIOR}, {0xff56, VK_NEXT},   {0xff57, 35},   {0xff63, 45},   {0xffff, 46},   {0xff95, 36},
        {0xff96, 37},   {0xff97, 38},   {0xff98, 39},   {0xff99, 40},   {0xff9a, VK_PRIOR}, {0xff9b, VK_NEXT},
        {0xff9c, 35},   {0xff9e, 45},   {0xff9f, 46},   {0xffe1, 16},   {0xffe2, 16},   {0xffe3, 17},
        {0xffe4, 17},   {0xffe9, 18},   {0xffea, 18},   {0xffe5, 20},   {0xff7f, 0x90}, {0xffaa, 0x6a},
        {0xffab, 0x6b}, {0xffad, 0x6d}, {0xffae, 0x6e}, {0xffaf, 0x6f}, {';', 0xba},    {'=', 0xbb},
        {',', 0xbc},    {'-', 0xbd},    {'.', 0xbe},    {'/', 0xbf},    {'`', 0xc0},    {'[', 0xdb},
        {'\\', 0xdc},   {']', 0xdd},    {'\'', 0xde}};
    auto i = others.find(s);
    return i == others.end() ? 0 : i->second;
}
UINT buttons(uint32_t state) {
    return (state & XCB_BUTTON_MASK_1 ? MK_LBUTTON : 0) | (state & XCB_BUTTON_MASK_2 ? MK_MBUTTON : 0) |
           (state & XCB_BUTTON_MASK_3 ? MK_RBUTTON : 0) | (state & XCB_MOD_MASK_SHIFT ? MK_SHIFT : 0) |
           (state & XCB_MOD_MASK_CONTROL ? MK_CONTROL : 0);
}
HWND target(HWND h) { return focused && GetAncestor(focused, GA_ROOT) == h ? focused : h; }

void pointer(HWND root, UINT m, WPARAM keys, POINT p, bool press) {
    if (!reachable(root))
        return;
    p.y-=inset(root);
    auto h = captured ? captured : hitChild(root, p);
    if (!h)
        return;
    if (!ClientToScreen(root, &p))
        return;
    pointerAt(p, root); // GetCursorPos and MSG.pt (CowKit 0.38.01, as W3b's qt/window.cpp)
    if (!ScreenToClient(h, &p) || !reachable(h))
        return;
    if (press && acceptsPointerFocus(h))
        SetFocus(h);
    PostMessageW(h, pointerMessage(h,m,p), keys, MAKELPARAM(p.x, p.y));
}
void button(const xcb_button_press_event_t &e, bool down) {
    lately = e.time;
    auto root = owner(e.event);
    if (!root)
        return;
    POINT p{e.event_x, e.event_y};
    if (e.detail == 4 || e.detail == 5) { // the wheel
        if (down && reachable(root)) {
            p.y-=inset(root);
            ClientToScreen(root, &p);
            pointerAt(p, root);
            if (auto to = wheelTarget(root, p))
                PostMessageW(to, WM_MOUSEWHEEL, MAKEWPARAM(buttons(e.state), e.detail == 4 ? 120 : -120),
                             MAKELPARAM(p.x, p.y));
        }
        return;
    }
    UINT m = e.detail == 1 ? WM_LBUTTONDOWN : e.detail == 2 ? WM_MBUTTONDOWN : e.detail == 3 ? WM_RBUTTONDOWN : 0;
    if (!m)
        return;
    // X tells the buttons before the event, Windows those after it
    uint32_t bit = XCB_BUTTON_MASK_1 << (e.detail - 1), state = down ? e.state | bit : e.state & ~bit;
    if (down && !views[root].focus) // no window manager, or one that leaves it to us
        xcb_set_input_focus(c, XCB_INPUT_FOCUS_PARENT, e.event, e.time);
    pointer(root, m + (down ? 0 : 1), buttons(state), p, down);
}
void keyboard(const xcb_key_press_event_t &e, bool down) {
    lately = e.time;
    auto root = owner(e.event);
    if (!root)
        return;
    bool shift = e.state & XCB_MOD_MASK_SHIFT, caps = e.state & XCB_MOD_MASK_LOCK, num = e.state & XCB_MOD_MASK_2;
    int group = (e.state >> 13 & 3) == 1 && symbol(e.detail, 2) ? 2 : 0;
    auto base = symbol(e.detail, group), upper = symbol(e.detail, group + 1);
    bool pad = upper >= 0xffaa && upper <= 0xffb9;
    uint32_t s = pad ? (num != shift ? upper : base) : shift && upper ? upper : base;
    if (caps && base >= 'a' && base <= 'z')
        s = shift ? base : base - 32;
    auto k = virtualKey(base, pad && num != shift ? upper : 0);
    const bool right = base == 0xffe2 || base == 0xffe4 || base == 0xffea; // Shift_R, Control_R, Alt_R
    if (k)
        physicalKey(k, down, right); // GetAsyncKeyState and DirectInput hear of it whoever has the focus
    // a program may have made another window of its own active that is not to be seen: the keys are for that one
    if (!reachable(root) && focused)
        root = GetAncestor(focused, GA_ROOT);
    auto h = target(root);
    if (!reachable(root) || !reachable(h))
        return;
    // with Alt, and F10: the messages for the menu, which is what Windows' programs expect
    const bool alt = (e.state & XCB_MOD_MASK_1) && !(e.state & XCB_MOD_MASK_CONTROL), sys = alt || k == VK_F10;
    if (!down) {
        if (k)
            key(h, sys ? WM_SYSKEYUP : WM_KEYUP, k, 0, right);
        return;
    }
    auto t = letter(s);
    if (e.state & XCB_MOD_MASK_CONTROL)
        t = base >= 'a' && base <= 'z' ? wchar_t(base - 96) : 0;
    if (k)
        key(h, sys ? WM_SYSKEYDOWN : WM_KEYDOWN, k, t, right);
    else if (t)
        PostMessageW(h, WM_CHAR, t, 1);
}
void moved(const xcb_configure_notify_event_t &e) {
    auto h = owner(e.window);
    if (!h)
        return;
    auto &v = views[h];
    if (int16_t(uint16_t(e.sequence - v.asked)) < 0)
        return;
    POINT at{e.x, e.y};
    if (!(e.response_type & 0x80)) { // from the server: inside the window manager's frame, not on the screen
        auto r = xcb_translate_coordinates_reply(c, xcb_translate_coordinates(c, e.window, screen->root, 0, 0), nullptr);
        if (!r)
            return;
        at = {r->dst_x, r->dst_y};
        std::free(r);
    }
    auto old = v.area;
    v.area = {at.x, at.y, at.x + e.width, at.y + e.height};
    bool go = old.left != at.x || old.top != at.y;
    bool size = old.right - old.left != e.width || old.bottom - old.top != e.height;
    if (!go && !size)
        return;
    syncing = bySystem = true;
    SetWindowPos(h, nullptr, at.x, at.y, e.width, e.height,
                 SWP_NOZORDER | SWP_NOACTIVATE | (go ? 0 : SWP_NOMOVE) | (size ? 0 : SWP_NOSIZE | SWP_NOREDRAW));
    syncing = bySystem = false;
    movedByUser(h);
}
void event(xcb_generic_event_t *g) {
    if (clipboardEvent(g))
        return;
    switch (g->response_type & 0x7f) {
    case 0: {
        auto e = reinterpret_cast<xcb_generic_error_t *>(g);
        // A window may go between its event and our answer (BadWindow, BadMatch of SetInputFocus).
        if (e->error_code != XCB_WINDOW && !(e->error_code == XCB_MATCH && e->major_code == XCB_SET_INPUT_FOCUS))
            std::fprintf(stderr, "YOURS: X error %d, request %d\n", e->error_code, e->major_code);
        break;
    }
    case XCB_EXPOSE: {
        auto e = reinterpret_cast<xcb_expose_event_t *>(g);
        if (auto h = owner(e->window))
            views[h].dirty = views[h].exposed = views[h].whole = true;
        break;
    }
    case XCB_CONFIGURE_NOTIFY:
        moved(*reinterpret_cast<xcb_configure_notify_event_t *>(g));
        break;
    case XCB_MOTION_NOTIFY: {
        auto e = reinterpret_cast<xcb_motion_notify_event_t *>(g);
        if (auto h = owner(e->event))
            pointer(h, WM_MOUSEMOVE, buttons(e->state), {e->event_x, e->event_y}, false);
        break;
    }
    case XCB_BUTTON_PRESS:
    case XCB_BUTTON_RELEASE:
        button(*reinterpret_cast<xcb_button_press_event_t *>(g), (g->response_type & 0x7f) == XCB_BUTTON_PRESS);
        break;
    case XCB_KEY_PRESS:
    case XCB_KEY_RELEASE:
        keyboard(*reinterpret_cast<xcb_key_press_event_t *>(g), (g->response_type & 0x7f) == XCB_KEY_PRESS);
        break;
    case XCB_FOCUS_IN:
    case XCB_FOCUS_OUT: {
        auto e = reinterpret_cast<xcb_focus_in_event_t *>(g);
        auto h = owner(e->event);
        if (!h || e->mode == XCB_NOTIFY_MODE_GRAB || e->mode == XCB_NOTIFY_MODE_UNGRAB ||
            e->detail == XCB_NOTIFY_DETAIL_POINTER)
            break;
        bool in = (g->response_type & 0x7f) == XCB_FOCUS_IN;
        views[h].focus = in;
        if (in)
            SetFocus(target(h));
        else {
            releaseKeys();
            if (captured && GetAncestor(captured, GA_ROOT) == h) // another window is active: the capture is lost
                ReleaseCapture();
            if (focused && GetAncestor(focused, GA_ROOT) == h)
                SetFocus(nullptr);
        }
        break;
    }
    case XCB_LEAVE_NOTIFY:
        if (reinterpret_cast<xcb_leave_notify_event_t *>(g)->mode == XCB_NOTIFY_MODE_NORMAL)
            pointerAway();
        break;
    case XCB_CLIENT_MESSAGE: {
        auto e = reinterpret_cast<xcb_client_message_event_t *>(g);
        auto h = owner(e->window);
        if (h && e->type == protocols && e->data.data32[0] == closing && reachable(h))
            PostMessageW(h, WM_CLOSE, 0, 0);
        break;
    }
    case XCB_MAPPING_NOTIFY:
        readKeys();
        break;
    }
}
bool drain() {
    bool any = false;
    // Of the mouse's movements in a row only the newest counts, as in Windows
    auto type = [](xcb_generic_event_t *g) { return g->response_type & 0x7f; };
    auto next = [&]() -> xcb_generic_event_t * {
        if (later.empty())
            return xcb_poll_for_event(c);
        auto g = later.front();
        later.pop_front();
        return g;
    };
    xcb_generic_event_t *g = next();
    while (g) {
        any = true;
        auto after = next();
        if (type(g) == XCB_MOTION_NOTIFY && after && type(after) == XCB_MOTION_NOTIFY &&
            reinterpret_cast<xcb_motion_notify_event_t *>(g)->event ==
                reinterpret_cast<xcb_motion_notify_event_t *>(after)->event) {
            std::free(g);
            g = after;
            continue;
        }
        // A key held down: X sends up + down at the same moment, Windows only the down
        if (type(g) == XCB_KEY_RELEASE && after && type(after) == XCB_KEY_PRESS) {
            auto a = reinterpret_cast<xcb_key_press_event_t *>(g), b = reinterpret_cast<xcb_key_press_event_t *>(after);
            if (a->detail == b->detail && a->time == b->time) {
                std::free(g);
                g = after;
                continue;
            }
        }
        event(g);
        std::free(g);
        g = after;
    }
    return any;
}
void repaint() {
    for (auto &v : views)
        if (v.second.dirty && v.second.exposed) {
            auto s = yours::screen(v.first);
            if (s && !show(v.second.shown, *s, v.second.whole))
                continue; // the server is not that far yet (CowKit 0.38.11)
            v.second.dirty = v.second.whole = false;
        }
}
void title(View &v, const std::wstring &s) {
    if (v.title == s)
        return;
    v.title = s;
    std::string plain, u = utf8(s);
    for (auto w : s)
        plain += uint32_t(w) < 256 ? char(w) : '?';
    xcb_change_property(c, XCB_PROP_MODE_REPLACE, v.x, XCB_ATOM_WM_NAME, XCB_ATOM_STRING, 8, uint32_t(plain.size()),
                        plain.data());
    xcb_change_property(c, XCB_PROP_MODE_REPLACE, v.x, name, utf, 8, uint32_t(u.size()), u.data());
}
} // namespace
xcb_atom_t atom(const char *s) {
    auto r = xcb_intern_atom_reply(c, xcb_intern_atom(c, 0, uint16_t(std::strlen(s)), s), nullptr);
    auto a = r ? r->atom : xcb_atom_t(XCB_ATOM_NONE);
    std::free(r);
    return a;
}
bool farAway() { return win32rhi::x11::farAway(c); }
Link link() {
    boot();
    return {c, screen, lately};
}
xcb_generic_event_t *waitFor(const std::function<bool(const xcb_generic_event_t *)> &wanted, int ms) {
    auto end = GetTickCount64() + uint64_t(ms);
    xcb_flush(c);
    for (;;) {
        while (auto g = xcb_poll_for_event(c)) {
            if (wanted(g))
                return g;
            later.push_back(g);
        }
        auto now = GetTickCount64();
        if (now >= end || xcb_connection_has_error(c))
            return nullptr;
        pollfd f{xcb_get_file_descriptor(c), POLLIN, 0};
        poll(&f, 1, int(end - now));
    }
}
void boot() {
    if (c)
        return;
    int which = 0;
    c = xcb_connect(nullptr, &which);
    if (xcb_connection_has_error(c)) {
        auto d = std::getenv("DISPLAY");
        std::fprintf(stderr, "YOURS: no X server (DISPLAY=%s)\n", d ? d : "");
        std::exit(1);
    }
    auto i = xcb_setup_roots_iterator(xcb_get_setup(c));
    while (which-- && i.rem > 1)
        xcb_screen_next(&i);
    screen = i.data;
    protocols = atom("WM_PROTOCOLS");
    closing = atom("WM_DELETE_WINDOW");
    name = atom("_NET_WM_NAME");
    utf = atom("UTF8_STRING");
    kind = atom("_NET_WM_WINDOW_TYPE");
    kindDialog = atom("_NET_WM_WINDOW_TYPE_DIALOG");
    kindNormal = atom("_NET_WM_WINDOW_TYPE_NORMAL");
    readKeys();
    if (bell[0] < 0 && pipe2(bell, O_CLOEXEC | O_NONBLOCK))
        bell[0] = bell[1] = -1;
    // Registered here, not a static object: this way it runs before Win32RHI's own statics go
    static bool once = !std::atexit(shutdown);
    (void)once;
}
void shutdown() {
    if (!c)
        return;
    for (auto &v : views)
        closeScreen(v.second.shown);
    views.clear();
    closeClipboard();
    for (auto g : later)
        std::free(g);
    later.clear();
    stopScreen();
    closeFonts();
    std::free(keymap);
    keymap = nullptr;
    xcb_disconnect(c);
    c = nullptr;
}
namespace {
// How long the program did not come for its messages, which is how long a click waited here (CowKit 0.38.11): yoursReport(),
// and every two seconds with YOURS_REPORT=1
struct Away {
    using Clock = std::chrono::steady_clock;
    const bool say = std::getenv("YOURS_REPORT") != nullptr;
    Clock::time_point left{}, since = Clock::now();
    double most = 0, last = 0;
    void back() {
        if (left == Clock::time_point{})
            return;
        const auto now = Clock::now();
        most = std::max(most, std::chrono::duration<double, std::milli>(now - left).count());
        if (now - since >= std::chrono::seconds(2)) {
            if (say)
                std::fprintf(stderr, "YOURS: a message waited %.0f ms at most for the program\n", most);
            since = now;
            last = most;
            most = 0;
        }
    }
} away;
} // namespace
void pump(int ms) {
    away.back();
    struct Leave {
        ~Leave() {
            away.left = Away::Clock::now();
        }
    } leave;
    boot();
    bool any = drain();
    repaint();
    xcb_flush(c);
    if (xcb_connection_has_error(c)) {
        std::fprintf(stderr, "YOURS: the connection to the X server broke\n");
        std::exit(1);
    }
    // repaint() may have read events into xcb's queue while it waited for an answer
    if (any || !ms || !later.empty() || drain())
        return;
    std::vector<pollfd> f{{xcb_get_file_descriptor(c), POLLIN, 0}, {bell[0], POLLIN, 0}};
    for (int fd : socketFds())
        f.push_back({fd, POLLIN, 0});
    poll(f.data(), nfds_t(f.size()), ms);
    char gone[64];
    while (bell[0] >= 0 && read(bell[0], gone, sizeof gone) > 0) {}
    drain();
    repaint();
    xcb_flush(c);
}
POINT origin(HWND, POINT fallback) { return fallback; }
void raise(HWND h) {
    auto v = view(h);
    if (!v || !v->mapped)
        return;
    uint32_t above = XCB_STACK_MODE_ABOVE;
    xcb_configure_window(c, v->x, XCB_CONFIG_WINDOW_STACK_MODE, &above);
    xcb_client_message_event_t e{}; // and the window manager, if there is one: it may be minimized
    e.response_type = XCB_CLIENT_MESSAGE;
    e.format = 32;
    e.window = v->x;
    e.type = atom("_NET_ACTIVE_WINDOW");
    e.data.data32[0] = 1;
    e.data.data32[1] = lately;
    xcb_send_event(c, 0, screen->root, XCB_EVENT_MASK_SUBSTRUCTURE_NOTIFY | XCB_EVENT_MASK_SUBSTRUCTURE_REDIRECT,
                   reinterpret_cast<char *>(&e));
    xcb_flush(c);
}
void wake() {
    char c = 0;
    if (bell[1] >= 0 && write(bell[1], &c, 1) < 0) {} // full: it will wake up anyway
}
void makeCursor(int id, int hotX, int hotY, int w, int h, const std::vector<unsigned char> &seen, const std::vector<unsigned char> &white) {
    boot();
    // X has cursors of two colours and a mask, of one bit a pixel: the server says which end of the byte is the left one
    const auto setup = xcb_get_setup(c);
    const size_t from = size_t(w + 7) / 8, pad = setup->bitmap_format_scanline_pad / 8u, to = (from + pad - 1) / pad * pad;
    const bool low = setup->bitmap_format_bit_order == XCB_IMAGE_ORDER_LSB_FIRST;
    const size_t unit = setup->bitmap_format_scanline_unit / 8u;
    const bool swap = (setup->image_byte_order == XCB_IMAGE_ORDER_LSB_FIRST) != low;
    auto pixmap = [&](const std::vector<unsigned char> &v) {
        std::vector<uint8_t> out(to * size_t(h));
        for (size_t y = 0; y < size_t(h); ++y)
            for (size_t x = 0; x < from; ++x) {
                unsigned b = v[y * from + x];
                if (low)
                    b = (b * 0x0202020202ull & 0x010884422010ull) % 1023;
                size_t at = swap ? x / unit * unit + (unit - 1 - x % unit) : x;
                out[y * to + at] = uint8_t(b);
            }
        auto p = xcb_generate_id(c), g = xcb_generate_id(c);
        xcb_create_pixmap(c, 1, p, screen->root, uint16_t(w), uint16_t(h));
        xcb_create_gc(c, g, p, 0, nullptr);
        xcb_put_image(c, XCB_IMAGE_FORMAT_XY_PIXMAP, p, g, uint16_t(w), uint16_t(h), 0, 0, 0, 1, uint32_t(out.size()), out.data());
        xcb_free_gc(c, g);
        return p;
    };
    auto front = pixmap(white), mask = pixmap(seen), cursor = xcb_generate_id(c);
    xcb_create_cursor(c, cursor, front, mask, 65535, 65535, 65535, 0, 0, 0, uint16_t(hotX), uint16_t(hotY));
    xcb_free_pixmap(c, front);
    xcb_free_pixmap(c, mask);
    made[id] = cursor;
}
void beep() {
    boot();
    xcb_bell(c, 0);
    xcb_flush(c);
}
static void askState(HWND h, bool on, const char *one, const char *two) {
    auto v = view(h);
    if (!v)
        return;
    xcb_client_message_event_t e{};
    e.response_type = XCB_CLIENT_MESSAGE;
    e.format = 32;
    e.window = v->x;
    e.type = atom("_NET_WM_STATE");
    e.data.data32[0] = on;
    e.data.data32[1] = atom(one);
    e.data.data32[2] = two ? atom(two) : 0;
    e.data.data32[3] = 1;
    xcb_send_event(c, 0, screen->root, XCB_EVENT_MASK_SUBSTRUCTURE_REDIRECT | XCB_EVENT_MASK_SUBSTRUCTURE_NOTIFY, reinterpret_cast<char *>(&e));
    xcb_flush(c);
}
void setWindowState(HWND h, int state) {
    auto v = view(h);
    if (!v)
        return;
    if (state == 1) {
        xcb_client_message_event_t e{};
        e.response_type = XCB_CLIENT_MESSAGE;
        e.format = 32;
        e.window = v->x;
        e.type = atom("WM_CHANGE_STATE");
        e.data.data32[0] = 3; // IconicState
        xcb_send_event(c, 0, screen->root, XCB_EVENT_MASK_SUBSTRUCTURE_REDIRECT | XCB_EVENT_MASK_SUBSTRUCTURE_NOTIFY, reinterpret_cast<char *>(&e));
        xcb_flush(c);
        return;
    }
    if (windowState(h) == 1)
        raise(h);
    askState(h, state == 2, "_NET_WM_STATE_MAXIMIZED_HORZ", "_NET_WM_STATE_MAXIMIZED_VERT");
}
void setIcon(HWND h, int w, int tall, const uint32_t *px) {
    auto v = view(h);
    if (!v)
        return;
    std::vector<uint32_t> all{uint32_t(w), uint32_t(tall)};
    all.insert(all.end(), px, px + size_t(w) * size_t(tall));
    xcb_change_property(c, XCB_PROP_MODE_REPLACE, v->x, atom("_NET_WM_ICON"), XCB_ATOM_CARDINAL, 32, uint32_t(all.size()), all.data());
}
RECT screenArea() {
    boot();
    return {0, 0, screen->width_in_pixels, screen->height_in_pixels};
}
int refreshRate() { return 60; } // RandR: NOT PORTED YET
int windowState(HWND h) {
    auto v = view(h);
    if (!v)
        return 0;
    auto r = xcb_get_property_reply(c, xcb_get_property(c, 0, v->x, atom("_NET_WM_STATE"), XCB_ATOM_ATOM, 0, 32), nullptr);
    int state = 0, wide = 0;
    if (r) {
        const auto hidden = atom("_NET_WM_STATE_HIDDEN"), across = atom("_NET_WM_STATE_MAXIMIZED_HORZ"),
                   down = atom("_NET_WM_STATE_MAXIMIZED_VERT");
        auto a = static_cast<const xcb_atom_t *>(xcb_get_property_value(r));
        for (int i = 0; i < xcb_get_property_value_length(r) / 4; ++i) {
            wide += a[i] == across || a[i] == down;
            if (a[i] == hidden)
                state = 1;
        }
    }
    std::free(r);
    return state ? state : wide == 2 ? 2 : 0;
}
RECT workArea(HWND) {
    boot();
    return {0, 0, screen->width_in_pixels, screen->height_in_pixels};
}
void present(HWND h) {
    if (auto v = view(h))
        v->dirty = true;
}
void cursor(HWND h,int id) {
    auto v=view(h);
    if (!c || !v) return;
    if (made.count(id)) {
        uint32_t own=made[id];
        xcb_change_window_attributes(c,v->x,XCB_CW_CURSOR,&own);
        return;
    }
    if (!id) {
        uint32_t none=XCB_NONE;
        xcb_change_window_attributes(c,v->x,XCB_CW_CURSOR,&none);
        return;
    }
    uint16_t glyph=id==32513 ? 152 : id==32644 ? 108 : id==32645 ? 116 : id==32514 ? 150 : id==32515 ? 34 : id==32646 ? 52 :
                   id==32649 ? 60 : id==32651 ? 92 : 68;
    auto font=xcb_generate_id(c), pointer=xcb_generate_id(c);
    xcb_open_font(c,font,6,"cursor");
    xcb_create_glyph_cursor(c,pointer,font,font,glyph,glyph+1,0,0,0,65535,65535,65535);
    xcb_change_window_attributes(c,v->x,XCB_CW_CURSOR,&pointer);
    xcb_free_cursor(c,pointer);
    xcb_close_font(c,font);
}
void capture(HWND h, bool on) {
    auto v = view(h);
    if (on && v && v->mapped) {
        auto r = xcb_grab_pointer_reply(
            c,
            xcb_grab_pointer(c, 0, v->x,
                             XCB_EVENT_MASK_BUTTON_PRESS | XCB_EVENT_MASK_BUTTON_RELEASE |
                                 XCB_EVENT_MASK_POINTER_MOTION,
                             XCB_GRAB_MODE_ASYNC, XCB_GRAB_MODE_ASYNC, XCB_NONE, XCB_NONE, XCB_CURRENT_TIME),
            nullptr);
        std::free(r);
        holder = h;
    } else if (!on && c && holder) {
        xcb_ungrab_pointer(c, XCB_CURRENT_TIME);
        holder = nullptr;
    }
}
void focus(HWND h) {
    auto v = view(h);
    if (!v || !v->mapped || v->focus)
        return;
    // Only from one of our own windows to another: another program's focus is not taken away
    for (auto &o : views)
        if (o.second.focus) {
            xcb_set_input_focus(c, XCB_INPUT_FOCUS_PARENT, v->x, XCB_CURRENT_TIME);
            return;
        }
}
void dispose(HWND h) {
    auto i = views.find(h);
    if (i == views.end())
        return;
    closeScreen(i->second.shown);
    xcb_destroy_window(c, i->second.x);
    views.erase(i);
    xcb_flush(c);
}
void sync(HWND h) {
    auto w = get(h);
    if (!w || w->parent || w->message)
        return;
    auto i = views.find(h);
    bool visible = w->style & WS_VISIBLE;
    if (!visible) {
        if (i != views.end() && i->second.mapped) {
            xcb_unmap_window(c, i->second.x);
            i->second.mapped = i->second.exposed = false;
        }
        return;
    }
    boot();
    auto r = w->area;
    auto width = uint32_t(std::max(1L, long(r.right - r.left))), height = uint32_t(std::max(1L, long(r.bottom - r.top)));
    bool menu = (w->style & WS_POPUP) && !(w->style & 0x00c00000); // no title bar: menus, tips
    if (i == views.end()) {
        View v;
        v.x = xcb_generate_id(c);
        // No background: the X server does not paint it grey (or black) before our picture comes
        uint32_t values[]{XCB_GRAVITY_NORTH_WEST, menu,
                          XCB_EVENT_MASK_EXPOSURE | XCB_EVENT_MASK_STRUCTURE_NOTIFY | XCB_EVENT_MASK_FOCUS_CHANGE |
                              XCB_EVENT_MASK_KEY_PRESS | XCB_EVENT_MASK_KEY_RELEASE | XCB_EVENT_MASK_BUTTON_PRESS |
                              XCB_EVENT_MASK_BUTTON_RELEASE | XCB_EVENT_MASK_POINTER_MOTION | XCB_EVENT_MASK_LEAVE_WINDOW};
        xcb_create_window(c, XCB_COPY_FROM_PARENT, v.x, screen->root, int16_t(r.left), int16_t(r.top), uint16_t(width),
                          uint16_t(height), 0, XCB_WINDOW_CLASS_INPUT_OUTPUT, screen->root_visual,
                          XCB_CW_BIT_GRAVITY | XCB_CW_OVERRIDE_REDIRECT | XCB_CW_EVENT_MASK, values);
        xcb_change_property(c, XCB_PROP_MODE_REPLACE, v.x, protocols, XCB_ATOM_ATOM, 32, 1, &closing);
        xcb_change_property(c, XCB_PROP_MODE_REPLACE, v.x, kind, XCB_ATOM_ATOM, 32, 1,
                            w->owner ? &kindDialog : &kindNormal);
        // WM_CLASS: instance and class
        static const char cls[] = "yours\0YOURS";
        xcb_change_property(c, XCB_PROP_MODE_REPLACE, v.x, XCB_ATOM_WM_CLASS, XCB_ATOM_STRING, 8, sizeof cls, cls);
        // WM_HINTS: "give me the keyboard"; WM_NORMAL_HINTS: the program chose this place and size
        uint32_t hints[9]{1, 1};
        xcb_change_property(c, XCB_PROP_MODE_REPLACE, v.x, XCB_ATOM_WM_HINTS, XCB_ATOM_WM_HINTS, 32, 9, hints);
        uint32_t size[18]{4 | 8};
        xcb_change_property(c, XCB_PROP_MODE_REPLACE, v.x, XCB_ATOM_WM_NORMAL_HINTS, XCB_ATOM_WM_SIZE_HINTS, 32, 18,
                            size);
        if (auto o = view(w->owner))
            xcb_change_property(c, XCB_PROP_MODE_REPLACE, v.x, XCB_ATOM_WM_TRANSIENT_FOR, XCB_ATOM_WINDOW, 32, 1,
                                &o->x);
        v.area = r;
        v.menu = menu;
        i = views.emplace(h, v).first;
        i->second.shown = openScreen(c, screen, v.x, menu);
    }
    title(i->second, w->title);
    // A window without a sizing border has one size: its smallest and largest are the same, and window managers leave out the
    // button that would maximize it (CowKit 0.38.09)
    const bool fixed = (w->style & WS_CAPTION) == WS_CAPTION && !(w->style & (WS_THICKFRAME | WS_MAXIMIZEBOX | WS_MAXIMIZE));
    if (auto least = fixed ? POINT{LONG(width), LONG(height)} : leastSize(h); least.x != i->second.least.x || least.y != i->second.least.y || fixed != i->second.fixed) {
        i->second.fixed = fixed;
        uint32_t size[18]{4 | 8 | 16 | (fixed ? 32u : 0u)};
        size[5] = uint32_t(least.x);
        size[6] = uint32_t(least.y);
        if (fixed)
            size[7] = size[5], size[8] = size[6];
        xcb_change_property(c, XCB_PROP_MODE_REPLACE, i->second.x, XCB_ATOM_WM_NORMAL_HINTS, XCB_ATOM_WM_SIZE_HINTS, 32, 18, size);
        i->second.least = least;
    }
    auto &v = i->second;
    // A title and a border come and go with the style: a program's full screen is such a window over all of it (0.38.09)
    if (const bool bare = !v.menu && (w->style & WS_POPUP) && !(w->style & WS_CAPTION); bare != v.bare) {
        v.bare = bare;
        const uint32_t hints[5]{2, 0, bare ? 0u : 1u, 0, 0};
        xcb_change_property(c, XCB_PROP_MODE_REPLACE, v.x, atom("_MOTIF_WM_HINTS"), atom("_MOTIF_WM_HINTS"), 32, 5, hints);
    }
    const auto screenful = screenArea();
    if (const bool all = v.bare && EqualRect(&r, &screenful); !syncing && all != v.all) { // the program's will, not what the window manager answers
        v.all = all;
        if (v.mapped)
            askState(h, all, "_NET_WM_STATE_FULLSCREEN", nullptr);
        else if (auto one = atom("_NET_WM_STATE_FULLSCREEN"))
            xcb_change_property(c, XCB_PROP_MODE_REPLACE, v.x, atom("_NET_WM_STATE"), XCB_ATOM_ATOM, 32, all, &one);
    }
    if (!syncing) {
        uint16_t what = 0;
        uint32_t values[4];
        int n = 0;
        if (v.area.left != r.left || v.area.top != r.top) {
            what |= XCB_CONFIG_WINDOW_X | XCB_CONFIG_WINDOW_Y;
            POINT frame{}; // the window manager places its frame there, the window is inside it
            if (v.mapped && !v.menu)
                if (auto e = xcb_get_property_reply(c, xcb_get_property(c, 0, v.x, atom("_NET_FRAME_EXTENTS"), XCB_ATOM_CARDINAL, 0, 4), nullptr)) {
                    if (e->format == 32 && xcb_get_property_value_length(e) == 16 && !v.bare) {
                        auto side = static_cast<const uint32_t *>(xcb_get_property_value(e));
                        frame = {LONG(side[0]), LONG(side[2])};
                    }
                    std::free(e);
                }
            values[n++] = uint32_t(r.left - frame.x);
            values[n++] = uint32_t(r.top - frame.y);
        }
        if (v.area.right - v.area.left != r.right - r.left || v.area.bottom - v.area.top != r.bottom - r.top) {
            what |= XCB_CONFIG_WINDOW_WIDTH | XCB_CONFIG_WINDOW_HEIGHT;
            values[n++] = width;
            values[n++] = height;
        }
        if (what) {
            v.asked = xcb_configure_window(c, v.x, what, values).sequence;
            v.area = r;
        }
    }
    if (!v.mapped) {
        xcb_map_window(c, v.x);
        v.mapped = v.dirty = true;
    }
    xcb_flush(c);
}
} // namespace yours::platform
YoursReport yoursReport() { return {yours::platform::shortWay(), unsigned(std::max(yours::platform::away.last, yours::platform::away.most) + 0.5)}; }
