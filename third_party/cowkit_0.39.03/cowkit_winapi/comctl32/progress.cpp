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
// The progress bar (W7, CowKit 0.38.05): filled without gaps.  PBS_MARQUEE: NOT PORTED YET.
#include "../user32/controls.h"
#include <commctrl.h>
namespace yours {
struct MeterState {
    COLORREF bar{CLR_DEFAULT}, back{CLR_DEFAULT};
    int lo{}, hi{100}, pos{}, step{10};
};
LRESULT meterProc(HWND h, UINT m, WPARAM a, LPARAM b, Control &control, HDC d) {
    if (m == WM_NCCREATE) {
        control.meter = std::make_shared<MeterState>();
        if (get(h)->style & PBS_MARQUEE)
            missing("progress bar PBS_MARQUEE");
        return TRUE;
    }
    auto &c = *control.meter;
    auto put = [&](int64_t v) {
        int old = c.pos;
        c.pos = int(std::clamp<int64_t>(v, c.lo, std::max(c.lo, c.hi)));
        if (old != c.pos)
            redraw(h);
        return old;
    };
    if (d) {
        auto r = client(h);
        fill(d, r, c.back == CLR_DEFAULT ? GetSysColor(COLOR_BTNFACE) : c.back);
        outline(d, r, 0x808080);
        r = {r.left + 2, r.top + 2, r.right - 2, r.bottom - 2};
        if (c.hi > c.lo) {
            r.right = r.left + int(int64_t(r.right - r.left) * (c.pos - c.lo) / (c.hi - c.lo));
            fill(d, r, c.bar == CLR_DEFAULT ? GetSysColor(COLOR_HIGHLIGHT) : c.bar);
        }
        return 0;
    }
    switch (m) {
    case PBM_SETRANGE: case PBM_SETRANGE32: {
        auto old = MAKELONG(c.lo, c.hi);
        c.lo = m == PBM_SETRANGE ? LOWORD(b) : int(a);
        c.hi = m == PBM_SETRANGE ? HIWORD(b) : int(b);
        put(c.pos);
        redraw(h);
        return old;
    }
    case PBM_SETPOS:
        return put(int(a));
    case PBM_DELTAPOS:
        return put(int64_t(c.pos) + int(a));
    case PBM_STEPIT:
        return put(int64_t(c.pos) + c.step > c.hi ? int64_t(c.lo) + c.pos + c.step - c.hi : int64_t(c.pos) + c.step);
    case PBM_SETSTEP: {
        int old = c.step;
        c.step = int(a);
        return old;
    }
    case PBM_SETBARCOLOR: case PBM_SETBKCOLOR: {
        auto &to = m == PBM_SETBARCOLOR ? c.bar : c.back;
        auto old = to;
        to = COLORREF(b);
        redraw(h);
        return LRESULT(old);
    }
    case PBM_GETPOS:
        return c.pos;
    case WM_SETFONT:
        return 0;
    }
    return DefWindowProcW(h, m, a, b);
}
} // namespace yours
