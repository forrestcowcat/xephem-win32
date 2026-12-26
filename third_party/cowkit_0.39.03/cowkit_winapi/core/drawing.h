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
#pragma once
#include "state.h"
namespace yours {
bool pathLine(HDC, POINT, POINT); // path.cpp
struct Bitmap {
    int w = 0, h = 0;
    bool bottom = false;
    std::vector<uint32_t> pixels;
    bool resize(int x, int y) {
        if (x <= 0 || y <= 0 || x > 32768 || y > 32768 || uint64_t(x) * y > 67108864)
            return false;
        if (x != w || y != h) {
            pixels.assign(size_t(x) * y, 0);
            w = x;
            h = y;
        }
        return true;
    }
};
using Surface = std::shared_ptr<Bitmap>;
struct Clip {
    RECT box;
    int rx = 0, ry = 0;
    bool exclude = false;
};
struct Draw {
    Surface image;
    POINT origin{};
    std::vector<Clip> bounds, clip;
    COLORREF ink = 0, fill = 0xffffff, text = 0, bg = 0xffffff;
    int mode = OPAQUE, rop = R2_COPYPEN, width = 1;
    UINT align = 0;
    bool pen = true, brush = true;
    LOGFONTW font{};
};
enum class Op { Fill, Frame, Line, Oval, Box, Round, Copy, Text, Pixel, Read };
struct Command {
    Op op;
    RECT r;
    int dx = 0, dy = 0;
    Surface src{};
    std::wstring text{};
    COLORREF color{};
};
Surface screen(HWND);
namespace platform {
bool draw(const Draw &, Command &);
bool metrics(const LOGFONTW &, const std::wstring &, SIZE *, TEXTMETRICW *);
HANDLE font(const void *, DWORD, DWORD *);
bool removeFont(HANDLE);
void present(HWND);
void boot();
void shutdown();
} // namespace platform
} // namespace yours
