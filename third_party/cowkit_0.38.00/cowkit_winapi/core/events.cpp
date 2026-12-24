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
#include "state.h"
#include <chrono>
#include <deque>
#include <thread>
using namespace yours;
namespace {
std::deque<MSG> queue;
struct Timer {
    HWND h;
    UINT_PTR id;
    UINT period;
    uint64_t next;
    TIMERPROC cb;
};
std::vector<Timer> timers;
DWORD last{};
bool match(HWND filter, HWND h) {
    return !filter || (filter == HWND(-1) ? !h : filter == h || IsChild(filter, h));
}
bool poll(MSG *out, HWND h, UINT lo, UINT hi, UINT flags, int &wait) {
    auto wanted = [&](HWND target, UINT m) {
        return m == WM_QUIT || (match(h, target) && ((!lo && !hi) || (lo <= m && m <= hi)));
    };
    auto now = GetTickCount64();
    auto take = [&](auto i) {
        *out = *i;
        if (flags & PM_REMOVE) {
            last = i->time;
            queue.erase(i);
        }
        return true;
    };
    for (auto i = queue.begin(); i != queue.end(); ++i)
        if (wanted(i->hwnd, i->message))
            return take(i);
    for (auto &entry : live) {
        auto w = entry.second;
        if (!empty(w->invalid) && IsWindowVisible(w->id) && wanted(w->id, WM_PAINT)) {
            *out = {w->id, WM_PAINT, 0, 0, DWORD(now), {}, 0};
            last = out->time;
            return true;
        }
    }
    wait = -1;
    for (auto &t : timers)
        if (wanted(t.h, WM_TIMER)) {
            if (t.next <= now) {
                t.next = now + t.period;
                queue.push_back({t.h, WM_TIMER, t.id, LPARAM(t.cb), DWORD(now), {}, 0});
                return take(queue.end() - 1);
            }
            int remain = int(t.next - now);
            if (wait < 0 || remain < wait)
                wait = remain;
        }
    return false;
}
} // namespace
uint64_t GetTickCount64() {
    using namespace std::chrono;
    return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}
DWORD GetTickCount() { return DWORD(GetTickCount64()); }
void Sleep(DWORD t) { std::this_thread::sleep_for(std::chrono::milliseconds(t)); }
void yours::forget(HWND h) {
    timers.erase(std::remove_if(timers.begin(), timers.end(), [&](auto &t) { return t.h == h; }),
                 timers.end());
    queue.erase(std::remove_if(queue.begin(), queue.end(), [&](auto &m) { return m.hwnd == h; }),
                queue.end());
}
LRESULT SendMessageW(HWND h, UINT m, WPARAM a, LPARAM b) {
    auto w = get(h);
    if (!w)
        return 0;
    return w->proc(h, m, a, b);
}
BOOL PostMessageW(HWND h, UINT m, WPARAM a, LPARAM b) {
    if (h && !get(h))
        return 0;
    queue.push_back({h, m, a, b, GetTickCount(), {}, 0});
    return 1;
}
void PostQuitMessage(int n) { PostMessageW(nullptr, WM_QUIT, n, 0); }
BOOL PeekMessageW(MSG *out, HWND h, UINT lo, UINT hi, UINT flags) {
    if (!out)
        return 0;
    platform::pump(0);
    int wait;
    return poll(out, h, lo, hi, flags, wait);
}
BOOL GetMessageW(MSG *out, HWND h, UINT lo, UINT hi) {
    platform::pump(0);
    if (!out)
        return -1;
    for (;;) {
        if (h && h != HWND(-1) && !get(h)) {
            error = 1400;
            return -1;
        }
        int wait;
        if (poll(out, h, lo, hi, PM_REMOVE, wait))
            return out->message != WM_QUIT;
        platform::pump(wait);
    }
}
LONG GetMessageTime() { return LONG(last); }
void yours::key(HWND h, UINT message, UINT vk, wchar_t text) {
    if (PostMessageW(h, message, vk, 1))
        queue.back().lPrivate = 0x80000000u | DWORD(text);
}
BOOL TranslateMessage(const MSG *m) {
    if (!m)
        return FALSE;
    if (m->message == WM_KEYDOWN) {
        auto k = m->wParam;
        if (m->lPrivate & 0x80000000u) {
            if (auto c = m->lPrivate & 0x7fffffffu)
                PostMessageW(m->hwnd, WM_CHAR, c, m->lParam);
        } else if ((k >= 48 && k <= 57) || (k >= 65 && k <= 90) || k == 32 || k == 13 || k == 8)
            PostMessageW(m->hwnd, WM_CHAR, k, m->lParam);
        return TRUE;
    }
    return m->message == WM_KEYUP;
}
LRESULT DispatchMessageW(const MSG *m) {
    if (!m)
        return 0;
    if (m->message == WM_TIMER && m->lParam) {
        TIMERPROC(m->lParam)(m->hwnd, WM_TIMER, m->wParam, GetTickCount());
        return 0;
    }
    return SendMessageW(m->hwnd, m->message, m->wParam, m->lParam);
}
UINT_PTR SetTimer(HWND h, UINT_PTR id, UINT period, TIMERPROC cb) {
    if (h && !get(h))
        return 0;
    static UINT_PTR next = 100;
    auto i = std::find_if(timers.begin(), timers.end(), [&](auto &t) { return h == t.h && id == t.id; });
    if ((!h && i == timers.end()) || !id)
        id = ++next;
    period = std::clamp(period, 10u, 0x7fffffffu);
    Timer t{h, id, period, GetTickCount64() + period, cb};
    if (i == timers.end())
        timers.push_back(t);
    else
        *i = t;
    return id;
}
BOOL KillTimer(HWND h, UINT_PTR id) {
    auto i = std::find_if(timers.begin(), timers.end(), [&](auto &t) { return h == t.h && id == t.id; });
    if (i == timers.end())
        return 0;
    timers.erase(i);
    return 1;
}
BOOL InvalidateRect(HWND h, LPCRECT r, BOOL erase) {
    auto w = get(h);
    if (!w)
        return FALSE;
    RECT b{};
    GetClientRect(h, &b);
    if (r)
        b = intersection(b, *r);
    if (empty(b))
        return TRUE;
    auto &a = w->invalid;
    if (empty(a))
        a = b;
    else
        a = {std::min(a.left, b.left), std::min(a.top, b.top), std::max(a.right, b.right),
             std::max(a.bottom, b.bottom)};
    w->erase |= !!erase;
    // On a shared surface a parent repaint can cover its descendants. A
    // resize can also replace the whole bitmap, even with WS_CLIPCHILDREN.
    for (auto k : w->children) {
        auto c = get(k);
        if (!c || !(c->style & WS_VISIBLE))
            continue;
        auto q = intersection(c->area, b);
        if (empty(q))
            continue;
        RECT local{q.left - c->area.left, q.top - c->area.top, q.right - c->area.left,
                   q.bottom - c->area.top};
        InvalidateRect(k, &local, erase);
    }
    return TRUE;
}
BOOL UpdateWindow(HWND h) {
    auto w = get(h);
    if (!w)
        return FALSE;
    if (!empty(w->invalid) && IsWindowVisible(h))
        SendMessageW(h, WM_PAINT, 0, 0);
    return TRUE;
}
HDC BeginPaint(HWND h, PAINTSTRUCT *p) {
    auto w = get(h);
    if (!w || !p)
        return nullptr;
    *p = {};
    p->rcPaint = w->invalid;
    p->hdc = platform::paint(h, p->rcPaint);
    if (!p->hdc)
        return nullptr;
    w->invalid = {};
    bool erase = w->erase;
    w->erase = false;
    if (erase)
        p->fErase = !SendMessageW(h, WM_ERASEBKGND, WPARAM(p->hdc), 0);
    return p->hdc;
}
BOOL EndPaint(HWND h, const PAINTSTRUCT *p) {
    if (!p || !p->hdc)
        return FALSE;
    platform::finish(h, p->hdc);
    return TRUE;
}
