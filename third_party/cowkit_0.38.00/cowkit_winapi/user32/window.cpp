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
#include "../core/state.h"
#include <cwctype>
namespace yours {
std::map<HWND, Ref> live;
std::vector<HWND> roots;
HWND focused{}, captured{}, active{};
DWORD error{};
struct Class {
    ATOM atom;
    WNDPROC proc;
    HBRUSH bg;
    std::wstring name;
};
static std::map<std::wstring, Class> classes;
static std::wstring key(LPCWSTR s) {
    if (uintptr_t(s) <= 65535)
        return L"#" + std::to_wstring(uintptr_t(s));
    std::wstring k = s;
    for (auto &c : k)
        c = std::towlower(c);
    return k;
}
static int copy(const std::wstring &s, LPWSTR p, int cap) {
    if (!p || cap <= 0)
        return 0;
    auto n = s.copy(p, cap - 1);
    p[n] = 0;
    return int(n);
}
static auto &peers(Ref w) {
    auto p = get(w->parent);
    return p ? p->children : roots;
}
static void remove(std::vector<HWND> &v, HWND h) { v.erase(std::remove(v.begin(), v.end(), h), v.end()); }
} // namespace yours
using namespace yours;
DWORD GetLastError() { return error; }
HMODULE GetModuleHandleW(LPCWSTR name) {
    if (name) {
        missing("GetModuleHandleW(name)");
        return nullptr;
    }
    return reinterpret_cast<HMODULE>(1);
}
ATOM RegisterClassExW(const WNDCLASSEXW *c) {
    if (!c || c->cbSize != sizeof(*c) || !c->lpfnWndProc || !c->lpszClassName)
        return 0;
    if (c->cbClsExtra || c->cbWndExtra || c->lpszMenuName) {
        missing("class extra bytes/menu");
        return 0;
    }
    auto k = key(c->lpszClassName);
    if (classes.count(k)) {
        error = 1410;
        return 0;
    }
    ATOM a = ATOM(0xc000 + classes.size());
    classes[k] = {a, c->lpfnWndProc, c->hbrBackground, c->lpszClassName};
    return a;
}
HWND CreateWindowExW(DWORD ex, LPCWSTR cn, LPCWSTR text, DWORD style, int x, int y, int width, int height,
                     HWND parent, HMENU menu, HINSTANCE inst, void *param) {
    auto it = classes.find(key(cn));
    if (uintptr_t(cn) <= 65535)
        it = std::find_if(classes.begin(), classes.end(),
                          [&](auto &c) { return c.second.atom == uintptr_t(cn); });
    if (it == classes.end()) {
        error = 1407;
        missing("unregistered class or standard control");
        return nullptr;
    }
    bool child = style & WS_CHILD;
    if (child && (!get(parent) || get(parent)->dying)) {
        error = 1400;
        return nullptr;
    }
    if (!child && menu) {
        missing("window menu");
        return nullptr;
    }
    if (x == CW_USEDEFAULT) {
        x = 40;
        y = 40;
    }
    if (width == CW_USEDEFAULT) {
        width = 480;
        height = 300;
    }
    // Monotonic generation tokens, never dereferenced, never recycled.
    static uintptr_t next = 65536;
    if (!next)
        return nullptr;
    HWND h = reinterpret_cast<HWND>(next++);
    auto w = std::make_shared<Window>();
    w->id = h;
    w->cls = it->second.name;
    w->bg = it->second.bg;
    w->proc = it->second.proc;
    w->title = text ? text : L"";
    w->style = style & ~WS_VISIBLE;
    w->ex = ex;
    w->parent = child ? parent : nullptr;
    w->message = parent == HWND_MESSAGE;
    w->owner = child ? nullptr : parent;
    w->cid = LONG_PTR(menu);
    w->area = {x, y, x + std::max(0, width), y + std::max(0, height)};
    live.emplace(h, w);
    auto &list = peers(w);
    list.insert(list.begin(), h);
    CREATESTRUCTW cs{param, inst, menu, parent, height, width, y, x, LONG(style), text, cn, ex};
    if (!SendMessageW(h, WM_NCCREATE, 0, LPARAM(&cs)) || !get(h)) {
        if (get(h)) {
            w->dying = true;
            SendMessageW(h, WM_NCDESTROY, 0, 0);
            forget(h);
            remove(peers(w), h);
            live.erase(h);
        }
        return nullptr;
    }
    RECT r = w->area;
    SendMessageW(h, WM_NCCALCSIZE, 0, LPARAM(&r));
    if (!get(h) || SendMessageW(h, WM_CREATE, 0, LPARAM(&cs)) == -1) {
        DestroyWindow(h);
        return nullptr;
    }
    if (style & WS_VISIBLE)
        ShowWindow(h, SW_SHOW);
    return get(h) ? h : nullptr;
}
BOOL DestroyWindow(HWND h) {
    auto w = get(h);
    if (!w || w->dying)
        return FALSE;
    w->dying = true;
    if (captured == h)
        ReleaseCapture();
    if (focused == h)
        SetFocus(nullptr);
    if (active == h)
        active = nullptr;
    SendMessageW(h, WM_DESTROY, 0, 0);
    auto kids = w->children;
    for (auto k : kids)
        DestroyWindow(k);
    auto owners = roots;
    for (auto o : owners)
        if (auto a = get(o); a && a->owner == h)
            DestroyWindow(o);
    SendMessageW(h, WM_NCDESTROY, 0, 0);
    forget(h);
    remove(peers(w), h);
    live.erase(h);
    if (!w->parent && !w->message)
        platform::dispose(h);
    if (w->parent)
        InvalidateRect(w->parent, &w->area, TRUE);
    return TRUE;
}
BOOL IsWindow(HWND h) { return bool(get(h)); }
BOOL IsChild(HWND p, HWND h) {
    if (!get(p))
        return FALSE;
    while (auto w = get(h)) {
        h = w->parent;
        if (h == p)
            return TRUE;
    }
    return FALSE;
}
HWND GetParent(HWND h) {
    auto w = get(h);
    return w ? (w->parent ? w->parent : w->owner) : nullptr;
}
HWND GetAncestor(HWND h, UINT flag) {
    if (flag != GA_ROOT) {
        missing("GetAncestor flag");
        return nullptr;
    }
    while (auto w = get(h)) {
        if (!w->parent)
            return h;
        h = w->parent;
    }
    return nullptr;
}
HWND GetWindow(HWND h, UINT dir) {
    auto w = get(h);
    if (!w)
        return nullptr;
    if (dir == GW_CHILD)
        return w->children.empty() ? nullptr : w->children.front();
    auto &v = peers(w);
    auto i = std::find(v.begin(), v.end(), h);
    if (dir == GW_HWNDNEXT && i != v.end() && ++i != v.end())
        return *i;
    if (dir == GW_HWNDPREV && i != v.begin() && i != v.end())
        return *--i;
    return nullptr;
}
HWND GetDlgItem(HWND h, int id) {
    auto w = get(h);
    if (w)
        for (auto k : w->children)
            if (get(k)->cid == id)
                return k;
    return nullptr;
}
BOOL EnumChildWindows(HWND h, WNDENUMPROC fn, LPARAM l) {
    auto w = get(h);
    if (!fn || (!w && h))
        return FALSE;
    auto v = w ? w->children : roots;
    for (auto k : v)
        if (get(k) && (!fn(k, l) || (get(k) && !EnumChildWindows(k, fn, l))))
            return FALSE;
    return TRUE;
}
BOOL IsWindowVisible(HWND h) {
    while (auto w = get(h)) {
        if (!(w->style & WS_VISIBLE) || w->message)
            return FALSE;
        if (!w->parent)
            return TRUE;
        h = w->parent;
    }
    return FALSE;
}
BOOL IsWindowEnabled(HWND h) {
    auto w = get(h);
    return w && !(w->style & WS_DISABLED);
}
BOOL EnableWindow(HWND h, BOOL on) {
    auto w = get(h);
    if (!w)
        return FALSE;
    bool was = !IsWindowEnabled(h);
    if (was == bool(on)) {
        w->style = on ? w->style & ~WS_DISABLED : w->style | WS_DISABLED;
        if (!w->parent)
            platform::sync(h);
        SendMessageW(h, WM_ENABLE, on, 0);
    }
    return was;
}
BOOL ShowWindow(HWND h, int cmd) {
    auto w = get(h);
    if (!w || w->message)
        return FALSE;
    bool was = w->style & WS_VISIBLE;
    bool show = cmd != SW_HIDE;
    if (cmd != SW_SHOW && cmd != SW_HIDE && cmd != SW_RESTORE && cmd != SW_SHOWNORMAL && cmd != SW_SHOWNA &&
        cmd != SW_SHOWNOACTIVATE) {
        missing("ShowWindow command");
        return FALSE;
    }
    if (was != show) {
        if (show)
            w->style |= WS_VISIBLE;
        else
            w->style &= ~WS_VISIBLE;
        SendMessageW(h, WM_SHOWWINDOW, show, 0);
        if (!get(h))
            return was;
        if (!w->parent)
            platform::sync(h);
        else
            InvalidateRect(w->parent, &w->area, TRUE);
        if (show)
            InvalidateRect(h, nullptr, TRUE);
    }
    return was;
}
BOOL GetWindowRect(HWND h, RECT *r) {
    auto w = get(h);
    if (!w || !r)
        return 0;
    GetClientRect(h, r);
    POINT p{};
    ClientToScreen(h, &p);
    r->left += p.x;
    r->right += p.x;
    r->top += p.y;
    r->bottom += p.y;
    return 1;
}
BOOL GetClientRect(HWND h, RECT *r) {
    auto w = get(h);
    if (!w || !r)
        return 0;
    auto a = w->area;
    *r = {0, 0, a.right - a.left, a.bottom - a.top};
    return 1;
}
BOOL ClientToScreen(HWND h, POINT *p) {
    if (!p || !get(h))
        return 0;
    while (auto w = get(h)) {
        POINT delta{w->area.left, w->area.top};
        if (!w->parent)
            delta = platform::origin(h, delta);
        p->x += delta.x;
        p->y += delta.y;
        h = w->parent;
    }
    return 1;
}
BOOL ScreenToClient(HWND h, POINT *p) {
    POINT a{};
    if (!p || !ClientToScreen(h, &a))
        return 0;
    p->x -= a.x;
    p->y -= a.y;
    return 1;
}
BOOL SetWindowPos(HWND h, HWND after, int x, int y, int cx, int cy, UINT f) {
    auto w = get(h);
    if (!w)
        return FALSE;
    WINDOWPOS pos{h, after, x, y, cx, cy, f};
    if (!(f & SWP_NOSENDCHANGING))
        SendMessageW(h, WM_WINDOWPOSCHANGING, 0, LPARAM(&pos));
    if (!get(h))
        return FALSE;
    auto a = w->area;
    if (!(pos.flags & SWP_NOZORDER)) {
        auto &v = peers(w);
        auto other = pos.hwndInsertAfter;
        if (other != h) {
            if (other && std::find(v.begin(), v.end(), other) == v.end())
                return FALSE;
            remove(v, h);
            v.insert(other ? std::find(v.begin(), v.end(), other) + 1 : v.begin(), h);
        }
    }
    if (pos.flags & SWP_NOMOVE) {
        pos.x = a.left;
        pos.y = a.top;
    }
    if (pos.flags & SWP_NOSIZE) {
        pos.cx = a.right - a.left;
        pos.cy = a.bottom - a.top;
    }
    w->area = {pos.x, pos.y, pos.x + std::max(0, pos.cx), pos.y + std::max(0, pos.cy)};
    if (pos.flags & SWP_SHOWWINDOW)
        ShowWindow(h, SW_SHOW);
    if (pos.flags & SWP_HIDEWINDOW)
        ShowWindow(h, SW_HIDE);
    if (!get(h))
        return FALSE;
    if (!w->parent)
        platform::sync(h);
    SendMessageW(h, WM_WINDOWPOSCHANGED, 0, LPARAM(&pos));
    if (!(pos.flags & SWP_NOREDRAW)) {
        InvalidateRect(h, nullptr, TRUE);
        if (w->parent)
            InvalidateRect(w->parent, nullptr, TRUE);
    }
    return !!get(h);
}
LONG_PTR GetWindowLongPtrW(HWND h, int i) {
    auto w = get(h);
    if (!w)
        return 0;
    switch (i) {
    case GWLP_USERDATA:
        return w->data;
    case GWLP_ID:
        return w->cid;
    case GWL_STYLE:
        return LONG(w->style);
    case GWL_EXSTYLE:
        return LONG(w->ex);
    default:
        missing("window index");
        return 0;
    }
}
LONG_PTR SetWindowLongPtrW(HWND h, int i, LONG_PTR v) {
    auto old = GetWindowLongPtrW(h, i);
    auto w = get(h);
    if (!w)
        return 0;
    switch (i) {
    case GWLP_USERDATA:
        w->data = v;
        break;
    case GWLP_ID:
        w->cid = v;
        break;
    case GWL_STYLE:
        w->style = DWORD(v);
        break;
    case GWL_EXSTYLE:
        w->ex = DWORD(v);
        break;
    }
    return old;
}
BOOL SetPropW(HWND h, LPCWSTR s, HANDLE v) {
    auto w = get(h);
    if (!w || !s)
        return 0;
    w->props[key(s)] = v;
    return 1;
}
HANDLE GetPropW(HWND h, LPCWSTR s) {
    auto w = get(h);
    if (!w || !s)
        return nullptr;
    auto i = w->props.find(key(s));
    return i == w->props.end() ? nullptr : i->second;
}
HANDLE RemovePropW(HWND h, LPCWSTR s) {
    auto v = GetPropW(h, s);
    if (get(h) && s)
        get(h)->props.erase(key(s));
    return v;
}
int GetClassNameW(HWND h, LPWSTR s, int n) {
    auto w = get(h);
    return w ? copy(w->cls, s, n) : 0;
}
int GetWindowTextW(HWND h, LPWSTR s, int n) { return int(SendMessageW(h, WM_GETTEXT, n, LPARAM(s))); }
int GetWindowTextLengthW(HWND h) { return int(SendMessageW(h, WM_GETTEXTLENGTH, 0, 0)); }
BOOL SetWindowTextW(HWND h, LPCWSTR s) { return BOOL(SendMessageW(h, WM_SETTEXT, 0, LPARAM(s))); }
HWND GetFocus() { return focused; }
HWND GetActiveWindow() { return active; }
HWND SetFocus(HWND h) {
    if (h && (!IsWindowEnabled(h) || get(h)->dying))
        return nullptr;
    auto old = focused;
    if (old == h)
        return old;
    focused = h;
    if (old)
        SendMessageW(old, WM_KILLFOCUS, WPARAM(h), 0);
    if (h && focused == h && get(h)) {
        active = GetAncestor(h, GA_ROOT);
        platform::focus(h);
        if (focused == h)
            SendMessageW(h, WM_SETFOCUS, WPARAM(old), 0);
    }
    return old;
}
HWND GetCapture() { return captured; }
HWND SetCapture(HWND h) {
    if (h && (!get(h) || get(h)->dying))
        return nullptr;
    auto old = captured;
    if (old == h)
        return old;
    captured = h;
    if (old)
        platform::capture(old, false);
    if (h)
        platform::capture(h, true);
    if (old)
        SendMessageW(old, WM_CAPTURECHANGED, 0, LPARAM(h));
    return old;
}
BOOL ReleaseCapture() {
    SetCapture(nullptr);
    return TRUE;
}
LRESULT DefWindowProcW(HWND h, UINT m, WPARAM a, LPARAM b) {
    auto w = get(h);
    if (!w)
        return 0;
    switch (m) {
    case WM_ERASEBKGND: {
        RECT r{};
        return w->bg && GetClientRect(h, &r) && FillRect(HDC(a), &r, w->bg);
    }
    case WM_NCCREATE:
        return TRUE;
    case WM_CLOSE:
        DestroyWindow(h);
        break;
    case WM_SETTEXT:
        w->title = b ? LPCWSTR(b) : L"";
        if (!w->parent)
            platform::sync(h);
        InvalidateRect(h, nullptr, TRUE);
        return TRUE;
    case WM_GETTEXT:
        return copy(w->title, LPWSTR(b), int(a));
    case WM_GETTEXTLENGTH:
        return w->title.size();
    case WM_WINDOWPOSCHANGED:
        if (b) {
            auto p = *reinterpret_cast<WINDOWPOS *>(b);
            if (!(p.flags & SWP_NOMOVE))
                SendMessageW(h, WM_MOVE, 0, MAKELPARAM(p.x, p.y));
            if (!(p.flags & SWP_NOSIZE))
                SendMessageW(h, WM_SIZE, 0, MAKELPARAM(p.cx, p.cy));
        }
        break;
    case WM_PAINT: {
        PAINTSTRUCT ps{};
        if (BeginPaint(h, &ps))
            EndPaint(h, &ps);
        break;
    }
    }
    return 0;
}
