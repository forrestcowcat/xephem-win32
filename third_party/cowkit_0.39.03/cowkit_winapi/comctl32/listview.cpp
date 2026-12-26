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
// The list view (W7, CowKit 0.38.05), LVS_REPORT only, with its header, check boxes and LVS_OWNERDATA (the rows stay with
// the program, which is asked for the text of those that are seen).  Since 0.38.09 sorting and
// LPSTR_TEXTCALLBACK.  Icons, moving columns by hand, custom draw: NOT PORTED YET.
#include "../user32/controls.h"
#include <climits>
#include <commctrl.h>
#include <cwctype>
namespace yours {
struct TableState {
    struct Column { std::wstring text; int width, fmt; };
    struct Row { std::vector<std::wstring> cells; LPARAM data; };
    std::vector<Column> columns;
    std::vector<int> order;
    std::vector<Row> rows;      // empty with LVS_OWNERDATA
    std::vector<UINT> states;   // one a row: LVIS_SELECTED and the check box's image
    int focus{-1}, anchor{}, top{}, left{}, text{16}, wheel{};
    int shown{-1};              // a row to be seen as soon as there is room for it: asked for before the size came
    DWORD ex{};
    COLORREF back{CLR_DEFAULT}, under{CLR_DEFAULT}, ink{CLR_DEFAULT}; // the list, below the texts, the texts
    HWND header{};
    bool layout{}, plain{};     // plain: the button went down on a row, NM_CLICK follows when it comes up
    int drag{-1}, dragAt{}, dragWidth{}; // the column whose edge is held
};
namespace {
constexpr int pad = 6, box = 16;
const std::wstring asked(1, 0); // LPSTR_TEXTCALLBACK: the program knows the text
int rowHeight(const TableState &c) { return std::max(17, c.text + 4); }
bool checks(const TableState &c) { return c.ex & LVS_EX_CHECKBOXES; }
// LVS_LIST is shown as one column without a header (Windows: as many beside each other as fit)
bool headless(const Ref &w) { return (w->style & LVS_NOCOLUMNHEADER) || (w->style & LVS_TYPEMASK) == LVS_LIST; }
int headerHeight(const Ref &w, const TableState &c) { return headless(w) ? 0 : c.text + 8; }
int total(const TableState &c) {
    int x = 0;
    for (auto &k : c.columns)
        x += k.width;
    return x;
}
int columnLeft(const TableState &c, int k) {
    int x = -c.left;
    for (int i : c.order) {
        if (i == k)
            break;
        x += c.columns[size_t(i)].width;
    }
    return x;
}
int page(const Ref &w, const TableState &c) {
    return std::max(0, int(client(w->id).bottom) - headerHeight(w, c)) / rowHeight(c);
}
int count(const TableState &c) { return int(c.states.size()); }
UINT state(const TableState &c, int i) { return c.states[size_t(i)] | (i == c.focus ? LVIS_FOCUSED : 0); }
void layout(const Ref &w, TableState &c) { // which bars, how far they go, and where the header is
    if (c.layout || w->dying)
        return;
    auto h = w->id;
    c.layout = true;
    int width = w->area.right - w->area.left, height = w->area.bottom - w->area.top - headerHeight(w, c), n = count(c),
        all = total(c);
    bool v = false, s = false;
    for (int k = 0; k < 2; ++k) {
        v = n > std::max(0, height - (s ? barWidth : 0)) / rowHeight(c);
        s = all > width - (v ? barWidth : 0);
    }
    if (v != bool(w->style & WS_VSCROLL))
        ShowScrollBar(h, SB_VERT, v);
    if (s != bool(w->style & WS_HSCROLL))
        ShowScrollBar(h, SB_HORZ, s);
    c.layout = false;
    if (!get(h))
        return;
    auto r = client(h);
    auto set = [&](int axis, int size, int seen, int &pos) {
        auto &b = w->bars[axis];
        b.nMin = 0;
        b.nMax = std::max(0, size - 1);
        b.nPage = UINT(std::clamp(seen, 1, std::max(1, size)));
        b.nPos = pos = std::clamp(pos, 0, scrollLimit(b));
        if (!w->thumbDrag || w->scrollAxis != axis)
            b.nTrackPos = pos;
    };
    set(SB_VERT, n, page(w, c), c.top);
    set(SB_HORZ, all, r.right, c.left);
    if (get(c.header))
        SetWindowPos(c.header, nullptr, -c.left, 0, std::max(int(r.right), all) + c.left, headerHeight(w, c),
                     SWP_NOZORDER | SWP_NOACTIVATE);
    if (w->style & (WS_VSCROLL | WS_HSCROLL))
        paintScroll(h);
    redraw(h);
}
void reveal(const Ref &w, TableState &c, int i) {
    int seen = page(w, c);
    if (!seen) {
        c.shown = i;
        return;
    }
    c.shown = -1;
    if (i < c.top)
        c.top = i;
    else if (i >= c.top + seen)
        c.top = i - seen + 1;
    layout(w, c);
}
LRESULT tell(const Ref &w, NMHDR &n, UINT code) {
    if (w->dying || !w->parent)
        return 0;
    n.hwndFrom = w->id;
    n.idFrom = UINT_PTR(w->cid);
    n.code = code;
    return SendMessageW(w->parent, WM_NOTIFY, WPARAM(w->cid), LPARAM(&n));
}
LRESULT tell(const Ref &w, UINT code) {
    NMHDR n{};
    return tell(w, n, code);
}
LPARAM data(const TableState &c, int i) { return i >= 0 && i < int(c.rows.size()) ? c.rows[size_t(i)].data : 0; }
// false: the program did not allow it, or the control is gone
bool put(const Ref &w, TableState &c, int i, UINT mask, UINT value) {
    auto old = state(c, i), now = (old & ~mask) | (value & mask);
    if (old == now)
        return true;
    NMLISTVIEW n{};
    n.iItem = i;
    n.uNewState = now;
    n.uOldState = old;
    n.uChanged = LVIF_STATE;
    n.lParam = data(c, i);
    if (tell(w, n.hdr, LVN_ITEMCHANGING) || !get(w->id) || i >= count(c))
        return false;
    c.states[size_t(i)] = now & ~UINT(LVIS_FOCUSED);
    if (now & LVIS_FOCUSED)
        c.focus = i;
    else if (c.focus == i)
        c.focus = -1;
    redraw(w->id);
    tell(w, n.hdr, LVN_ITEMCHANGED);
    return get(w->id) != nullptr;
}
bool clear(const Ref &w, TableState &c, int except) { // the selection
    for (int i = 0; i < count(c); ++i)
        if (i != except && (c.states[size_t(i)] & LVIS_SELECTED) && !put(w, c, i, LVIS_SELECTED, 0) && !get(w->id))
            return false;
    return true;
}
bool set(const Ref &w, TableState &c, int i, UINT mask, UINT value) { // LVM_SETITEMSTATE of one row
    if ((mask & value & LVIS_SELECTED) && (w->style & LVS_SINGLESEL) && !clear(w, c, i))
        return false;
    if ((mask & value & LVIS_FOCUSED) && c.focus >= 0 && c.focus != i && c.focus < count(c) &&
        !put(w, c, c.focus, LVIS_FOCUSED, 0) && !get(w->id))
        return false;
    return i < count(c) && put(w, c, i, mask, value);
}
void choose(const Ref &w, TableState &c, int i, bool ctrl, bool shift) { // by hand
    constexpr UINT both = LVIS_SELECTED | LVIS_FOCUSED;
    if (i < 0 || i >= count(c))
        return;
    if (w->style & LVS_SINGLESEL)
        ctrl = shift = false;
    reveal(w, c, i);
    if (shift) {
        int a = std::min(i, c.anchor), b = std::min(count(c) - 1, std::max(i, c.anchor));
        for (int k = 0; k < count(c); ++k)
            if (bool in = k >= a && k <= b; in || !ctrl)
                if (!put(w, c, k, LVIS_SELECTED, in ? LVIS_SELECTED : 0) && !get(w->id))
                    return;
        set(w, c, i, LVIS_FOCUSED, LVIS_FOCUSED);
        return;
    }
    c.anchor = i;
    if (ctrl)
        set(w, c, i, both, LVIS_FOCUSED | ((c.states[size_t(i)] ^ LVIS_SELECTED) & LVIS_SELECTED));
    else if (clear(w, c, i))
        set(w, c, i, both, both);
}
void toggle(const Ref &w, TableState &c, int i) {
    auto now = c.states[size_t(i)] & LVIS_STATEIMAGEMASK;
    put(w, c, i, LVIS_STATEIMAGEMASK, INDEXTOSTATEIMAGEMASK(now == INDEXTOSTATEIMAGEMASK(2) ? 1 : 2));
}
std::wstring cell(const Ref &w, const TableState &c, int i, int k) {
    if (w->style & LVS_OWNERDATA) {
        wchar_t room[264]{};
        NMLVDISPINFOW n{};
        n.item.mask = LVIF_TEXT;
        n.item.iItem = i;
        n.item.iSubItem = k;
        n.item.pszText = room;
        n.item.cchTextMax = 260;
        tell(w, n.hdr, LVN_GETDISPINFOW);
        return n.item.pszText ? n.item.pszText : L""; // the program may point to its own
    }
    auto &cells = c.rows[size_t(i)].cells;
    if (k >= int(cells.size()) || cells[size_t(k)] == asked) { // never set is asked for too, as Windows does
        wchar_t room[264]{};
        NMLVDISPINFOW n{};
        n.item.mask = LVIF_TEXT;
        n.item.iItem = i;
        n.item.iSubItem = k;
        n.item.pszText = room;
        n.item.cchTextMax = 260;
        n.item.lParam = c.rows[size_t(i)].data;
        tell(w, n.hdr, LVN_GETDISPINFOW);
        return n.item.pszText && n.item.pszText != LPSTR_TEXTCALLBACKW ? n.item.pszText : L"";
    }
    return cells[size_t(k)];
}
int measured(HFONT font, const std::wstring &s) {
    auto d = CreateCompatibleDC(nullptr);
    auto old = font ? SelectObject(d, font) : nullptr;
    SIZE z{};
    if (!s.empty())
        GetTextExtentPoint32W(d, s.c_str(), int(s.size()), &z);
    if (old)
        SelectObject(d, old);
    DeleteDC(d);
    return z.cx;
}
UINT align(int fmt) {
    fmt &= LVCFMT_JUSTIFYMASK;
    return fmt == LVCFMT_RIGHT ? DT_RIGHT : fmt == LVCFMT_CENTER ? DT_CENTER : DT_LEFT;
}
void paintTable(const Ref &w, TableState &c, HDC d) {
    auto h = w->id;
    auto r = client(h);
    const int step = rowHeight(c), head = headerHeight(w, c), n = count(c);
    const bool mine = GetFocus() == h, whole = c.ex & LVS_EX_FULLROWSELECT;
    const auto ground = !IsWindowEnabled(h) ? GetSysColor(COLOR_BTNFACE) : c.back == CLR_DEFAULT || c.back == CLR_NONE ? GetSysColor(COLOR_WINDOW) : c.back;
    fill(d, r, ground);
    for (int i = c.top, y = head; i < n && y < r.bottom; ++i, y += step) {
        const auto s = c.states[size_t(i)];
        const bool chosen = (s & LVIS_SELECTED) && (mine || (w->style & LVS_SHOWSELALWAYS));
        const auto back = GetSysColor(mine ? COLOR_HIGHLIGHT : COLOR_BTNFACE);
        auto front = [&](bool in) {
            return !IsWindowEnabled(h) ? GetSysColor(COLOR_GRAYTEXT) : (in && mine) || c.ink == CLR_DEFAULT ? GetSysColor(in && mine ? COLOR_HIGHLIGHTTEXT : COLOR_WINDOWTEXT) : c.ink;
        };
        int x = -c.left;
        for (int k : c.order) {
            auto &col = c.columns[size_t(k)];
            RECT at{x, y, x + col.width, y + step};
            x += col.width;
            if (at.right <= 0 || at.left >= r.right)
                continue;
            auto t = cell(w, c, i, k);
            if (!get(h) || i >= count(c) || k >= int(c.columns.size()))
                return;
            SaveDC(d);
            IntersectClipRect(d, at.left, at.top, at.right, at.bottom);
            RECT in = at;
            if (!k && checks(c)) {
                int cx = at.left + 2, cy = y + (step - 13) / 2;
                RECT mark{cx, cy, cx + 13, cy + 13};
                outline(d, mark, 0x404040);
                if ((s & LVIS_STATEIMAGEMASK) == INDEXTOSTATEIMAGEMASK(2)) {
                    MoveToEx(d, cx + 3, cy + 6, nullptr);
                    LineTo(d, cx + 5, cy + 8);
                    LineTo(d, cx + 10, cy + 3);
                }
                in.left += box;
            }
            bool lit = chosen && (whole || !k);
            if (!lit && c.under != CLR_DEFAULT && c.under != CLR_NONE && c.under != ground)
                fill(d, in, c.under);
            if (lit) {
                RECT under = in;
                if (!whole)
                    under.right = std::min(int(under.right), int(under.left) + measured(w->control->font, t) + 2 * pad);
                fill(d, under, back);
            }
            SetTextColor(d, front(lit));
            in = {in.left + (k ? pad : 2), in.top, in.right - pad, in.bottom};
            if (in.right > in.left)
                DrawTextW(d, t.c_str(), -1, &in, DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS | align(k ? col.fmt : 0));
            RestoreDC(d, -1);
        }
        if (mine && i == c.focus && x > 0) {
            RECT ring{std::max(0, -c.left + (checks(c) ? box : 0)), y, std::min(int(r.right), x), y + step};
            DrawFocusRect(d, &ring);
        }
    }
    if (c.ex & LVS_EX_GRIDLINES) {
        const COLORREF line = 0xe0e0e0;
        for (int y = head + step - 1; y < r.bottom; y += step)
            fill(d, {0, y, r.right, y + 1}, line);
        int x = -c.left;
        for (int k : c.order) {
            x += c.columns[size_t(k)].width;
            fill(d, {x - 1, head, x, r.bottom}, line);
        }
    }
    if (w->style & WS_BORDER)
        outline(d, r, 0x808080);
}
LVHITTESTINFO hit(const Ref &w, const TableState &c, POINT p) {
    LVHITTESTINFO t{p, LVHT_NOWHERE, -1, -1, 0};
    int y = p.y - headerHeight(w, c), i = c.top + y / rowHeight(c);
    if (y < 0 || !inside(client(w->id), p.x, p.y) || i >= count(c))
        return t;
    for (int k : c.order) {
        int x = columnLeft(c, k);
        if (p.x < x || p.x >= x + c.columns[size_t(k)].width)
            continue;
        bool mark = !k && checks(c) && p.x < x + box;
        t = {p, UINT(mark ? LVHT_ONITEMSTATEICON : LVHT_ONITEMLABEL), i, k, 0};
        break;
    }
    return t;
}
} // namespace
LRESULT headerProc(HWND h, UINT m, WPARAM a, LPARAM b, Control &control, HDC d) {
    auto w = get(h), p = get(w->parent);
    auto c = p && p->control ? p->control->table : nullptr;
    if (!c)
        return m == WM_NCCREATE ? TRUE : DefWindowProcW(h, m, a, b);
    if (m == WM_NCCREATE)
        return TRUE;
    // The whole header's width is there; the list moves it to the left
    auto edge = [&](int x) {
        int at = 0, found = -1;
        for (int k : c->order) {
            at += c->columns[size_t(k)].width;
            if (x >= at - 4 && x <= at + 4)
                found = k;
        }
        return found;
    };
    if (d) {
        auto r = client(h);
        fill(d, r, GetSysColor(COLOR_BTNFACE));
        if (p->control->font)
            SelectObject(d, p->control->font);
        int x = 0;
        for (int k : c->order) {
            auto &col = c->columns[size_t(k)];
            RECT at{x, 0, x + col.width, r.bottom};
            x += col.width;
            if (at.right <= at.left)
                continue;
            bevel(d, at, false);
            at = {at.left + pad, at.top, at.right - pad, at.bottom};
            if (at.right > at.left)
                DrawTextW(d, col.text.c_str(), -1, &at, DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX | DT_END_ELLIPSIS | align(k ? col.fmt : 0));
        }
        if (x < r.right)
            bevel(d, {x, 0, r.right + 2, r.bottom}, false);
        return 0;
    }
    int x = SHORT(LOWORD(b));
    const int which = int(a);
    const bool known = which >= 0 && which < int(c->columns.size());
    switch (m) {
    case WM_GETFONT:
        return LRESULT(p->control->font);
    case HDM_GETITEMCOUNT:
        return LRESULT(c->columns.size());
    case HDM_GETITEMRECT:
        if (!known || !b)
            return FALSE;
        x = columnLeft(*c, which) + c->left;
        *reinterpret_cast<RECT *>(b) = {x, 0, x + c->columns[size_t(which)].width, client(h).bottom};
        return TRUE;
    case HDM_GETITEMW: {
        auto t = reinterpret_cast<HDITEMW *>(b);
        if (!known || !t)
            return FALSE;
        auto &col = c->columns[size_t(which)];
        if (t->mask & HDI_WIDTH)
            t->cxy = col.width;
        if (t->mask & HDI_FORMAT)
            t->fmt = col.fmt & LVCFMT_JUSTIFYMASK;
        if ((t->mask & HDI_TEXT) && t->pszText && t->cchTextMax > 0)
            t->pszText[col.text.copy(t->pszText, size_t(t->cchTextMax) - 1)] = 0;
        return TRUE;
    }
    case WM_SETCURSOR: {
        POINT at{};
        GetCursorPos(&at);
        ScreenToClient(h, &at);
        SetCursor(LoadCursorW(nullptr, c->drag >= 0 || edge(int(at.x)) >= 0 ? IDC_SIZEWE : IDC_ARROW));
        return TRUE;
    }
    case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK:
        c->drag = edge(x);
        c->plain = c->drag < 0;
        c->dragAt = x;
        if (c->drag >= 0)
            c->dragWidth = c->columns[size_t(c->drag)].width;
        SetCapture(h);
        return 0;
    case WM_MOUSEMOVE:
        if (c->drag >= 0 && c->drag < int(c->columns.size()) && GetCapture() == h) {
            c->columns[size_t(c->drag)].width = std::max(0, c->dragWidth + x - c->dragAt);
            layout(p, *c);
            redraw(h);
        }
        return 0;
    case WM_LBUTTONUP: {
        bool click = c->plain && GetCapture() == h && inside(client(h), x, SHORT(HIWORD(b)));
        c->drag = -1;
        c->plain = false;
        if (GetCapture() == h)
            ReleaseCapture();
        if (!click || (p->style & LVS_NOSORTHEADER))
            return 0;
        int at = 0;
        for (int k : c->order) {
            at += c->columns[size_t(k)].width;
            if (x < at) {
                NMLISTVIEW n{};
                n.iItem = -1;
                n.iSubItem = k;
                tell(p, n.hdr, LVN_COLUMNCLICK);
                break;
            }
        }
        return 0;
    }
    case WM_CAPTURECHANGED:
        c->drag = -1;
        c->plain = false;
        return 0;
    case WM_SETFONT:
        return 0;
    }
    (void)control;
    return DefWindowProcW(h, m, a, b);
}
LRESULT tableProc(HWND h, UINT m, WPARAM a, LPARAM b, Control &control, HDC d) {
    auto w = get(h);
    if (m == WM_NCCREATE) {
        control.table = std::make_shared<TableState>();
        if ((w->style & LVS_TYPEMASK) != LVS_REPORT && (w->style & LVS_TYPEMASK) != LVS_LIST)
            missing("list view with large or small icons");
        w->style &= ~DWORD(WS_VSCROLL | WS_HSCROLL); // it shows them itself, when there is something to scroll
        return TRUE;
    }
    auto keep = control.table;
    auto &c = *keep;
    if (d) {
        paintTable(w, c, d);
        return 0;
    }
    const int n = count(c), i = int(a);
    const bool virtualRows = w->style & LVS_OWNERDATA;
    auto valid = [&](int k) { return k >= 0 && k < n; };
    auto item = reinterpret_cast<LVITEMW *>(b);
    auto column = reinterpret_cast<LVCOLUMNW *>(b);
    auto read = [&](int row, LVITEMW &t) {
        if (t.mask & LVIF_TEXT) {
            auto s = cell(w, c, row, t.iSubItem);
            if (t.pszText && t.cchTextMax > 0)
                t.pszText[s.copy(t.pszText, size_t(t.cchTextMax) - 1)] = 0;
        }
        if (t.mask & LVIF_STATE)
            t.state = state(c, row) & t.stateMask;
        if (t.mask & LVIF_PARAM)
            t.lParam = data(c, row);
    };
    auto write = [&](int row, int k, LPWSTR s) {
        if (virtualRows || !valid(row) || k < 0 || k >= std::max(1, int(c.columns.size())))
            return FALSE;
        auto &cells = c.rows[size_t(row)].cells;
        if (int(cells.size()) <= k)
            cells.resize(size_t(k) + 1, asked);
        cells[size_t(k)] = s == LPSTR_TEXTCALLBACKW ? asked : s ? std::wstring(s) : std::wstring();
        RECT r = client(h);
        r.top = headerHeight(w, c) + (row - c.top) * rowHeight(c);
        r.bottom = r.top + rowHeight(c);
        if (row >= c.top)
            InvalidateRect(h, &r, FALSE);
        return TRUE;
    };
    switch (m) {
    case WM_CREATE:
        c.header = CreateWindowExW(0, WC_HEADERW, L"", WS_CHILD | (headless(w) ? 0 : WS_VISIBLE), 0, 0, 0,
                                   0, h, nullptr, nullptr, nullptr);
        if ((w->style & LVS_TYPEMASK) == LVS_LIST) {
            c.columns.push_back({L"", std::max(1, int(client(h).right)), 0});
            c.order.push_back(0);
        }
        [[fallthrough]];
    case WM_SETFONT: {
        auto dc = CreateCompatibleDC(nullptr);
        auto old = control.font ? SelectObject(dc, control.font) : nullptr;
        TEXTMETRICW t{};
        if (GetTextMetricsW(dc, &t))
            c.text = std::max(1, int(t.tmHeight));
        if (old)
            SelectObject(dc, old);
        DeleteDC(dc);
        layout(w, c);
        return 0;
    }
    case WM_SIZE:
        if ((w->style & LVS_TYPEMASK) == LVS_LIST && !c.columns.empty())
            c.columns[0].width = std::max(1, int(client(h).right));
        layout(w, c);
        if (c.shown >= 0 && page(w, c) > 0)
            reveal(w, c, std::min(c.shown, std::max(0, n - 1)));
        return 0;
    case WM_SETREDRAW: {
        auto r = DefWindowProcW(h, m, a, b);
        if (a)
            layout(w, c);
        return r;
    }
    case WM_GETDLGCODE:
        return DLGC_WANTARROWS | DLGC_WANTCHARS;
    case WM_SETFOCUS: case WM_KILLFOCUS:
        redraw(h);
        tell(w, m == WM_SETFOCUS ? NM_SETFOCUS : NM_KILLFOCUS);
        return 0;
    // ---- columns
    case LVM_INSERTCOLUMNW: {
        if (!column || i < 0)
            return -1;
        int at = std::min(i, int(c.columns.size()));
        TableState::Column k{L"", 10, 0};
        if ((column->mask & LVCF_TEXT) && column->pszText)
            k.text = column->pszText;
        if (column->mask & LVCF_WIDTH)
            k.width = std::max(0, column->cx);
        if (column->mask & LVCF_FMT)
            k.fmt = column->fmt;
        for (auto &o : c.order)
            o += o >= at;
        c.order.insert(c.order.begin() + at, at);
        c.columns.insert(c.columns.begin() + at, k);
        for (auto &row : c.rows)
            if (at && at < int(row.cells.size()))
                row.cells.insert(row.cells.begin() + at, L"");
        layout(w, c);
        return at;
    }
    case LVM_SETCOLUMNW:
        if (!column || i < 0 || i >= int(c.columns.size()))
            return FALSE;
        if ((column->mask & LVCF_TEXT) && column->pszText)
            c.columns[size_t(i)].text = column->pszText;
        if (column->mask & LVCF_WIDTH)
            c.columns[size_t(i)].width = std::max(0, column->cx);
        if (column->mask & LVCF_FMT)
            c.columns[size_t(i)].fmt = column->fmt;
        layout(w, c);
        redraw(c.header);
        return TRUE;
    case LVM_GETCOLUMNW: {
        if (!column || i < 0 || i >= int(c.columns.size()))
            return FALSE;
        auto &k = c.columns[size_t(i)];
        if ((column->mask & LVCF_TEXT) && column->pszText && column->cchTextMax > 0)
            lstrcpynW(column->pszText, k.text.c_str(), column->cchTextMax);
        if (column->mask & LVCF_WIDTH)
            column->cx = k.width;
        if (column->mask & LVCF_FMT)
            column->fmt = k.fmt;
        if (column->mask & LVCF_SUBITEM)
            column->iSubItem = i;
        if (column->mask & LVCF_ORDER)
            column->iOrder = int(std::find(c.order.begin(), c.order.end(), i) - c.order.begin());
        return TRUE;
    }
    case LVM_DELETECOLUMN:
        if (i < 0 || i >= int(c.columns.size()))
            return FALSE;
        c.columns.erase(c.columns.begin() + i);
        c.order.erase(std::find(c.order.begin(), c.order.end(), i));
        for (auto &o : c.order)
            o -= o > i;
        for (auto &row : c.rows)
            if (i < int(row.cells.size()))
                row.cells.erase(row.cells.begin() + i);
        layout(w, c);
        redraw(c.header);
        return TRUE;
    case LVM_GETCOLUMNWIDTH:
        return i < 0 || i >= int(c.columns.size()) ? 0 : c.columns[size_t(i)].width;
    case LVM_SETCOLUMNWIDTH: {
        if (i < 0 || i >= int(c.columns.size()))
            return FALSE;
        int width = SHORT(LOWORD(b));
        if (width < 0) {
            int most = width == LVSCW_AUTOSIZE_USEHEADER ? measured(control.font, c.columns[size_t(i)].text) : 0;
            for (int k = 0; !virtualRows && k < n; ++k)
                most = std::max(most, measured(control.font, cell(w, c, k, i)) + (i || !checks(c) ? 0 : box));
            width = most + 2 * pad;
        }
        c.columns[size_t(i)].width = width;
        layout(w, c);
        redraw(c.header);
        return TRUE;
    }
    case LVM_SETCOLUMNORDERARRAY: {
        if (!b || i != int(c.columns.size()))
            return FALSE;
        std::vector<int> o(reinterpret_cast<int *>(b), reinterpret_cast<int *>(b) + i);
        auto sorted = o;
        std::sort(sorted.begin(), sorted.end());
        for (int k = 0; k < i; ++k)
            if (sorted[size_t(k)] != k)
                return FALSE;
        c.order = o;
        redraw(h);
        return TRUE;
    }
    case LVM_GETCOLUMNORDERARRAY:
        if (!b || i > int(c.order.size()))
            return FALSE;
        std::copy(c.order.begin(), c.order.begin() + i, reinterpret_cast<int *>(b));
        return TRUE;
    case LVM_GETHEADER:
        return LRESULT(c.header);
    case LVM_SETEXTENDEDLISTVIEWSTYLE: {
        auto old = c.ex, mask = a ? DWORD(a) : ~0u;
        c.ex = (old & ~mask) | (DWORD(b) & mask);
        if (checks(c) && !(old & LVS_EX_CHECKBOXES))
            for (auto &s : c.states)
                s = (s & ~UINT(LVIS_STATEIMAGEMASK)) | INDEXTOSTATEIMAGEMASK(1);
        redraw(h);
        return LRESULT(old);
    }
    case LVM_GETEXTENDEDLISTVIEWSTYLE:
        return LRESULT(c.ex);
    case LVM_SETBKCOLOR: c.back = COLORREF(b); redraw(h); return TRUE;
    case LVM_SETTEXTBKCOLOR: c.under = COLORREF(b); redraw(h); return TRUE;
    case LVM_SETTEXTCOLOR: c.ink = COLORREF(b); redraw(h); return TRUE;
    // ---- rows
    case LVM_GETITEMCOUNT:
        return n;
    case LVM_SORTITEMS: { // by the program's own order of the rows' lParam
        auto f = PFNLVCOMPARE(b);
        if (!f || virtualRows)
            return FALSE;
        std::vector<int> by(static_cast<size_t>(n));
        for (int k = 0; k < n; ++k)
            by[size_t(k)] = k;
        std::stable_sort(by.begin(), by.end(), [&](int x, int y) { return f(c.rows[size_t(x)].data, c.rows[size_t(y)].data, LPARAM(a)) < 0; });
        std::vector<TableState::Row> rows;
        std::vector<UINT> states;
        int focus = -1;
        for (int k : by) {
            if (k == c.focus)
                focus = int(rows.size());
            rows.push_back(std::move(c.rows[size_t(k)]));
            states.push_back(c.states[size_t(k)]);
        }
        c.rows = std::move(rows);
        c.states = std::move(states);
        c.focus = focus;
        redraw(h);
        return TRUE;
    }
    case LVM_SETITEMCOUNT:
        if (!virtualRows) { // only a hint how many are to come
            if (i > 0)
                c.rows.reserve(size_t(i));
            return TRUE;
        }
        c.states.resize(size_t(std::max(0, i)));
        if (c.focus >= i)
            c.focus = -1;
        layout(w, c);
        return TRUE;
    case LVM_INSERTITEMW: {
        if (!item || virtualRows || item->iItem < 0 || item->iSubItem)
            return -1;
        int at = std::min(item->iItem, n);
        c.rows.insert(c.rows.begin() + at, {{L""}, item->mask & LVIF_PARAM ? item->lParam : 0});
        c.states.insert(c.states.begin() + at, 0u);
        if (c.focus >= at)
            ++c.focus;
        if (item->mask & LVIF_TEXT) {
            if (item->pszText == LPSTR_TEXTCALLBACKW)
                c.rows[size_t(at)].cells[0] = asked;
            else if (item->pszText)
                c.rows[size_t(at)].cells[0] = item->pszText;
        }
        layout(w, c);
        NMLISTVIEW t{};
        t.iItem = at;
        t.lParam = data(c, at);
        tell(w, t.hdr, LVN_INSERTITEM);
        if (!get(h))
            return -1;
        if (checks(c))
            put(w, c, at, LVIS_STATEIMAGEMASK, INDEXTOSTATEIMAGEMASK(1));
        if (get(h) && (item->mask & LVIF_STATE))
            set(w, c, at, item->stateMask, item->state);
        return get(h) ? at : -1;
    }
    case LVM_DELETEITEM: {
        if (!valid(i))
            return FALSE;
        NMLISTVIEW t{};
        t.iItem = i;
        t.lParam = data(c, i);
        tell(w, t.hdr, LVN_DELETEITEM);
        if (!get(h) || i >= count(c))
            return FALSE;
        if (!virtualRows)
            c.rows.erase(c.rows.begin() + i);
        c.states.erase(c.states.begin() + i);
        if (c.focus == i)
            c.focus = -1;
        else if (c.focus > i)
            --c.focus;
        layout(w, c);
        return TRUE;
    }
    case LVM_DELETEALLITEMS: {
        NMLISTVIEW t{};
        t.iItem = -1;
        if (n && !tell(w, t.hdr, LVN_DELETEALLITEMS) && !virtualRows) // TRUE: no word about each row
            for (int k = count(c); get(h) && k-- > 0;) {
                t.iItem = k;
                t.lParam = data(c, k);
                tell(w, t.hdr, LVN_DELETEITEM);
            }
        if (!get(h))
            return FALSE;
        c.rows.clear();
        c.states.clear();
        c.focus = c.shown = -1;
        c.top = c.anchor = 0;
        layout(w, c);
        return TRUE;
    }
    case LVM_GETITEMW: {
        if (!item || !valid(item->iItem))
            return FALSE;
        read(item->iItem, *item);
        return TRUE;
    }
    case LVM_SETITEMW:
        if (!item || !valid(item->iItem))
            return FALSE;
        if ((item->mask & LVIF_TEXT) && !write(item->iItem, item->iSubItem, item->pszText))
            return FALSE;
        if ((item->mask & LVIF_PARAM) && !virtualRows)
            c.rows[size_t(item->iItem)].data = item->lParam;
        if (item->mask & LVIF_STATE)
            set(w, c, item->iItem, item->stateMask, item->state);
        return TRUE;
    case LVM_GETITEMTEXTW: {
        if (!item || !item->pszText || item->cchTextMax <= 0)
            return 0;
        item->pszText[0] = 0;
        if (!valid(i))
            return 0;
        auto s = cell(w, c, i, item->iSubItem);
        auto k = s.copy(item->pszText, size_t(item->cchTextMax) - 1);
        item->pszText[k] = 0;
        return LRESULT(k);
    }
    case LVM_SETITEMTEXTW:
        return item && write(i, item->iSubItem, item->pszText);
    case LVM_SETITEMSTATE:
        if (!item || (i != -1 && !valid(i)))
            return FALSE;
        if (i >= 0)
            return set(w, c, i, item->stateMask, item->state);
        if (virtualRows && n && !(item->state & item->stateMask)) { // all at once: one word about row -1
            bool any = false;
            for (auto &s : c.states) {
                any |= (s & item->stateMask) != 0;
                s &= ~item->stateMask;
            }
            if (item->stateMask & LVIS_FOCUSED)
                c.focus = -1;
            redraw(h);
            if (any) {
                NMLISTVIEW t{};
                t.iItem = -1;
                t.uOldState = item->stateMask;
                t.uChanged = LVIF_STATE;
                tell(w, t.hdr, LVN_ITEMCHANGED);
            }
            return TRUE;
        }
        for (int k = 0; k < count(c) && get(h); ++k)
            put(w, c, k, item->stateMask, item->state);
        return TRUE;
    case LVM_GETITEMSTATE:
        return valid(i) ? LRESULT(state(c, i) & UINT(b)) : 0;
    case LVM_GETSELECTEDCOUNT:
        return std::count_if(c.states.begin(), c.states.end(), [](UINT s) { return s & LVIS_SELECTED; });
    case LVM_GETNEXTITEM: {
        auto want = UINT(LOWORD(b));
        if (want & ~UINT(LVNI_FOCUSED | LVNI_SELECTED))
            missing("LVM_GETNEXTITEM direction");
        if (want & LVNI_FOCUSED)
            return c.focus > i && valid(c.focus) && (!(want & LVNI_SELECTED) || (c.states[size_t(c.focus)] & LVIS_SELECTED)) ? c.focus : -1;
        for (int k = std::max(-1, i) + 1; k < n; ++k)
            if (!(want & LVNI_SELECTED) || (c.states[size_t(k)] & LVIS_SELECTED))
                return k;
        return -1;
    }
    // ---- where
    case LVM_GETTOPINDEX:
        return c.top;
    case LVM_GETCOUNTPERPAGE:
        return page(w, c);
    case LVM_ENSUREVISIBLE:
        if (!valid(i))
            return FALSE;
        reveal(w, c, i);
        return TRUE;
    case LVM_SCROLL: // pixels both ways; down by whole rows
        c.top += int(b) / rowHeight(c);
        c.left += int(a);
        layout(w, c); // keeps them inside
        return TRUE;
    case LVM_REDRAWITEMS:
        redraw(h);
        return TRUE;
    case LVM_GETITEMRECT: {
        auto r = reinterpret_cast<RECT *>(b);
        if (!r || !valid(i))
            return FALSE;
        auto part = r->left;
        int y = headerHeight(w, c) + (i - c.top) * rowHeight(c), x = columnLeft(c, 0) + (checks(c) ? box : 0);
        *r = {part == LVIR_BOUNDS ? -c.left : x, y, -c.left + total(c), y + rowHeight(c)};
        if (part == LVIR_ICON)
            r->right = r->left;
        else if (part == LVIR_LABEL && !c.columns.empty())
            r->right = columnLeft(c, 0) + c.columns[0].width;
        return TRUE;
    }
    case LVM_HITTEST: case LVM_SUBITEMHITTEST: {
        auto t = reinterpret_cast<LVHITTESTINFO *>(b);
        if (!t)
            return -1;
        *t = hit(w, c, t->pt);
        return t->iItem;
    }
    case WM_VSCROLL: case WM_HSCROLL: {
        bool v = m == WM_VSCROLL;
        auto &s = w->bars[v];
        int &pos = v ? c.top : c.left, line = v ? 1 : 16, seen = int(s.nPage);
        switch (LOWORD(a)) {
        case SB_LINEUP: pos -= line; break;
        case SB_LINEDOWN: pos += line; break;
        case SB_PAGEUP: pos -= seen; break;
        case SB_PAGEDOWN: pos += seen; break;
        case SB_TOP: pos = 0; break;
        case SB_BOTTOM: pos = INT_MAX; break;
        case SB_THUMBTRACK: case SB_THUMBPOSITION:
            pos = w->thumbDrag && w->scrollAxis == int(v) ? s.nTrackPos : HIWORD(a);
            break;
        }
        layout(w, c);
        return 0;
    }
    case WM_MOUSEWHEEL:
        c.wheel += SHORT(HIWORD(a));
        c.top -= 3 * (c.wheel / 120);
        c.wheel %= 120;
        layout(w, c);
        return 0;
    // ---- by hand
    case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK: case WM_RBUTTONDOWN: {
        if (!IsWindowEnabled(h))
            return 0;
        SetFocus(h);
        if (!get(h))
            return 0;
        POINT p{SHORT(LOWORD(b)), SHORT(HIWORD(b))};
        auto t = hit(w, c, p);
        c.plain = m != WM_RBUTTONDOWN;
        if (t.flags & LVHT_ONITEMSTATEICON) {
            if (m != WM_RBUTTONDOWN)
                toggle(w, c, t.iItem);
        } else if (t.iItem >= 0 && (!t.iSubItem || (c.ex & LVS_EX_FULLROWSELECT)))
            choose(w, c, t.iItem, a & MK_CONTROL, a & MK_SHIFT);
        else if (!(a & (MK_CONTROL | MK_SHIFT)))
            clear(w, c, -1);
        if (!get(h))
            return 0;
        if (m == WM_LBUTTONDBLCLK || m == WM_RBUTTONDOWN) {
            NMITEMACTIVATE e{};
            e.iItem = t.iItem;
            e.iSubItem = t.iSubItem;
            e.ptAction = p;
            tell(w, e.hdr, m == WM_RBUTTONDOWN ? NM_RCLICK : NM_DBLCLK);
            if (m == WM_LBUTTONDBLCLK && t.iItem >= 0 && get(h))
                tell(w, e.hdr, UINT(LVN_ITEMACTIVATE));
        }
        return 0;
    }
    case WM_LBUTTONUP: {
        if (!c.plain)
            return 0;
        c.plain = false;
        POINT p{SHORT(LOWORD(b)), SHORT(HIWORD(b))};
        auto t = hit(w, c, p);
        NMITEMACTIVATE e{};
        e.iItem = !t.iSubItem || (c.ex & LVS_EX_FULLROWSELECT) ? t.iItem : -1;
        e.iSubItem = t.iSubItem;
        e.ptAction = p;
        tell(w, e.hdr, NM_CLICK);
        return 0;
    }
    case WM_KEYDOWN: {
        if (!IsWindowEnabled(h))
            return 0;
        bool shift = GetKeyState(VK_SHIFT) < 0, ctrl = GetKeyState(VK_CONTROL) < 0;
        int to = c.focus, seen = std::max(1, page(w, c));
        NMLVKEYDOWN down{{}, WORD(a), 0};
        tell(w, down.hdr, UINT(LVN_KEYDOWN));
        if (!get(h))
            return 0;
        switch (a) {
        case VK_RETURN:
            tell(w, NM_RETURN);
            if (get(h) && valid(c.focus)) {
                NMITEMACTIVATE e{};
                e.iItem = c.focus;
                tell(w, e.hdr, UINT(LVN_ITEMACTIVATE));
            }
            return 0;
        case VK_SPACE:
            if (checks(c) && valid(c.focus))
                toggle(w, c, c.focus);
            else if (valid(c.focus))
                choose(w, c, c.focus, ctrl, shift);
            return 0;
        case VK_LEFT: case VK_RIGHT:
            SendMessageW(h, WM_HSCROLL, a == VK_LEFT ? SB_LINELEFT : SB_LINERIGHT, 0);
            return 0;
        case VK_UP: --to; break;
        case VK_DOWN: ++to; break;
        case VK_PRIOR: to -= seen; break;
        case VK_NEXT: to += seen; break;
        case VK_HOME: to = 0; break;
        case VK_END: to = n - 1; break;
        default: return 0;
        }
        if (n)
            choose(w, c, std::clamp(to, 0, n - 1), false, shift);
        return 0;
    }
    case WM_CHAR: {
        if (a <= 32 || virtualRows)
            return 0;
        for (int k = 1; k <= n; ++k) {
            int at = (std::max(0, c.focus) + (c.focus < 0 ? k - 1 : k)) % n;
            auto s = cell(w, c, at, 0);
            if (!s.empty() && std::towlower(wint_t(s[0])) == std::towlower(wint_t(a))) {
                choose(w, c, at, false, false);
                break;
            }
        }
        return 0;
    }
    }
    return DefWindowProcW(h, m, a, b);
}
} // namespace yours
