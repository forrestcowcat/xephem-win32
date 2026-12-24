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
// platform.h: what the files of this folder tell each other.  YOURS on Linux without Qt: xcb for windows and input,
// X.Org's mi for shapes, FreeType + fontconfig for text, Win32RHI (Vulkan) or XPutImage to the screen.
#pragma once
#include "../core/drawing.h"
#include <functional>
#include <xcb/xcb.h>
namespace yours::platform {
// ---- spans.cpp: rows of pixels through a DC's clip
class Rows {
  public:
    explicit Rows(const Draw &);
    // The clipped pieces of row y, x0 <= x < x1, in DC coordinates; put(pixels, first x, count).
    void span(int x0, int x1, int y, const std::function<void(uint32_t *, int, int)> &put) const;
    void fill(int x0, int x1, int y, uint32_t rgb, bool toggle = false) const;
    uint32_t *at(int x, int y) const; // nullptr: clipped
  private:
    const Draw &d;
};
inline uint32_t pixel(COLORREF c) { return (c & 255) << 16 | (c & 0xff00) | ((c >> 16) & 255); }
// ---- shapes.cpp
void line(const Draw &, RECT);
void oval(const Draw &, RECT);
void box(const Draw &, RECT);
void roundBox(const Draw &, RECT, int cx, int cy);
// ---- text.cpp
void text(const Draw &, POINT, const std::wstring &);
void closeFonts();
std::string utf8(const std::wstring &);
// ---- screen.cpp: a window's picture to the X server
struct Shown; // one per top-level window
Shown *openScreen(xcb_connection_t *, xcb_screen_t *, xcb_window_t);
void closeScreen(Shown *);
void show(Shown *, const Bitmap &);
void stopScreen();
const char *screenWay(); // "Vulkan on ..." or "XPutImage"
} // namespace yours::platform
