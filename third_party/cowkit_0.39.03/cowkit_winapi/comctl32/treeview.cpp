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
// The tree (CowKit 0.38.09): rows with pictures, branches that open, the mouse, the keys, the bar at its edge.  Editing a
// label, dragging, sorting, LPSTR_TEXTCALLBACK: NOT PORTED YET.
#include "../user32/controls.h"
#include <commctrl.h>
namespace yours {
struct Leaf {
    HTREEITEM id{};
    Leaf *up{};
    std::vector<std::unique_ptr<Leaf>> kids;
    std::wstring text;
    int image{}, chosen{}, children{};
    UINT state{};
    LPARAM data{};
};
struct TreeState {
    Leaf root;
    std::map<HTREEITEM, Leaf *> all;
    Leaf *caret{};
    HIMAGELIST pictures{};
    COLORREF back{CLR_DEFAULT}, ink{CLR_DEFAULT};
    int top{}, tall{18};
};
namespace {
using Rows = std::vector<std::pair<Leaf *, int>>; // with how deep they are
void spread(Leaf &l, int depth, Rows &out) {
    for (auto &k : l.kids) {
        out.push_back({k.get(), depth});
        if (k->state & TVIS_EXPANDED)
            spread(*k, depth + 1, out);
    }
}
Rows rows(TreeState &c) {
    Rows r;
    spread(c.root, 0, r);
    return r;
}
int place(const Rows &r, const Leaf *l) {
    for (size_t i = 0; i < r.size(); ++i)
        if (r[i].first == l)
            return int(i);
    return -1;
}
void layout(const Ref &w, TreeState &c) {
    const int n = int(rows(c).size()), page = std::max(1, int(client(w->id).bottom) / c.tall);
    c.top = std::clamp(c.top, 0, std::max(0, n - page));
    SCROLLINFO s{sizeof s, SIF_ALL, 0, std::max(0, n - 1), UINT(page), c.top, 0};
    SetScrollInfo(w->id, SB_VERT, &s, TRUE);
    redraw(w->id);
}
TVITEMW describe(const Leaf *l) {
    TVITEMW i{};
    if (l) {
        i.mask = TVIF_HANDLE | TVIF_PARAM | TVIF_STATE;
        i.hItem = l->id;
        i.lParam = l->data;
        i.state = l->state;
    }
    return i;
}
LRESULT tell(const Ref &w, UINT code, UINT action, const Leaf *before, const Leaf *now, POINT at = {}) {
    if (w->dying || !w->parent)
        return 0;
    NMTREEVIEWW n{{w->id, UINT_PTR(w->cid), code}, action, describe(before), describe(now), at};
    return SendMessageW(w->parent, WM_NOTIFY, WPARAM(w->cid), LPARAM(&n));
}
bool select(const Ref &w, TreeState &c, Leaf *l, UINT how) {
    if (c.caret == l)
        return true;
    auto was = c.caret;
    if (tell(w, UINT(TVN_SELCHANGINGW), how, was, l) || !get(w->id))
        return false;
    if (was)
        was->state &= ~UINT(TVIS_SELECTED);
    c.caret = l;
    if (l) {
        l->state |= TVIS_SELECTED;
        for (auto u = l->up; u && u != &c.root; u = u->up)
            u->state |= TVIS_EXPANDED;
        const int i = place(rows(c), l), page = std::max(1, int(client(w->id).bottom) / c.tall);
        if (i < c.top)
            c.top = i;
        else if (i >= c.top + page)
            c.top = i - page + 1;
    }
    layout(w, c);
    tell(w, UINT(TVN_SELCHANGEDW), how, was, l);
    return true;
}
bool expand(const Ref &w, TreeState &c, Leaf *l, UINT how) {
    const bool open = l->state & TVIS_EXPANDED, want = how == TVE_TOGGLE ? !open : how == TVE_EXPAND;
    if (open == want || (l->kids.empty() && !l->children))
        return false;
    if (tell(w, UINT(TVN_ITEMEXPANDINGW), want ? TVE_EXPAND : TVE_COLLAPSE, nullptr, l) || !get(w->id))
        return false;
    l->state = want ? l->state | TVIS_EXPANDED : l->state & ~UINT(TVIS_EXPANDED);
    layout(w, c);
    tell(w, UINT(TVN_ITEMEXPANDEDW), want ? TVE_EXPAND : TVE_COLLAPSE, nullptr, l);
    return true;
}
void drop(const Ref &w, TreeState &c, Leaf *l) {
    while (!l->kids.empty())
        drop(w, c, l->kids.back().get());
    if (l == &c.root)
        return;
    tell(w, UINT(TVN_DELETEITEMW), 0, l, nullptr);
    if (c.caret == l)
        c.caret = nullptr;
    c.all.erase(l->id);
    auto &v = l->up->kids;
    v.erase(std::find_if(v.begin(), v.end(), [&](auto &k) { return k.get() == l; }));
}
constexpr int step = 19, knob = 9;
int left(const Ref &w, int depth) { return (depth + ((w->style & (TVS_LINESATROOT | TVS_HASBUTTONS)) == (TVS_LINESATROOT | TVS_HASBUTTONS) ? 1 : 0)) * step + 2; }
Leaf *hit(const Ref &w, TreeState &c, POINT p, UINT &flags) {
    auto all = rows(c);
    const int i = p.y < 0 ? -1 : c.top + int(p.y) / c.tall;
    flags = TVHT_NOWHERE;
    if (i < 0 || i >= int(all.size()))
        return nullptr;
    int x = left(w, all[size_t(i)].second), pw = 0, ph = 0;
    ImageList_GetIconSize(c.pictures, &pw, &ph);
    auto l = all[size_t(i)].first;
    flags = p.x < x - step || (p.x < x && (l->kids.empty() || !(w->style & TVS_HASBUTTONS))) ? UINT(8) : p.x < x ? UINT(TVHT_ONITEMBUTTON) : p.x < x + pw ? UINT(TVHT_ONITEMICON) : UINT(TVHT_ONITEMLABEL);
    return l;
}
} // namespace
LRESULT treeProc(HWND h, UINT m, WPARAM a, LPARAM b, Control &control, HDC d) {
    auto w = get(h);
    if (m == WM_NCCREATE) {
        control.tree = std::make_shared<TreeState>();
        w->style &= ~DWORD(WS_VSCROLL | WS_HSCROLL);
        return TRUE;
    }
    auto hold = control.tree;
    auto &c = *hold;
    auto of = [&](LPARAM v) -> Leaf * {
        auto i = c.all.find(HTREEITEM(v));
        return i == c.all.end() ? nullptr : i->second;
    };
    if (d) {
        auto r = client(h);
        const auto back = c.back == CLR_DEFAULT || c.back == CLR_NONE ? GetSysColor(COLOR_WINDOW) : c.back;
        const auto ink = !IsWindowEnabled(h) ? 0x808080 : c.ink == CLR_DEFAULT || c.ink == CLR_NONE ? GetSysColor(COLOR_WINDOWTEXT) : c.ink;
        fill(d, r, back);
        auto all = rows(c);
        int pw = 0, ph = 0;
        ImageList_GetIconSize(c.pictures, &pw, &ph);
        for (int i = c.top, y = 0; i < int(all.size()) && y < r.bottom; ++i, y += c.tall) {
            auto l = all[size_t(i)].first;
            int x = left(w, all[size_t(i)].second);
            if (!l->kids.empty() && (w->style & TVS_HASBUTTONS)) {
                const int cx = x - step / 2 - 1, cy = y + c.tall / 2;
                outline(d, {cx - knob / 2, cy - knob / 2, cx + knob / 2 + 1, cy + knob / 2 + 1}, 0x808080);
                fill(d, {cx - 2, cy, cx + 3, cy + 1}, ink);
                if (!(l->state & TVIS_EXPANDED))
                    fill(d, {cx, cy - 2, cx + 1, cy + 3}, ink);
            }
            if (pw) {
                ImageList_Draw(c.pictures, l == c.caret ? l->chosen : l->image, d, x, y + (c.tall - ph) / 2, ILD_TRANSPARENT);
                x += pw + 3;
            }
            SIZE z{};
            GetTextExtentPoint32W(d, l->text.c_str(), int(l->text.size()), &z);
            RECT t{x, y, x + z.cx + 4, y + c.tall};
            const bool mine = GetFocus() == h, lit = l == c.caret && (mine || (w->style & TVS_SHOWSELALWAYS));
            if (lit)
                fill(d, t, mine ? GetSysColor(COLOR_HIGHLIGHT) : 0xc0c0c0);
            SetTextColor(d, lit && mine ? GetSysColor(COLOR_HIGHLIGHTTEXT) : lit ? 0 : ink);
            t.left += 2;
            DrawTextW(d, l->text.c_str(), -1, &t, DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX);
        }
        if (w->style & WS_BORDER)
            outline(d, r, 0x808080);
        return 0;
    }
    switch (m) {
    case TVM_INSERTITEMW: {
        auto i = reinterpret_cast<const TVINSERTSTRUCTW *>(b);
        if (!i)
            return 0;
        auto up = !i->hParent || i->hParent == TVI_ROOT ? &c.root : of(LPARAM(i->hParent));
        if (!up)
            return 0;
        static uintptr_t serial = 0x600000;
        auto l = std::make_unique<Leaf>();
        l->id = HTREEITEM(++serial);
        l->up = up;
        auto &t = i->item;
        if ((t.mask & TVIF_TEXT) && t.pszText) {
            if (t.pszText == LPSTR_TEXTCALLBACKW)
                missing("tree view LPSTR_TEXTCALLBACK");
            else
                l->text = t.pszText;
        }
        if (t.mask & TVIF_IMAGE) l->image = t.iImage;
        l->chosen = t.mask & TVIF_SELECTEDIMAGE ? t.iSelectedImage : l->image;
        if (t.mask & TVIF_PARAM) l->data = t.lParam;
        if (t.mask & TVIF_STATE) l->state = t.state & t.stateMask;
        if (t.mask & TVIF_CHILDREN) l->children = t.cChildren;
        auto at = up->kids.end();
        if (i->hInsertAfter == TVI_FIRST)
            at = up->kids.begin();
        else if (i->hInsertAfter == TVI_SORT)
            at = std::find_if(up->kids.begin(), up->kids.end(), [&](auto &k) { return lstrcmpiW(k->text.c_str(), l->text.c_str()) > 0; });
        else if (i->hInsertAfter && i->hInsertAfter != TVI_LAST)
            if (auto x = std::find_if(up->kids.begin(), up->kids.end(), [&](auto &k) { return k->id == i->hInsertAfter; }); x != up->kids.end())
                at = x + 1;
        auto id = l->id;
        c.all[id] = l.get();
        up->kids.insert(at, std::move(l));
        layout(w, c);
        return LRESULT(id);
    }
    case TVM_DELETEITEM: {
        auto l = !b || HTREEITEM(b) == TVI_ROOT ? &c.root : of(b);
        if (!l)
            return FALSE;
        drop(w, c, l);
        if (get(h))
            layout(w, c);
        return TRUE;
    }
    case TVM_GETNEXTITEM: {
        auto l = of(b);
        auto id = [](const Leaf *x) { return LRESULT(x ? x->id : nullptr); };
        auto beside = [&](int by) -> const Leaf * {
            if (!l)
                return nullptr;
            auto &v = l->up->kids;
            auto i = std::find_if(v.begin(), v.end(), [&](auto &k) { return k.get() == l; }) - v.begin() + by;
            return i >= 0 && i < ptrdiff_t(v.size()) ? v[size_t(i)].get() : nullptr;
        };
        auto all = rows(c);
        const int at = place(all, l);
        auto seen = [&](int i) { return i >= 0 && i < int(all.size()) ? all[size_t(i)].first : nullptr; };
        switch (a) {
        case TVGN_ROOT: return id(c.root.kids.empty() ? nullptr : c.root.kids[0].get());
        case TVGN_NEXT: return id(beside(1));
        case TVGN_PREVIOUS: return id(beside(-1));
        case TVGN_PARENT: return id(l && l->up != &c.root ? l->up : nullptr);
        case TVGN_CHILD: return !b || HTREEITEM(b) == TVI_ROOT ? id(c.root.kids.empty() ? nullptr : c.root.kids[0].get()) : id(l && !l->kids.empty() ? l->kids[0].get() : nullptr);
        case TVGN_FIRSTVISIBLE: return id(seen(c.top));
        case TVGN_NEXTVISIBLE: return id(at < 0 ? nullptr : seen(at + 1));
        case TVGN_PREVIOUSVISIBLE: return id(at < 0 ? nullptr : seen(at - 1));
        case TVGN_CARET: return id(c.caret);
        }
        return 0;
    }
    case TVM_SELECTITEM:
        if (a == TVGN_CARET)
            return (!b || of(b)) && select(w, c, of(b), TVC_UNKNOWN);
        if (a == TVGN_FIRSTVISIBLE && of(b)) {
            c.top = place(rows(c), of(b));
            layout(w, c);
            return TRUE;
        }
        return FALSE;
    case TVM_EXPAND: return of(b) && expand(w, c, of(b), UINT(a) & 3);
    case TVM_ENSUREVISIBLE:
        if (auto l = of(b)) {
            const int i = place(rows(c), l), page = std::max(1, int(client(h).bottom) / c.tall);
            if (i < c.top) c.top = i;
            else if (i >= c.top + page) c.top = i - page + 1;
            layout(w, c);
        }
        return FALSE;
    case TVM_GETITEMW: case TVM_SETITEMW: {
        auto t = reinterpret_cast<TVITEMW *>(b);
        auto l = t ? of(LPARAM(t->hItem)) : nullptr;
        if (!l)
            return FALSE;
        if (m == TVM_GETITEMW) {
            if ((t->mask & TVIF_TEXT) && t->pszText && t->cchTextMax > 0) lstrcpynW(t->pszText, l->text.c_str(), t->cchTextMax);
            if (t->mask & TVIF_IMAGE) t->iImage = l->image;
            if (t->mask & TVIF_SELECTEDIMAGE) t->iSelectedImage = l->chosen;
            if (t->mask & TVIF_PARAM) t->lParam = l->data;
            if (t->mask & TVIF_STATE) t->state = l->state;
            if (t->mask & TVIF_CHILDREN) t->cChildren = !l->kids.empty() || l->children;
            return TRUE;
        }
        if ((t->mask & TVIF_TEXT) && t->pszText) l->text = t->pszText;
        if (t->mask & TVIF_IMAGE) l->image = t->iImage;
        if (t->mask & TVIF_SELECTEDIMAGE) l->chosen = t->iSelectedImage;
        if (t->mask & TVIF_PARAM) l->data = t->lParam;
        if (t->mask & TVIF_STATE) l->state = (l->state & ~t->stateMask) | (t->state & t->stateMask);
        if (t->mask & TVIF_CHILDREN) l->children = t->cChildren;
        layout(w, c);
        return TRUE;
    }
    case TVM_GETCOUNT: return LRESULT(c.all.size());
    case TVM_GETVISIBLECOUNT: return client(h).bottom / c.tall;
    case TVM_GETITEMHEIGHT: return c.tall;
    case TVM_SETITEMHEIGHT: { auto old = c.tall; if (int(a) > 0) c.tall = int(a); layout(w, c); return old; }
    case TVM_GETITEMRECT: {
        auto r = reinterpret_cast<RECT *>(b);
        auto l = r ? of(LPARAM(*reinterpret_cast<HTREEITEM *>(r))) : nullptr;
        const int i = l ? place(rows(c), l) : -1;
        if (i < c.top)
            return FALSE;
        *r = {0, (i - c.top) * c.tall, client(h).right, (i - c.top + 1) * c.tall};
        return r->top < client(h).bottom;
    }
    case TVM_HITTEST: {
        auto t = reinterpret_cast<TVHITTESTINFO *>(b);
        if (!t)
            return 0;
        auto l = hit(w, c, t->pt, t->flags);
        t->hItem = l ? l->id : nullptr;
        return LRESULT(t->hItem);
    }
    case TVM_SETIMAGELIST: {
        if (a != TVSIL_NORMAL)
            return 0;
        auto old = c.pictures;
        c.pictures = HIMAGELIST(b);
        int pw = 0, ph = 0;
        if (ImageList_GetIconSize(c.pictures, &pw, &ph))
            c.tall = std::max(c.tall, ph + 2);
        layout(w, c);
        return LRESULT(old);
    }
    case TVM_GETIMAGELIST: return a == TVSIL_NORMAL ? LRESULT(c.pictures) : 0;
    case TVM_SETBKCOLOR: { auto old = c.back; c.back = COLORREF(b); redraw(h); return LRESULT(old); }
    case TVM_SETTEXTCOLOR: { auto old = c.ink; c.ink = COLORREF(b); redraw(h); return LRESULT(old); }
    case TVM_GETBKCOLOR: return LRESULT(c.back);
    case TVM_GETTEXTCOLOR: return LRESULT(c.ink);
    case WM_SETFONT: {
        auto dc = GetDC(h);
        auto old = control.font ? SelectObject(dc, control.font) : nullptr;
        TEXTMETRICW t{};
        GetTextMetricsW(dc, &t);
        if (old) SelectObject(dc, old);
        ReleaseDC(h, dc);
        c.tall = std::max(16, int(t.tmHeight) + 3);
        layout(w, c);
        return 0;
    }
    case WM_SIZE: layout(w, c); return 0;
    case WM_GETDLGCODE: return DLGC_WANTARROWS;
    case WM_VSCROLL: {
        const int page = std::max(1, int(client(h).bottom) / c.tall);
        switch (LOWORD(a)) {
        case SB_LINEUP: --c.top; break;
        case SB_LINEDOWN: ++c.top; break;
        case SB_PAGEUP: c.top -= page; break;
        case SB_PAGEDOWN: c.top += page; break;
        case SB_THUMBTRACK: case SB_THUMBPOSITION: c.top = int(HIWORD(a)); break;
        case SB_TOP: c.top = 0; break;
        case SB_BOTTOM: c.top = INT32_MAX / 2; break;
        }
        layout(w, c);
        return 0;
    }
    case WM_MOUSEWHEEL: c.top -= SHORT(HIWORD(a)) / 40; layout(w, c); return 0;
    case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK: case WM_RBUTTONDOWN: {
        POINT p{SHORT(LOWORD(b)), SHORT(HIWORD(b))};
        UINT f;
        SetFocus(h);
        auto l = hit(w, c, p, f);
        NMHDR n{h, UINT_PTR(w->cid), m == WM_RBUTTONDOWN ? UINT(NM_RCLICK) : m == WM_LBUTTONDBLCLK ? UINT(NM_DBLCLK) : UINT(NM_CLICK)};
        if (l && m != WM_RBUTTONDOWN) {
            if (f == UINT(TVHT_ONITEMBUTTON))
                expand(w, c, l, TVE_TOGGLE);
            else if (f != 8 || (w->style & TVS_FULLROWSELECT)) {
                select(w, c, l, TVC_BYMOUSE);
                if (m == WM_LBUTTONDBLCLK && get(h))
                    expand(w, c, l, TVE_TOGGLE);
            }
        }
        if (get(h) && w->parent)
            SendMessageW(w->parent, WM_NOTIFY, WPARAM(w->cid), LPARAM(&n));
        return 0;
    }
    case WM_KEYDOWN: {
        NMTVKEYDOWN k{{h, UINT_PTR(w->cid), UINT(TVN_KEYDOWN)}, WORD(a), 0};
        if (w->parent)
            SendMessageW(w->parent, WM_NOTIFY, WPARAM(w->cid), LPARAM(&k));
        if (!get(h))
            return 0;
        auto all = rows(c);
        if (all.empty())
            return 0;
        const int page = std::max(1, int(client(h).bottom) / c.tall), n = int(all.size());
        int i = place(all, c.caret);
        switch (a) {
        case VK_UP: i = std::max(0, i - 1); break;
        case VK_DOWN: i = std::min(n - 1, i + 1); break;
        case VK_PRIOR: i = std::max(0, i - page); break;
        case VK_NEXT: i = std::min(n - 1, i + page); break;
        case VK_HOME: i = 0; break;
        case VK_END: i = n - 1; break;
        case VK_LEFT:
            if (c.caret && !expand(w, c, c.caret, TVE_COLLAPSE) && get(h) && c.caret->up != &c.root)
                select(w, c, c.caret->up, TVC_BYKEYBOARD);
            return 0;
        case VK_RIGHT:
            if (c.caret && !expand(w, c, c.caret, TVE_EXPAND) && get(h) && !c.caret->kids.empty())
                select(w, c, c.caret->kids[0].get(), TVC_BYKEYBOARD);
            return 0;
        default: return 0;
        }
        select(w, c, all[size_t(i)].first, TVC_BYKEYBOARD);
        return 0;
    }
    case WM_DESTROY:
        drop(w, c, &c.root);
        return 0;
    }
    return DefWindowProcW(h, m, a, b);
}
} // namespace yours
