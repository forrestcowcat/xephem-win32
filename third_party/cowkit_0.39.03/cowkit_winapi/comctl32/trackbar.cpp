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
// The slider (CowKit 0.38.09): lying and standing, ticks, the mouse, the wheel and the keys.  A selection range: NOT PORTED YET.
#include "../user32/controls.h"
#include <commctrl.h>
namespace yours {
struct SlideState {
    int lo{}, hi{100}, pos{}, line{1}, page{20}, every{1};
    std::vector<int> ticks;
    bool drag{};
    int grab{};
};
namespace {
constexpr int thumbWide = 11, thumbTall = 21;
struct Shape {
    bool standing;
    int from, room, middle; // where the thumb's centre may be, and across
    Shape(const Ref &w, const SlideState &) {
        auto r = client(w->id);
        standing = w->style & TBS_VERT;
        const int length = int(standing ? r.bottom : r.right);
        from = 5 + thumbWide / 2;
        room = std::max(1, length - 2 * from);
        const int across = int(standing ? r.right : r.bottom);
        middle = (w->style & (TBS_BOTH | TBS_NOTICKS)) ? across / 2 : std::min(across / 2, 2 + thumbTall / 2);
    }
    int at(const SlideState &c, int v) const { return from + (c.hi > c.lo ? int(int64_t(v - c.lo) * room / (c.hi - c.lo)) : 0); }
    int value(const SlideState &c, int x) const {
        return c.hi > c.lo ? c.lo + int((int64_t(std::clamp(x - from, 0, room)) * (c.hi - c.lo) + room / 2) / room) : c.lo;
    }
    RECT box(int along, int a, int b, int half) const {
        return standing ? RECT{middle - half, along - a, middle + half + 1, along + b} : RECT{along - a, middle - half, along + b, middle + half + 1};
    }
};
void report(const Ref &w, SlideState &c, int code) {
    if (!w->parent || w->dying)
        return;
    const bool place = code == TB_THUMBTRACK || code == TB_THUMBPOSITION;
    SendMessageW(w->parent, w->style & TBS_VERT ? WM_VSCROLL : WM_HSCROLL, MAKEWPARAM(code, place ? c.pos : 0), LPARAM(w->id));
}
} // namespace
LRESULT slideProc(HWND h, UINT m, WPARAM a, LPARAM b, Control &control, HDC d) {
    auto w = get(h);
    if (m == WM_NCCREATE) {
        control.slide = std::make_shared<SlideState>();
        return TRUE;
    }
    auto hold = control.slide; // the program may destroy the window in answer to a report
    auto &c = *hold;
    Shape s(w, c);
    auto move = [&](int64_t to, int code) {
        const int v = int(std::clamp<int64_t>(to, c.lo, std::max(c.lo, c.hi)));
        const bool other = v != c.pos;
        c.pos = v;
        if (other)
            redraw(h);
        if (code >= 0 && (other || code == TB_ENDTRACK))
            report(w, c, code);
    };
    if (d) {
        auto r = client(h);
        auto brush = w->parent ? HBRUSH(SendMessageW(w->parent, WM_CTLCOLORSTATIC, WPARAM(d), LPARAM(h))) : nullptr;
        if (!get(h))
            return 0;
        FillRect(d, &r, brush ? brush : GetSysColorBrush(COLOR_BTNFACE));
        const bool on = IsWindowEnabled(h);
        auto groove = s.box(s.from, thumbWide / 2, s.room + thumbWide / 2, 2);
        fill(d, groove, 0xffffff);
        outline(d, groove, 0x808080);
        if (!(w->style & TBS_NOTICKS)) {
            auto tick = [&](int v) {
                const int x = s.at(c, v), y = s.middle + thumbTall / 2 + 3;
                fill(d, s.standing ? RECT{y, x, y + 4, x + 1} : RECT{x, y, x + 1, y + 4}, on ? 0 : 0x808080);
            };
            if ((w->style & TBS_AUTOTICKS) && c.every > 0 && int64_t(c.hi - c.lo) / c.every <= s.room / 2)
                for (int64_t v = c.lo; v <= c.hi; v += c.every)
                    tick(int(v));
            tick(c.lo);
            tick(c.hi);
            for (int v : c.ticks)
                tick(v);
        }
        if (!(w->style & TBS_NOTHUMB)) {
            auto t = s.box(s.at(c, c.pos), thumbWide / 2, thumbWide / 2 + 1, thumbTall / 2);
            fill(d, t, on && c.drag ? 0xe8e8e8 : GetSysColor(COLOR_BTNFACE));
            bevel(d, t, false);
        }
        if (GetFocus() == h)
            DrawFocusRect(d, &r);
        return 0;
    }
    const int x = SHORT(LOWORD(b)), y = SHORT(HIWORD(b)), along = s.standing ? y : x;
    switch (m) {
    case TBM_GETPOS: return c.pos;
    case TBM_GETRANGEMIN: return c.lo;
    case TBM_GETRANGEMAX: return c.hi;
    case TBM_SETPOS: move(int(b), -1); return 0;
    case TBM_SETRANGE: case TBM_SETRANGEMIN: case TBM_SETRANGEMAX:
        if (m != TBM_SETRANGEMAX)
            c.lo = m == TBM_SETRANGE ? int(SHORT(LOWORD(b))) : int(b);
        if (m != TBM_SETRANGEMIN)
            c.hi = m == TBM_SETRANGE ? int(SHORT(HIWORD(b))) : int(b);
        c.page = std::max(1, (c.hi - c.lo) / 5);
        c.pos = std::clamp(c.pos, c.lo, std::max(c.lo, c.hi));
        redraw(h);
        return 0;
    case TBM_SETTIC: c.ticks.push_back(int(b)); redraw(h); return TRUE;
    case TBM_CLEARTICS: c.ticks.clear(); redraw(h); return 0;
    case TBM_SETTICFREQ: c.every = std::max(1, int(a)); redraw(h); return 0;
    case TBM_GETNUMTICS: return 2 + LRESULT(c.ticks.size()) + (c.every > 0 ? std::max(0, (c.hi - c.lo) / c.every - 1) : 0);
    case TBM_SETPAGESIZE: return std::exchange(c.page, int(b));
    case TBM_GETPAGESIZE: return c.page;
    case TBM_SETLINESIZE: return std::exchange(c.line, int(b));
    case TBM_GETLINESIZE: return c.line;
    case TBM_GETTHUMBLENGTH: return thumbTall;
    case TBM_GETTHUMBRECT: *reinterpret_cast<RECT *>(b) = s.box(s.at(c, c.pos), thumbWide / 2, thumbWide / 2 + 1, thumbTall / 2); return 0;
    case TBM_GETCHANNELRECT: *reinterpret_cast<RECT *>(b) = s.box(s.from, thumbWide / 2, s.room + thumbWide / 2, 2); return 0;
    case WM_GETDLGCODE: return DLGC_WANTARROWS;
    case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK: {
        if (!IsWindowEnabled(h))
            return 0;
        SetFocus(h);
        const int t = s.at(c, c.pos);
        if (std::abs(along - t) <= thumbWide / 2 + 2) {
            c.drag = true;
            c.grab = along - t;
            SetCapture(h);
            redraw(h);
        } else {
            move(int64_t(c.pos) + (along < t ? -c.page : c.page), along < t ? TB_PAGEUP : TB_PAGEDOWN);
            if (get(h))
                report(w, c, TB_ENDTRACK);
        }
        return 0;
    }
    case WM_MOUSEMOVE:
        if (c.drag)
            move(s.value(c, along - c.grab), TB_THUMBTRACK);
        return 0;
    case WM_LBUTTONUP: case WM_CAPTURECHANGED:
        if (!c.drag)
            return 0;
        c.drag = false;
        if (m == WM_LBUTTONUP)
            ReleaseCapture();
        redraw(h);
        report(w, c, TB_THUMBPOSITION);
        if (get(h))
            report(w, c, TB_ENDTRACK);
        return 0;
    case WM_MOUSEWHEEL:
        move(int64_t(c.pos) - SHORT(HIWORD(a)) / 120 * std::max(1, c.line), TB_THUMBPOSITION);
        return 0;
    case WM_KEYDOWN: {
        int code;
        int64_t to = c.pos;
        switch (a) {
        case VK_LEFT: case VK_UP: code = TB_LINEUP; to -= c.line; break;
        case VK_RIGHT: case VK_DOWN: code = TB_LINEDOWN; to += c.line; break;
        case VK_PRIOR: code = TB_PAGEUP; to -= c.page; break;
        case VK_NEXT: code = TB_PAGEDOWN; to += c.page; break;
        case VK_HOME: code = TB_TOP; to = c.lo; break;
        case VK_END: code = TB_BOTTOM; to = c.hi; break;
        default: return 0;
        }
        move(to, code);
        return 0;
    }
    case WM_KEYUP:
        if (a >= VK_PRIOR && a <= VK_DOWN)
            report(w, c, TB_ENDTRACK);
        return 0;
    }
    return DefWindowProcW(h, m, a, b);
}
} // namespace yours
