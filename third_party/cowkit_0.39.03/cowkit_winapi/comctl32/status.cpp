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
// The status bar (CowKit 0.38.08): at the foot of its parent, whose WM_SIZE the program passes on.  Parts, texts, the
// one text of the simple mode.  Owner-drawn parts, icons and the grip in the corner: NOT PORTED YET.
#include "../user32/controls.h"
#include <commctrl.h>
namespace yours {
struct FootState {
    std::vector<int> ends{-1}; // each part's right side; -1: the window's
    std::vector<std::wstring> texts{L""};
    std::wstring simple;
    bool only{}; // SB_SIMPLE
    int least{};
    COLORREF back{CLR_DEFAULT};
};
namespace {
RECT part(HWND h, const FootState &c, size_t i) {
    auto r = client(h);
    int right = c.ends[i] < 0 ? int(r.right) : c.ends[i];
    return {i ? c.ends[i - 1] + 2 : 0, 2, std::min<LONG>(r.right, right), r.bottom};
}
void place(HWND h, const FootState &c, HFONT font) {
    auto w = get(h);
    if (!w->parent || (w->style & CCS_NORESIZE))
        return;
    auto d = GetDC(h);
    auto old = font ? SelectObject(d, font) : nullptr;
    TEXTMETRICW t{};
    GetTextMetricsW(d, &t);
    if (old)
        SelectObject(d, old);
    ReleaseDC(h, d);
    auto all = client(w->parent);
    const int tall = std::max(int(t.tmHeight) + 4, c.least) + 3;
    RECT want{0, all.bottom - tall, all.right, all.bottom};
    if (!EqualRect(&want, &w->area))
        SetWindowPos(h, nullptr, 0, want.top, want.right, tall, SWP_NOZORDER | SWP_NOACTIVATE);
}
} // namespace
LRESULT footProc(HWND h, UINT m, WPARAM a, LPARAM b, Control &control, HDC d) {
    if (m == WM_NCCREATE) {
        control.foot = std::make_shared<FootState>();
        control.foot->texts[0] = control.foot->simple = get(h)->title;
        return TRUE;
    }
    auto &c = *control.foot;
    const size_t i = a & 0xff;
    auto text = [&]() -> std::wstring * { return i == 0xff ? &c.simple : i < c.texts.size() ? &c.texts[i] : nullptr; };
    if (d) {
        auto r = client(h);
        fill(d, r, c.back == CLR_DEFAULT ? GetSysColor(COLOR_BTNFACE) : c.back);
        fill(d, {0, 0, r.right, 1}, 0xd7d7d7);
        for (size_t n = 0; n < (c.only ? 1 : c.texts.size()); ++n) {
            auto q = c.only ? RECT{0, 2, r.right, r.bottom} : part(h, c, n);
            if (n)
                fill(d, {q.left - 2, 3, q.left - 1, r.bottom - 1}, 0xd7d7d7);
            q.left += 2;
            auto &s = c.only ? c.simple : c.texts[n];
            UINT where = DT_LEFT; // one tab: in the middle, two: on the right
            size_t from = 0;
            for (; from < 2 && from < s.size() && s[from] == '\t'; ++from)
                where = from ? DT_RIGHT : DT_CENTER;
            DrawTextW(d, s.c_str() + from, -1, &q, where | DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX);
        }
        return 0;
    }
    switch (m) {
    case WM_CREATE: case WM_SIZE:
        place(h, c, control.font);
        redraw(h);
        return 0;
    case WM_SETFONT:
        place(h, c, control.font);
        redraw(h);
        return 0;
    case WM_SETTEXT:
        a = 0;
        c.texts[0] = b ? LPCWSTR(b) : L"";
        redraw(h);
        return TRUE;
    case WM_GETTEXTLENGTH:
        return LRESULT(c.texts[0].size());
    case WM_GETTEXT:
        if (!a || !b)
            return 0;
        lstrcpynW(LPWSTR(b), c.texts[0].c_str(), int(a));
        return LRESULT(std::min<size_t>(a - 1, c.texts[0].size()));
    case SB_SETTEXTW: {
        auto s = text();
        if (!s)
            return FALSE;
        if (a & SBT_OWNERDRAW) {
            missing("status bar SBT_OWNERDRAW");
            return FALSE;
        }
        *s = b ? LPCWSTR(b) : L"";
        redraw(h);
        return TRUE;
    }
    case SB_GETTEXTLENGTHW:
        return text() ? LRESULT(text()->size() & 0xffff) : 0;
    case SB_GETTEXTW:
        if (!text() || !b)
            return 0;
        std::copy_n(text()->c_str(), text()->size() + 1, LPWSTR(b));
        return LRESULT(text()->size() & 0xffff);
    case SB_SETPARTS:
        if (!a || a > 256 || !b)
            return FALSE;
        c.ends.assign(reinterpret_cast<int *>(b), reinterpret_cast<int *>(b) + a);
        c.texts.resize(a);
        redraw(h);
        return TRUE;
    case SB_GETPARTS:
        if (b)
            std::copy_n(c.ends.begin(), std::min<size_t>(a, c.ends.size()), reinterpret_cast<int *>(b));
        return LRESULT(c.ends.size());
    case SB_GETBORDERS:
        if (!b)
            return FALSE;
        reinterpret_cast<int *>(b)[0] = 0;
        reinterpret_cast<int *>(b)[1] = 2;
        reinterpret_cast<int *>(b)[2] = 2;
        return TRUE;
    case SB_SETMINHEIGHT:
        c.least = int(a);
        return 0;
    case SB_SIMPLE:
        c.only = a != 0;
        redraw(h);
        return TRUE;
    case SB_ISSIMPLE:
        return c.only;
    case SB_GETRECT:
        if (!b || a >= c.ends.size())
            return FALSE;
        *reinterpret_cast<RECT *>(b) = part(h, c, a);
        return TRUE;
    case SB_SETBKCOLOR: {
        auto old = c.back;
        c.back = COLORREF(b);
        redraw(h);
        return LRESULT(old);
    }
    }
    return DefWindowProcW(h, m, a, b);
}
} // namespace yours
