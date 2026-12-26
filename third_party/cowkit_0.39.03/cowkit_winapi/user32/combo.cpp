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
// The COMBOBOX control, CBS_DROPDOWNLIST (W6, CowKit 0.38.04).  The list is a small window of
// its own (since 0.38.08), as the menus are, with a message loop of its own while it is open.
#include "controls.h"
#include <climits>
#include <cwctype>
namespace yours {
struct ComboState {
    struct Item { std::wstring text; LONG_PTR data{}; };
    std::vector<Item> items;
    int selected{-1}, height{16}, list{}, wheel{};
    bool open{}, stop{};
};
namespace {
constexpr UINT openLater = WM_APP + 0x3e17; // CB_SHOWDROPDOWN does not wait in Windows: ours opens a message later
int closed(const ComboState &c) { return c.height + 8; }
void arrow(HDC d, RECT r, COLORREF ink) {
    int x = (r.left + r.right) / 2, y = (r.top + r.bottom) / 2 - 1;
    for (int k = 0; k < 4; ++k)
        fill(d, {x - 3 + k, y + k, x + 4 - k, y + k + 1}, ink);
}
void measure(HFONT font, ComboState &c) {
    auto d = CreateCompatibleDC(nullptr);
    auto old = font ? SelectObject(d, font) : nullptr;
    TEXTMETRICW t{};
    if (GetTextMetricsW(d, &t))
        c.height = std::max(1, int(t.tmHeight));
    if (old)
        SelectObject(d, old);
    DeleteDC(d);
}
bool starts(const std::wstring &s, const std::wstring &key, bool whole) {
    return (whole ? s.size() == key.size() : s.size() >= key.size()) &&
           std::equal(key.begin(), key.end(), s.begin(),
                      [](wchar_t x, wchar_t y) { return std::towlower(wint_t(x)) == std::towlower(wint_t(y)); });
}
int find(const ComboState &c, int after, const std::wstring &key, bool whole) {
    int n = int(c.items.size());
    if (after < -1 || after >= n)
        after = -1;
    for (int k = 1; k <= n; ++k)
        if (int i = (after + k) % n; starts(c.items[size_t(i)].text, key, whole))
            return i;
    return CB_ERR;
}
// ---- the open list
struct Drop {
    RECT box;
    int row, page, top, hot;
};
RECT track(const Drop &p, int n) { // the thumb
    int length = int(p.box.bottom - p.box.top) - 2, size = std::max(12, length * p.page / std::max(1, n));
    int y = int(p.box.top) + 1 + (length - size) * p.top / std::max(1, n - p.page);
    return {p.box.right - barWidth, y, p.box.right - 1, y + size};
}
void paintDrop(HWND h, HDC d, HFONT font, const ComboState &c, Drop p) {
    p.box = {0, 0, p.box.right - p.box.left, p.box.bottom - p.box.top}; // in its own window
    int n = int(c.items.size());
    auto old = font ? SelectObject(d, font) : nullptr;
    SetBkMode(d, TRANSPARENT);
    COLORREF ink{};
    auto brush = listColours(h, h, d, ink);
    if (!get(h))
        return;
    FillRect(d, &p.box, brush);
    outline(d, p.box, GetSysColor(COLOR_BTNSHADOW));
    int right = p.box.right - 1;
    if (n > p.page) {
        right -= barWidth - 1;
        fill(d, {right, p.box.top + 1, p.box.right - 1, p.box.bottom - 1}, 0xe8e8e8);
        bevel(d, track(p, n), false);
    }
    SaveDC(d);
    IntersectClipRect(d, p.box.left + 1, p.box.top + 1, right, p.box.bottom - 1);
    for (int i = 0; i < p.page && p.top + i < n; ++i) {
        RECT r{p.box.left + 1, p.box.top + 1 + i * p.row, right, p.box.top + 1 + (i + 1) * p.row};
        bool hot = p.top + i == p.hot;
        if (hot)
            fill(d, r, GetSysColor(COLOR_HIGHLIGHT));
        SetTextColor(d, hot ? GetSysColor(COLOR_HIGHLIGHTTEXT) : ink);
        r.left += 3;
        DrawTextW(d, c.items[size_t(p.top + i)].text.c_str(), -1, &r, DT_NOPREFIX | DT_SINGLELINE | DT_VCENTER);
    }
    RestoreDC(d, -1);
    if (old)
        SelectObject(d, old);
}
void drop(const Ref &w, ComboState &c) {
    auto h = w->id;
    if (c.open || !IsWindowEnabled(h) || !IsWindowVisible(h))
        return;
    auto alive = [&] { return get(h) && !w->dying; };
    c.open = true;
    c.stop = false;
    redraw(h);
    notify(h, CBN_DROPDOWN); // the program may fill the list only now
    if (!alive())
        return;
    auto root = GetAncestor(h, GA_ROOT);
    auto all = platform::workArea(root), at = client(h);
    MapWindowPoints(h, HWND_DESKTOP, reinterpret_cast<POINT *>(&at), 2);
    auto count = [&] { return int(c.items.size()); };
    Drop p{};
    p.row = c.height + 2;
    int rows = std::clamp(count(), 1, std::max(1, (c.list - 2) / p.row));
    int below = int(all.bottom - at.bottom - 2) / p.row, above = int(at.top - all.top - 2) / p.row;
    bool up = below < rows && above > below;
    p.page = std::clamp(rows, 1, std::max(1, up ? above : below));
    int tall = p.page * p.row + 2;
    p.box = {at.left, up ? at.top - tall : at.bottom, at.right, up ? at.top : at.bottom + tall};
    p.hot = c.selected;
    auto show = [&](int i) {
        p.hot = std::clamp(i, 0, std::max(0, count() - 1));
        p.top = std::clamp(p.top, p.hot - p.page + 1, p.hot);
    };
    if (p.hot >= 0)
        show(p.hot);
    const int was = c.selected;
    int told = was; // what CBN_SELCHANGE was last about
    auto before = GetCapture();
    SetCapture(root);
    Drop drawn = p;
    bool chosen = false, over = false, thumb = false;
    int grip = 0;
    auto window = openPopup(root, p.box, [&](HWND, HDC d) { paintDrop(h, d, w->control->font, c, p); });
    while (!c.stop && alive() && get(root) && GetCapture() == root) {
        p.top = std::clamp(p.top, 0, std::max(0, count() - p.page));
        if (p.top != drawn.top || p.hot != drawn.hot) {
            redraw(window);
            drawn = p;
        }
        MSG msg{};
        int rc = GetMessageW(&msg, nullptr, 0, 0);
        if (!rc)
            PostQuitMessage(int(msg.wParam));
        if (rc <= 0 || !alive())
            break;
        auto step = [&](int i) {
            if (!count())
                return;
            show(i);
            if (c.selected != p.hot) {
                told = c.selected = p.hot;
                redraw(h);
                notify(h, CBN_SELCHANGE);
            }
        };
        UINT u = msg.message;
        if (u == WM_KEYDOWN || u == WM_SYSKEYDOWN) {
            auto k = msg.wParam;
            if (k == VK_ESCAPE)
                break;
            if (k == VK_RETURN || k == VK_TAB || k == VK_F4 || (u == WM_SYSKEYDOWN && (k == VK_UP || k == VK_DOWN))) {
                chosen = p.hot >= 0 && p.hot < count();
                break;
            }
            if (k == VK_UP) step(p.hot - 1);
            else if (k == VK_DOWN) step(p.hot + 1);
            else if (k == VK_PRIOR) step(p.hot - p.page);
            else if (k == VK_NEXT) step(p.hot + p.page);
            else if (k == VK_HOME) step(0);
            else if (k == VK_END) step(count() - 1);
            else TranslateMessage(&msg);
        } else if (u == WM_KEYUP || u == WM_SYSKEYUP) {
        } else if (u == WM_CHAR) {
            if (int i = find(c, p.hot, std::wstring(1, wchar_t(msg.wParam)), false); i >= 0)
                step(i);
        } else if (u == WM_MOUSEWHEEL) {
            c.wheel += SHORT(HIWORD(msg.wParam));
            p.top -= 3 * (c.wheel / 120);
            c.wheel %= 120;
        } else if (u == WM_MOUSEMOVE || u == WM_LBUTTONDOWN || u == WM_LBUTTONUP) {
            POINT q{SHORT(LOWORD(msg.lParam)), SHORT(HIWORD(msg.lParam))};
            ClientToScreen(msg.hwnd, &q);
            int n = count();
            auto t = track(p, n);
            bool in = inside(p.box, q.x, q.y), bar = in && n > p.page && q.x >= t.left;
            if (thumb) {
                int free = int(p.box.bottom - p.box.top) - 2 - int(t.bottom - t.top);
                if (free > 0)
                    p.top = ((q.y - grip - int(p.box.top) - 1) * (n - p.page) + free / 2) / free;
                if (u == WM_LBUTTONUP)
                    thumb = false;
            } else if (bar) {
                over = true;
                if (u == WM_LBUTTONDOWN) {
                    thumb = inside(t, q.x, q.y);
                    grip = q.y - int(t.top);
                    if (!thumb)
                        p.top += q.y < t.top ? -p.page : p.page;
                }
            } else if (in) {
                over = true;
                int i = p.top + std::clamp((q.y - int(p.box.top) - 1) / p.row, 0, p.page - 1);
                if (i < n) {
                    p.hot = i;
                    if (u == WM_LBUTTONUP) {
                        chosen = true;
                        break;
                    }
                }
            } else if (u == WM_LBUTTONDOWN || (u == WM_LBUTTONUP && over && !inside(at, q.x, q.y)))
                break; // a click beside it; or the button let go beside it, once the pointer has been in it
        } else if (u == WM_CANCELMODE || u == WM_CAPTURECHANGED)
            break;
        else
            DispatchMessageW(&msg);
    }
    c.open = false;
    if (get(window))
        DestroyWindow(window);
    if (get(root)) {
        if (GetCapture() == root) {
            if (before && get(before))
                SetCapture(before);
            else
                ReleaseCapture();
        }
    }
    if (!alive())
        return;
    if (chosen && p.hot < count())
        c.selected = p.hot;
    else if (c.selected != was && was < count())
        c.selected = was; // Esc: as it was
    redraw(h);
    int now = c.selected;
    notify(h, chosen ? CBN_SELENDOK : CBN_SELENDCANCEL);
    if (alive())
        notify(h, CBN_CLOSEUP);
    if (alive() && chosen && now != told)
        notify(h, CBN_SELCHANGE);
}
} // namespace
LRESULT comboProc(HWND h, UINT m, WPARAM a, LPARAM b, Control &control, HDC d) {
    auto w = get(h);
    // The window is as high as the closed box; the height the program gives is the open list's too
    auto fit = [&](ComboState &c) { measure(control.font, c); };
    if (m == WM_NCCREATE) {
        control.combo = std::make_shared<ComboState>();
        auto &c = *control.combo;
        if ((w->style & 3) != CBS_DROPDOWNLIST)
            missing("COMBOBOX other than CBS_DROPDOWNLIST");
        fit(c);
        c.list = std::max(0, int(w->area.bottom - w->area.top) - closed(c));
        w->area.bottom = w->area.top + closed(c);
        w->style &= ~DWORD(WS_VSCROLL | WS_HSCROLL); // the list's, not the box's
        return TRUE;
    }
    auto &c = *control.combo;
    int n = int(c.items.size()), i = int(a);
    if (d) {
        auto r = client(h);
        bool on = IsWindowEnabled(h);
        auto brush = HBRUSH(SendMessageW(w->parent, on ? WM_CTLCOLOREDIT : WM_CTLCOLORSTATIC, WPARAM(d), LPARAM(h)));
        if (!get(h))
            return 0;
        FillRect(d, &r, brush ? brush : GetSysColorBrush(on ? COLOR_WINDOW : COLOR_BTNFACE));
        outline(d, r, 0x808080);
        RECT knob{r.right - barWidth - 1, r.top + 1, r.right - 1, r.bottom - 1}, text{r.left + 3, r.top + 3, knob.left - 1, r.bottom - 3};
        bevel(d, knob, c.open);
        arrow(d, knob, on ? 0 : 0x808080);
        bool mine = GetFocus() == h && !c.open;
        if (mine) {
            fill(d, text, GetSysColor(COLOR_HIGHLIGHT));
            SetTextColor(d, GetSysColor(COLOR_HIGHLIGHTTEXT));
        }
        text.left += 2;
        if (c.selected >= 0) {
            SaveDC(d);
            IntersectClipRect(d, text.left, text.top, text.right, text.bottom);
            DrawTextW(d, c.items[size_t(c.selected)].text.c_str(), -1, &text, DT_NOPREFIX | DT_SINGLELINE | DT_VCENTER);
            RestoreDC(d, -1);
        }
        return 0;
    }
    auto pick = [&](int k) { // from the keyboard or the wheel, the list closed
        k = std::clamp(k, 0, std::max(0, n - 1));
        if (!n || k == c.selected)
            return;
        c.selected = k;
        redraw(h);
        notify(h, CBN_SELENDOK);
        if (get(h))
            notify(h, CBN_SELCHANGE);
    };
    auto text = [&](int k) -> const std::wstring & {
        static const std::wstring none;
        return k >= 0 && k < n ? c.items[size_t(k)].text : none;
    };
    auto give = [&](const std::wstring &s) {
        if (b)
            std::copy(s.c_str(), s.c_str() + s.size() + 1, LPWSTR(b));
        return LRESULT(s.size());
    };
    if (m == WM_CTLCOLORLISTBOX) // its list asks it, and it asks its parent
        return SendMessageW(w->parent, m, a, b);
    switch (m) {
    case WM_SETFONT:
        fit(c);
        SetWindowPos(h, nullptr, 0, 0, int(w->area.right - w->area.left), closed(c) + c.list,
                     SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE | (b ? 0 : SWP_NOREDRAW));
        return 0;
    case WM_WINDOWPOSCHANGING:
        if (auto p = reinterpret_cast<WINDOWPOS *>(b); p && !(p->flags & SWP_NOSIZE)) {
            if (p->cy > closed(c))
                c.list = p->cy - closed(c);
            p->cy = closed(c);
        }
        return 0;
    case WM_SIZE:
        redraw(h);
        return 0;
    case WM_GETTEXTLENGTH:
        return LRESULT(text(c.selected).size());
    case WM_GETTEXT: {
        if (!b || i <= 0)
            return 0;
        auto &s = text(c.selected);
        auto k = s.copy(LPWSTR(b), a - 1);
        reinterpret_cast<LPWSTR>(b)[k] = 0;
        return LRESULT(k);
    }
    case WM_SETTEXT:
        return CB_ERR;
    case WM_GETDLGCODE:
        return DLGC_WANTARROWS | DLGC_WANTCHARS;
    case WM_SETFOCUS:
        notify(h, CBN_SETFOCUS);
        return 0;
    case WM_KILLFOCUS:
        c.stop = c.open;
        notify(h, CBN_KILLFOCUS);
        return 0;
    case CB_ADDSTRING: case CB_INSERTSTRING: {
        if (!b)
            return CB_ERR;
        std::wstring s = LPCWSTR(b);
        int at = m == CB_INSERTSTRING && i != -1 ? i : n;
        if (at < 0 || at > n)
            return CB_ERR;
        if (m == CB_ADDSTRING && (w->style & CBS_SORT))
            for (at = 0; at < n && !std::lexicographical_compare(s.begin(), s.end(), text(at).begin(), text(at).end(),
                     [](wchar_t x, wchar_t y) { return std::towlower(wint_t(x)) < std::towlower(wint_t(y)); });)
                ++at;
        c.items.insert(c.items.begin() + at, {s, 0});
        if (c.selected >= at)
            ++c.selected;
        return at;
    }
    case CB_DELETESTRING:
        if (i < 0 || i >= n)
            return CB_ERR;
        c.items.erase(c.items.begin() + i);
        if (c.selected == i)
            c.selected = -1;
        else if (c.selected > i)
            --c.selected;
        redraw(h);
        return n - 1;
    case CB_RESETCONTENT:
        c.items.clear();
        c.selected = -1;
        redraw(h);
        return 0;
    case CB_GETCOUNT:
        return n;
    case CB_GETCURSEL:
        return c.selected;
    case CB_SETCURSEL:
        c.selected = i >= 0 && i < n ? i : -1;
        redraw(h);
        return c.selected;
    case CB_GETLBTEXTLEN:
        return i < 0 || i >= n ? CB_ERR : LRESULT(text(i).size());
    case CB_GETLBTEXT:
        return i < 0 || i >= n ? CB_ERR : give(text(i));
    case CB_FINDSTRING: case CB_FINDSTRINGEXACT:
        return b ? find(c, i, LPCWSTR(b), m == CB_FINDSTRINGEXACT) : CB_ERR;
    case CB_SELECTSTRING: {
        int k = b ? find(c, i, LPCWSTR(b), false) : CB_ERR;
        if (k >= 0) {
            c.selected = k;
            redraw(h);
        }
        return k;
    }
    case CB_GETITEMDATA:
        return i < 0 || i >= n ? CB_ERR : c.items[size_t(i)].data;
    case CB_SETITEMDATA:
        if (i < 0 || i >= n)
            return CB_ERR;
        c.items[size_t(i)].data = b;
        return 0;
    case CB_GETITEMHEIGHT:
        return i == -1 ? c.height + 2 : c.height;
    case CB_GETDROPPEDSTATE:
        return c.open;
    case CB_SHOWDROPDOWN:
        if (!a)
            c.stop = c.open;
        else if (!c.open)
            PostMessageW(h, openLater, 0, 0);
        return TRUE;
    case openLater:
        drop(w, c);
        return 0;
    case WM_LBUTTONDOWN: case WM_LBUTTONDBLCLK:
        if (!IsWindowEnabled(h))
            return 0;
        SetFocus(h);
        if (get(h))
            drop(w, c);
        return 0;
    case WM_MOUSEWHEEL:
        c.wheel += SHORT(HIWORD(a));
        if (int k = c.wheel / 120) {
            c.wheel %= 120;
            pick(std::max(0, c.selected) - k);
        }
        return 0;
    case WM_SYSKEYDOWN:
        if (a == VK_UP || a == VK_DOWN) {
            drop(w, c);
            return 0;
        }
        break;
    case WM_KEYDOWN:
        switch (a) {
        case VK_UP: case VK_LEFT: pick(c.selected - 1); return 0;
        case VK_DOWN: case VK_RIGHT: pick(c.selected + 1); return 0;
        case VK_HOME: pick(0); return 0;
        case VK_END: pick(n - 1); return 0;
        case VK_PRIOR: pick(c.selected - 8); return 0;
        case VK_NEXT: pick(c.selected + 8); return 0;
        case VK_F4: drop(w, c); return 0;
        }
        break;
    case WM_CHAR:
        if (int k = a >= 32 ? find(c, c.selected, std::wstring(1, wchar_t(a)), false) : CB_ERR; k >= 0)
            pick(k);
        return 0;
    }
    return DefWindowProcW(h, m, a, b);
}
} // namespace yours
