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
// SetWindowSubclass and its family (W7, CowKit 0.38.05): the newest is asked first, the window's own procedure last.
#include "../core/state.h"
#include <commctrl.h>
namespace yours {
struct Hook {
    SUBCLASSPROC proc;
    UINT_PTR id;
    DWORD_PTR ref;
    bool gone{};
};
namespace {
// One call on its way down.  It keeps the hooks it began with; one that is removed meanwhile is stepped over.
struct Call {
    Ref w;
    std::vector<std::shared_ptr<Hook>> hooks;
    size_t left;
    Call *outer;
};
Call *current{};
LRESULT next(Call &c, UINT m, WPARAM a, LPARAM b) {
    const auto was = c.left;
    while (c.left) {
        auto k = c.hooks[--c.left];
        if (k->gone)
            continue;
        auto r = k->proc(c.w->id, m, a, b, k->id, k->ref);
        c.left = was; // a procedure may ask those below it more than once
        return r;
    }
    auto r = c.w->proc(c.w->id, m, a, b);
    c.left = was;
    return r;
}
std::shared_ptr<Hook> find(const Ref &w, SUBCLASSPROC p, UINT_PTR id) {
    for (auto &k : w->hooks)
        if (k->proc == p && k->id == id)
            return k;
    return nullptr;
}
} // namespace
LRESULT callWindow(const Ref &w, UINT m, WPARAM a, LPARAM b) {
    if (w->hooks.empty())
        return w->proc(w->id, m, a, b);
    Call c{w, w->hooks, w->hooks.size(), current};
    struct Scope { Call *&at, *was; ~Scope() { at = was; } } scope{current, current};
    current = &c;
    return next(c, m, a, b);
}
} // namespace yours
using namespace yours;
BOOL SetWindowSubclass(HWND h, SUBCLASSPROC p, UINT_PTR id, DWORD_PTR ref) {
    auto w = get(h);
    if (!w || !p)
        return FALSE;
    if (auto k = find(w, p, id))
        k->ref = ref;
    else
        w->hooks.push_back(std::make_shared<Hook>(Hook{p, id, ref}));
    return TRUE;
}
BOOL GetWindowSubclass(HWND h, SUBCLASSPROC p, UINT_PTR id, DWORD_PTR *ref) {
    auto w = get(h);
    auto k = w ? find(w, p, id) : nullptr;
    if (ref)
        *ref = k ? k->ref : 0;
    return k != nullptr;
}
BOOL RemoveWindowSubclass(HWND h, SUBCLASSPROC p, UINT_PTR id) {
    auto w = get(h);
    auto k = w ? find(w, p, id) : nullptr;
    if (!k)
        return FALSE;
    k->gone = true;
    w->hooks.erase(std::find(w->hooks.begin(), w->hooks.end(), k));
    return TRUE;
}
LRESULT DefSubclassProc(HWND h, UINT m, WPARAM a, LPARAM b) {
    for (auto c = current; c; c = c->outer)
        if (c->w->id == h) {
            struct Scope { Call *&at, *was; ~Scope() { at = was; } } scope{current, current};
            current = c;
            return next(*c, m, a, b);
        }
    return DefWindowProcW(h, m, a, b);
}
BOOL InitCommonControlsEx(const INITCOMMONCONTROLSEX *p) { return p && p->dwSize == sizeof *p; } // they are always there
