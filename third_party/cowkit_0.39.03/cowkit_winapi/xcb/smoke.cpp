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
#include <commctrl.h>
#include <cstdlib>
#include <atomic>
#include <cstring>
#include <thread>
#define CHECK(x)                                                                                             \
    do {                                                                                                     \
        if (!(x)) {                                                                                          \
            std::fprintf(stderr, "FAIL %d %s\n", __LINE__, #x);                                              \
            return 1;                                                                                        \
        }                                                                                                    \
    } while (false)
namespace {
std::wstring chars;
HWND clicked{}, wheelTo{};
int lost{};
int right{}, wheel{}, sizes{};
POINT where{};
std::vector<int> downs;
int menuCommands{};
int listChanges{}, listDoubles{};
int buttonNotices{}, labelNotices{}, scrollSteps{}, scrollEnds{};
LRESULT CALLBACK proc(HWND h, UINT m, WPARAM a, LPARAM b) {
    if (m==WM_COMMAND && !b && LOWORD(a)==914) ++menuCommands;
    if (m==WM_VSCROLL && !b) {
        if (LOWORD(a)==SB_LINEUP) ++scrollSteps;
        if (LOWORD(a)==SB_ENDSCROLL) ++scrollEnds;
    }
    if (m==WM_COMMAND && b && HWND(b)==GetDlgItem(h,LOWORD(a))) {
        if (LOWORD(a)==43 && HIWORD(a)==LBN_SELCHANGE) ++listChanges;
        if (LOWORD(a)==43 && HIWORD(a)==LBN_DBLCLK) ++listDoubles;
        if (LOWORD(a)==41 && HIWORD(a)==BN_CLICKED) ++buttonNotices;
        if (LOWORD(a)==42 && HIWORD(a)==STN_CLICKED) ++labelNotices;
    }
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
        wheelTo = h;
        break;
    case WM_CAPTURECHANGED:
        ++lost;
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
// ---- another program with a clipboard, in a thread and a connection of its own
xcb_atom_t named(xcb_connection_t *k, const char *s) {
    auto i = xcb_intern_atom_reply(k, xcb_intern_atom(k, 0, uint16_t(std::strlen(s)), s), nullptr);
    auto n = i ? i->atom : xcb_atom_t(XCB_ATOM_NONE);
    std::free(i);
    return n;
}
struct Other {
    xcb_connection_t *k = xcb_connect(nullptr, nullptr);
    xcb_window_t win = xcb_generate_id(k);
    xcb_atom_t clip = named(k, "CLIPBOARD"), utf = named(k, "UTF8_STRING"), incr = named(k, "INCR"),
               put = named(k, "SMOKE_TEXT");
    Other() {
        uint32_t mask = XCB_EVENT_MASK_PROPERTY_CHANGE;
        xcb_create_window(k, XCB_COPY_FROM_PARENT, win, root, 0, 0, 1, 1, 0, XCB_WINDOW_CLASS_INPUT_OUTPUT,
                          XCB_COPY_FROM_PARENT, XCB_CW_EVENT_MASK, &mask);
    }
    ~Other() { xcb_disconnect(k); }
    void own() {
        xcb_set_selection_owner(k, win, clip, XCB_CURRENT_TIME);
        std::free(xcb_get_input_focus_reply(k, xcb_get_input_focus(k), nullptr));
    }
    // Answers one request with s, whole or in pieces
    void serve(const std::string &s, size_t piece) {
        std::string left;
        xcb_window_t to{};
        xcb_atom_t where{};
        while (auto g = xcb_wait_for_event(k)) {
            auto type = g->response_type & 0x7f;
            if (type == XCB_SELECTION_REQUEST) {
                auto q = *reinterpret_cast<xcb_selection_request_event_t *>(g);
                to = q.requestor;
                where = q.property;
                if (piece) {
                    uint32_t mask = XCB_EVENT_MASK_PROPERTY_CHANGE, size = uint32_t(s.size());
                    xcb_change_window_attributes(k, to, XCB_CW_EVENT_MASK, &mask);
                    xcb_change_property(k, XCB_PROP_MODE_REPLACE, to, where, incr, 32, 1, &size);
                    left = s;
                } else
                    xcb_change_property(k, XCB_PROP_MODE_REPLACE, to, where, utf, 8, uint32_t(s.size()), s.data());
                union { xcb_selection_notify_event_t e; char room[32]; } u{};
                u.e.response_type = XCB_SELECTION_NOTIFY;
                u.e.requestor = to;
                u.e.selection = q.selection;
                u.e.target = q.target;
                u.e.property = where;
                xcb_send_event(k, 0, to, 0, u.room);
                xcb_flush(k);
            } else if (type == XCB_PROPERTY_NOTIFY && to) {
                auto e = reinterpret_cast<xcb_property_notify_event_t *>(g);
                if (e->window == to && e->atom == where && e->state == XCB_PROPERTY_DELETE) {
                    auto part = left.substr(0, piece);
                    left.erase(0, part.size());
                    xcb_change_property(k, XCB_PROP_MODE_REPLACE, to, where, utf, 8, uint32_t(part.size()), part.data());
                    xcb_flush(k);
                    if (part.empty())
                        piece = 0;
                }
            }
            std::free(g);
            if (to && !piece)
                return;
        }
    }
    std::string fetch() {
        xcb_convert_selection(k, win, clip, utf, put, XCB_CURRENT_TIME);
        xcb_flush(k);
        std::string s;
        while (auto g = xcb_wait_for_event(k)) {
            bool mine = (g->response_type & 0x7f) == XCB_SELECTION_NOTIFY;
            std::free(g);
            if (!mine)
                continue;
            auto r = xcb_get_property_reply(k, xcb_get_property(k, 1, win, put, XCB_ATOM_ANY, 0, 1 << 20), nullptr);
            if (r)
                s.assign(static_cast<char *>(xcb_get_property_value(r)), size_t(xcb_get_property_value_length(r)));
            std::free(r);
            return s;
        }
        return s;
    }
};
std::wstring typed(HWND h) {
    wchar_t s[200]{};
    GetWindowTextW(h, s, 200);
    return s;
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
    // W3b - W3g on this backend: the pointer's place, the wheel to the focus, a disabled window, the capture
    POINT now{};
    CHECK(GetCursorPos(&now) && now.x == 20 + 90 && now.y == 25 + 90);
    SetFocus(child);
    press(w, XCB_BUTTON_PRESS, 4, 90, 90);
    run(80);
    CHECK(wheel == 240 && wheelTo == a); // since 0.38.08 the pointer's window, not the focus's: Windows 10's way
    SetCapture(child);
    EnableWindow(a, FALSE);
    CHECK(!GetCapture() && lost == 1 && GetFocus() != child);
    clicked = nullptr;
    press(w, XCB_BUTTON_PRESS, 1, 12, 14);
    press(w, XCB_BUTTON_PRESS, 4, 12, 14);
    run(80);
    CHECK(!clicked && wheel == 240);
    EnableWindow(a, TRUE);
    SetFocus(a);
    auto toggle=CreateWindowExW(0,L"BUTTON",L"Grid",WS_CHILD|WS_VISIBLE|BS_AUTOCHECKBOX,
                                40,40,75,25,a,HMENU(41),nullptr,nullptr);
    auto caption=CreateWindowExW(0,L"STATIC",L"Time",WS_CHILD|WS_VISIBLE|SS_NOTIFY,
                                 75,75,75,25,a,HMENU(42),nullptr,nullptr);
    CHECK(toggle && caption);
    auto tap = [&](int pos) {
        press(w,XCB_BUTTON_PRESS,1,pos,pos);
        press(w,XCB_BUTTON_RELEASE,1,pos,pos,XCB_BUTTON_MASK_1);
        run(100);
    };
    tap(50);
    CHECK(buttonNotices==1 && SendMessageW(toggle,BM_GETCHECK,0,0)==BST_CHECKED);
    CHECK(GetFocus()==toggle && !GetCapture());
    tap(85);
    CHECK(labelNotices==1 && GetFocus()==toggle);
    CHECK(DestroyWindow(caption) && DestroyWindow(toggle));
    CHECK(ShowScrollBar(a,SB_VERT,TRUE));
    RECT reduced{};
    CHECK(GetClientRect(a,&reduced));
    int barX=reduced.right+5;
    press(w,XCB_BUTTON_PRESS,1,barX,6);
    press(w,XCB_BUTTON_RELEASE,1,barX,6,XCB_BUTTON_MASK_1);
    run(100);
    CHECK(scrollSteps==1 && scrollEnds==1 && !GetCapture());
    CHECK(ShowScrollBar(a,SB_VERT,FALSE));
    std::puts("PASS W4a host scrollbar click and end");
    auto lb=CreateWindowExW(0,L"LISTBOX",L"",WS_CHILD|WS_VISIBLE|LBS_NOTIFY|LBS_NOINTEGRALHEIGHT,
                            48,48,100,52,a,HMENU(43),nullptr,nullptr);
    CHECK(lb && SendMessageW(lb,LB_ADDSTRING,0,LPARAM(L"Altair"))==0);
    tap(55);
    CHECK(GetFocus()==lb && listChanges==1 && SendMessageW(lb,LB_GETCURSEL,0,0)==0);
    tap(55);
    CHECK(listDoubles==1 && listChanges==1);
    CHECK(DestroyWindow(lb));
    std::puts("PASS W4b host list click and double click");
    auto bar=CreateMenu();
    CHECK(AppendMenuW(bar,MF_STRING,914,L"Test") && SetMenu(a,bar));
    tap(9);
    CHECK(menuCommands==1);
    clicked=nullptr;
    tap(31);
    CHECK(clicked==child);
    CHECK(SetMenu(a,nullptr) && DestroyMenu(bar));
    std::puts("PASS W5 menu click and child offset");
    SetFocus(a);
    std::puts("PASS W4 host input, checkbox, notifying label and focus");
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
    // Alt down, then another program: Alt must not stay down here
    press(w, XCB_KEY_PRESS, code(0xffe9), 0, 0);
    run(80);
    CHECK(GetKeyState(VK_MENU) < 0);
    xcb_focus_out_event_t away{};
    away.response_type = XCB_FOCUS_OUT;
    away.event = w;
    away.detail = XCB_NOTIFY_DETAIL_NONLINEAR;
    xcb_send_event(o, 0, w, 0, reinterpret_cast<char *>(&away));
    xcb_flush(o);
    run(80);
    CHECK(GetKeyState(VK_MENU) == 0);
    // W6: an edit control and a drop-down list under a hand, and the clipboard with another program
    auto field = CreateWindowExW(0, L"EDIT", L"", WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL, 45, 45, 120, 24, a,
                                 HMENU(51), nullptr, nullptr);
    CHECK(field);
    tap(55);
    CHECK(GetFocus() == field && !GetCapture());
    for (auto k : {'h', 'u', 's', 'h'})
        press(w, XCB_KEY_PRESS, code(uint32_t(k)), 0, 0);
    run(80);
    CHECK(typed(field) == L"hush");
    press(w, XCB_KEY_PRESS, code('a'), 0, 0, XCB_MOD_MASK_CONTROL);
    press(w, XCB_KEY_PRESS, code('c'), 0, 0, XCB_MOD_MASK_CONTROL);
    run(80);
    {
        Other other;
        std::string got;
        std::atomic<bool> done{false};
        std::thread t([&] { got = other.fetch(); done = true; });
        for (int i = 0; i < 40 && !done; ++i)
            run(50);
        CHECK(done);
        t.join();
        CHECK(got == "hush");
        other.own();
        std::string cat = "\xe5\xa5\xb6\xe7\x89\x9b\xe7\x8c\xab Vaco", large;
        while (large.size() < 300000)
            large += "0123456789 the seeing was good\n";
        std::thread first([&] { other.serve(cat, 0); });
        press(w, XCB_KEY_PRESS, code('v'), 0, 0, XCB_MOD_MASK_CONTROL);
        run(300);
        first.join();
        CHECK(typed(field) == L"\x5976\x725b\x732b Vaco");
        std::thread second([&] { other.serve(large, 65536); });
        CHECK(OpenClipboard(a));
        auto data = static_cast<const wchar_t *>(GlobalLock(HGLOBAL(GetClipboardData(CF_UNICODETEXT))));
        CHECK(data);
        std::string back;
        for (; *data; ++data)
            if (*data != L'\r')
                back += char(*data);
        CloseClipboard();
        second.join();
        CHECK(back == large);
    }
    CHECK(DestroyWindow(field));
    auto box = CreateWindowExW(0, L"COMBOBOX", L"", WS_CHILD | WS_VISIBLE | CBS_DROPDOWNLIST, 40, 40, 100, 100, a, HMENU(52),
                               nullptr, nullptr);
    CHECK(box);
    for (auto s : {L"Altair", L"Deneb", L"Vega"})
        SendMessageW(box, CB_ADDSTRING, 0, LPARAM(s));
    RECT shut{};
    GetWindowRect(box, &shut);
    int row = 20, below = 40 + int(shut.bottom - shut.top);
    // press, let go: open; press on the second line, let go: chosen.  All sent before: the list has its own loop
    for (int y : {50, below + row + row / 2}) {
        press(w, XCB_BUTTON_PRESS, 1, 60, y);
        press(w, XCB_BUTTON_RELEASE, 1, 60, y, XCB_BUTTON_MASK_1);
    }
    run(200);
    CHECK(SendMessageW(box, CB_GETCURSEL, 0, 0) == 1 && !SendMessageW(box, CB_GETDROPPEDSTATE, 0, 0) && !GetCapture());
    for (int y : {50, 150}) { // and beside it: nothing chosen
        press(w, XCB_BUTTON_PRESS, 1, y == 50 ? 60 : 220, y);
        press(w, XCB_BUTTON_RELEASE, 1, y == 50 ? 60 : 220, y, XCB_BUTTON_MASK_1);
    }
    run(200);
    CHECK(SendMessageW(box, CB_GETCURSEL, 0, 0) == 1 && !SendMessageW(box, CB_GETDROPPEDSTATE, 0, 0) && !GetCapture());
    CHECK(DestroyWindow(box));
    SetFocus(a);
    std::puts("PASS W6 typing, drop-down list, clipboard with another program");
    auto sweep = [&](int px, int py, int state = 0) {
        press(w, XCB_MOTION_NOTIFY, 0, px, py, state); // the same fields as a button's event
    };
    auto hand = [&](int px, int py) {
        press(w, XCB_BUTTON_PRESS, 1, px, py);
        press(w, XCB_BUTTON_RELEASE, 1, px, py, XCB_BUTTON_MASK_1);
        run(100);
    };
    auto drag = [&](int from, int py, int to) {
        press(w, XCB_BUTTON_PRESS, 1, from, py);
        sweep(to, py, XCB_BUTTON_MASK_1);
        press(w, XCB_BUTTON_RELEASE, 1, to, py, XCB_BUTTON_MASK_1);
        run(100);
    };
    // W7: a list under a hand, its header's edge, a tool tip in a window of its own
    auto table = CreateWindowExW(0, WC_LISTVIEWW, L"", WS_CHILD | WS_VISIBLE | LVS_REPORT | LVS_SINGLESEL, 40, 40, 150, 100, a,
                                 HMENU(61), nullptr, nullptr);
    CHECK(table);
    SendMessageW(table, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, LVS_EX_FULLROWSELECT | LVS_EX_CHECKBOXES);
    wchar_t star[] = L"Vega";
    LVCOLUMNW column{};
    column.mask = LVCF_WIDTH | LVCF_TEXT;
    column.cx = 90;
    column.pszText = star;
    SendMessageW(table, LVM_INSERTCOLUMNW, 0, LPARAM(&column));
    LVITEMW line{};
    line.mask = LVIF_TEXT;
    line.pszText = star;
    for (int i = 0; i < 30; ++i)
        SendMessageW(table, LVM_INSERTITEMW, 0, LPARAM(&line));
    RECT cell{};
    SendMessageW(table, LVM_GETITEMRECT, 1, LPARAM(&cell));
    int rowY = 40 + int(cell.top + cell.bottom) / 2;
    hand(100, rowY);
    CHECK(GetFocus() == table && SendMessageW(table, LVM_GETNEXTITEM, WPARAM(-1), LVNI_SELECTED) == 1);
    hand(48, rowY);
    CHECK((SendMessageW(table, LVM_GETITEMSTATE, 1, LVIS_STATEIMAGEMASK) >> 12) == 2 && !GetCapture());
    drag(130, 48, 150);
    CHECK(SendMessageW(table, LVM_GETCOLUMNWIDTH, 0, 0) == 110 && !GetCapture());
    auto tip = CreateWindowExW(WS_EX_TOPMOST, TOOLTIPS_CLASSW, nullptr, WS_POPUP | TTS_ALWAYSTIP, 0, 0, 0, 0, table, nullptr,
                               nullptr, nullptr);
    wchar_t words[] = L"What is up tonight";
    TOOLINFOW info{};
    info.cbSize = TTTOOLINFOW_V1_SIZE;
    info.uFlags = TTF_IDISHWND | TTF_SUBCLASS;
    info.hwnd = table;
    info.uId = UINT_PTR(table);
    info.lpszText = words;
    CHECK(SendMessageW(tip, TTM_ADDTOOLW, 0, LPARAM(&info)));
    sweep(110, rowY);
    run(250);
    CHECK(!IsWindowVisible(tip));
    run(500);
    RECT seen{};
    CHECK(IsWindowVisible(tip) && GetWindowRect(tip, &seen) && seen.right - seen.left > 40 && seen.bottom - seen.top > 10);
    CHECK(GetFocus() == table); // it does not take the keyboard
    hand(110, rowY);
    CHECK(!IsWindowVisible(tip));
    CHECK(DestroyWindow(table) && !IsWindow(tip));
    SetFocus(a);
    std::puts("PASS W7 list, header, tool tip");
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
