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
// Another X client looks at YOURS' windows and does to them what a window manager and a person do.
#include "platform.h"
#include <cstdlib>
#include <cstring>
#define CHECK(x)                                                                                             \
    do {                                                                                                     \
        if (!(x)) {                                                                                          \
            std::fprintf(stderr, "FAIL %d %s\n", __LINE__, #x);                                              \
            return 1;                                                                                        \
        }                                                                                                    \
    } while (false)
namespace {
std::wstring chars;
HWND clicked{};
int right{}, wheel{}, sizes{};
POINT where{};
std::vector<int> downs;
LRESULT CALLBACK proc(HWND h, UINT m, WPARAM a, LPARAM b) {
    switch (m) {
    case WM_PAINT: {
        PAINTSTRUCT ps{};
        auto d = BeginPaint(h, &ps);
        RECT r{};
        GetClientRect(h, &r);
        auto brush = CreateSolidBrush(GetParent(h) ? RGB(0, 60, 120) : RGB(212, 208, 200));
        FillRect(d, &r, brush);
        DeleteObject(brush);
        EndPaint(h, &ps);
        return 0;
    }
    case WM_LBUTTONDOWN:
        clicked = h;
        where = {short(LOWORD(b)), short(HIWORD(b))};
        break;
    case WM_RBUTTONDOWN:
        ++right;
        break;
    case WM_MOUSEWHEEL:
        wheel += short(HIWORD(a));
        break;
    case WM_KEYDOWN:
        downs.push_back(int(a));
        break;
    case WM_CHAR:
        chars += wchar_t(a);
        break;
    case WM_SIZE:
        ++sizes;
        break;
    }
    return DefWindowProcW(h, m, a, b);
}
void run(int ms = 250) {
    auto end = GetTickCount64() + ms;
    MSG m{};
    while (GetTickCount64() < end)
        if (PeekMessageW(&m, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&m);
            DispatchMessageW(&m);
        } else
            Sleep(5);
}
xcb_connection_t *o;
xcb_window_t root;
long at(xcb_window_t w, int x, int y) {
    auto r = xcb_get_image_reply(o, xcb_get_image(o, XCB_IMAGE_FORMAT_Z_PIXMAP, w, x, y, 1, 1, ~0u), nullptr);
    if (!r)
        return -1;
    uint32_t v{};
    std::memcpy(&v, xcb_get_image_data(r), 4);
    std::free(r);
    return v & 0xffffff;
}
void press(xcb_window_t w, int type, int detail, int x, int y, int state = 0) {
    xcb_button_press_event_t e{};
    e.response_type = uint8_t(type);
    e.detail = uint8_t(detail);
    e.root = root;
    e.event = w;
    e.event_x = int16_t(x);
    e.event_y = int16_t(y);
    e.state = uint16_t(state);
    e.same_screen = 1;
    xcb_send_event(o, 0, w, 0, reinterpret_cast<char *>(&e));
    xcb_flush(o);
}
} // namespace
int main() {
    if (!std::getenv("DISPLAY")) {
        std::puts("SKIP no X server");
        return 77;
    }
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = proc;
    wc.lpszClassName = L"Probe";
    CHECK(RegisterClassExW(&wc));
    auto a = CreateWindowExW(0, wc.lpszClassName, L"A \x732b", WS_OVERLAPPEDWINDOW, 30, 40, 240, 145, nullptr, nullptr,
                             nullptr, nullptr);
    auto child = CreateWindowExW(0, wc.lpszClassName, L"C", WS_CHILD, 5, 5, 30, 30, a, nullptr, nullptr, nullptr);
    CHECK(a && child);
    ShowWindow(a, SW_SHOW);
    ShowWindow(child, SW_SHOW);
    run();
    std::printf("shown by %s\n", yours::platform::screenWay());
    o = xcb_connect(nullptr, nullptr);
    CHECK(!xcb_connection_has_error(o));
    root = xcb_setup_roots_iterator(xcb_get_setup(o)).data->root;
    // our window: the last one under the root that holds "yours" in WM_CLASS (no window manager in between)
    xcb_window_t w{};
    auto tree = xcb_query_tree_reply(o, xcb_query_tree(o, root), nullptr);
    CHECK(tree);
    for (int i = 0; i < xcb_query_tree_children_length(tree); ++i) {
        auto k = xcb_query_tree_children(tree)[i];
        auto p = xcb_get_property_reply(o, xcb_get_property(o, 0, k, XCB_ATOM_WM_CLASS, XCB_ATOM_STRING, 0, 8), nullptr);
        if (p && xcb_get_property_value_length(p) >= 5 && !std::memcmp(xcb_get_property_value(p), "yours", 5))
            w = k;
        std::free(p);
    }
    std::free(tree);
    if (!w) {
        std::puts("SKIP a window manager put a frame around the window");
        return 77;
    }
    const long grey = 0xd4d0c8, blue = 0x003c78;
    CHECK(at(w, 10, 10) == blue && at(w, 60, 60) == grey);
    // the window manager moves and resizes it
    uint32_t v[]{70, 80, 333, 222};
    sizes = 0;
    xcb_configure_window(o, w, 15, v);
    xcb_flush(o);
    run();
    RECT r{};
    CHECK(GetClientRect(a, &r) && r.right == 333 && r.bottom == 222 && sizes == 1);
    CHECK(GetWindowRect(a, &r) && r.left == 70 && r.top == 80);
    CHECK(at(w, 10, 10) == blue && at(w, 320, 210) == grey);
    // the program does
    CHECK(SetWindowPos(a, nullptr, 20, 25, 260, 180, SWP_NOZORDER));
    run();
    auto g = xcb_get_geometry_reply(o, xcb_get_geometry(o, w), nullptr);
    CHECK(g && g->x == 20 && g->y == 25 && g->width == 260 && g->height == 180);
    std::free(g);
    CHECK(at(w, 10, 10) == blue && at(w, 250, 170) == grey);
    press(w, XCB_BUTTON_PRESS, 1, 12, 14);
    press(w, XCB_BUTTON_RELEASE, 1, 12, 14, XCB_BUTTON_MASK_1);
    run(80);
    CHECK(clicked == child && where.x == 7 && where.y == 9 && GetFocus() == child);
    press(w, XCB_BUTTON_PRESS, 3, 90, 90);
    press(w, XCB_BUTTON_PRESS, 4, 90, 90);
    press(w, XCB_BUTTON_PRESS, 4, 90, 90);
    press(w, XCB_BUTTON_PRESS, 5, 90, 90);
    run(80);
    CHECK(right == 1 && wheel == 120 && GetFocus() == a);
    // keys, by what the server's own keyboard has them on
    auto code = [&](uint32_t s) {
        auto n = xcb_get_setup(o);
        auto k = xcb_get_keyboard_mapping_reply(
            o, xcb_get_keyboard_mapping(o, n->min_keycode, uint8_t(n->max_keycode - n->min_keycode + 1)), nullptr);
        int found = 0;
        for (int i = 0; k && !found && i < xcb_get_keyboard_mapping_keysyms_length(k); i += k->keysyms_per_keycode)
            if (xcb_get_keyboard_mapping_keysyms(k)[i] == s)
                found = n->min_keycode + i / k->keysyms_per_keycode;
        std::free(k);
        return found;
    };
    press(w, XCB_KEY_PRESS, code('a'), 0, 0);
    press(w, XCB_KEY_PRESS, code('a'), 0, 0, XCB_MOD_MASK_SHIFT);
    press(w, XCB_KEY_PRESS, code('1'), 0, 0, XCB_MOD_MASK_SHIFT);
    press(w, XCB_KEY_PRESS, code('c'), 0, 0, XCB_MOD_MASK_CONTROL);
    press(w, XCB_KEY_PRESS, code(0xffc2), 0, 0); // F5
    run(80);
    CHECK((chars == std::wstring{L'a', L'A', L'!', wchar_t(3)}));
    CHECK((downs == std::vector<int>{65, 65, 49, 67, 0x74}));
    ShowWindow(a, SW_HIDE);
    run(80);
    ShowWindow(a, SW_SHOW);
    run();
    CHECK(at(w, 10, 10) == blue && at(w, 250, 170) == grey);
    // the window manager's close button
    auto name = [&](const char *s) {
        auto i = xcb_intern_atom_reply(o, xcb_intern_atom(o, 0, uint16_t(std::strlen(s)), s), nullptr);
        auto n = i->atom;
        std::free(i);
        return n;
    };
    xcb_client_message_event_t e{};
    e.response_type = XCB_CLIENT_MESSAGE;
    e.format = 32;
    e.window = w;
    e.type = name("WM_PROTOCOLS");
    e.data.data32[0] = name("WM_DELETE_WINDOW");
    xcb_send_event(o, 0, w, 0, reinterpret_cast<char *>(&e));
    xcb_flush(o);
    run(80);
    CHECK(!IsWindow(a) && !IsWindow(child));
    xcb_disconnect(o);
    std::puts("PASS xcb_smoke");
    return 0;
}
