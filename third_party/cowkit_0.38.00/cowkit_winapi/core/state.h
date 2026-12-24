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
#include "backend.h"
#include <algorithm>
#include <cstdio>
#include <map>
#include <memory>
#include <set>
#include <vector>
namespace yours {
inline void missing(const char *s) {
    static std::set<std::string> seen;
    if (seen.insert(s).second)
        std::fprintf(stderr, "NOT PORTED YET: %s\n", s);
}
struct Window {
    std::shared_ptr<struct Bitmap> surface;
    HWND id{}, parent{}, owner{};
    WNDPROC proc{};
    std::wstring title, cls;
    DWORD style{}, ex{};
    LONG_PTR data{}, cid{};
    HBRUSH bg{};
    std::map<std::wstring, HANDLE> props;
    std::vector<HWND> children;
    RECT area{}, invalid{};
    bool erase{}, dying{}, message{};
};
using Ref = std::shared_ptr<Window>;
extern std::map<HWND, Ref> live;
extern std::vector<HWND> roots;
extern HWND focused, captured, active;
extern DWORD error;
inline Ref get(HWND h) {
    auto i = live.find(h);
    return i == live.end() ? nullptr : i->second;
}
inline bool empty(RECT r) { return r.left >= r.right || r.top >= r.bottom; }
inline RECT intersection(RECT a, RECT b) {
    return {std::max(a.left, b.left), std::max(a.top, b.top), std::min(a.right, b.right),
            std::min(a.bottom, b.bottom)};
}
void key(HWND, UINT, UINT, wchar_t);
void forget(HWND);
} // namespace yours
