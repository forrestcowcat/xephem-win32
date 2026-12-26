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
// Tool tips (W7, CowKit 0.38.05).  The tip is a top-level window of its own, so that it can stand outside its program's
// window; the backends keep the keyboard and the mouse away from it (Window::tip).
#include "../user32/controls.h"
#include <commctrl.h>
namespace yours {
struct TipState {
    struct Tool {
        HWND owner;
        UINT_PTR id;
        UINT flags;
        RECT box;
        std::wstring text;
        HWND window() const { return flags & TTF_IDISHWND ? HWND(id) : owner; }
    };
    std::vector<Tool> tools;
    COLORREF back{CLR_DEFAULT}, ink{CLR_DEFAULT};
    int over{-1}, widest{-1}; // over: the tool the pointer is on
    bool active{true}, quiet{};
};
namespace {
constexpr UINT_PTR wait = 1, watch = 2, expire = 3;
void hide(HWND h, TipState &c) {
    KillTimer(h, wait);
    KillTimer(h, expire);
    c.quiet = true; // not again before the pointer has been elsewhere
    ShowWindow(h, SW_HIDE);
}
bool on(const TipState::Tool &t, HWND at, POINT p) {
    auto w = t.window();
    if (!get(w) || (at != w && !IsChild(w, at)))
        return false;
    ScreenToClient(w, &p);
    return (t.flags & TTF_IDISHWND) || inside(t.box, p.x, p.y);
}
// The tools' windows' messages come by here first
LRESULT CALLBACK listen(HWND w, UINT m, WPARAM a, LPARAM b, UINT_PTR id, DWORD_PTR) {
    auto tip = get(HWND(id));
    if (!tip || !tip->control)
        return DefSubclassProc(w, m, a, b);
    auto &c = *tip->control->tip;
    if (m == WM_MOUSEMOVE && c.active && !captured) {
        POINT p{SHORT(LOWORD(b)), SHORT(HIWORD(b))};
        ClientToScreen(w, &p);
        int now = -1;
        for (int i = 0; i < int(c.tools.size()); ++i)
            if (on(c.tools[size_t(i)], w, p))
                now = i;
        if (now != c.over) {
            hide(tip->id, c);
            c.over = now;
            c.quiet = false;
        }
        if (now >= 0 && !c.quiet && !IsWindowVisible(tip->id)) {
            SetTimer(tip->id, wait, 500, nullptr); // half a second at rest
            SetTimer(tip->id, watch, 100, nullptr);
        }
    } else if ((m > WM_MOUSEMOVE && m <= WM_MOUSELAST) || m == WM_KEYDOWN)
        hide(tip->id, c);
    return DefSubclassProc(w, m, a, b);
}
void show(HWND h, TipState &c, HFONT font) {
    auto w = get(h);
    auto &t = c.tools[size_t(c.over)];
    if (t.text.empty())
        return;
    auto d = CreateCompatibleDC(nullptr);
    auto old = font ? SelectObject(d, font) : nullptr;
    RECT r{0, 0, c.widest > 0 ? c.widest : 0, 0};
    DrawTextW(d, t.text.c_str(), -1, &r, DT_CALCRECT | DT_EXPANDTABS | (c.widest > 0 ? DT_WORDBREAK : DT_SINGLELINE) |
              (w->style & TTS_NOPREFIX ? DT_NOPREFIX : DT_HIDEPREFIX));
    if (old)
        SelectObject(d, old);
    DeleteDC(d);
    int wide = r.right + 8, tall = r.bottom + 4;
    POINT p{};
    GetCursorPos(&p);
    auto all = platform::workArea(t.window());
    int x = std::max(int(all.left), std::min(int(p.x), int(all.right) - wide)), y = p.y + 20;
    if (y + tall > all.bottom)
        y = p.y - tall - 4;
    SetWindowPos(h, nullptr, x, y, wide, tall, SWP_NOACTIVATE | SWP_SHOWWINDOW);
    SetTimer(h, expire, 5000 + 40 * UINT(std::min<size_t>(t.text.size(), 500)), nullptr); // time to read it
}
} // namespace
LRESULT tipProc(HWND h, UINT m, WPARAM a, LPARAM b, Control &control, HDC d) {
    auto w = get(h);
    if (m == WM_NCCREATE) {
        control.tip = std::make_shared<TipState>();
        w->tip = true;
        return TRUE;
    }
    auto &c = *control.tip;
    if (d) {
        auto r = client(h);
        fill(d, r, c.back == CLR_DEFAULT ? GetSysColor(COLOR_INFOBK) : c.back);
        outline(d, r, 0);
        if (c.over >= 0) {
            r = {4, 2, r.right - 4, r.bottom - 2};
            SetTextColor(d, c.ink == CLR_DEFAULT ? GetSysColor(COLOR_INFOTEXT) : c.ink);
            DrawTextW(d, c.tools[size_t(c.over)].text.c_str(), -1, &r, DT_EXPANDTABS | DT_NOCLIP |
                      (c.widest > 0 ? DT_WORDBREAK : DT_SINGLELINE) | (w->style & TTS_NOPREFIX ? DT_NOPREFIX : DT_HIDEPREFIX));
        }
        return 0;
    }
    auto info = reinterpret_cast<TOOLINFOW *>(b); // its size tells which fields it has; ours are in the oldest
    auto find = [&] {
        for (size_t i = 0; info && i < c.tools.size(); ++i)
            if (c.tools[i].owner == info->hwnd && c.tools[i].id == info->uId)
                return int(i);
        return -1;
    };
    switch (m) {
    case WM_TIMER: {
        POINT p{};
        bool still = c.over >= 0 && pointerHere() && GetCursorPos(&p) && on(c.tools[size_t(c.over)], WindowFromPoint(p), p);
        if (!still) {
            hide(h, c);
            KillTimer(h, watch);
            c.over = -1;
            c.quiet = false;
        } else if (a == wait) {
            KillTimer(h, wait);
            if (c.active && !c.quiet)
                show(h, c, control.font);
        } else if (a == expire)
            hide(h, c);
        return 0;
    }
    case WM_SETFONT:
        return 0;
    case WM_NCDESTROY:
        for (auto &t : c.tools)
            RemoveWindowSubclass(t.window(), listen, UINT_PTR(h));
        return 0;
    case TTM_ACTIVATE:
        c.active = a != 0;
        if (!a)
            hide(h, c);
        return 0;
    case TTM_SETTIPBKCOLOR: c.back = COLORREF(a); redraw(h); return 0;
    case TTM_SETTIPTEXTCOLOR: c.ink = COLORREF(a); redraw(h); return 0;
    case TTM_POP:
        hide(h, c);
        return 0;
    case TTM_ADDTOOLW: {
        if (!info || info->cbSize < TTTOOLINFOW_V1_SIZE || !info->lpszText)
            return FALSE;
        if (info->lpszText == LPSTR_TEXTCALLBACKW) {
            missing("tool tip text asked for by TTN_GETDISPINFO");
            return FALSE;
        }
        int i = find();
        TipState::Tool t{info->hwnd, info->uId, info->uFlags, info->rect, info->lpszText};
        if (i < 0)
            c.tools.push_back(t);
        else
            c.tools[size_t(i)] = t;
        if (t.flags & TTF_SUBCLASS)
            SetWindowSubclass(t.window(), listen, UINT_PTR(h), 0);
        return TRUE;
    }
    case TTM_DELTOOLW: {
        int i = find();
        if (i < 0)
            return 0;
        hide(h, c);
        c.over = -1;
        auto gone = c.tools[size_t(i)].window();
        c.tools.erase(c.tools.begin() + i);
        for (auto &t : c.tools)
            if (t.window() == gone)
                return 0;
        RemoveWindowSubclass(gone, listen, UINT_PTR(h));
        return 0;
    }
    case TTM_UPDATETIPTEXTW:
        if (int i = find(); i >= 0 && info->lpszText) {
            c.tools[size_t(i)].text = info->lpszText;
            if (i == c.over && IsWindowVisible(h))
                show(h, c, control.font);
        }
        return 0;
    case TTM_GETTEXTW: {
        int i = find();
        if (i < 0 || !info->lpszText)
            return 0;
        auto &s = c.tools[size_t(i)].text;
        // wParam: how many letters there is room for; 0 from programs older than that: the 80 of those days
        auto n = s.copy(info->lpszText, a ? size_t(a) - 1 : 79);
        info->lpszText[n] = 0;
        return 0;
    }
    case TTM_GETTOOLCOUNT:
        return LRESULT(c.tools.size());
    case TTM_SETMAXTIPWIDTH: {
        int old = c.widest;
        c.widest = int(b);
        return old;
    }
    case TTM_GETMAXTIPWIDTH:
        return c.widest;
    }
    return DefWindowProcW(h, m, a, b);
}
} // namespace yours
