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
#include "../core/state.h"
#include <winver.h>
namespace yours {
struct Resource {
    std::wstring type, name; // "#5" for a number
    uint32_t language{};
    const unsigned char *data{};
    size_t size{};
};
const Resource *resource(HMODULE, LPCWSTR name, LPCWSTR type);
struct Reader { // the numbers and texts of a template, which are not aligned as here and have 16-bit letters
    const unsigned char *p, *end, *begin;
    explicit Reader(const Resource &r) : p(r.data), end(r.data + r.size), begin(r.data) {}
    Reader(const void *at, size_t n) : p(static_cast<const unsigned char *>(at)), end(p + n), begin(p) {}
    uint32_t word() {
        if (end - p < 2) {
            p = end;
            return 0;
        }
        p += 2;
        return uint32_t(p[-2]) | uint32_t(p[-1]) << 8;
    }
    uint32_t dword() {
        auto a = word();
        return a | word() << 16;
    }
    int coord() { return int16_t(word()); }
    std::wstring text() {
        std::wstring s;
        while (end - p >= 2)
            if (auto c = word())
                s += wchar_t(c);
            else
                break;
        return s;
    }
    bool id(uint32_t &n, std::wstring &s) { // 0xffff and a number, or a text: true for the number
        if (end - p >= 2 && p[0] == 0xff && p[1] == 0xff) {
            p += 2;
            n = word();
            return true;
        }
        s = text();
        return false;
    }
    void align() { p = begin + std::min<size_t>(size_t(end - begin), (size_t(p - begin) + 3) & ~size_t(3)); }
    bool done() const { return p >= end; }
};
} // namespace yours
