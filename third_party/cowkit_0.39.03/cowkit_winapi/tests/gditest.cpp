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
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <vector>
#include <windows.h>
#define CHECK(x)                                                                                             \
    do {                                                                                                     \
        if (!(x)) {                                                                                          \
            std::fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #x);                                        \
            return 1;                                                                                        \
        }                                                                                                    \
    } while (0)
// Portable PNG writer: RGB, filter 0, stored deflate blocks. No image library on the reference side.
using Bytes = std::vector<unsigned char>;
static void u32(Bytes &b, uint32_t v) {
    for (int i = 24; i >= 0; i -= 8)
        b.push_back(static_cast<unsigned char>(v >> i));
}
static void chunk(Bytes &png, const char *name, const Bytes &data) {
    u32(png, uint32_t(data.size()));
    auto n = png.size();
    png.insert(png.end(), name, name + 4);
    png.insert(png.end(), data.begin(), data.end());
    uint32_t crc = ~0u;
    for (; n < png.size(); n++) {
        crc ^= png[n];
        for (int i = 0; i < 8; i++)
            crc = (crc >> 1) ^ ((crc & 1) ? 0xedb88320 : 0);
    }
    u32(png, ~crc);
}
static bool image(const uint32_t *p, int w, int h) {
    Bytes png{137, 80, 78, 71, 13, 10, 26, 10}, ih, raw, z{120, 1};
    u32(ih, w);
    u32(ih, h);
    ih.insert(ih.end(), {8, 2, 0, 0, 0});
    chunk(png, "IHDR", ih);
    for (int y = 0; y < h; y++) {
        raw.push_back(0);
        for (int x = 0; x < w; x++, p++)
            for (int i = 16; i >= 0; i -= 8)
                raw.push_back(BYTE(*p >> i));
    }
    unsigned a = 1, b = 0;
    for (auto v : raw) {
        a = (a + v) % 65521;
        b = (b + a) % 65521;
    }
    for (size_t i = 0; i < raw.size();) {
        auto count = raw.size() - i;
        if (count > 65535)
            count = 65535;
        z.insert(z.end(), {BYTE(i + count == raw.size()), BYTE(count), BYTE(count >> 8), BYTE(~count),
                           BYTE((~count) >> 8)});
        z.insert(z.end(), raw.begin() + i, raw.begin() + i + count);
        i += count;
    }
    u32(z, (b << 16) | a);
    chunk(png, "IDAT", z);
    chunk(png, "IEND", {});
    std::ofstream out("gditest.png", std::ios::binary);
    out.write(reinterpret_cast<const char *>(png.data()), png.size());
    out.close();
    return bool(out);
}
int main(int, char **) {
    constexpr int W = 400, H = 200;
    auto dc = CreateCompatibleDC(nullptr);
    CHECK(dc);
    BITMAPINFO info{};
    auto &bi = info.bmiHeader;
    bi.biSize = sizeof bi;
    bi.biWidth = W;
    bi.biHeight = -H;
    bi.biPlanes = 1;
    bi.biBitCount = 32;
    void *data = nullptr;
    auto bmp = CreateDIBSection(dc, &info, DIB_RGB_COLORS, &data, nullptr, 0);
    CHECK(bmp && data);
    auto old = SelectObject(dc, bmp);
    CHECK(old);
    auto p = static_cast<uint32_t *>(data);
    auto face = CreateSolidBrush(RGB(212, 208, 200));
    RECT full{0, 0, W, H};
    CHECK(FillRect(dc, &full, face));
    CHECK(SetPixelV(dc, 0, 0, RGB(1, 2, 3)));
    GdiFlush();
    CHECK((p[0] & 0xffffff) == 0x010203);
    p[4] = 0xff0000;
    CHECK(GetPixel(dc, 4, 0) == RGB(255, 0, 0));
    auto blue = CreateSolidBrush(RGB(27, 80, 145));
    auto pen = CreatePen(PS_SOLID, 1, RGB(30, 40, 70));
    auto saved = SaveDC(dc);
    CHECK(saved);
    CHECK(SelectObject(dc, blue));
    CHECK(SelectObject(dc, pen));
    CHECK(RoundRect(dc, 12, 12, 388, 54, 10, 10));
    CHECK(Ellipse(dc, 14, 68, 114, 168));
    auto f = CreateFontW(-20, 0, 0, 0, FW_BOLD, 0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                         CLIP_DEFAULT_PRECIS, DEFAULT_QUALITY, 0, L"Arial");
    CHECK(SelectObject(dc, f));
    SetTextColor(dc, RGB(255, 255, 255));
    SetBkMode(dc, TRANSPARENT);
    RECT title{12, 12, 388, 54};
    SIZE sz{};
    TEXTMETRICW tm{};
    CHECK(GetTextExtentPoint32W(dc, L"YOURS", 5, &sz) && GetTextMetricsW(dc, &tm) && sz.cx > 0 &&
          tm.tmHeight == sz.cy);
    CHECK(DrawTextW(dc, L"YOURS   /   GDI32", -1, &title,
                    DT_CENTER | DT_SINGLELINE | DT_VCENTER | DT_NOPREFIX));
    auto reg = CreateRoundRectRgn(128, 68, 249, 168, 22, 22);
    CHECK(reg);
    CHECK(SaveDC(dc));
    CHECK(ExtSelectClipRgn(dc, reg, RGN_AND));
    CHECK(ExcludeClipRect(dc, 155, 90, 220, 140));
    CHECK(PatBlt(dc, 110, 60, 155, 120, PATCOPY));
    CHECK(RestoreDC(dc, -1));
    CHECK(GetPixel(dc, 160, 110) == RGB(212, 208, 200));
    CHECK(GetPixel(dc, 140, 110) == RGB(27, 80, 145));
    CHECK(BitBlt(dc, 260, 68, 122, 100, dc, 128, 68, SRCCOPY));
    CHECK(GetPixel(dc, 272, 110) == RGB(27, 80, 145));
    CHECK(DeleteObject(reg));
    CHECK(SetROP2(dc, R2_XORPEN));
    GdiFlush();
    std::vector<uint32_t> before(p, p + W * H);
    for (int pass = 0; pass < 2; ++pass) {
        CHECK(MoveToEx(dc, 16, 180, nullptr) && LineTo(dc, 380, 180));
        GdiFlush();
        if (!pass)
            CHECK((p[180 * W + 100] & 0xffffff) != (before[180 * W + 100] & 0xffffff));
    }
    for (int i = 0; i < W * H; ++i)
        CHECK(((before[i] ^ p[i]) & 0xffffff) == 0);
    CHECK(RestoreDC(dc, saved));
    CHECK(DeleteObject(blue) && DeleteObject(face) && DeleteObject(pen) && DeleteObject(f));
    CHECK(image(p, W, H));
    CHECK(SelectObject(dc, old));
    CHECK(DeleteObject(bmp));
    bi.biHeight = H;
    auto bottom = CreateDIBSection(dc, &info, DIB_RGB_COLORS, &data, nullptr, 0);
    CHECK(bottom && data);
    CHECK(SelectObject(dc, bottom));
    CHECK(SetPixelV(dc, 1, 0, RGB(0, 0, 255)));
    GdiFlush();
    CHECK((static_cast<uint32_t *>(data)[(H - 1) * W + 1] & 0xffffff) == 255);
    SelectObject(dc, old);
    CHECK(DeleteObject(bottom));
    CHECK(DeleteDC(dc));
    std::puts("PASS gditest");
    return 0;
}
