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
    std::ofstream out("edit.png", std::ios::binary);
    out.write(reinterpret_cast<const char *>(png.data()), png.size());
    out.close();
    return bool(out);
}
#include <cstring>
#include <cwchar>
#include <string>
#include <uxtheme.h>
static HWND top;
static std::string heard;
static LRESULT CALLBACK host(HWND h, UINT m, WPARAM a, LPARAM b) {
    if (m == WM_COMMAND && b) {
        int id = LOWORD(a), code = HIWORD(a);
        char s[40];
        std::snprintf(s, sizeof s, " %d:%x", id, unsigned(code));
        heard += s;
        if (id == 3 && code == CBN_DROPDOWN && !SendMessageW(HWND(b), CB_GETCOUNT, 0, 0))
            for (auto t : {L"Mercury", L"Venus", L"Mars", L"Jupiter", L"Saturn", L"Uranus", L"Neptune"})
                SendMessageW(HWND(b), CB_ADDSTRING, 0, LPARAM(t));
        return 0;
    }
    return DefWindowProcW(h, m, a, b);
}
static LRESULT send(HWND h, UINT m, WPARAM a = 0, LPARAM b = 0) { return SendMessageW(h, m, a, b); }
static LRESULT send(HWND h, UINT m, WPARAM a, const wchar_t *s) { return SendMessageW(h, m, a, LPARAM(s)); }
static std::wstring text(HWND h) {
    std::wstring s(size_t(GetWindowTextLengthW(h)) + 1, 0);
    s.resize(size_t(GetWindowTextW(h, &s[0], int(s.size()))));
    return s;
}
static void type(HWND h, const wchar_t *s) {
    for (; *s; ++s)
        send(h, WM_CHAR, *s, LPARAM(1));
}
static bool chosen(HWND h, DWORD a, DWORD b) {
    DWORD x = 9999, y = 9999;
    send(h, EM_GETSEL, WPARAM(&x), LPARAM(&y));
    if (x != a || y != b)
        std::fprintf(stderr, "selection %u-%u\n", unsigned(x), unsigned(y));
    return x == a && y == b;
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
    send(k, WM_SETFONT, WPARAM(GetStockObject(DEFAULT_GUI_FONT)), LPARAM(0));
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
static bool put(const std::wstring &s) {
    if (!OpenClipboard(top))
        return false;
    EmptyClipboard();
    auto g = GlobalAlloc(GMEM_MOVEABLE, (s.size() + 1) * sizeof(wchar_t));
    std::memcpy(GlobalLock(g), s.c_str(), (s.size() + 1) * sizeof(wchar_t));
    GlobalUnlock(g);
    bool ok = SetClipboardData(CF_UNICODETEXT, g) != nullptr;
    CloseClipboard();
    return ok;
}
static std::wstring taken() {
    std::wstring s;
    if (!OpenClipboard(top))
        return L"?";
    if (auto g = HGLOBAL(GetClipboardData(CF_UNICODETEXT))) {
        s = static_cast<const wchar_t *>(GlobalLock(g));
        GlobalUnlock(g);
    }
    CloseClipboard();
    return s;
}
// While the list is open; YOURS has a message loop of its own then
static void CALLBACK choose(HWND h, UINT, UINT_PTR id, DWORD) {
    KillTimer(h, id);
    auto box = GetDlgItem(h, 3);
    std::printf("open %d\n", int(send(box, CB_GETDROPPEDSTATE)));
    say("the program fills the list as it opens");
    for (int i = 0; i < 3; ++i)
        PostMessageW(box, WM_KEYDOWN, VK_DOWN, 1);
    PostMessageW(box, WM_KEYDOWN, VK_RETURN, 1);
}
int main(int argc, char **argv) {
    bool hidden = argc > 1 && !std::strcmp(argv[1], "--hidden");
    WNDCLASSEXW wc{};
    wc.cbSize = sizeof wc;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.lpszClassName = L"YoursEditTest";
    wc.lpfnWndProc = host;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = GetSysColorBrush(COLOR_BTNFACE);
    CHECK(RegisterClassExW(&wc));
    top = CreateWindowExW(0, wc.lpszClassName, L"YOURS W6", WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, 60, 60, 440, 420,
                          nullptr, nullptr, wc.hInstance, nullptr);
    CHECK(top);
    if (!hidden)
        ShowWindow(top, SW_SHOW);

    // ---- one line
    auto one = make(L"EDIT", L"Betelgeuse", WS_BORDER | WS_TABSTOP | ES_AUTOHSCROLL, 10, 10, 180, 22, 1);
    CHECK(one && text(one) == L"Betelgeuse" && chosen(one, 0, 0));
    heard.clear();
    send(one, WM_SETTEXT, 0, L"Rigel");
    say("set text, one line");
    send(one, EM_SETSEL, 2, LPARAM(4));
    CHECK(chosen(one, 2, 4));
    send(one, EM_SETSEL, 4, LPARAM(2));
    CHECK(chosen(one, 2, 4));
    send(one, EM_SETSEL, 0, LPARAM(-1));
    CHECK(chosen(one, 0, 5));
    send(one, EM_SETSEL, WPARAM(-1), LPARAM(0));
    CHECK(send(one, EM_GETSEL) >= 0);
    send(one, EM_SETSEL, 5, LPARAM(5));
    heard.clear();
    type(one, L" Ab");
    say("type 3");
    CHECK(text(one) == L"Rigel Ab" && send(one, EM_GETMODIFY));
    CHECK(send(one, EM_CANUNDO) && send(one, WM_UNDO) && text(one) == L"Rigel");
    CHECK(send(one, WM_UNDO) && text(one) == L"Rigel Ab");
    send(one, EM_SETSEL, 0, LPARAM(5));
    type(one, L"\b");
    CHECK(text(one) == L" Ab" && chosen(one, 0, 0));
    send(one, WM_KEYDOWN, VK_DELETE);
    CHECK(text(one) == L"Ab");
    send(one, WM_KEYDOWN, VK_END);
    CHECK(chosen(one, 2, 2));
    send(one, WM_KEYDOWN, VK_LEFT);
    CHECK(chosen(one, 1, 1));
    send(one, EM_SETLIMITTEXT, 5);
    heard.clear();
    type(one, L"1234");
    say("beyond the limit");
    CHECK(text(one) == L"A123b" && send(one, EM_GETLIMITTEXT) == 5);
    send(one, EM_SETLIMITTEXT, 0);
    send(one, WM_SETTEXT, 0, L"");
    heard.clear();
    send(one, EM_REPLACESEL, 0, L"M31\r\nM33");
    say("replace");
    std::printf("two lines into one: %d kept\n", GetWindowTextLengthW(one));
    CHECK(!send(one, EM_CANUNDO) && send(one, EM_GETLINECOUNT) == 1);
    std::puts("one line OK");

    // ---- read only, password, numbers
    auto shut = make(L"EDIT", L"fixed", WS_BORDER | ES_READONLY | ES_AUTOHSCROLL, 200, 10, 90, 22, 4);
    heard.clear();
    type(shut, L"x\b");
    send(shut, WM_KEYDOWN, VK_DELETE);
    CHECK(text(shut) == L"fixed" && heard.empty());
    send(shut, EM_REPLACESEL, 0, L"the program may ");
    CHECK(text(shut) == L"the program may fixed");
    auto secret = make(L"EDIT", L"kalle", WS_BORDER | ES_PASSWORD | ES_AUTOHSCROLL, 300, 10, 100, 22, 5);
    CHECK(send(secret, EM_GETPASSWORDCHAR) && text(secret) == L"kalle");
    auto digits = make(L"EDIT", L"", WS_BORDER | ES_NUMBER | ES_AUTOHSCROLL, 200, 40, 90, 22, 6);
    type(digits, L"1a2b3");
    CHECK(text(digits) == L"123");
    auto narrow = make(L"EDIT", L"", WS_BORDER, 300, 40, 40, 22, 7); // no ES_AUTOHSCROLL: what is seen is all there is
    type(narrow, L"WWWWWWWWWWWWWWWWWWWW");
    CHECK(GetWindowTextLengthW(narrow) > 0 && GetWindowTextLengthW(narrow) < 12);
    std::puts("read only, password, numbers OK");

    // ---- many lines
    auto many = make(L"EDIT", L"", WS_BORDER | WS_VSCROLL | WS_HSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_AUTOHSCROLL |
                     ES_WANTRETURN, 10, 70, 190, 110, 2);
    heard.clear();
    send(many, WM_SETTEXT, 0, L"zero\r\none\r\n\r\nthree");
    say("set text, many lines");
    CHECK(send(many, EM_GETLINECOUNT) == 4 && send(many, EM_LINEINDEX, 1) == 6 && send(many, EM_LINEINDEX, 2) == 11);
    CHECK(send(many, EM_LINEINDEX, 3) == 13 && send(many, EM_LINEINDEX, 4) == -1);
    CHECK(send(many, EM_LINEFROMCHAR, 7) == 1 && send(many, EM_LINELENGTH, 14) == 5 && send(many, EM_LINELENGTH, 11) == 0);
    wchar_t line[20]{};
    line[0] = 19;
    CHECK(send(many, EM_GETLINE, 3, LPARAM(line)) == 5 && !std::wcsncmp(line, L"three", 5));
    send(many, EM_SETSEL, 4, LPARAM(4));
    type(many, L"\r2");
    CHECK(text(many) == L"zero\r\n2\r\none\r\n\r\nthree" && send(many, EM_GETLINECOUNT) == 5 && chosen(many, 7, 7));
    type(many, L"\b\b");
    CHECK(text(many) == L"zero\r\none\r\n\r\nthree" && send(many, EM_LINEINDEX, 3) == 13);
    send(many, WM_KEYDOWN, VK_DELETE); // the line end goes as one
    CHECK(text(many) == L"zeroone\r\n\r\nthree" && send(many, EM_GETLINECOUNT) == 3);
    send(many, WM_KEYDOWN, VK_DOWN);
    CHECK(send(many, EM_LINEFROMCHAR, WPARAM(-1)) == 1);
    send(many, WM_KEYDOWN, VK_DOWN);
    CHECK(send(many, EM_LINEFROMCHAR, WPARAM(-1)) == 2);
    std::wstring log;
    for (int i = 0; i < 300; ++i)
        log += L"line " + std::to_wstring(i) + L"\r\n";
    send(many, EM_SETLIMITTEXT, 0);
    send(many, WM_SETTEXT, 0, log.c_str());
    CHECK(send(many, EM_GETLINECOUNT) == 301 && send(many, EM_GETFIRSTVISIBLELINE) == 0);
    send(many, EM_LINESCROLL, 0, LPARAM(120));
    CHECK(send(many, EM_GETFIRSTVISIBLELINE) == 120);
    send(many, WM_VSCROLL, SB_LINEUP);
    CHECK(send(many, EM_GETFIRSTVISIBLELINE) == 119);
    send(many, EM_LINESCROLL, 0, LPARAM(-1000));
    CHECK(send(many, EM_GETFIRSTVISIBLELINE) == 0);
    send(many, EM_SETSEL, WPARAM(-2), LPARAM(-1)); // XEphem's way to the end of a log
    send(many, EM_REPLACESEL, 0, L"the last");
    send(many, EM_SCROLLCARET);
    CHECK(send(many, EM_GETFIRSTVISIBLELINE) > 280 && GetScrollPos(many, SB_VERT) == send(many, EM_GETFIRSTVISIBLELINE));
    CHECK(text(many).size() == log.size() + 8);
    std::puts("many lines OK");

    // ---- broken into lines by the window's width
    std::wstring prose = L"Clear skies: the seeing was good, a slight wind from the north, and Saturn's rings nearly edge on.";
    auto wrap = make(L"EDIT", prose.c_str(), WS_BORDER | WS_VSCROLL | ES_MULTILINE | ES_READONLY, 210, 70, 190, 110, 8);
    auto whole = [&] {
        std::wstring s;
        for (int i = 0; i < send(wrap, EM_GETLINECOUNT); ++i) {
            wchar_t part[200]{};
            part[0] = 199;
            s.append(part, size_t(send(wrap, EM_GETLINE, WPARAM(i), LPARAM(part))));
        }
        return s;
    };
    auto lines = send(wrap, EM_GETLINECOUNT);
    CHECK(lines > 2 && lines < 10 && whole() == prose);
    MoveWindow(wrap, 210, 70, 110, 110, TRUE);
    CHECK(send(wrap, EM_GETLINECOUNT) > lines && whole() == prose);
    MoveWindow(wrap, 210, 70, 190, 110, TRUE);
    CHECK(send(wrap, EM_GETLINECOUNT) == lines);
    std::puts("wrapping OK");

    // ---- the clipboard
    auto before = taken();
    CHECK(put(L"Hush\r\nand Vaco") && IsClipboardFormatAvailable(CF_UNICODETEXT));
    CHECK(taken() == L"Hush\r\nand Vaco");
    send(one, WM_SETTEXT, 0, L"");
    send(one, WM_PASTE);
    CHECK(text(one) == L"Hush");
    send(many, WM_SETTEXT, 0, L"[]");
    send(many, EM_SETSEL, 1, LPARAM(1));
    send(many, WM_PASTE);
    CHECK(text(many) == L"[Hush\r\nand Vaco]");
    send(many, EM_SETSEL, 1, LPARAM(7));
    send(many, WM_CUT);
    CHECK(text(many) == L"[and Vaco]" && taken() == L"Hush\r\n");
    send(secret, EM_SETSEL, 0, LPARAM(-1));
    send(secret, WM_COPY);
    CHECK(taken() == L"Hush\r\n"); // a password is not given away
    CHECK(put(L"\x661f\x7a7a \x2014 caf\xe9") && taken() == L"\x661f\x7a7a \x2014 caf\xe9");
    if (OpenClipboard(top)) {
        EmptyClipboard();
        CloseClipboard();
    }
    CHECK(!IsClipboardFormatAvailable(CF_UNICODETEXT));
    if (!before.empty())
        put(before);
    std::puts("clipboard OK");

    // ---- the drop-down list
    auto box = make(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, 10, 200, 150, 140, 3);
    RECT r{};
    GetWindowRect(box, &r);
    CHECK(r.bottom - r.top > 15 && r.bottom - r.top < 40); // the closed box, not 140
    CHECK(send(box, CB_GETCOUNT) == 0 && send(box, CB_GETCURSEL) == CB_ERR);
    for (auto t : {L"Sun", L"Moon", L"Mars", L"Moonlight"})
        CHECK(send(box, CB_ADDSTRING, 0, t) >= 0);
    heard.clear();
    CHECK(send(box, CB_SELECTSTRING, WPARAM(-1), L"moon") == 1 && send(box, CB_GETCURSEL) == 1);
    CHECK(send(box, CB_FINDSTRING, 1, L"MOON") == 3 && send(box, CB_FINDSTRINGEXACT, WPARAM(-1), L"moonlight") == 3);
    CHECK(send(box, CB_SELECTSTRING, WPARAM(-1), L"Pluto") == CB_ERR && send(box, CB_GETCURSEL) == 1);
    wchar_t item[30]{};
    CHECK(send(box, CB_GETLBTEXT, 2, LPARAM(item)) == 4 && !std::wcscmp(item, L"Mars"));
    CHECK(send(box, CB_GETLBTEXTLEN, 3) == 9 && text(box) == L"Moon" && heard.empty());
    CHECK(send(box, CB_SETITEMDATA, 2, LPARAM(499)) != CB_ERR && send(box, CB_GETITEMDATA, 2) == 499);
    CHECK(send(box, CB_DELETESTRING, 0) == 3 && send(box, CB_GETCURSEL) == 0);
    CHECK(send(box, CB_SETCURSEL, WPARAM(-1)) == CB_ERR && text(box).empty());
    send(box, CB_RESETCONTENT);
    CHECK(send(box, CB_GETCOUNT) == 0);
    std::puts("drop-down list OK");
    if (hidden) {
        CHECK(DestroyWindow(top));
        std::puts("PASS edit_test");
        return 0;
    }

    // ---- with the keyboard's focus
    drain(200);
    SetFocus(one);
    heard.clear();
    SetFocus(many);
    say("focus from 1 to 2");
    SetFocus(box);
    drain(50);
    heard.clear();
    PostMessageW(box, CB_SHOWDROPDOWN, TRUE, 0);
    SetTimer(top, 7, 150, choose);
    drain(500);
    std::printf("chosen %d\n", int(send(box, CB_GETCURSEL)));
    say("three down and Return");
    SetFocus(one);
    send(one, WM_SETTEXT, 0, L"Mizar and Alcor");
    send(one, EM_SETSEL, 0, LPARAM(5));
    drain(100);
    CHECK(snapshot(top));
    CHECK(DestroyWindow(top));
    std::puts("PASS edit_test");
    return 0;
}
