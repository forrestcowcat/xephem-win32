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
// Pictures from the program's own memory, and the ...A functions of gdi32 (W8, CowKit 0.38.08).
#include "../core/drawing.h"
#include <cmath>
#include <cstdlib>
#include <cstring>
using namespace yours;
namespace {
// The part x, y, w, h of a 32-bit DIB; y counts from its first row in memory for a top-down one, from the bottom for the other
bool part(const BITMAPINFO *i, const void *bits, UINT use, int x, int y, int w, int h, std::vector<uint32_t> &out) {
    if (!i || !bits || w <= 0 || h <= 0)
        return false;
    auto &a = i->bmiHeader;
    if (use != DIB_RGB_COLORS || a.biBitCount != 32 || a.biCompression != BI_RGB) {
        missing("DIB: only 32-bit BI_RGB");
        return false;
    }
    const int W = a.biWidth, H = std::abs(a.biHeight);
    out.assign(size_t(w) * size_t(h), 0);
    auto p = static_cast<const uint32_t *>(bits);
    for (int r = 0; r < h; ++r) {
        // bottom-up: the lowest row wanted is y, and rows go up in memory
        int row = a.biHeight > 0 ? y + h - 1 - r : y + r;
        if (row < 0 || row >= H)
            continue;
        int from = std::max(0, -x), to = std::min(w, W - x);
        if (to > from)
            std::memcpy(&out[size_t(r) * size_t(w) + size_t(from)], p + size_t(row) * size_t(W) + x + from, size_t(to - from) * 4);
    }
    return true;
}
bool show(HDC d, int x, int y, int w, int h, const std::vector<uint32_t> &px) {
    BITMAPINFO bi{};
    bi.bmiHeader.biSize = sizeof bi.bmiHeader;
    bi.bmiHeader.biWidth = w;
    bi.bmiHeader.biHeight = -h;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    void *to = nullptr;
    auto b = CreateDIBSection(nullptr, &bi, DIB_RGB_COLORS, &to, nullptr, 0);
    if (!b)
        return false;
    std::memcpy(to, px.data(), px.size() * 4);
    auto m = CreateCompatibleDC(nullptr);
    auto old = SelectObject(m, b);
    bool ok = BitBlt(d, x, y, w, h, m, 0, 0, SRCCOPY);
    SelectObject(m, old);
    DeleteDC(m);
    DeleteObject(b);
    return ok;
}
std::wstring wide(LPCSTR s, int n) {
    std::wstring w;
    if (!s || !n)
        return w;
    w.resize(size_t(MultiByteToWideChar(CP_ACP, 0, s, n, nullptr, 0)));
    MultiByteToWideChar(CP_ACP, 0, s, n, &w[0], int(w.size()));
    if (n < 0)
        w.pop_back();
    return w;
}
std::map<HDC, int> modes; // SetStretchBltMode
} // namespace
int SetDIBitsToDevice(HDC d, int x, int y, DWORD w, DWORD h, int sx, int sy, UINT first, UINT lines, const void *bits,
                      const BITMAPINFO *i, UINT use) {
    if (first || (i && lines < UINT(std::abs(i->bmiHeader.biHeight))))
        missing("SetDIBitsToDevice in strips");
    std::vector<uint32_t> px;
    // sy is the lower edge's, for either kind
    int top = i && i->bmiHeader.biHeight < 0 ? -i->bmiHeader.biHeight - sy - int(h) : sy;
    if (!part(i, bits, use, sx, top, int(w), int(h), px) || !show(d, x, y, int(w), int(h), px))
        return 0;
    return int(lines);
}
int SetStretchBltMode(HDC d, int mode) {
    int old = modes.count(d) ? modes[d] : BLACKONWHITE;
    if (mode == BLACKONWHITE)
        modes.erase(d);
    else
        modes[d] = mode;
    return old;
}
BOOL SetBrushOrgEx(HDC, int, int, POINT *old) { // for brushes with a pattern: there are none
    if (old)
        *old = {};
    return TRUE;
}
int SetMapMode(HDC, int mode) {
    if (mode != MM_TEXT)
        missing("SetMapMode other than MM_TEXT");
    return mode == MM_TEXT ? MM_TEXT : 0;
}
int StretchDIBits(HDC d, int x, int y, int w, int h, int sx, int sy, int sw, int sh, const void *bits, const BITMAPINFO *i,
                  UINT use, DWORD rop) {
    if (rop != SRCCOPY || w <= 0 || h <= 0) {
        missing("StretchDIBits mirrored, or other than SRCCOPY");
        return 0;
    }
    std::vector<uint32_t> px;
    if (!part(i, bits, use, sx, sy, sw, sh, px))
        return 0;
    if (w != sw || h != sh) {
        std::vector<uint32_t> out(size_t(w) * size_t(h));
        const bool smooth = modes.count(d) && modes[d] == HALFTONE && (w < sw || h < sh);
        for (int v = 0; v < h; ++v)
            for (int u = 0; u < w; ++u) {
                int x0 = int(int64_t(u) * sw / w), y0 = int(int64_t(v) * sh / h);
                if (!smooth) {
                    out[size_t(v) * size_t(w) + size_t(u)] = px[size_t(y0) * size_t(sw) + size_t(x0)];
                    continue;
                }
                // smaller: the average of what falls into the pixel
                int x1 = std::max(x0 + 1, int(int64_t(u + 1) * sw / w)), y1 = std::max(y0 + 1, int(int64_t(v + 1) * sh / h));
                uint32_t sum[3]{}, n = 0;
                for (int b = y0; b < y1; ++b)
                    for (int a = x0; a < x1; ++a, ++n) {
                        auto c = px[size_t(b) * size_t(sw) + size_t(a)];
                        for (int k = 0; k < 3; ++k)
                            sum[k] += c >> (8 * k) & 255;
                    }
                out[size_t(v) * size_t(w) + size_t(u)] = (sum[0] + n / 2) / n | ((sum[1] + n / 2) / n) << 8 | ((sum[2] + n / 2) / n) << 16;
            }
        px.swap(out);
    }
    return show(d, x, y, w, h, px) ? sh : 0;
}
HFONT CreateFontIndirectA(const LOGFONTA *a) {
    if (!a)
        return nullptr;
    LOGFONTW w{};
    w.lfHeight = a->lfHeight;
    w.lfWidth = a->lfWidth;
    w.lfEscapement = a->lfEscapement;
    w.lfOrientation = a->lfOrientation;
    w.lfWeight = a->lfWeight;
    w.lfItalic = a->lfItalic;
    w.lfUnderline = a->lfUnderline;
    w.lfStrikeOut = a->lfStrikeOut;
    w.lfCharSet = a->lfCharSet;
    w.lfOutPrecision = a->lfOutPrecision;
    w.lfClipPrecision = a->lfClipPrecision;
    w.lfQuality = a->lfQuality;
    w.lfPitchAndFamily = a->lfPitchAndFamily;
    lstrcpynW(w.lfFaceName, wide(a->lfFaceName, -1).c_str(), 32);
    return CreateFontIndirectW(&w);
}
BOOL TextOutA(HDC d, int x, int y, LPCSTR s, int n) {
    auto w = wide(s, n);
    return TextOutW(d, x, y, w.c_str(), int(w.size()));
}
BOOL GetTextExtentPoint32A(HDC d, LPCSTR s, int n, SIZE *z) {
    auto w = wide(s, n);
    return GetTextExtentPoint32W(d, w.c_str(), int(w.size()), z);
}
