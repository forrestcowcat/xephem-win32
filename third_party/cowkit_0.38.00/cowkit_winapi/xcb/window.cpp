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
#include <cstdlib>
#include <cstring>
#include <poll.h>
namespace yours::platform {
namespace {
xcb_connection_t *c{};
xcb_screen_t *screen{};
xcb_atom_t protocols, closing, name, utf, kind, kindDialog, kindNormal;
struct View {
    xcb_window_t x{};
    Shown *shown{};
    bool mapped{}, dirty{}, exposed{}, focus{};
    unsigned asked{}; // the sequence number of our last configure: older answers are about the size before it
    RECT area{};
    std::wstring title;
};
std::map<HWND, View> views;
xcb_get_keyboard_mapping_reply_t *keymap{};
bool syncing{};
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
xcb_atom_t atom(const char *s) {
    auto r = xcb_intern_atom_reply(c, xcb_intern_atom(c, 0, uint16_t(std::strlen(s)), s), nullptr);
    auto a = r ? r->atom : xcb_atom_t(XCB_ATOM_NONE);
    std::free(r);
    return a;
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
        {0xff55, 33},   {0xff56, 34},   {0xff57, 35},   {0xff63, 45},   {0xffff, 46},   {0xff95, 36},
        {0xff96, 37},   {0xff97, 38},   {0xff98, 39},   {0xff99, 40},   {0xff9a, 33},   {0xff9b, 34},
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
HWND hit(HWND id, POINT p) {
    auto w = get(id);
    if (!w)
        return nullptr;
    for (auto child : w->children) {
        auto k = get(child);
        if (!k || !(k->style & WS_VISIBLE) || (k->style & WS_DISABLED))
            continue;
        auto r = k->area;
        if (p.x >= r.left && p.x < r.right && p.y >= r.top && p.y < r.bottom)
            return hit(child, {p.x - r.left, p.y - r.top});
    }
    return id;
}
void pointer(HWND root, UINT m, WPARAM keys, POINT p, bool press) {
    if (!IsWindowEnabled(root))
        return;
    auto h = captured ? captured : hit(root, p);
    if (!h)
        return;
    ClientToScreen(root, &p);
    ScreenToClient(h, &p);
    if (press)
        SetFocus(h);
    PostMessageW(h, m, keys, MAKELPARAM(p.x, p.y));
}
void button(const xcb_button_press_event_t &e, bool down) {
    auto root = owner(e.event);
    if (!root)
        return;
    POINT p{e.event_x, e.event_y};
    if (e.detail == 4 || e.detail == 5) { // the wheel
        if (down && IsWindowEnabled(root)) {
            ClientToScreen(root, &p);
            PostMessageW(target(root), WM_MOUSEWHEEL, MAKEWPARAM(buttons(e.state), e.detail == 4 ? 120 : -120),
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
    auto root = owner(e.event);
    if (!root || !IsWindowEnabled(root))
        return;
    bool shift = e.state & XCB_MOD_MASK_SHIFT, caps = e.state & XCB_MOD_MASK_LOCK, num = e.state & XCB_MOD_MASK_2;
    int group = (e.state >> 13 & 3) == 1 && symbol(e.detail, 2) ? 2 : 0;
    auto base = symbol(e.detail, group), upper = symbol(e.detail, group + 1);
    bool pad = upper >= 0xffaa && upper <= 0xffb9;
    uint32_t s = pad ? (num != shift ? upper : base) : shift && upper ? upper : base;
    if (caps && base >= 'a' && base <= 'z')
        s = shift ? base : base - 32;
    auto h = target(root);
    auto k = virtualKey(base, pad && num != shift ? upper : 0);
    if (!down) {
        if (k)
            key(h, WM_KEYUP, k, 0);
        return;
    }
    auto t = letter(s);
    if (e.state & XCB_MOD_MASK_CONTROL)
        t = base >= 'a' && base <= 'z' ? wchar_t(base - 96) : 0;
    if (e.state & XCB_MOD_MASK_1) {
        missing("Alt + key (WM_SYSKEYDOWN)");
        t = 0;
    }
    if (k)
        key(h, WM_KEYDOWN, k, t);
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
    syncing = true;
    SetWindowPos(h, nullptr, at.x, at.y, e.width, e.height,
                 SWP_NOZORDER | SWP_NOACTIVATE | (go ? 0 : SWP_NOMOVE) | (size ? 0 : SWP_NOSIZE | SWP_NOREDRAW));
    syncing = false;
}
void event(xcb_generic_event_t *g) {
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
            views[h].dirty = views[h].exposed = true;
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
        else if (focused && GetAncestor(focused, GA_ROOT) == h)
            SetFocus(nullptr);
        break;
    }
    case XCB_CLIENT_MESSAGE: {
        auto e = reinterpret_cast<xcb_client_message_event_t *>(g);
        auto h = owner(e->window);
        if (h && e->type == protocols && e->data.data32[0] == closing && IsWindowEnabled(h))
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
    auto next = [&]() { return xcb_poll_for_event(c); };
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
            v.second.dirty = false;
            if (auto s = yours::screen(v.first))
                show(v.second.shown, *s);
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
    stopScreen();
    closeFonts();
    std::free(keymap);
    keymap = nullptr;
    xcb_disconnect(c);
    c = nullptr;
}
void pump(int ms) {
    boot();
    bool any = drain();
    repaint();
    xcb_flush(c);
    if (xcb_connection_has_error(c)) {
        std::fprintf(stderr, "YOURS: the connection to the X server broke\n");
        std::exit(1);
    }
    // repaint() may have read events into xcb's queue while it waited for an answer
    if (any || !ms || drain())
        return;
    pollfd f{xcb_get_file_descriptor(c), POLLIN, 0};
    poll(&f, 1, ms);
    drain();
    repaint();
    xcb_flush(c);
}
POINT origin(HWND, POINT fallback) { return fallback; }
void present(HWND h) {
    if (auto v = view(h))
        v->dirty = true;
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
                              XCB_EVENT_MASK_BUTTON_RELEASE | XCB_EVENT_MASK_POINTER_MOTION};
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
        i = views.emplace(h, v).first;
        i->second.shown = openScreen(c, screen, v.x);
    }
    auto &v = i->second;
    title(v, w->title);
    if (!syncing) {
        uint16_t what = 0;
        uint32_t values[4];
        int n = 0;
        if (v.area.left != r.left || v.area.top != r.top) {
            what |= XCB_CONFIG_WINDOW_X | XCB_CONFIG_WINDOW_Y;
            values[n++] = uint32_t(r.left);
            values[n++] = uint32_t(r.top);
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
