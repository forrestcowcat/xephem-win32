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
#include <atomic>
#include <deque>
#include <mutex>
#include <thread>
using namespace yours;
namespace {
std::deque<MSG> queue;
std::mutex gate; // of foreign alone
std::vector<MSG> foreign; // posted by other threads
std::atomic<std::thread::id> home{}; // the windows' thread
struct Timer {
    HWND h;
    UINT_PTR id;
    UINT period;
    uint64_t next;
    TIMERPROC cb;
};
std::vector<Timer> timers;
// Single UI thread. PostQuitMessage sets queue state, not a FIFO entry.
bool quitPending{};
int quitCode{};
DWORD last{};
POINT cursor{};
bool knownPointer=false, away=false;
bool match(HWND filter, HWND h) {
    return !filter || (filter == HWND(-1) ? !h : filter == h || IsChild(filter, h));
}
HWND shifted{}; // moved or sized from outside, a moment ago
uint64_t shiftedAt{};
bool poll(MSG *out, HWND h, UINT lo, UINT hi, UINT flags, int &wait) {
    auto wanted = [&](HWND target, UINT m) {
        return m == WM_QUIT || (match(h, target) && ((!lo && !hi) || (lo <= m && m <= hi)));
    };
    {
        std::lock_guard<std::mutex> hold(gate);
        for (auto &m : foreign)
            if (!m.hwnd || get(m.hwnd))
                queue.push_back(m);
        foreign.clear();
    }
    postSockets();
    auto now = GetTickCount64();
    auto take = [&](auto i) {
        *out = *i;
        if (flags & PM_REMOVE) {
            keyState(i->message,i->wParam);
            last = i->time;
            queue.erase(i);
        }
        return true;
    };
    for (auto i = queue.begin(); i != queue.end(); ++i)
        if (wanted(i->hwnd, i->message))
            return take(i);
    if (quitPending && queue.empty()) {
        *out = {nullptr, WM_QUIT, WPARAM(quitCode), 0, DWORD(now), cursor, 0};
        if (flags & PM_REMOVE) {
            last = out->time;
            quitPending = false;
        }
        return true;
    }
    for (auto &entry : live) {
        auto w = entry.second;
        if (!empty(w->invalid) && IsWindowVisible(w->id) && wanted(w->id, WM_PAINT)) {
            *out = {w->id, WM_PAINT, 0, 0, DWORD(now), cursor, 0};
            last = out->time;
            return true;
        }
    }
    wait = socketWait();
    if (shifted && wanted(shifted, WM_EXITSIZEMOVE)) {
        const auto until = shiftedAt + 250;
        if (now >= until) {
            *out = {shifted, WM_EXITSIZEMOVE, 0, 0, DWORD(now), cursor, 0};
            last = out->time;
            shifted = nullptr;
            return true;
        }
        wait = wait < 0 ? int(until - now) : std::min(wait, int(until - now));
    }
    for (auto &t : timers)
        if (wanted(t.h, WM_TIMER)) {
            if (t.next <= now) {
                t.next = now + t.period;
                queue.push_back({t.h, WM_TIMER, t.id, LPARAM(t.cb), DWORD(now), cursor, 0});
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
namespace { HWND under{}; }
HWND yours::pointerRoot(){ return pointerHere() ? under : nullptr; }
void yours::pointerAt(POINT p, HWND root){ under=root;cursor=p;knownPointer=true;away=false; }
namespace { HWND watched[2]{}; } // the client area's, the frame's
void yours::leaveTracked(HWND now, bool frame) {
    for (int i : {0,1}) {
        if (!watched[i] || (watched[i]==now && frame==!!i)) continue;
        PostMessageW(watched[i],i ? WM_NCMOUSELEAVE : WM_MOUSELEAVE,0,0);
        watched[i]=nullptr;
    }
}
BOOL TrackMouseEvent(TRACKMOUSEEVENT *t) {
    if (!t || t->cbSize!=sizeof *t || !get(t->hwndTrack)) return FALSE;
    if (t->dwFlags & ~(TME_LEAVE|TME_CANCEL|TME_NONCLIENT)) { missing("TrackMouseEvent other than TME_LEAVE"); return FALSE; }
    auto &one=watched[!!(t->dwFlags & TME_NONCLIENT)];
    if (t->dwFlags & TME_CANCEL) { if (one==t->hwndTrack) one=nullptr; }
    else {
        one=t->hwndTrack;
        if (!pointerHere()) leaveTracked(nullptr); // it has gone already
    }
    return TRUE;
}
void yours::pointerAway(){ away=true; if (!captured) leaveTracked(nullptr); }
bool yours::pointerHere(){ return knownPointer && !away; }
BOOL GetCursorPos(POINT* p){
    if(!p || !knownPointer)return FALSE;
    *p=cursor;return TRUE;
}
// Windows 10's way: the window under the pointer, active or not; one that does not want it hands it to its parent
// (DefWindowProcW).  The window that has the mouse comes first.
HWND yours::wheelTarget(HWND root, POINT p) {
    auto h = captured;
    if (!h) {
        ScreenToClient(root, &p);
        h = hitChild(root, p);
    }
    return h && IsWindowEnabled(h) ? h : nullptr;
}
void yours::movedByUser(HWND h) {
    shifted = h;
    shiftedAt = GetTickCount64();
}
void yours::forget(HWND h) {
    if (shifted == h)
        shifted = nullptr;
    timers.erase(std::remove_if(timers.begin(), timers.end(), [&](auto &t) { return t.h == h; }),
                 timers.end());
    queue.erase(std::remove_if(queue.begin(), queue.end(), [&](auto &m) { return m.hwnd == h; }),
                queue.end());
}
namespace { bool fromQueue{}; } // DispatchMessageW's: WH_CALLWNDPROCRET hears of the sent ones only
LRESULT SendMessageW(HWND h, UINT m, WPARAM a, LPARAM b) {
    const bool sent = !std::exchange(fromQueue, false);
    auto w = get(h);
    if (!w)
        return 0;
    if (!captured && w->scrollAxis < 0 && (w->style & (WS_VSCROLL|WS_HSCROLL)) && frameInput(h,m,b)) return 0;
    if (!get(h)) return 0;
    if (m==WM_MOUSEMOVE && !captured) leaveTracked(h);
    if (m==WM_MOUSEMOVE && !captured)
        SendMessageW(h,WM_SETCURSOR,WPARAM(h),MAKELPARAM(1,m));
    if (!get(h)) return 0;
    if (menuInput(h,m,a,b)) return 0;
    if (w->scrollAxis >= 0 && scrollInput(h,m,b))
        return 0;
    if (!get(h)) return 0;
    auto result = callWindow(w, m, a, b);
    if (sent)
        afterMessage(w, m, a, b, result);
    if (m==WM_PAINT && w->menu) DrawMenuBar(h);
    if (m == WM_PAINT && (w->style & (WS_VSCROLL|WS_HSCROLL))) SendMessageW(h,WM_NCPAINT,1,0);
    return result;
}
namespace { DWORD homeNumber; }
DWORD yours::uiThread() { return homeNumber; }
void yours::claimThread() {
    if (!homeNumber)
        homeNumber = GetCurrentThreadId();
    if (home.load() == std::thread::id())
        home = std::this_thread::get_id();
}
void yours::post(HWND h, UINT m, WPARAM a, LPARAM b) { queue.push_back({h, m, a, b, GetTickCount(), cursor, 0}); }
bool yours::waiting(HWND h, UINT m, WPARAM a) {
    return std::any_of(queue.begin(), queue.end(), [&](const MSG &q) { return q.hwnd == h && q.message == m && q.wParam == a; });
}
BOOL PostMessageW(HWND h, UINT m, WPARAM a, LPARAM b) {
    if (home.load() != std::thread::id() && home.load() != std::this_thread::get_id()) {
        { // whether the window is still there, the windows' thread sees when it takes the message
            std::lock_guard<std::mutex> hold(gate);
            foreign.push_back({h, m, a, b, GetTickCount(), {}, 0});
        }
        platform::wake();
        return 1;
    }
    if (h && !get(h))
        return 0;
    queue.push_back({h, m, a, b, GetTickCount(), cursor, 0});
    return 1;
}
void PostQuitMessage(int n) {
    quitPending = true;
    quitCode = n;
}
BOOL PeekMessageW(MSG *out, HWND h, UINT lo, UINT hi, UINT flags) {
    if (!out)
        return 0;
    platform::pump(0);
    int wait;
    return poll(out, h, lo, hi, flags, wait);
}
BOOL GetMessageW(MSG *out, HWND h, UINT lo, UINT hi) {
    claimThread();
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
void yours::key(HWND h, UINT message, UINT vk, wchar_t text, bool right) {
    const bool up = message == WM_KEYUP || message == WM_SYSKEYUP, held = GetKeyState(vk) < 0;
    physicalKey(vk, !up, right);
    bool more;
    auto scan = scanCode(right && vk >= VK_SHIFT && vk <= VK_MENU ? VK_RSHIFT + (vk - VK_SHIFT) * 2 : vk, more);
    const auto l = DWORD(1) | scan << 16 | (more ? 1u << 24 : 0) | (message == WM_SYSKEYDOWN || message == WM_SYSKEYUP ? 1u << 29 : 0) |
                   (held || up ? 1u << 30 : 0) | (up ? 1u << 31 : 0);
    if (PostMessageW(h, message, vk, LPARAM(LONG(l))))
        queue.back().lPrivate = 0x80000000u | DWORD(text);
}
BOOL TranslateMessage(const MSG *m) {
    if (!m)
        return FALSE;
    if (m->message == WM_SYSKEYDOWN) {
        if (auto c = m->lPrivate & 0x7fffffffu; (m->lPrivate & 0x80000000u) && c >= 32)
            PostMessageW(m->hwnd, WM_SYSCHAR, c, m->lParam);
        return TRUE;
    }
    if (m->message == WM_KEYDOWN) {
        auto k = m->wParam;
        if (m->lPrivate & 0x80000000u) {
            if (auto c = m->lPrivate & 0x7fffffffu)
                PostMessageW(m->hwnd, WM_CHAR, c, m->lParam);
        } else if ((k >= 48 && k <= 57) || (k >= 65 && k <= 90) || k == 32 || k == 13 || k == 8)
            PostMessageW(m->hwnd, WM_CHAR, k, m->lParam);
        return TRUE;
    }
    return m->message == WM_KEYUP || m->message == WM_SYSKEYUP;
}
LRESULT DispatchMessageW(const MSG *m) {
    if (!m)
        return 0;
    if (m->message == WM_TIMER && m->lParam) {
        TIMERPROC(m->lParam)(m->hwnd, WM_TIMER, m->wParam, GetTickCount());
        return 0;
    }
    fromQueue = true;
    return SendMessageW(m->hwnd, m->message, m->wParam, m->lParam);
}
UINT_PTR SetTimer(HWND h, UINT_PTR id, UINT period, TIMERPROC cb) {
    if (h && !get(h))
        return 0;
    static UINT_PTR next = 100;
    auto i = std::find_if(timers.begin(), timers.end(), [&](auto &t) { return h == t.h && id == t.id; });
    if (!h && (i == timers.end() || !id)) // of a window: 0 is a number like others (Nestopia's first timer)
        id = ++next;
    period = std::clamp(period, 10u, 0x7fffffffu);
    Timer t{h, id, period, GetTickCount64() + period, cb};
    if (i == timers.end())
        timers.push_back(t);
    else
        *i = t;
    return id ? id : 1;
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
    if (!redrawable(h)) // all of it is drawn again when WM_SETREDRAW comes back
        return TRUE;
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
        // BeginPaint clips to the merged bounds. Children in the gap between
        // two separate invalidations also need to restore their pixels.
        auto q = intersection(c->area, a);
        if (empty(q))
            continue;
        RECT local{q.left - c->area.left, q.top - c->area.top, q.right - c->area.left,
                   q.bottom - c->area.top};
        InvalidateRect(k, &local, erase);
    }
    return TRUE;
}
BOOL ValidateRect(HWND h, LPCRECT r) {
    auto w = get(h);
    if (!w)
        return FALSE;
    if (!r || empty(w->invalid) || (r->left <= w->invalid.left && r->top <= w->invalid.top && r->right >= w->invalid.right &&
                                    r->bottom >= w->invalid.bottom)) { // else what is left has no rectangle of its own
        w->invalid = {};
        w->erase = false;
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
    p->fErase = w->needsErase;
    w->needsErase = false;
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
