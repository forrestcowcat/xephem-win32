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
#include "../core/drawing.h"
#include <cstring>
#include <cwchar>
#include <utility>
using namespace yours;
namespace {
enum Kind { Pen, Brush, Font, Image, Region };
struct Object {
    Kind kind;
    int stock = -1;
    COLORREF color{};
    int width = 1;
    LOGFONTW font{};
    Surface bitmap{};
    Clip region{};
};
using Obj = std::shared_ptr<Object>;
std::map<HGDIOBJ, Obj> objects;
std::map<int, HGDIOBJ> stocks;
uintptr_t serial = 0x100000;
HGDIOBJ make(Kind kind) {
    auto id = HGDIOBJ(++serial);
    auto obj = std::make_shared<Object>();
    obj->kind = kind;
    objects[id] = obj;
    return id;
}
Obj find(HGDIOBJ id) {
    auto i = objects.find(id);
    return i == objects.end() ? nullptr : i->second;
}
struct State {
    Draw d;
    POINT at{};
    COLORREF dcPen = 0, dcBrush = 0xffffff;
    HGDIOBJ selected[4] = {GetStockObject(BLACK_PEN), GetStockObject(WHITE_BRUSH),
                           GetStockObject(SYSTEM_FONT), nullptr};
};
struct Context : State {
    HWND h{};
    HGDIOBJ initial{};
    std::vector<State> stack;
};
std::map<HDC, Context> dcs;
Context *dc(HDC h) {
    auto i = dcs.find(h);
    return i == dcs.end() ? nullptr : &i->second;
}
HBITMAP bitmap(int x, int y, bool bottom) {
    auto b = std::make_shared<Bitmap>();
    if (!b->resize(x, y))
        return nullptr;
    b->bottom = bottom;
    auto id = make(Image);
    find(id)->bitmap = b;
    return HBITMAP(id);
}
RECT offset(RECT r, POINT p) { return {r.left + p.x, r.top + p.y, r.right + p.x, r.bottom + p.y}; }
bool run(HDC h, Command &cmd) {
    auto c = dc(h);
    if (!c)
        return false;
    auto &d = c->d;
    auto p = find(c->selected[Pen]), b = find(c->selected[Brush]), f = find(c->selected[Font]);
    if (!p || !b || !f)
        return false;
    d.ink = p->stock == DC_PEN ? c->dcPen : p->color;
    d.width = p->width;
    d.pen = p->stock != NULL_PEN;
    d.fill = b->stock == DC_BRUSH ? c->dcBrush : b->color;
    d.brush = b->stock != NULL_BRUSH;
    d.font = f->font;
    return platform::draw(d, cmd);
}
bool go(HDC h, Command cmd) { return run(h, cmd); }
int clip(HDC h, Clip a) {
    auto c = dc(h);
    if (!c)
        return 0;
    a.box = offset(a.box, c->d.origin);
    c->d.clip.push_back(a);
    return empty(a.box) && !a.exclude ? NULLREGION : a.exclude || a.rx ? COMPLEXREGION : SIMPLEREGION;
}
bool selected(HGDIOBJ o) {
    for (auto &pair : dcs) {
        auto test = [&](const State &s) {
            for (auto i : s.selected)
                if (i == o)
                    return true;
            return false;
        };
        if (test(pair.second))
            return true;
        for (auto &s : pair.second.stack)
            if (test(s))
                return true;
    }
    return false;
}
} // namespace
Surface yours::screen(HWND h) {
    auto w = get(GetAncestor(h, GA_ROOT));
    if (!w)
        return {};
    if (!w->surface)
        w->surface = std::make_shared<Bitmap>();
    RECT r{};
    GetClientRect(w->id, &r);
    if (!w->surface->resize(r.right, r.bottom))
        return {};
    return w->surface;
}
HDC GetDC(HWND h) {
    auto w = get(h);
    if (!w) {
        missing("desktop DC");
        return nullptr;
    }
    auto image = screen(h);
    if (!image)
        return nullptr;
    auto id = HDC(++serial);
    auto &c = dcs[id];
    c.h = h;
    c.d.image = image;
    POINT p{};
    ClientToScreen(h, &p);
    auto root = GetAncestor(h, GA_ROOT);
    ScreenToClient(root, &p);
    c.d.origin = p;
    for (auto a = w; a; a = get(a->parent)) {
        RECT r{};
        GetWindowRect(a->id, &r);
        RECT t{};
        GetWindowRect(root, &t);
        c.d.bounds.push_back({offset(r, {-t.left, -t.top})});
        auto skip = [&](HWND k) {
            if (IsWindowVisible(k)) {
                RECT q{};
                GetWindowRect(k, &q);
                c.d.bounds.push_back({offset(q, {-t.left, -t.top}), 0, 0, true});
            }
        };
        if (a == w && (a->style & WS_CLIPCHILDREN))
            for (auto k : a->children)
                skip(k);
        if (a->parent && (a->style & WS_CLIPSIBLINGS))
            for (auto k : get(a->parent)->children) {
                if (k == a->id)
                    break;
                skip(k);
            }
    }
    return id;
}
int ReleaseDC(HWND w, HDC h) {
    if (!dc(h) || !w || dc(h)->h != w)
        return 0;
    dcs.erase(h);
    if (get(w))
        platform::present(GetAncestor(w, GA_ROOT));
    return 1;
}
HDC yours::platform::paint(HWND w, RECT r) {
    auto h = GetDC(w);
    if (auto c = dc(h))
        c->d.bounds.push_back({offset(r, c->d.origin)});
    return h;
}
void yours::platform::finish(HWND w, HDC h) { ReleaseDC(w, h); }
HDC CreateCompatibleDC(HDC ref) {
    if (ref && !dc(ref))
        return nullptr;
    auto h = HDC(++serial);
    auto &c = dcs[h];
    c.initial = c.selected[Image] = bitmap(1, 1, false);
    c.d.image = find(c.initial)->bitmap;
    return h;
}
BOOL DeleteDC(HDC h) {
    auto c = dc(h);
    if (!c || c->h)
        return 0;
    objects.erase(c->initial);
    dcs.erase(h);
    return 1;
}
HBITMAP CreateCompatibleBitmap(HDC h, int w, int y) { return dc(h) ? bitmap(w, y, false) : nullptr; }
HBITMAP CreateBitmap(int w, int h, UINT planes, UINT bits, const void *data) {
    if (planes != 1 || bits != 32) {
        missing("CreateBitmap other than 32 bpp");
        return nullptr;
    }
    auto b = bitmap(w, h, true);
    if (b && data)
        std::memcpy(find(b)->bitmap->pixels.data(), data, size_t(w) * h * 4);
    return b;
}
HBITMAP CreateDIBSection(HDC h, const BITMAPINFO *i, UINT use, void **p, HANDLE file, DWORD off) {
    if (p)
        *p = nullptr;
    if (!i || !p || (h && !dc(h)))
        return nullptr;
    auto a = i->bmiHeader;
    if (a.biSize < sizeof a || a.biCompression != BI_RGB || a.biBitCount != 32 || a.biPlanes != 1 || file ||
        use || off || a.biHeight < -32768) {
        missing("DIB: only anonymous 32-bit BI_RGB");
        return nullptr;
    }
    auto b = bitmap(a.biWidth, std::abs(a.biHeight), a.biHeight > 0);
    if (b)
        *p = find(b)->bitmap->pixels.data();
    return b;
}
HBRUSH CreateSolidBrush(COLORREF col) {
    auto o = make(Brush);
    find(o)->color = col;
    return HBRUSH(o);
}
HPEN CreatePen(int style, int width, COLORREF col) {
    if (style != PS_SOLID || width < 0) {
        missing("pen style");
        return nullptr;
    }
    auto o = make(Pen);
    find(o)->color = col;
    find(o)->width = std::max(1, width);
    return HPEN(o);
}
HPEN ExtCreatePen(DWORD s, DWORD w, const LOGBRUSH *b, DWORD n, const DWORD *) {
    if (!b || b->lbStyle != BS_SOLID || n || (s & ~(PS_GEOMETRIC | PS_ENDCAP_FLAT))) {
        missing("ExtCreatePen style");
        return nullptr;
    }
    return CreatePen(0, int(w), b->lbColor);
}
HGDIOBJ GetStockObject(int n) {
    if (stocks.count(n))
        return stocks.at(n);
    Kind k;
    switch (n) {
    case BLACK_PEN:
    case WHITE_PEN:
    case NULL_PEN:
    case DC_PEN:
        k = Pen;
        break;
    case WHITE_BRUSH:
    case BLACK_BRUSH:
    case NULL_BRUSH:
    case DC_BRUSH:
        k = Brush;
        break;
    case SYSTEM_FONT:
    case DEFAULT_GUI_FONT:
        k = Font;
        break;
    default:
        missing("stock object");
        return nullptr;
    }
    auto o = make(k);
    auto a = find(o);
    a->stock = n;
    a->color = (n == WHITE_PEN || n == WHITE_BRUSH) ? 0xffffff : 0;
    return stocks[n] = o;
}
HGDIOBJ SelectObject(HDC h, HGDIOBJ o) {
    auto c = dc(h);
    auto a = find(o);
    if (!c || !a)
        return nullptr;
    auto k = a->kind;
    if (k == Region)
        return HGDIOBJ(intptr_t(SelectClipRgn(h, HRGN(o))));
    if (k == Image) {
        if (c->h)
            return nullptr;
        for (auto &pair : dcs)
            if (pair.first != h && pair.second.selected[Image] == o)
                return nullptr;
        c->d.image = a->bitmap;
    }
    return std::exchange(c->selected[k], o);
}
BOOL DeleteObject(HGDIOBJ o) {
    auto a = find(o);
    if (!a)
        return 0;
    if (a->stock != -1)
        return TRUE;
    if (selected(o))
        return FALSE;
    objects.erase(o);
    return TRUE;
}
int GetObjectW(HGDIOBJ o, int n, void *p) {
    auto a = find(o);
    if (!a)
        return 0;
    if (a->kind != Image) {
        missing("GetObjectW non-bitmap");
        return 0;
    }
    auto b = a->bitmap;
    if (!p)
        return sizeof(BITMAP);
    if (n < int(sizeof(BITMAP)))
        return 0;
    *static_cast<BITMAP *>(p) = {0, b->w, b->h, b->w * 4, 1, 32, b->pixels.data()};
    return sizeof(BITMAP);
}
int SaveDC(HDC h) {
    auto c = dc(h);
    if (!c)
        return 0;
    c->stack.push_back(*c);
    return int(c->stack.size());
}
BOOL RestoreDC(HDC h, int n) {
    auto c = dc(h);
    if (!c || !n)
        return 0;
    int size = int(c->stack.size());
    int i = n < 0 ? size + n : n - 1;
    if (i < 0 || i >= size)
        return 0;
    static_cast<State &>(*c) = c->stack[i];
    c->stack.resize(i);
    return 1;
}
#define SETTER(T, name, field, fail)                                                                         \
    T name(HDC h, T v) {                                                                                     \
        auto c = dc(h);                                                                                      \
        return c ? std::exchange(c->field, v) : T(fail);                                                     \
    }
SETTER(COLORREF, SetTextColor, d.text, CLR_INVALID)
SETTER(COLORREF, SetBkColor, d.bg, CLR_INVALID)
SETTER(COLORREF, SetDCPenColor, dcPen, CLR_INVALID)
SETTER(COLORREF, SetDCBrushColor, dcBrush, CLR_INVALID)
SETTER(UINT, SetTextAlign, d.align, ~0u)
int SetROP2(HDC h, int v) {
    if (v != R2_XORPEN && v != R2_COPYPEN) {
        missing("ROP2 mode");
        return 0;
    }
    auto c = dc(h);
    return c ? std::exchange(c->d.rop, v) : 0;
}
int SetBkMode(HDC h, int v) {
    auto c = dc(h);
    return c && (v == 1 || v == 2) ? std::exchange(c->d.mode, v) : 0;
}
BOOL MoveToEx(HDC h, int x, int y, POINT *p) {
    auto c = dc(h);
    if (!c)
        return 0;
    if (p)
        *p = c->at;
    c->at = {x, y};
    return 1;
}
BOOL LineTo(HDC h, int x, int y) {
    POINT p{};
    return MoveToEx(h, x, y, &p) && go(h, {Op::Line, {p.x, p.y, x, y}});
}
BOOL Polyline(HDC h, const POINT *p, int n) {
    if (!p || n < 2)
        return 0;
    for (int i = 1; i < n; i++)
        if (!go(h, {Op::Line, {p[i - 1].x, p[i - 1].y, p[i].x, p[i].y}}))
            return 0;
    return 1;
}
BOOL Ellipse(HDC h, int x, int y, int r, int b) { return go(h, {Op::Oval, {x, y, r, b}}); }
BOOL Rectangle(HDC h, int x, int y, int r, int b) { return go(h, {Op::Box, {x, y, r, b}}); }
BOOL RoundRect(HDC h, int x, int y, int r, int b, int a, int c) {
    return go(h, {Op::Round, {x, y, r, b}, a, c});
}
static int fill(HDC h, LPCRECT r, HBRUSH b, Op op) {
    if (uintptr_t(b) > 0 && uintptr_t(b) < 32)
        b = GetSysColorBrush(int(uintptr_t(b)) - 1);
    auto a = find(b);
    if (!a || !r || a->kind != Brush || !dc(h))
        return 0;
    Command cmd{op, *r};
    cmd.color = a->stock == DC_BRUSH ? dc(h)->dcBrush : a->color;
    return run(h, cmd);
}
int FillRect(HDC h, LPCRECT r, HBRUSH b) { return fill(h, r, b, Op::Fill); }
int FrameRect(HDC h, LPCRECT r, HBRUSH b) { return fill(h, r, b, Op::Frame); }
BOOL BitBlt(HDC h, int x, int y, int w, int t, HDC src, int u, int v, DWORD rop) {
    if (rop != SRCCOPY) {
        missing("BitBlt ROP");
        return 0;
    }
    auto c = dc(src);
    if (!c)
        return 0;
    return go(h, {Op::Copy, {x, y, x + w, y + t}, u + c->d.origin.x, v + c->d.origin.y, c->d.image});
}
BOOL PatBlt(HDC h, int x, int y, int w, int t, DWORD op) {
    auto c = dc(h);
    if (!c)
        return 0;
    if (op != PATCOPY && op != PATINVERT) {
        missing("PatBlt ROP");
        return 0;
    }
    RECT r{x, y, x + w, y + t};
    auto old = SetROP2(h, op == PATINVERT ? R2_XORPEN : R2_COPYPEN);
    auto result = fill(h, &r, HBRUSH(c->selected[Brush]), Op::Fill);
    SetROP2(h, old);
    return result;
}
COLORREF GetPixel(HDC h, int x, int y) {
    Command c{Op::Read, {x, y, 0, 0}};
    return run(h, c) ? c.color : CLR_INVALID;
}
BOOL SetPixelV(HDC h, int x, int y, COLORREF col) {
    Command c{Op::Pixel, {x, y, 0, 0}};
    c.color = col;
    return run(h, c);
}
BOOL GetViewportOrgEx(HDC h, POINT *p) {
    auto c = dc(h);
    if (!c || !p)
        return 0;
    *p = c->d.origin;
    return 1;
}
BOOL SetViewportOrgEx(HDC h, int x, int y, POINT *p) {
    auto c = dc(h);
    if (!c)
        return 0;
    if (p)
        *p = c->d.origin;
    c->d.origin = {x, y};
    return 1;
}
HRGN CreateRoundRectRgn(int x, int y, int r, int b, int a, int d) {
    auto o = make(Region);
    find(o)->region = {{x, y, r, b}, a, d, false};
    return HRGN(o);
}
HRGN CreateRectRgn(int x, int y, int r, int b) { return CreateRoundRectRgn(x, y, r, b, 0, 0); }
int OffsetRgn(HRGN h, int x, int y) {
    auto a = find(h);
    if (!a || a->kind != Region)
        return 0;
    a->region.box = offset(a->region.box, {x, y});
    return a->region.rx ? 3 : 2;
}
int ExtSelectClipRgn(HDC h, HRGN r, int mode) {
    auto c = dc(h);
    if (!c)
        return 0;
    if (mode != RGN_COPY && mode != RGN_AND) {
        missing("region mode");
        return 0;
    }
    auto a = find(r);
    if ((r && (!a || a->kind != Region)) || (!r && mode != RGN_COPY))
        return 0;
    if (mode == RGN_COPY)
        c->d.clip.clear();
    if (!r)
        return 2;
    c->d.clip.push_back(a->region);
    return a->region.rx ? 3 : 2;
}
int SelectClipRgn(HDC h, HRGN r) { return ExtSelectClipRgn(h, r, RGN_COPY); }
int ExcludeClipRect(HDC h, int l, int t, int r, int b) { return clip(h, {{l, t, r, b}, 0, 0, true}); }
int IntersectClipRect(HDC h, int l, int t, int r, int b) { return clip(h, {{l, t, r, b}}); }
HFONT CreateFontIndirectW(const LOGFONTW *f) {
    if (!f)
        return nullptr;
    if (f->lfEscapement || f->lfOrientation || f->lfWidth) {
        missing("rotated/explicit-width fonts");
        return nullptr;
    }
    auto o = make(Font);
    find(o)->font = *f;
    find(o)->font.lfFaceName[31] = 0;
    return HFONT(o);
}
HFONT CreateFontW(int h, int w, int e, int o, int weight, DWORD i, DWORD u, DWORD s, DWORD cs, DWORD out,
                  DWORD clipper, DWORD q, DWORD fam, LPCWSTR face) {
    LOGFONTW f{h,         w,       e,        o,         weight,        BYTE(i),
               BYTE(u),   BYTE(s), BYTE(cs), BYTE(out), BYTE(clipper), BYTE(q),
               BYTE(fam), {}};
    if (face)
        std::wcsncpy(f.lfFaceName, face, 31);
    return CreateFontIndirectW(&f);
}
static bool measure(HDC h, const std::wstring &s, SIZE *p, TEXTMETRICW *m) {
    auto c = dc(h);
    return c && platform::metrics(find(c->selected[Font])->font, s, p, m);
}
BOOL GetTextMetricsW(HDC h, TEXTMETRICW *m) { return m && measure(h, L"", nullptr, m); }
BOOL GetTextExtentPoint32W(HDC h, LPCWSTR s, int n, SIZE *p) {
    return s && n >= 0 && p && measure(h, std::wstring(s, n), p, nullptr);
}
BOOL TextOutW(HDC h, int x, int y, LPCWSTR s, int n) {
    return s && n >= 0 && go(h, {Op::Text, {x, y, 0, 0}, 0, 0, {}, std::wstring(s, n)});
}
int DrawTextW(HDC h, LPCWSTR s, int n, LPRECT r, UINT flags) {
    if (!s || !r)
        return 0;
    if (flags & ~(DT_SINGLELINE | DT_NOPREFIX | DT_CALCRECT | DT_LEFT | DT_CENTER | DT_RIGHT | DT_VCENTER |
                  DT_HIDEPREFIX)) {
        missing("DrawTextW flags");
        return 0;
    }
    if (n < 0)
        n = int(std::wcslen(s));
    SIZE sz{};
    if (!GetTextExtentPoint32W(h, s, n, &sz))
        return 0;
    if (flags & DT_CALCRECT) {
        r->right = r->left + sz.cx;
        r->bottom = r->top + sz.cy;
        return sz.cy;
    }
    auto x = r->left, y = r->top;
    if (flags & DT_CENTER)
        x += (r->right - x - sz.cx) / 2;
    else if (flags & DT_RIGHT)
        x = r->right - sz.cx;
    if (flags & DT_VCENTER)
        y += (r->bottom - y - sz.cy) / 2;
    SaveDC(h);
    IntersectClipRect(h, r->left, r->top, r->right, r->bottom);
    SetTextAlign(h, 0);
    auto ok = TextOutW(h, x, y, s, n);
    RestoreDC(h, -1);
    return ok ? sz.cy : 0;
}
HANDLE AddFontMemResourceEx(void *p, DWORD n, void *res, DWORD *c) {
    return p && n && !res && c ? platform::font(p, n, c) : nullptr;
}
BOOL RemoveFontMemResourceEx(HANDLE h) { return platform::removeFont(h); }
BOOL GdiFlush() { return TRUE; }
COLORREF GetSysColor(int i) {
    switch (i) {
    case COLOR_BTNFACE:
        return RGB(212, 208, 200);
    case COLOR_HIGHLIGHT:
        return RGB(10, 36, 106);
    case COLOR_HIGHLIGHTTEXT:
        return 0xffffff;
    case COLOR_BTNTEXT:
        return 0;
    default:
        missing("system color");
        return 0;
    }
}
HBRUSH GetSysColorBrush(int i) {
    if (!stocks.count(100 + i)) {
        auto b = CreateSolidBrush(GetSysColor(i));
        find(b)->stock = 100 + i;
        stocks[100 + i] = b;
    }
    return HBRUSH(stocks[100 + i]);
}
