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
// Picture.h -- CowKit 0.39.02 (the interface only; what is behind it: NOT PORTED YET), requested by Forrest Cowcat ("先得按能复用 设计 之后再用"): what the desk's files hand each
// other.  Plain C++17: no Qt, no Android, no Win32, no program's name in any file of this folder's headers.
//
// Three rulers, never mixed (a type each, so that the compiler says so):
//   Glass   the phone's own pixels, where fingers are            (2340 x 1080)
//   Desk    the desktop's pixels = Win32's screen coordinates    (UI Size 200%: 1170 x 540)
//   Picture the pixels of a window's picture: Desk pixels x its scale (1: as today; 2: drawn sharp for 200%)
#pragma once
#include <cstdint>
namespace yours::desk {
struct GlassPoint { double x = 0, y = 0; };
struct Point { int x = 0, y = 0; };             // Desk
struct Size { int w = 0, h = 0; };              // Desk
struct Rect { int x = 0, y = 0, w = 0, h = 0; }; // Desk
struct Edges { int left = 0, top = 0, right = 0, bottom = 0; }; // Glass: the camera's hole, Android's bars, its keyboard
// 0xAARRGGBB, rows from the top, `stride` pixels from one to the next.  Only looked at during the call it is given to.
// The alpha counts for icons, the pointer and the wallpaper; a window's picture is opaque.
struct Picture {
    const uint32_t *pixels = nullptr;
    int w = 0, h = 0, stride = 0;
};
using Id = std::uintptr_t; // a window: the caller's own number for it (YOURS: the HWND).  0: none
} // namespace yours::desk
