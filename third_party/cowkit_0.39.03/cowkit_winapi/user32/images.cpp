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
// Icons, cursors and bitmaps out of a module's resources (CowKit 0.38.09): 1, 4, 8, 16, 24 and 32 bits.  Icons as PNG:
// NOT PORTED YET.
#include "../core/drawing.h"
#include "../kernel32/resources.h"
#include "controls.h"
namespace yours {
namespace {
struct Icon {
    int w{}, h{};
    std::vector<uint32_t> pixels; // 0xAARRGGBB
    std::wstring from;
};
std::map<HICON, std::shared_ptr<Icon>> icons;
uintptr_t serial = 0x40000;
// A device-independent bitmap from the start of its header: rows from above, 0x00RRGGBB, or 0xAARRGGBB for 32 bits
bool decode(Reader r, bool half, int &w, int &h, std::vector<uint32_t> &px, bool &alpha, Reader *rest = nullptr) {
    auto start = r.p;
    const auto size = r.dword();
    if (size < 40)
        return false;
    w = int(r.dword());
    int tall = int(r.dword());
    r.word();
    const int bits = int(r.word());
    const auto packed = r.dword();
    r.dword();
    r.dword();
    r.dword();
    auto used = r.dword();
    if (packed || w <= 0 || w > 4096 || !tall)
        return false;
    const bool down = tall < 0;
    h = std::abs(tall) / (half ? 2 : 1);
    if (h <= 0 || h > 4096)
        return false;
    r.p = start + std::min<size_t>(size, size_t(r.end - start));
    std::vector<uint32_t> table;
    if (bits <= 8) {
        if (!used || used > 256)
            used = 1u << bits;
        for (uint32_t i = 0; i < used; ++i)
            table.push_back(r.dword() & 0xffffff);
    }
    const size_t row = (size_t(w) * size_t(bits) + 31) / 32 * 4;
    if (size_t(r.end - r.p) < row * size_t(h))
        return false;
    px.assign(size_t(w) * size_t(h), 0);
    alpha = false;
    for (int y = 0; y < h; ++y) {
        auto p = r.p + row * size_t(down ? y : h - 1 - y);
        for (int x = 0; x < w; ++x) {
            uint32_t v = 0;
            switch (bits) {
            case 1: v = p[x / 8] >> (7 - x % 8) & 1; break;
            case 4: v = p[x / 2] >> (x % 2 ? 0 : 4) & 15; break;
            case 8: v = p[x]; break;
            case 16: {
                uint32_t c = p[x * 2] | uint32_t(p[x * 2 + 1]) << 8, R = c >> 10 & 31, G = c >> 5 & 31, B = c & 31;
                v = (R << 3 | R >> 2) << 16 | (G << 3 | G >> 2) << 8 | (B << 3 | B >> 2);
                break;
            }
            case 24: v = p[x * 3] | uint32_t(p[x * 3 + 1]) << 8 | uint32_t(p[x * 3 + 2]) << 16; break;
            case 32: v = p[x * 4] | uint32_t(p[x * 4 + 1]) << 8 | uint32_t(p[x * 4 + 2]) << 16 | uint32_t(p[x * 4 + 3]) << 24; break;
            default: return false;
            }
            if (bits <= 8)
                v = v < table.size() ? table[v] : 0;
            alpha |= bits == 32 && v >> 24;
            px[size_t(y) * size_t(w) + size_t(x)] = v;
        }
    }
    if (rest) {
        *rest = r;
        rest->p += row * size_t(h);
    }
    return true;
}
// One picture of an icon or a cursor, with its mask
bool picture(Reader r, Icon &i) {
    if (r.end - r.p > 8 && r.p[0] == 0x89 && r.p[1] == 'P') {
        missing("icons as PNG");
        return false;
    }
    bool alpha;
    Reader mask = r;
    if (!decode(r, true, i.w, i.h, i.pixels, alpha, &mask))
        return false;
    if (alpha)
        return true;
    const size_t row = size_t(i.w + 31) / 32 * 4;
    const bool there = size_t(mask.end - mask.p) >= row * size_t(i.h);
    for (int y = 0; y < i.h; ++y)
        for (int x = 0; x < i.w; ++x) {
            auto &v = i.pixels[size_t(y) * size_t(i.w) + size_t(x)];
            const bool out = there && (mask.p[row * size_t(i.h - 1 - y) + size_t(x) / 8] >> (7 - x % 8) & 1);
            v = out ? 0 : v | 0xff000000u;
        }
    return true;
}
// The one of the group that fits best: at least the size wanted, with the most colours
uint32_t choose(const Resource &group, int want, bool cursor) {
    Reader r(group);
    r.word();
    r.word();
    int best = -1;
    uint32_t id = 0;
    for (int n = int(r.word()); n-- > 0 && !r.done();) {
        int w;
        if (cursor) {
            w = int(r.word());
            r.word();
        } else {
            w = r.p[0] ? r.p[0] : 256;
            r.p += std::min<ptrdiff_t>(4, r.end - r.p);
        }
        r.word();
        const int bits = int(r.word());
        r.dword();
        const auto one = r.word();
        const int score = (w == want ? 100000 : w > want ? 50000 - w : w * 10) + std::min(bits, 32);
        if (score > best) {
            best = score;
            id = one;
        }
    }
    return id;
}
HICON loadIcon(HINSTANCE m, LPCWSTR name, int want) {
    auto group = resource(m, name, RT_GROUP_ICON);
    if (!group)
        return nullptr;
    const auto tag = std::to_wstring(uintptr_t(m)) + L"/" + group->name + L"/" + std::to_wstring(want);
    for (auto &i : icons) // the same one again is the same handle, as LoadIconW's
        if (i.second->from == tag)
            return i.first;
    auto one = resource(m, MAKEINTRESOURCEW(choose(*group, want, false)), RT_ICON);
    auto i = std::make_shared<Icon>();
    if (!one || !picture(Reader(*one), *i))
        return nullptr;
    i->from = tag;
    auto h = HICON(++serial);
    icons[h] = i;
    return h;
}
} // namespace
bool iconPixels(HICON h, int &w, int &tall, const uint32_t *&px) {
    auto i = icons.find(h);
    if (i == icons.end())
        return false;
    w = i->second->w;
    tall = i->second->h;
    px = i->second->pixels.data();
    return true;
}
bool paintPicture(HDC d, int x, int y, int w, int h, int sw, int sh, const uint32_t *px) { // with its alpha, over what is there
    if (w <= 0 || h <= 0)
        return false;
    for (int v = 0; v < h; ++v)
        for (int u = 0; u < w; ++u) {
            const auto c = px[size_t(v * sh / h) * size_t(sw) + size_t(u * sw / w)];
            const uint32_t a = c >> 24;
            if (!a)
                continue;
            uint32_t R = c >> 16 & 255, G = c >> 8 & 255, B = c & 255;
            if (a < 255) {
                const auto under = GetPixel(d, x + u, y + v);
                if (under == CLR_INVALID)
                    continue;
                R = (R * a + GetRValue(under) * (255 - a)) / 255;
                G = (G * a + GetGValue(under) * (255 - a)) / 255;
                B = (B * a + GetBValue(under) * (255 - a)) / 255;
            }
            SetPixelV(d, x + u, y + v, RGB(R, G, B));
        }
    return true;
}
} // namespace yours
using namespace yours;
HICON LoadIconW(HINSTANCE from, LPCWSTR name) {
    auto id = uintptr_t(name);
    if (!from)
        return id >= 32512 && id <= 32516 ? HICON(id) : nullptr;
    return loadIcon(from, name, 32);
}
BOOL DestroyIcon(HICON h) { return uintptr_t(h) < 65536 || icons.count(h) != 0; } // kept: another may have the same one
HCURSOR LoadCursorW(HINSTANCE from, LPCWSTR name) {
    if (!from)
        switch (uintptr_t(name)) {
        case 32512: case 32513: case 32514: case 32515: case 32516: case 32642: case 32643: case 32644: case 32645: case 32646:
        case 32648: case 32649: case 32650: case 32651: return HCURSOR(name);
        default: return nullptr;
        }
    auto group = resource(from, name, RT_GROUP_CURSOR);
    auto one = group ? resource(from, MAKEINTRESOURCEW(choose(*group, 32, true)), RT_CURSOR) : nullptr;
    if (!one)
        return nullptr;
    Reader r(*one);
    const int x = int(r.word()), y = int(r.word());
    Icon i;
    if (!picture(Reader(r.p, size_t(r.end - r.p)), i))
        return nullptr;
    const size_t row = size_t(i.w + 15) / 16 * 2;
    std::vector<BYTE> both(row * size_t(i.h)), either(row * size_t(i.h));
    for (int v = 0; v < i.h; ++v)
        for (int u = 0; u < i.w; ++u) {
            const auto c = i.pixels[size_t(v) * size_t(i.w) + size_t(u)];
            const auto bit = BYTE(0x80 >> (u % 8));
            if (!(c >> 24))
                both[size_t(v) * row + size_t(u) / 8] |= bit;
            else if ((c >> 16 & 255) + (c >> 8 & 255) + (c & 255) > 384)
                either[size_t(v) * row + size_t(u) / 8] |= bit;
        }
    return CreateCursor(from, x, y, i.w, i.h, both.data(), either.data());
}
HBITMAP LoadBitmapW(HINSTANCE from, LPCWSTR name) {
    auto r = from ? resource(from, name, RT_BITMAP) : nullptr;
    int w, h;
    bool alpha;
    std::vector<uint32_t> px;
    if (!r || !decode(Reader(*r), false, w, h, px, alpha))
        return nullptr;
    return CreateBitmap(w, h, 1, 32, px.data());
}
HANDLE LoadImageW(HINSTANCE from, LPCWSTR name, UINT type, int w, int, UINT flags) {
    if (flags & LR_LOADFROMFILE) {
        missing("LoadImageW from a file");
        return nullptr;
    }
    if (type == IMAGE_ICON)
        return from ? loadIcon(from, name, w > 0 ? w : 32) : LoadIconW(nullptr, name);
    return type == IMAGE_CURSOR ? HANDLE(LoadCursorW(from, name)) : type == IMAGE_BITMAP ? HANDLE(LoadBitmapW(from, name)) : nullptr;
}
BOOL DrawIconEx(HDC d, int x, int y, HICON h, int w, int tall, UINT, HBRUSH, UINT flags) {
    int sw, sh;
    const uint32_t *px;
    if (!iconPixels(h, sw, sh, px)) {
        if (uintptr_t(h) < 32512 || uintptr_t(h) > 32516)
            return FALSE;
        drawIcon(d, x, y, h);
        return TRUE;
    }
    if (flags & 8) // DI_DEFAULTSIZE
        w = w ? w : 32, tall = tall ? tall : 32;
    return paintPicture(d, x, y, w ? w : sw, tall ? tall : sh, sw, sh, px);
}
BOOL DrawIcon(HDC d, int x, int y, HICON h) { return DrawIconEx(d, x, y, h, 32, 32, 0, nullptr, DI_NORMAL); }
// ---- image lists
struct List {
    int w, h;
    bool masked;
    std::vector<std::vector<uint32_t>> pictures;
};
static std::map<HIMAGELIST, std::shared_ptr<List>> lists;
static std::shared_ptr<List> listOf(HIMAGELIST h) {
    auto i = lists.find(h);
    return i == lists.end() ? nullptr : i->second;
}
HIMAGELIST ImageList_Create(int w, int h, UINT flags, int, int) {
    if (w <= 0 || h <= 0 || w > 1024 || h > 1024)
        return nullptr;
    static uintptr_t next = 0xe00000;
    auto id = HIMAGELIST(++next);
    lists[id] = std::make_shared<List>(List{w, h, (flags & ILC_MASK) != 0, {}});
    return id;
}
BOOL ImageList_Destroy(HIMAGELIST h) { return lists.erase(h) != 0; }
int ImageList_GetImageCount(HIMAGELIST h) {
    auto l = listOf(h);
    return l ? int(l->pictures.size()) : 0;
}
BOOL ImageList_GetIconSize(HIMAGELIST h, int *w, int *tall) {
    auto l = listOf(h);
    if (!l || !w || !tall)
        return FALSE;
    *w = l->w;
    *tall = l->h;
    return TRUE;
}
static int addStrip(HIMAGELIST h, HBITMAP b, const std::function<bool(COLORREF, int, int)> &out) { // one or more side by side
    auto l = listOf(h);
    BITMAP s{};
    if (!l || !b || !GetObjectW(b, sizeof s, &s))
        return -1;
    auto d = CreateCompatibleDC(nullptr);
    auto old = SelectObject(d, b);
    const int first = int(l->pictures.size());
    for (int n = 0; n < s.bmWidth / l->w; ++n) {
        std::vector<uint32_t> px(size_t(l->w) * size_t(l->h));
        for (int y = 0; y < std::min(l->h, int(std::abs(s.bmHeight))); ++y)
            for (int x = 0; x < l->w; ++x) {
                const auto c = GetPixel(d, n * l->w + x, y);
                if (!out(c, n * l->w + x, y))
                    px[size_t(y) * size_t(l->w) + size_t(x)] = 0xff000000u | uint32_t(GetRValue(c)) << 16 | uint32_t(GetGValue(c)) << 8 | GetBValue(c);
            }
        l->pictures.push_back(std::move(px));
    }
    SelectObject(d, old);
    DeleteDC(d);
    return s.bmWidth >= l->w ? first : -1;
}
int ImageList_AddMasked(HIMAGELIST h, HBITMAP b, COLORREF hole) {
    return addStrip(h, b, [&](COLORREF c, int, int) { return c == (hole & 0xffffff); });
}
int ImageList_Add(HIMAGELIST h, HBITMAP b, HBITMAP mask) {
    if (!mask)
        return addStrip(h, b, [](COLORREF, int, int) { return false; });
    auto d = CreateCompatibleDC(nullptr);
    auto old = SelectObject(d, mask);
    int n = addStrip(h, b, [&](COLORREF, int x, int y) { return GetPixel(d, x, y) != 0; });
    SelectObject(d, old);
    DeleteDC(d);
    return n;
}
int ImageList_ReplaceIcon(HIMAGELIST h, int at, HICON icon) {
    auto l = listOf(h);
    int w, tall;
    const uint32_t *px;
    if (!l || !iconPixels(icon, w, tall, px) || at >= int(l->pictures.size()))
        return -1;
    std::vector<uint32_t> to(size_t(l->w) * size_t(l->h));
    for (int y = 0; y < l->h; ++y)
        for (int x = 0; x < l->w; ++x)
            to[size_t(y) * size_t(l->w) + size_t(x)] = px[size_t(y * tall / l->h) * size_t(w) + size_t(x * w / l->w)];
    if (at < 0) {
        at = int(l->pictures.size());
        l->pictures.emplace_back();
    }
    l->pictures[size_t(at)] = std::move(to);
    return at;
}
BOOL ImageList_Draw(HIMAGELIST h, int i, HDC d, int x, int y, UINT) {
    auto l = listOf(h);
    return l && i >= 0 && i < int(l->pictures.size()) && paintPicture(d, x, y, l->w, l->h, l->w, l->h, l->pictures[size_t(i)].data());
}
