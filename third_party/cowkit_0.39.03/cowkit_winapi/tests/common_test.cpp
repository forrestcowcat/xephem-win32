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
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <vector>
#include <windows.h>
#include <commctrl.h>
#define CHECK(x)                                                                                             \
    do {                                                                                                     \
        if (!(x)) {                                                                                          \
            std::fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #x);                                        \
            return 1;                                                                                        \
        }                                                                                                    \
    } while (0)
// Portable PNG writer: RGB, filter 0, stored deflate blocks. No image library on the reference side.
using Bytes = std::vector<unsigned char>;
static void u32(Bytes &b, uint32_t v) {
    for (int i = 24; i >= 0; i -= 8)
        b.push_back(static_cast<unsigned char>(v >> i));
}
static void chunk(Bytes &png, const char *name, const Bytes &data) {
    u32(png, uint32_t(data.size()));
    auto n = png.size();
    png.insert(png.end(), name, name + 4);
    png.insert(png.end(), data.begin(), data.end());
    uint32_t crc = ~0u;
    for (; n < png.size(); n++) {
        crc ^= png[n];
        for (int i = 0; i < 8; i++)
            crc = (crc >> 1) ^ ((crc & 1) ? 0xedb88320 : 0);
    }
    u32(png, ~crc);
}
static bool image(const uint32_t *p, int w, int h) {
    Bytes png{137, 80, 78, 71, 13, 10, 26, 10}, ih, raw, z{120, 1};
    u32(ih, w);
    u32(ih, h);
    ih.insert(ih.end(), {8, 2, 0, 0, 0});
    chunk(png, "IHDR", ih);
    for (int y = 0; y < h; y++) {
        raw.push_back(0);
        for (int x = 0; x < w; x++, p++)
            for (int i = 16; i >= 0; i -= 8)
                raw.push_back(BYTE(*p >> i));
    }
    unsigned a = 1, b = 0;
    for (auto v : raw) {
        a = (a + v) % 65521;
        b = (b + a) % 65521;
    }
    for (size_t i = 0; i < raw.size();) {
        auto count = raw.size() - i;
        if (count > 65535)
            count = 65535;
        z.insert(z.end(), {BYTE(i + count == raw.size()), BYTE(count), BYTE(count >> 8), BYTE(~count),
                           BYTE((~count) >> 8)});
        z.insert(z.end(), raw.begin() + i, raw.begin() + i + count);
        i += count;
    }
    u32(z, (b << 16) | a);
    chunk(png, "IDAT", z);
    chunk(png, "IEND", {});
    std::ofstream out("common.png", std::ios::binary);
    out.write(reinterpret_cast<const char *>(png.data()), png.size());
    out.close();
    return bool(out);
}
#include <cstddef>
#include <cstring>
#include <cwchar>
#include <string>
#include <uxtheme.h>
static HWND top, table, many;
static std::string heard;
static int asked;
static bool say_no;
static LRESULT send(HWND h, UINT m, WPARAM a = 0, LPARAM b = 0) { return SendMessageW(h, m, a, b); }
static LRESULT CALLBACK host(HWND h, UINT m, WPARAM a, LPARAM b) {
    if (m == WM_NOTIFY) {
        auto n = reinterpret_cast<NMHDR *>(b);
        char s[80];
        if (n->code == LVN_GETDISPINFOW) {
            auto d = reinterpret_cast<NMLVDISPINFOW *>(b);
            ++asked;
            if ((d->item.mask & LVIF_TEXT) && d->item.pszText)
                std::swprintf(d->item.pszText, size_t(d->item.cchTextMax), L"NGC %d", d->item.iItem + 1);
            return 0;
        }
        if (n->code == LVN_ITEMCHANGING)
            return say_no;
        if (n->code == LVN_ITEMCHANGED) {
            auto v = reinterpret_cast<NMLISTVIEW *>(b);
            std::snprintf(s, sizeof s, " %d:%x>%x", v->iItem, v->uOldState, v->uNewState);
            heard += s;
        } else if (n->code == NM_CLICK || n->code == NM_RETURN || n->code == NM_DBLCLK || n->code == LVN_COLUMNCLICK ||
                   n->code == LVN_DELETEALLITEMS || n->code == LVN_DELETEITEM || n->code == LVN_INSERTITEM) {
            std::snprintf(s, sizeof s, " n%d", int(n->code));
            heard += s;
            if (n->code == NM_CLICK) {
                std::snprintf(s, sizeof s, "@%d", reinterpret_cast<NMITEMACTIVATE *>(b)->iItem);
                heard += s;
            }
        }
        return 0;
    }
    return DefWindowProcW(h, m, a, b);
}
static void say(const char *what) {
    std::printf("%s:%s\n", what, heard.c_str());
    heard.clear();
}
static void drain(int ms) {
    auto end = GetTickCount() + DWORD(ms);
    do {
        MSG msg{};
        while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        Sleep(5);
    } while (int(end - GetTickCount()) > 0);
}
static HWND make(LPCWSTR cls, LPCWSTR s, DWORD style, int x, int y, int w, int h, int id) {
    auto k = CreateWindowExW(0, cls, s, WS_CHILD | WS_VISIBLE | style, x, y, w, h, top, HMENU(intptr_t(id)),
                             GetModuleHandleW(nullptr), nullptr);
#ifdef _WIN32
    SetWindowTheme(k, L"", L"");
#endif
    send(k, WM_SETFONT, WPARAM(GetStockObject(DEFAULT_GUI_FONT)), 0);
    return k;
}
static bool snapshot(HWND h) {
    RECT r{};
    GetClientRect(h, &r);
    auto src = GetDC(h);
    auto copy = CreateCompatibleDC(src);
    BITMAPINFO bi{};
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = r.right;
    bi.bmiHeader.biHeight = -r.bottom;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    void *pixels = nullptr;
    auto bmp = CreateDIBSection(src, &bi, DIB_RGB_COLORS, &pixels, nullptr, 0);
    auto prev = SelectObject(copy, bmp);
    bool ok = pixels && BitBlt(copy, 0, 0, r.right, r.bottom, src, 0, 0, SRCCOPY);
    GdiFlush();
    if (ok)
        ok = image(static_cast<uint32_t *>(pixels), r.right, r.bottom);
    SelectObject(copy, prev);
    DeleteObject(bmp);
    DeleteDC(copy);
    ReleaseDC(h, src);
    return ok;
}

static void column(HWND h, int at, const wchar_t *s, int width, int fmt) {
    std::wstring t = s;
    LVCOLUMNW c{};
    c.mask = LVCF_TEXT | LVCF_WIDTH | LVCF_FMT;
    c.fmt = fmt;
    c.cx = width;
    c.pszText = &t[0];
    send(h, LVM_INSERTCOLUMNW, WPARAM(at), LPARAM(&c));
}
static int row(HWND h, int at, const wchar_t *s, const wchar_t *second) {
    std::wstring t = s, u = second;
    LVITEMW i{};
    i.mask = LVIF_TEXT | LVIF_PARAM;
    i.iItem = at;
    i.lParam = 500 + at;
    i.pszText = &t[0];
    int n = int(send(h, LVM_INSERTITEMW, 0, LPARAM(&i)));
    i.iSubItem = 1;
    i.pszText = &u[0];
    send(h, LVM_SETITEMTEXTW, WPARAM(n), LPARAM(&i));
    return n;
}
static std::wstring cell(HWND h, int at, int sub) {
    wchar_t s[64]{};
    LVITEMW i{};
    i.iSubItem = sub;
    i.pszText = s;
    i.cchTextMax = 64;
    send(h, LVM_GETITEMTEXTW, WPARAM(at), LPARAM(&i));
    return s;
}
static void state(HWND h, int at, UINT mask, UINT value) {
    LVITEMW i{};
    i.stateMask = mask;
    i.state = value;
    send(h, LVM_SETITEMSTATE, WPARAM(at), LPARAM(&i));
}
static int next(HWND h, int from, UINT what) { return int(send(h, LVM_GETNEXTITEM, WPARAM(from), MAKELPARAM(what, 0))); }
// ---- subclasses that say who they are
static std::string order;
static LRESULT CALLBACK sub(HWND h, UINT m, WPARAM a, LPARAM b, UINT_PTR id, DWORD_PTR ref) {
    if (m == WM_APP) {
        order += char('0' + id);
        if (ref == 7)
            RemoveWindowSubclass(h, sub, id - 1); // the one below, while it waits for its turn
    }
    auto r = DefSubclassProc(h, m, a, b);
    if (m == WM_APP) {
        order += char('a' + id);
        return r + 1;
    }
    return r;
}
static LRESULT CALLBACK base(HWND h, UINT m, WPARAM a, LPARAM b) {
    if (m == WM_APP) {
        order += '.';
        return 100;
    }
    return DefWindowProcW(h, m, a, b);
}
int main(int argc, char **argv) {
    bool hidden = argc > 1 && !std::strcmp(argv[1], "--hidden");
    INITCOMMONCONTROLSEX icc{sizeof icc, ICC_LISTVIEW_CLASSES | ICC_PROGRESS_CLASS | ICC_BAR_CLASSES};
    CHECK(InitCommonControlsEx(&icc));
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof wc;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.lpszClassName = L"YoursCommonTest";
    wc.lpfnWndProc = host;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = GetSysColorBrush(COLOR_BTNFACE);
    CHECK(RegisterClassExW(&wc));
    wc.lpszClassName = L"YoursSubTest";
    wc.lpfnWndProc = base;
    CHECK(RegisterClassExW(&wc));
    top = CreateWindowExW(0, L"YoursCommonTest", L"YOURS W7", WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, 60, 60, 460, 420,
                          nullptr, nullptr, wc.hInstance, nullptr);
    CHECK(top);
    if (!hidden)
        ShowWindow(top, SW_SHOW);

    // ---- subclassing
    auto s = CreateWindowExW(0, L"YoursSubTest", L"", WS_CHILD, 0, 0, 5, 5, top, nullptr, wc.hInstance, nullptr);
    CHECK(send(s, WM_APP) == 100 && order == ".");
    order.clear();
    CHECK(SetWindowSubclass(s, sub, 1, 0) && SetWindowSubclass(s, sub, 2, 0) && SetWindowSubclass(s, sub, 3, 0));
    CHECK(send(s, WM_APP) == 103 && order == "321.bcd");
    order.clear();
    CHECK(SetWindowSubclass(s, sub, 3, 7)); // the same again: only its data changes
    CHECK(send(s, WM_APP) == 102 && order == "31.bd");
    order.clear();
    DWORD_PTR ref = 0;
    CHECK(GetWindowSubclass(s, sub, 3, &ref) && ref == 7 && !GetWindowSubclass(s, sub, 2, nullptr));
    CHECK(RemoveWindowSubclass(s, sub, 1) && RemoveWindowSubclass(s, sub, 3) && !RemoveWindowSubclass(s, sub, 3));
    CHECK(send(s, WM_APP) == 100 && order == ".");
    CHECK(DestroyWindow(s));
    std::puts("subclass OK");

    // ---- the report view
    table = make(WC_LISTVIEWW, L"", LVS_REPORT | LVS_SINGLESEL | LVS_SHOWSELALWAYS | WS_BORDER | WS_TABSTOP, 10, 10, 260, 130, 1);
    CHECK(table);
    send(table, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);
    column(table, 0, L"Moon", 100, LVCFMT_LEFT);
    column(table, 1, L"Mag", 60, LVCFMT_RIGHT);
    heard.clear();
    CHECK(row(table, 0, L"Io", L"5.0") == 0 && row(table, 1, L"Ganymede", L"4.6") == 1 && row(table, 1, L"Europa", L"5.3") == 1);
    say("insert");
    CHECK(send(table, LVM_GETITEMCOUNT) == 3 && cell(table, 2, 0) == L"Ganymede" && cell(table, 1, 1) == L"5.3");
    LVITEMW it{};
    it.mask = LVIF_PARAM;
    it.iItem = 2;
    CHECK(send(table, LVM_GETITEMW, 0, LPARAM(&it)) && it.lParam == 501);
    CHECK(next(table, -1, LVNI_SELECTED) == -1);
    constexpr UINT both = LVIS_SELECTED | LVIS_FOCUSED;
    state(table, 1, both, both);
    say("select 1");
    CHECK(next(table, -1, LVNI_SELECTED) == 1 && next(table, -1, LVNI_FOCUSED) == 1 && send(table, LVM_GETSELECTEDCOUNT) == 1);
    state(table, 2, both, both);
    say("select 2");
    CHECK(next(table, -1, LVNI_SELECTED) == 2 && send(table, LVM_GETSELECTEDCOUNT) == 1);
    say_no = true;
    state(table, 0, both, both);
    say_no = false;
    say("not allowed");
    CHECK(send(table, LVM_GETCOLUMNWIDTH, 1) == 60 && send(table, LVM_SETCOLUMNWIDTH, 1, MAKELPARAM(70, 0)) &&
          send(table, LVM_GETCOLUMNWIDTH, 1) == 70);
    auto header = HWND(send(table, LVM_GETHEADER));
    RECT hr{}, r0{}, r1{};
    CHECK(header && GetParent(header) == table && GetWindowRect(header, &hr) && hr.bottom - hr.top > 10);
    r0.left = r1.left = LVIR_BOUNDS;
    CHECK(send(table, LVM_GETITEMRECT, 0, LPARAM(&r0)) && send(table, LVM_GETITEMRECT, 1, LPARAM(&r1)));
    CHECK(r0.bottom > r0.top && r1.top == r0.bottom && r0.right - r0.left == 170 && r0.top >= hr.bottom - hr.top);
    LVHITTESTINFO ht{};
    ht.pt = {120, r1.top + 3};
    CHECK(send(table, LVM_SUBITEMHITTEST, 0, LPARAM(&ht)) == 1 && ht.iSubItem == 1);
    ht.pt = {5, r1.bottom + 60};
    CHECK(send(table, LVM_SUBITEMHITTEST, 0, LPARAM(&ht)) == -1);
    send(table, WM_KEYDOWN, VK_HOME);
    CHECK(next(table, -1, LVNI_SELECTED) == 0);
    send(table, WM_KEYDOWN, VK_DOWN);
    CHECK(next(table, -1, LVNI_SELECTED) == 1);
    heard.clear();
    send(table, WM_KEYDOWN, VK_RETURN);
    say("Return");
    int two[]{1, 0};
    CHECK(send(table, LVM_SETCOLUMNORDERARRAY, 2, LPARAM(two)));
    ht.pt = {20, r1.top + 3};
    CHECK(send(table, LVM_SUBITEMHITTEST, 0, LPARAM(&ht)) == 1 && ht.iSubItem == 1);
    two[0] = 0;
    two[1] = 1;
    CHECK(send(table, LVM_SETCOLUMNORDERARRAY, 2, LPARAM(two)));
    std::puts("report view OK");

    // ---- check boxes
    auto boxes = make(WC_LISTVIEWW, L"", LVS_REPORT | LVS_NOCOLUMNHEADER | LVS_SINGLESEL | WS_BORDER, 280, 10, 160, 130, 2);
    send(boxes, LVM_SETEXTENDEDLISTVIEWSTYLE, 0, LVS_EX_FULLROWSELECT | LVS_EX_CHECKBOXES);
    column(boxes, 0, L"File", 140, LVCFMT_LEFT);
    heard.clear();
    row(boxes, 0, L"Messier.edb", L"");
    row(boxes, 1, L"YBS.edb", L"");
    say("insert with boxes");
    state(boxes, 1, LVIS_STATEIMAGEMASK, INDEXTOSTATEIMAGEMASK(2));
    say("check 1");
    CHECK((send(boxes, LVM_GETITEMSTATE, 1, LVIS_STATEIMAGEMASK) >> 12) == 2);
    CHECK((send(boxes, LVM_GETITEMSTATE, 0, LVIS_STATEIMAGEMASK) >> 12) == 1);
    send(boxes, LVM_DELETEITEM, 0);
    say("delete one");
    CHECK(send(boxes, LVM_GETITEMCOUNT) == 1 && cell(boxes, 0, 0) == L"YBS.edb");
    send(boxes, LVM_DELETEALLITEMS);
    say("delete all");
    row(boxes, 0, L"Messier.edb", L"");
    row(boxes, 1, L"YBS.edb", L"");
    state(boxes, 1, LVIS_STATEIMAGEMASK, INDEXTOSTATEIMAGEMASK(2));
    std::puts("check boxes OK");

    // ---- rows that stay with the program
    many = make(WC_LISTVIEWW, L"", LVS_REPORT | LVS_OWNERDATA | LVS_NOCOLUMNHEADER | LVS_SINGLESEL | LVS_SHOWSELALWAYS | WS_BORDER,
                10, 150, 200, 110, 3);
    column(many, 0, L"Name", 160, LVCFMT_LEFT);
    send(many, LVM_SETITEMCOUNT, 100000);
    int page = int(send(many, LVM_GETCOUNTPERPAGE));
    CHECK(send(many, LVM_GETITEMCOUNT) == 100000 && page >= 3 && page < 12 && send(many, LVM_GETTOPINDEX) == 0);
    asked = 0;
    CHECK(cell(many, 7839, 0) == L"NGC 7840" && asked == 1);
    CHECK(send(many, LVM_ENSUREVISIBLE, 5000) && send(many, LVM_GETTOPINDEX) == 5000 - page + 1);
    CHECK(send(many, LVM_ENSUREVISIBLE, 100) && send(many, LVM_GETTOPINDEX) == 100);
    heard.clear();
    state(many, 103, both, both);
    say("select 103");
    state(many, -1, both, 0);
    say("select none");
    CHECK(next(many, -1, LVNI_SELECTED) == -1);
    std::puts("owner data OK");

    // ---- progress bar, tool tip
    auto bar = make(PROGRESS_CLASSW, L"", 0, 220, 150, 220, 20, 4);
    CHECK(send(bar, PBM_SETPOS, 40) == 0 && send(bar, PBM_SETPOS, 140) == 40 && send(bar, PBM_GETPOS) == 100);
    send(bar, PBM_SETRANGE32, 0, 1000);
    send(bar, PBM_SETPOS, 600);
    CHECK(send(bar, PBM_DELTAPOS, 50) == 600 && send(bar, PBM_GETPOS) == 650);
    auto button = make(L"BUTTON", L"Now", BS_PUSHBUTTON, 220, 180, 80, 26, 5);
    auto tip = CreateWindowExW(WS_EX_TOPMOST, TOOLTIPS_CLASSW, nullptr, WS_POPUP | TTS_ALWAYSTIP | TTS_NOPREFIX, 0, 0, 0, 0,
                               button, nullptr, wc.hInstance, nullptr);
    CHECK(tip);
    std::wstring words = L"Go back to the present time & stay there";
    TOOLINFOW ti{};
    ti.cbSize = TTTOOLINFOW_V1_SIZE;
    ti.uFlags = TTF_IDISHWND | TTF_SUBCLASS;
    ti.hwnd = button;
    ti.uId = UINT_PTR(button);
    ti.lpszText = &words[0];
    CHECK(send(tip, TTM_ADDTOOLW, 0, LPARAM(&ti)) && send(tip, TTM_GETTOOLCOUNT) == 1);
    wchar_t got[100]{};
    ti.lpszText = got;
    send(tip, TTM_GETTEXTW, 100, LPARAM(&ti));
    CHECK(words == got);
    CHECK(send(tip, TTM_SETMAXTIPWIDTH, 0, 120) == -1 && send(tip, TTM_GETMAXTIPWIDTH) == 120 && !IsWindowVisible(tip));
    std::puts("progress, tip OK");

    // ---- DrawText over several lines
    auto d = GetDC(top);
    SelectObject(d, GetStockObject(DEFAULT_GUI_FONT));
    RECT a{0, 0, 0, 0}, b{0, 0, 120, 0}, c{0, 0, 0, 0};
    int h1 = DrawTextW(d, L"One line", -1, &a, DT_CALCRECT | DT_NOPREFIX);
    int h2 = DrawTextW(d, L"One\nTwo\r\nThree", -1, &c, DT_CALCRECT | DT_NOPREFIX);
    int hn = DrawTextW(d, words.c_str(), -1, &b, DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX);
    CHECK(h2 == 3 * h1 && a.bottom == h1 && hn >= 2 * h1 && hn % h1 == 0 && b.right > 0 && b.right <= 120);
    ReleaseDC(top, d);
    std::puts("DrawText OK");
    if (!hidden) {
        SetFocus(table);
        drain(200);
        CHECK(snapshot(top));
    }
    CHECK(DestroyWindow(top) && !IsWindow(tip) && !IsWindow(header));
    std::puts("PASS common_test");
    return 0;
}
