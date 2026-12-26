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
    HCURSOR cursor;
    HICON icon;
    UINT style;
    HINSTANCE instance;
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
void SetLastError(DWORD value) { error = value; }
HMODULE GetModuleHandleW(LPCWSTR name) {
    if (name) { // no DLLs here, as LoadLibraryW
        error = ERROR_MOD_NOT_FOUND;
        return nullptr;
    }
    return reinterpret_cast<HMODULE>(1);
}
ATOM RegisterClassExW(const WNDCLASSEXW *c) {
    registerControls();
    if (!c || c->cbSize != sizeof(*c) || !c->lpfnWndProc || !c->lpszClassName)
        return 0;
    if (c->cbClsExtra || c->lpszMenuName) {
        missing("class extra bytes/menu");
        return 0;
    }
    auto k = key(c->lpszClassName);
    if (classes.count(k)) {
        error = 1410;
        return 0;
    }
    ATOM a = ATOM(0xc000 + classes.size());
    classes[k] = {a, c->lpfnWndProc, c->hbrBackground, c->lpszClassName, c->hCursor, c->hIcon, c->style, c->hInstance};
    return a;
}
BOOL UnregisterClassW(LPCWSTR name, HINSTANCE) {
    auto i = classes.find(key(name));
    if (i == classes.end()) {
        error = 1411;
        return FALSE;
    }
    for (auto &w : live)
        if (!lstrcmpiW(w.second->cls.c_str(), i->second.name.c_str())) {
            error = 1412; // ERROR_CLASS_HAS_WINDOWS
            return FALSE;
        }
    classes.erase(i);
    return TRUE;
}
ATOM RegisterClassW(const WNDCLASSW *c) {
    if (!c)
        return 0;
    WNDCLASSEXW x{};
    x.cbSize = sizeof x;
    x.style = c->style;
    x.lpfnWndProc = c->lpfnWndProc;
    x.cbClsExtra = c->cbClsExtra;
    x.cbWndExtra = c->cbWndExtra;
    x.hInstance = c->hInstance;
    x.hIcon = c->hIcon;
    x.hCursor = c->hCursor;
    x.hbrBackground = c->hbrBackground;
    x.lpszMenuName = c->lpszMenuName;
    x.lpszClassName = c->lpszClassName;
    return RegisterClassExW(&x);
}
BOOL GetClassInfoExW(HINSTANCE, LPCWSTR name, WNDCLASSEXW *c) {
    registerControls();
    auto i = name && c ? classes.find(key(name)) : classes.end();
    if (i == classes.end()) {
        error = 1411;
        return FALSE;
    }
    auto &k = i->second;
    *c = {};
    c->cbSize = sizeof *c;
    c->style = k.style;
    c->lpfnWndProc = k.proc;
    c->hInstance = k.instance;
    c->hIcon = k.icon;
    c->hCursor = k.cursor;
    c->hbrBackground = k.bg;
    c->lpszClassName = name;
    return TRUE;
}
BOOL GetClassInfoW(HINSTANCE inst, LPCWSTR name, WNDCLASSW *c) {
    WNDCLASSEXW x{};
    if (!c || !GetClassInfoExW(inst, name, &x))
        return FALSE;
    *c = {x.style, x.lpfnWndProc, 0, 0, x.hInstance, x.hIcon, x.hCursor, x.hbrBackground, nullptr, name};
    return TRUE;
}
HWND CreateWindowExW(DWORD ex, LPCWSTR cn, LPCWSTR text, DWORD style, int x, int y, int width, int height,
                     HWND parent, HMENU menu, HINSTANCE inst, void *param) {
    claimThread();
    registerControls();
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
    if (!child && menu && !IsMenu(menu)) {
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
    w->classStyle = it->second.style;
    w->title = text ? text : L"";
    w->style = style & ~WS_VISIBLE;
    w->ex = ex;
    w->parent = child ? parent : nullptr;
    w->message = parent == HWND_MESSAGE;
    w->owner = child ? nullptr : parent;
    w->cid = child ? LONG_PTR(menu) : 0;
    w->cursor = it->second.cursor;
    w->area = {x, y, x + std::max(0, width), y + std::max(0, height)};
    live.emplace(h, w);
    if (!child && menu && !bindMenu(h,menu)) { live.erase(h); return nullptr; }
    auto &list = peers(w);
    list.insert(child ? list.end() : list.begin(), h); // a new child goes under the others, a new window over them
    CREATESTRUCTW cs{param, inst, menu, parent, height, width, y, x, LONG(style), text, cn, ex};
    CBT_CREATEWNDW made{&cs, nullptr};
    const bool forbidden = w->cls != L"YOURS.Popup" && cbt(HCBT_CREATEWND, WPARAM(h), LPARAM(&made));
    if (forbidden || !SendMessageW(h, WM_NCCREATE, 0, LPARAM(&cs)) || !get(h)) {
        if (get(h)) {
            w->dying = true;
            if (w->menu) SetMenu(h,nullptr);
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
    if (child && get(h)) {
        w->initialGeometrySent = true;
        SendMessageW(h, WM_SIZE, 0, clientSize(h));
        if (get(h))
            SendMessageW(h, WM_MOVE, 0, MAKELPARAM(w->area.left, w->area.top));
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
    if (IsWindowVisible(h))
        ShowWindow(h, SW_HIDE);
    if (captured == h)
        ReleaseCapture();
    if (focused == h || IsChild(h, focused)) {
        auto p = get(w->parent);
        SetFocus(p && !p->dying && IsWindowVisible(p->id) && IsWindowEnabled(p->id) ? p->id : nullptr);
    }
    if (active == h)
        active = nullptr;
    if (!w->tip)
        cbt(HCBT_DESTROYWND, WPARAM(h), 0);
    SendMessageW(h, WM_DESTROY, 0, 0);
    auto kids = w->children;
    for (auto k : kids)
        DestroyWindow(k);
    auto owners = roots;
    for (auto o : owners)
        if (auto a = get(o); a && a->owner == h)
            DestroyWindow(o);
    SendMessageW(h, WM_NCDESTROY, 0, 0);
    dialogGone(h);
    if (w->menu) DestroyMenu(w->menu);
    forget(h);
    remove(peers(w), h);
    live.erase(h);
    if (!w->parent && !w->message)
        platform::dispose(h);
    // A visible child was already hidden and invalidated by ShowWindow.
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
    if (dir == GW_OWNER)
        return w->owner;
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
// Its own state, as on Windows: the children of a disabled dialog say they are enabled, and look so (0.38.09)
BOOL IsWindowEnabled(HWND h) {
    auto w = get(h);
    return w && !(w->style & WS_DISABLED);
}
bool yours::reachable(HWND h) { // by the mouse and the keys: none of those it stands in is disabled
    while (auto w = get(h)) {
        if (w->style & WS_DISABLED)
            return false;
        if (!w->parent)
            return true;
        h = w->parent;
    }
    return false;
}
BOOL EnableWindow(HWND h, BOOL on) {
    auto w = get(h);
    if (!w)
        return FALSE;
    bool was = !!(w->style & WS_DISABLED);
    if(was!=bool(on)) return was;
    if(!on){
        if(w->cancelling)return was;
        w->cancelling=true;
        SendMessageW(h,WM_CANCELMODE,0,0);
        w->cancelling=false;
        if(!get(h)||(w->style&WS_DISABLED))return was;
        w->style|=WS_DISABLED;
        if(captured==h||IsChild(h,captured))ReleaseCapture();
        if(focused==h||IsChild(h,focused))SetFocus(nullptr);
    }else w->style&=~WS_DISABLED;
    if(!get(h) || bool(w->style&WS_DISABLED)==bool(on))return was;
    if(!w->parent)platform::sync(h);
    if(get(h))SendMessageW(h,WM_ENABLE,!!on,0);
    return was;
}
static void showIcon(HWND h);
BOOL ShowWindow(HWND h, int cmd) {
    auto w = get(h);
    if (!w || w->message)
        return FALSE;
    bool was = w->style & WS_VISIBLE;
    bool show = cmd != SW_HIDE;
    if (!w->parent && cmd != SW_SHOW && cmd != SW_HIDE && cmd != SW_SHOWNA) {
        const int state = cmd == SW_SHOWMINIMIZED || cmd == SW_MINIMIZE || cmd == SW_SHOWMINNOACTIVE ? 1 : cmd == SW_SHOWMAXIMIZED ? 2 : 0;
        if (state && !platform::windowState(h))
            w->normal = w->area;
        if (!was && state)
            ShowWindow(h, SW_SHOW);
        if (!get(h))
            return was;
        if (was || state)
            platform::setWindowState(h, state);
        was = w->style & WS_VISIBLE;
    }
    if (was == show)
        return was;
    const bool activate = show && !w->parent && cmd != SW_SHOWNA && cmd != SW_SHOWNOACTIVATE;
    // A handler may call ShowWindow again or destroy this HWND.
    if (show)
        w->style |= WS_VISIBLE;
    else
        w->style &= ~WS_VISIBLE;
    if (!w->dying || w->parent)
        SendMessageW(h, WM_SHOWWINDOW, show, 0);
    if (get(h) && bool(w->style & WS_VISIBLE) == show)
        SetWindowPos(h, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE |
                     (activate ? 0 : SWP_NOZORDER | SWP_NOACTIVATE) |
                     (show ? SWP_SHOWWINDOW : SWP_HIDEWINDOW));
    if (show && !was && get(h))
        showIcon(h);
    return was;
}
BOOL GetWindowRect(HWND h, RECT *r) {
    auto w = get(h);
    if (!w || !r)
        return 0;
    *r = {0,0,w->area.right-w->area.left,w->area.bottom-w->area.top};
    POINT p{};
    ClientToScreen(h, &p);
    p.y -= inset(h);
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
    *r = {0, 0, std::max(0,a.right-a.left-((w->style & WS_VSCROLL) ? barWidth : 0)),
                std::max(0,a.bottom-a.top-inset(h)-((w->style & WS_HSCROLL) ? barWidth : 0))};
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
        p->y += delta.y+inset(h);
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
// Logical client coordinates. Screen endpoints are represented by NULL.
int MapWindowPoints(HWND from, HWND to, LPPOINT points, UINT count) {
    if (!points || !count) {
        error = 87;
        return 0;
    }
    POINT src{}, dst{};
    for (auto h : {from, to}) {
        if (h && !get(h)) {
            error = 1400;
            return 0;
        }
        for (auto w = get(h); w; w = get(w->parent)) {
            if (w->ex & WS_EX_LAYOUTRTL) {
                missing("MapWindowPoints mirrored layout");
                error = 120;
                return 0;
            }
        }
    }
    if (from)
        ClientToScreen(from, &src);
    if (to)
        ClientToScreen(to, &dst);
    const DWORD dx = DWORD(src.x) - DWORD(dst.x);
    const DWORD dy = DWORD(src.y) - DWORD(dst.y);
    for (UINT i = 0; i < count; ++i) {
        points[i].x = LONG(DWORD(points[i].x) + dx);
        points[i].y = LONG(DWORD(points[i].y) + dy);
    }
    return MAKELONG(dx, dy);
}
// Send the erase notification without validating the pending paint region.
// A handler returning zero leaves the work to the next BeginPaint caller.
static void erasePending(HWND target) {
    auto w = get(target);
    if (!w || !w->erase || empty(w->invalid) || !IsWindowVisible(target))
        return;
    auto dc = platform::paint(target, w->invalid);
    if (!dc)
        return;
    w->erase = false;
    const bool handled = SendMessageW(target, WM_ERASEBKGND, WPARAM(dc), 0) != 0;
    platform::finish(target, dc);
    if (get(target) && !empty(w->invalid) && !w->erase)
        w->needsErase = !handled;
}
bool yours::bySystem{};
POINT yours::leastSize(HWND h) {
    auto w = get(h);
    if (!w || !(w->style & WS_THICKFRAME))
        return {1, 1};
    MINMAXINFO m{};
    m.ptMaxSize = m.ptMaxTrackSize = {GetSystemMetrics(SM_CXSCREEN), GetSystemMetrics(SM_CYSCREEN)};
    m.ptMinTrackSize = {1, 1};
    SendMessageW(h, WM_GETMINMAXINFO, 0, LPARAM(&m));
    return {std::max(1, m.ptMinTrackSize.x), std::max(1, m.ptMinTrackSize.y)};
}
// The window's icon for the system: its own, or its class's
static void showIcon(HWND h) {
    auto w = get(h);
    if (!w || w->parent || w->tip)
        return;
    auto c = classes.find(key(w->cls.c_str()));
    int x, y;
    const uint32_t *px;
    for (auto i : {w->icon[1], w->icon[0], c == classes.end() ? HICON() : c->second.icon})
        if (iconPixels(i, x, y, px)) {
            platform::setIcon(h, x, y, px);
            return;
        }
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
    } else if (!w->parent && !bySystem) {
        auto least = leastSize(h);
        if (!get(h))
            return FALSE;
        pos.cx = std::max(pos.cx, least.x);
        pos.cy = std::max(pos.cy, least.y);
    }
    RECT next{pos.x, pos.y, pos.x + std::max(0, pos.cx), pos.y + std::max(0, pos.cy)};
    if (!(pos.flags & SWP_NOSIZE)) {
        // This subset uses the entire window as the client surface.
        NCCALCSIZE_PARAMS calc{{next, a, a}, &pos};
        SendMessageW(h, WM_NCCALCSIZE, TRUE, LPARAM(&calc));
        if (!get(h))
            return FALSE;
    }
    w->area = next;
    if (w->menu)
        fitBar(h); // narrower: the menu bar may need another row
    if (pos.flags & SWP_SHOWWINDOW)
        w->style |= WS_VISIBLE;
    if (pos.flags & SWP_HIDEWINDOW)
        w->style &= ~WS_VISIBLE;
    if (!w->parent && (pos.flags & SWP_SHOWWINDOW) && !(pos.flags & SWP_NOACTIVATE) &&
        (w->style & WS_VISIBLE) && !w->dying)
        SetFocus(h);
    // to the top and hidden, while its owner is disabled: a window that only wants the keys (Nestopia's "press a key")
    if (!w->parent && (pos.flags & SWP_HIDEWINDOW) && !(pos.flags & (SWP_NOACTIVATE | SWP_NOZORDER)) && w->owner && !IsWindowEnabled(w->owner) && !w->dying)
        SetFocus(h);
    if (!get(h))
        return FALSE;
    // Hiding a QWidget can synchronously deliver focusOutEvent.
    const bool deferHide = !w->parent && (pos.flags & SWP_HIDEWINDOW);
    if (!w->parent && !deferHide)
        platform::sync(h);
    if (get(h) && !(pos.flags & SWP_NOREDRAW)) {
        if (w->parent) {
            // Restore both the uncovered area and the new child bounds.
            InvalidateRect(w->parent, &a, TRUE);
            InvalidateRect(w->parent, &next, TRUE);
            erasePending(w->parent);
        } else if (IsWindowVisible(h)) {
            InvalidateRect(h, nullptr, TRUE);
            erasePending(h);
        }
    }
    if (!get(h))
        return FALSE;
    SendMessageW(h, WM_WINDOWPOSCHANGED, 0, LPARAM(&pos));
    if (deferHide && get(h) && !(w->style & WS_VISIBLE))
        platform::sync(h);
    if (get(h) && !w->parent && !w->initialGeometrySent && (w->style & WS_VISIBLE)) {
        w->initialGeometrySent = true;
        if (pos.flags & SWP_NOSIZE)
            SendMessageW(h, WM_SIZE, 0, clientSize(h));
        if (get(h) && (pos.flags & SWP_NOMOVE))
            SendMessageW(h, WM_MOVE, 0, MAKELPARAM(pos.x, pos.y));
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
    case GWLP_WNDPROC:
        return LONG_PTR(w->proc);
    default: {
        if (i < 0)
            missing("window index");
        auto x = w->extra.find(i);
        return x == w->extra.end() ? 0 : x->second;
    }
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
    case GWLP_WNDPROC:
        w->proc = WNDPROC(v);
        break;
    case GWL_STYLE:
        w->style = DWORD(v);
        break;
    case GWL_EXSTYLE:
        w->ex = DWORD(v);
        break;
    default:
        if (i >= 0)
            w->extra[i] = v;
    }
    if (i == GWL_STYLE || i == GWL_EXSTYLE) {
        STYLESTRUCT s{DWORD(old), DWORD(v)};
        SendMessageW(h, WM_STYLECHANGED, WPARAM(i), LPARAM(&s));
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
bool yours::redrawable(HWND h) {
    for (auto w = get(h); w; w = get(w->parent))
        if (w->still)
            return false;
    return true;
}
HWND WindowFromPoint(POINT p) {
    // Which of two windows is above, only the system knows: the one that had the pointer's last event goes first
    auto order = roots;
    if (auto h = pointerRoot(); get(h))
        order.insert(order.begin(), h);
    for (auto h : order) {
        auto w = get(h);
        RECT r{};
        if (!w || w->tip || w->message || !IsWindowVisible(h) || !GetWindowRect(h, &r) || p.x < r.left || p.y < r.top ||
            p.x >= r.right || p.y >= r.bottom)
            continue;
        ScreenToClient(h, &p);
        return hitChild(h, p);
    }
    return nullptr;
}
HWND ChildWindowFromPointEx(HWND h, POINT p, UINT skip) {
    auto w = get(h);
    RECT r{};
    if (!w || !GetClientRect(h, &r) || p.x < 0 || p.y < 0 || p.x >= r.right || p.y >= r.bottom)
        return nullptr;
    for (auto k : w->children) {
        auto c = get(k);
        auto &a = c->area;
        if (((skip & CWP_SKIPINVISIBLE) && !(c->style & WS_VISIBLE)) || ((skip & CWP_SKIPDISABLED) && (c->style & WS_DISABLED)))
            continue;
        if (p.x >= a.left && p.y >= a.top && p.x < a.right && p.y < a.bottom)
            return k;
    }
    return h;
}
BOOL RedrawWindow(HWND h, LPCRECT r, HRGN region, UINT flags) {
    if (!get(h) || region) {
        missing("RedrawWindow of the desktop or a region");
        return FALSE;
    }
    if (flags & RDW_INVALIDATE)
        InvalidateRect(h, r, (flags & RDW_ERASE) != 0); // its children too, always
    if (flags & RDW_FRAME)
        SendMessageW(h, WM_NCPAINT, 1, 0);
    if (flags & RDW_UPDATENOW) {
        UpdateWindow(h);
        if (auto w = get(h); w && (flags & RDW_ALLCHILDREN)) {
            auto kids = w->children;
            for (auto k : kids)
                RedrawWindow(k, nullptr, nullptr, RDW_UPDATENOW | RDW_ALLCHILDREN);
        }
    }
    return TRUE;
}
HWND GetFocus() { return focused; }
HWND GetActiveWindow() { return active; }
HWND SetFocus(HWND h) {
    if (h && (!reachable(h) || get(h)->dying))
        return nullptr;
    auto old = focused;
    if (old == h)
        return old;
    focused = h;
    auto root = h ? GetAncestor(h, GA_ROOT) : nullptr;
    if (root != active) { // one window of the program after another, or none
        auto before = active;
        active = root;
        if (get(before))
            SendMessageW(before, WM_ACTIVATE, WA_INACTIVE, LPARAM(root));
        if (get(root) && active == root)
            SendMessageW(root, WM_ACTIVATE, WA_ACTIVE, LPARAM(before));
        if (focused != h)
            return old;
    }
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
    if (h && (!reachable(h) || get(h)->dying))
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
    case WM_RBUTTONUP: {
        POINT p{SHORT(LOWORD(b)), SHORT(HIWORD(b))};
        ClientToScreen(h, &p);
        SendMessageW(h, WM_CONTEXTMENU, WPARAM(h), MAKELPARAM(p.x, p.y));
        return 0;
    }
    case WM_CONTEXTMENU: case WM_MOUSEWHEEL: // nobody's yet: the parent's
        if (w->parent)
            SendMessageW(w->parent, m, a, b);
        return 0;
    case WM_SETCURSOR:
        if (w->cursor) { SetCursor(w->cursor); return TRUE; }
        return FALSE;
    case WM_ERASEBKGND: {
        RECT r{};
        return w->bg && GetClientRect(h, &r) && FillRect(HDC(a), &r, w->bg);
    }
    case WM_SETREDRAW: {
        bool was = w->still;
        w->still = !a;
        if (was && a) { // Windows leaves this to the program for most windows; its own lists do it, as here
            InvalidateRect(h, nullptr, TRUE);
            SendMessageW(h, WM_NCPAINT, 1, 0);
        }
        return 0;
    }
    case WM_NCPAINT:
        paintScroll(h);
        return 0;
    case WM_NCHITTEST: {
        POINT p{SHORT(LOWORD(b)), SHORT(HIWORD(b))};
        RECT r{};
        GetWindowRect(h, &r);
        if (p.x < r.left || p.y < r.top || p.x >= r.right || p.y >= r.bottom)
            return HTNOWHERE;
        ScreenToClient(h, &p);
        int bar = barUnder(h, p);
        return bar < 0 ? HTCLIENT : bar == SB_VERT ? HTVSCROLL : HTHSCROLL;
    }
    case WM_NCLBUTTONDOWN: case WM_NCLBUTTONDBLCLK:
        if (a == HTVSCROLL || a == HTHSCROLL) {
            POINT p{SHORT(LOWORD(b)), SHORT(HIWORD(b))};
            ScreenToClient(h, &p);
            scrollInput(h, WM_LBUTTONDOWN, MAKELPARAM(p.x, p.y));
        }
        return 0;
    case WM_CANCELMODE:
        if(captured==h)ReleaseCapture();
        return 0;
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
    case WM_SETICON: {
        auto &i = w->icon[a ? 1 : 0];
        auto was = i;
        i = HICON(b);
        showIcon(h);
        return LRESULT(was);
    }
    case WM_GETICON:
        return a <= 1 ? LRESULT(w->icon[a]) : 0;
    case WM_SYSCOMMAND:
        switch (a & 0xfff0) {
        case SC_CLOSE: SendMessageW(h, WM_CLOSE, 0, 0); break;
        case SC_MINIMIZE: ShowWindow(h, SW_MINIMIZE); break;
        case SC_MAXIMIZE: ShowWindow(h, SW_SHOWMAXIMIZED); break;
        case SC_RESTORE: ShowWindow(h, SW_RESTORE); break;
        }
        return 0;
    case WM_QUERYENDSESSION:
        return TRUE;
    case WM_GETTEXTLENGTH:
        return w->title.size();
    case WM_WINDOWPOSCHANGED:
        if (b) {
            auto p = *reinterpret_cast<WINDOWPOS *>(b);
            if (!(p.flags & SWP_NOMOVE))
                SendMessageW(h, WM_MOVE, 0, MAKELPARAM(p.x, p.y));
            if (!(p.flags & SWP_NOSIZE))
                SendMessageW(h, WM_SIZE, 0, clientSize(h));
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
