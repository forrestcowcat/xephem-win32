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
// The small ones of W8 (CowKit 0.38.06): the screen's measures, rectangles, edges, icons, several windows at once.
#include "controls.h"
namespace yours {
// The system's four, drawn: a circle, or a triangle for the warning, with its sign.  32 x 32
void drawIcon(HDC d, int x, int y, HICON icon) {
    auto id = uintptr_t(icon);
    if (id == 32515)
        for (int k = 0; k < 28; ++k) {
            int half = (k + 2) / 2;
            fill(d, {x + 16 - half, y + 2 + k, x + 16 + half, y + 3 + k}, k > 25 || k < 2 ? 0 : RGB(255, 210, 0));
            fill(d, {x + 15 - half, y + 2 + k, x + 16 - half, y + 3 + k}, 0);
            fill(d, {x + 16 + half, y + 2 + k, x + 17 + half, y + 3 + k}, 0);
        }
    else {
        auto brush = CreateSolidBrush(id == 32513 ? RGB(200, 30, 30) : id == 32512 ? RGB(128, 128, 128) : RGB(30, 80, 180));
        auto old = SelectObject(d, brush);
        Ellipse(d, x + 1, y + 1, x + 31, y + 31);
        SelectObject(d, old);
        DeleteObject(brush);
    }
    const COLORREF ink = id == 32515 ? 0 : 0xffffff;
    if (id == 32513) // an x
        for (int k = 0; k < 12; ++k) {
            fill(d, {x + 10 + k, y + 10 + k, x + 13 + k, y + 11 + k}, ink);
            fill(d, {x + 19 - k, y + 10 + k, x + 22 - k, y + 11 + k}, ink);
        }
    else if (id == 32515) {
        fill(d, {x + 15, y + 11, x + 18, y + 21}, ink);
        fill(d, {x + 15, y + 23, x + 18, y + 26}, ink);
    } else if (id == 32514) { // a question mark
        fill(d, {x + 11, y + 8, x + 21, y + 11}, ink);
        fill(d, {x + 10, y + 9, x + 13, y + 13}, ink);
        fill(d, {x + 19, y + 9, x + 22, y + 15}, ink);
        fill(d, {x + 15, y + 14, x + 21, y + 17}, ink);
        fill(d, {x + 15, y + 15, x + 18, y + 20}, ink);
        fill(d, {x + 15, y + 22, x + 18, y + 25}, ink);
    } else if (id == 32516) {
        fill(d, {x + 15, y + 7, x + 18, y + 10}, ink);
        fill(d, {x + 13, y + 13, x + 18, y + 15}, ink);
        fill(d, {x + 15, y + 13, x + 18, y + 24}, ink);
        fill(d, {x + 12, y + 23, x + 21, y + 25}, ink);
    }
}
namespace {
std::vector<std::pair<HHOOK, HOOKPROC>> hooks; // the newest last
int hookAt = -1;                               // the one that is being asked
LRESULT askHook(int i, int code, WPARAM a, LPARAM b) {
    if (i < 0 || i >= int(hooks.size()))
        return 0;
    auto was = hookAt;
    hookAt = i;
    auto r = hooks[size_t(i)].second(code, a, b);
    hookAt = was;
    return r;
}
struct Move { HWND h, after; int x, y, cx, cy; UINT flags; };
std::map<HDWP, std::vector<Move>> moves;
}
void afterMessage(const Ref &w, UINT m, WPARAM a, LPARAM b, LRESULT r) {
    if (hooks.empty())
        return;
    CWPRETSTRUCT c{r, b, a, m, w->id};
    askHook(int(hooks.size()) - 1, HC_ACTION, 0, LPARAM(&c));
}
} // namespace yours
using namespace yours;
HHOOK SetWindowsHookExW(int which, HOOKPROC f, HINSTANCE, DWORD thread) {
    if (which == WH_CBT) return cbtHook(f);
    if (which != WH_CALLWNDPROCRET || !f || (thread && thread != GetCurrentThreadId())) {
        missing("hooks other than WH_CALLWNDPROCRET and WH_CBT");
        return nullptr;
    }
    static uintptr_t serial = 0xb00000;
    hooks.push_back({HHOOK(++serial), f});
    return hooks.back().first;
}
BOOL UnhookWindowsHookEx(HHOOK h) {
    if (cbtUnhook(h)) return TRUE;
    auto n = hooks.size();
    hooks.erase(std::remove_if(hooks.begin(), hooks.end(), [&](auto &k) { return k.first == h; }), hooks.end());
    return n != hooks.size();
}
LRESULT CallNextHookEx(HHOOK, int code, WPARAM a, LPARAM b) { return askHook(hookAt - 1, code, a, b); }
// Not a window of ours: every function that is given it says no
HWND GetDesktopWindow() { return HWND(uintptr_t(0x10)); }
HCURSOR CreateCursor(HINSTANCE, int hotX, int hotY, int w, int h, const void *both, const void *either) {
    static int serial = 0x20000;
    if (!both || !either || w <= 0 || h <= 0 || w > 256 || h > 256)
        return nullptr;
    // Windows' two masks: 1 in the first leaves what is below, the second gives white; both 1 would invert: black here
    const size_t from = size_t(w + 15) / 16 * 2, to = size_t(w + 7) / 8;
    std::vector<unsigned char> seen(to * size_t(h)), white(to * size_t(h));
    for (size_t y = 0; y < size_t(h); ++y)
        for (size_t x = 0; x < to; ++x) {
            auto a = static_cast<const BYTE *>(both)[y * from + x], b = static_cast<const BYTE *>(either)[y * from + x];
            seen[y * to + x] = BYTE(~a | b);
            white[y * to + x] = BYTE(b & ~a);
        }
    platform::makeCursor(++serial, hotX, hotY, w, h, seen, white);
    return HCURSOR(uintptr_t(serial));
}
BOOL DestroyCursor(HCURSOR) { return TRUE; } // a few small ones: kept to the end
// ---- the screen
int GetSystemMetrics(int i) {
    auto r = [] { return platform::screenArea(); };
    switch (i) {
    case SM_CXSCREEN: case SM_CXVIRTUALSCREEN: { auto a = r(); return a.right - a.left; }
    case SM_CYSCREEN: case SM_CYVIRTUALSCREEN: { auto a = r(); return a.bottom - a.top; }
    case SM_XVIRTUALSCREEN: return r().left;
    case SM_YVIRTUALSCREEN: return r().top;
    case SM_CXVSCROLL: case SM_CYHSCROLL: case SM_CYVSCROLL: case SM_CXHSCROLL: return barWidth;
    // The frame and the title are the window manager's here, not a part of the window
    case SM_CYCAPTION: case SM_CXFRAME: case SM_CYFRAME: return 0;
    case SM_CXBORDER: case SM_CYBORDER: return 1;
    case SM_CXEDGE: case SM_CYEDGE: return 2;
    case SM_CXICON: case SM_CYICON: case SM_CXCURSOR: case SM_CYCURSOR: return 32;
    case SM_CXSMICON: case SM_CYSMICON: return 16;
    case SM_CYMENU: case SM_CYMENUSIZE: return menuHeight;
    case SM_CXMENUCHECK: case SM_CYMENUCHECK: return 15;
    case SM_SWAPBUTTON: case SM_CXFIXEDFRAME: case SM_CYFIXEDFRAME: return 0;
    case SM_CXDRAG: case SM_CYDRAG: case SM_CXDOUBLECLK: case SM_CYDOUBLECLK: return 4;
    }
    missing("GetSystemMetrics index");
    return 0;
}
HMONITOR MonitorFromWindow(HWND, DWORD) { return HMONITOR(uintptr_t(1)); }
HMONITOR MonitorFromPoint(POINT, DWORD) { return HMONITOR(uintptr_t(1)); }
BOOL GetMonitorInfoW(HMONITOR m, MONITORINFO *i) {
    if (m != HMONITOR(uintptr_t(1)) || !i || i->cbSize < sizeof *i)
        return FALSE;
    i->rcMonitor = platform::screenArea();
    i->rcWork = platform::workArea(nullptr);
    i->dwFlags = MONITORINFOF_PRIMARY;
    return TRUE;
}
BOOL SystemParametersInfoW(UINT what, UINT, void *p, UINT) {
    if (!p)
        return FALSE;
    switch (what) {
    case SPI_GETWORKAREA:
        *static_cast<RECT *>(p) = platform::workArea(nullptr);
        return TRUE;
    case SPI_GETWHEELSCROLLLINES:
        *static_cast<UINT *>(p) = 3;
        return TRUE;
    case SPI_GETHIGHCONTRAST: {
        auto c = static_cast<HIGHCONTRASTW *>(p);
        c->dwFlags = 0;
        c->lpszDefaultScheme = nullptr;
        return TRUE;
    }
    case SPI_GETNONCLIENTMETRICS: {
        auto n = static_cast<NONCLIENTMETRICSW *>(p);
        if (n->cbSize < offsetof(NONCLIENTMETRICSW, iPaddedBorderWidth))
            return FALSE;
        LOGFONTW f{};
        GetObjectW(GetStockObject(DEFAULT_GUI_FONT), sizeof f, &f);
        const auto size = n->cbSize;
        NONCLIENTMETRICSW all{};
        all.cbSize = size;
        all.iBorderWidth = 1;
        all.iScrollWidth = all.iScrollHeight = barWidth;
        all.iCaptionWidth = all.iCaptionHeight = all.iSmCaptionWidth = all.iSmCaptionHeight = menuHeight - 1;
        all.iMenuWidth = all.iMenuHeight = menuHeight - 1;
        all.lfCaptionFont = all.lfSmCaptionFont = all.lfMenuFont = all.lfStatusFont = all.lfMessageFont = f;
        std::copy_n(reinterpret_cast<char *>(&all), std::min<size_t>(size, sizeof all), static_cast<char *>(p));
        return TRUE;
    }
    }
    missing("SystemParametersInfoW action");
    return FALSE;
}
BOOL MessageBeep(UINT) {
    platform::beep();
    return TRUE;
}
// ---- windows
LONG GetWindowLongW(HWND h, int i) { return LONG(GetWindowLongPtrW(h, i)); }
LONG SetWindowLongW(HWND h, int i, LONG v) { return LONG(SetWindowLongPtrW(h, i, v)); }
// The title and the frame are outside; only a menu bar takes room
BOOL AdjustWindowRectEx(LPRECT r, DWORD, BOOL menu, DWORD) {
    if (!r)
        return FALSE;
    if (menu)
        r->top -= menuHeight;
    return TRUE;
}
BOOL AdjustWindowRect(LPRECT r, DWORD style, BOOL menu) { return AdjustWindowRectEx(r, style, menu, 0); }
HDWP BeginDeferWindowPos(int n) {
    static uintptr_t serial = 0x900000;
    if (n < 0)
        return nullptr;
    auto d = HDWP(++serial);
    moves[d].reserve(size_t(n));
    return d;
}
HDWP DeferWindowPos(HDWP d, HWND h, HWND after, int x, int y, int cx, int cy, UINT flags) {
    auto i = moves.find(d);
    if (i == moves.end())
        return nullptr;
    if (!get(h)) {
        moves.erase(i); // the program is not to end it now
        return nullptr;
    }
    i->second.push_back({h, after, x, y, cx, cy, flags});
    return d;
}
BOOL EndDeferWindowPos(HDWP d) {
    auto i = moves.find(d);
    if (i == moves.end())
        return FALSE;
    auto all = std::move(i->second);
    moves.erase(i);
    bool ok = true;
    for (auto &m : all)
        ok = SetWindowPos(m.h, m.after, m.x, m.y, m.cx, m.cy, m.flags) && ok;
    return ok;
}
BOOL EnumThreadWindows(DWORD thread, WNDENUMPROC f, LPARAM p) {
    if (!f || thread != GetCurrentThreadId())
        return FALSE;
    auto all = roots;
    for (auto h : all)
        if (get(h) && !get(h)->message && !f(h, p))
            return FALSE;
    return !all.empty();
}
BOOL SetForegroundWindow(HWND h) {
    auto w = get(h);
    if (!w || w->parent || !IsWindowVisible(h))
        return FALSE;
    platform::raise(h);
    if (get(h) && IsWindowEnabled(h) && GetAncestor(focused, GA_ROOT) != h)
        SetFocus(h);
    return TRUE;
}
HWND GetForegroundWindow() { return get(active) ? active : nullptr; }
BOOL IsIconic(HWND h) { return get(h) && platform::windowState(h) == 1; }
BOOL IsZoomed(HWND h) { return get(h) && platform::windowState(h) == 2; }
UINT RegisterWindowMessageW(LPCWSTR s) {
    static std::map<std::wstring, UINT> names;
    if (!s || !*s)
        return 0;
    return names.emplace(s, 0xc000 + UINT(names.size())).first->second;
}
// ---- rectangles
BOOL SetRect(LPRECT r, int a, int b, int c, int d) {
    if (r)
        *r = {a, b, c, d};
    return r != nullptr;
}
BOOL InflateRect(LPRECT r, int x, int y) {
    if (r)
        *r = {r->left - x, r->top - y, r->right + x, r->bottom + y};
    return r != nullptr;
}
BOOL EqualRect(LPCRECT a, LPCRECT b) {
    return a && b && a->left == b->left && a->top == b->top && a->right == b->right && a->bottom == b->bottom;
}
BOOL OffsetRect(LPRECT r, int x, int y) {
    if (r)
        *r = {r->left + x, r->top + y, r->right + x, r->bottom + y};
    return r != nullptr;
}
BOOL IsRectEmpty(LPCRECT r) { return !r || empty(*r); }
BOOL IntersectRect(LPRECT to, LPCRECT a, LPCRECT b) {
    if (!to || !a || !b)
        return FALSE;
    auto r = intersection(*a, *b);
    bool any = !empty(*a) && !empty(*b) && !empty(r);
    *to = any ? r : RECT{};
    return any;
}
BOOL PtInRect(LPCRECT r, POINT p) { return r && inside(*r, p.x, p.y); }
BOOL DrawEdge(HDC d, LPRECT r, UINT edge, UINT how) {
    if (!d || !r)
        return FALSE;
    if (how & ~(BF_RECT | BF_MIDDLE | BF_ADJUST)) {
        missing("DrawEdge flags");
        return FALSE;
    }
    const COLORREF face = GetSysColor(COLOR_BTNFACE), white = 0xffffff, shade = 0x808080, dark = 0x404040;
    auto in = *r;
    auto ring = [&](COLORREF first, COLORREF second) {
        if (how & BF_LEFT) fill(d, {in.left, in.top, in.left + 1, in.bottom}, first);
        if (how & BF_TOP) fill(d, {in.left, in.top, in.right, in.top + 1}, first);
        if (how & BF_RIGHT) fill(d, {in.right - 1, in.top, in.right, in.bottom}, second);
        if (how & BF_BOTTOM) fill(d, {in.left, in.bottom - 1, in.right, in.bottom}, second);
        in = {in.left + !!(how & BF_LEFT), in.top + !!(how & BF_TOP), in.right - !!(how & BF_RIGHT), in.bottom - !!(how & BF_BOTTOM)};
    };
    if (edge & BDR_RAISEDOUTER) ring(face, dark);
    else if (edge & BDR_SUNKENOUTER) ring(shade, white);
    if (edge & BDR_RAISEDINNER) ring(white, shade);
    else if (edge & BDR_SUNKENINNER) ring(dark, face);
    if (how & BF_MIDDLE)
        fill(d, in, face);
    if (how & BF_ADJUST)
        *r = in;
    return TRUE;
}
