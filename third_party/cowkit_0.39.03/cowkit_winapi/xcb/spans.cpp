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
#include "platform.h"
#include <cmath>
namespace yours::platform {
Rows::Rows(const Draw &x) : d(x) {}
// What a clip leaves of row y: [a, b)
static std::pair<int, int> row(const Clip &c, int y) {
    auto &r = c.box;
    if (y < r.top || y >= r.bottom || r.left >= r.right)
        return {0, 0};
    int in = 0;
    if (c.rx > 0 && c.ry > 0) {
        double a = std::min<double>(c.rx, r.right - r.left) / 2, b = std::min<double>(c.ry, r.bottom - r.top) / 2;
        double mid = y + .5, off = mid < r.top + b ? r.top + b - mid : mid > r.bottom - b ? mid - (r.bottom - b) : 0;
        if (off > 0)
            in = int(std::floor(a - a * std::sqrt(std::max(0., 1 - off * off / (b * b))) + .5));
    }
    return {r.left + in, r.right - in};
}
void Rows::span(int x0, int x1, int y, const std::function<void(uint32_t *, int, int)> &put) const {
    auto &b = *d.image;
    int ox = d.origin.x;
    y += d.origin.y;
    if (y < 0 || y >= b.h)
        return;
    std::vector<std::pair<int, int>> parts{{std::max(0, x0 + ox), std::min(b.w, x1 + ox)}};
    auto cut = [&](const std::vector<Clip> &list) {
        for (auto &c : list) {
            auto k = row(c, y);
            std::vector<std::pair<int, int>> next;
            for (auto p : parts) {
                auto add = [&](int l, int r) {
                    if (l < r)
                        next.push_back({l, r});
                };
                if (!c.exclude)
                    add(std::max(p.first, k.first), std::min(p.second, k.second));
                else if (k.first >= k.second)
                    add(p.first, p.second);
                else {
                    add(p.first, std::min(p.second, k.first));
                    add(std::max(p.first, k.second), p.second);
                }
            }
            parts.swap(next);
        }
    };
    cut(d.bounds);
    cut(d.clip);
    auto start = b.pixels.data() + size_t(b.bottom ? b.h - 1 - y : y) * b.w;
    for (auto p : parts)
        if (p.first < p.second)
            put(start + p.first, p.first - ox, p.second - p.first);
}
void Rows::fill(int x0, int x1, int y, uint32_t rgb, bool toggle) const {
    span(x0, x1, y, [&](uint32_t *p, int, int n) {
        if (toggle)
            for (int i = 0; i < n; ++i)
                p[i] = (p[i] ^ rgb) & 0xffffff;
        else
            std::fill_n(p, n, rgb);
    });
}
uint32_t *Rows::at(int x, int y) const {
    uint32_t *found = nullptr;
    span(x, x + 1, y, [&](uint32_t *p, int, int) { found = p; });
    return found;
}
// ---- the operations GDI asks for (core/drawing.h)
bool draw(const Draw &d, Command &cmd) {
    Rows rows(d);
    auto r = cmd.r;
    switch (cmd.op) {
    case Op::Read:
    case Op::Pixel: {
        auto p = rows.at(r.left, r.top);
        if (!p)
            return false;
        if (cmd.op == Op::Read)
            cmd.color = RGB(*p >> 16, *p >> 8, *p);
        else
            *p = pixel(cmd.color);
        return true;
    }
    case Op::Fill:
        for (int y = r.top; y < r.bottom; ++y)
            rows.fill(r.left, r.right, y, pixel(cmd.color), d.rop == R2_XORPEN);
        return true;
    case Op::Frame:
        if (empty(r))
            return true;
        for (int y = r.top; y < r.bottom; ++y)
            if (y == r.top || y == r.bottom - 1)
                rows.fill(r.left, r.right, y, pixel(cmd.color));
            else {
                rows.fill(r.left, r.left + 1, y, pixel(cmd.color));
                rows.fill(r.right - 1, r.right, y, pixel(cmd.color));
            }
        return true;
    case Op::Copy: {
        if (!cmd.src || empty(r))
            return false;
        auto &s = *cmd.src;
        int w = r.right - r.left, h = r.bottom - r.top;
        if (cmd.dx < 0 || cmd.dy < 0 || cmd.dx + w > s.w || cmd.dy + h > s.h)
            return false;
        auto from = [&](int y) {
            y += cmd.dy;
            return s.pixels.data() + size_t(s.bottom ? s.h - 1 - y : y) * s.w + cmd.dx;
        };
        // A copy inside one bitmap (scrolling) may overlap itself.
        std::vector<uint32_t> own;
        if (cmd.src == d.image) {
            own.reserve(size_t(w) * h);
            for (int y = 0; y < h; ++y)
                own.insert(own.end(), from(y), from(y) + w);
        }
        for (int y = 0; y < h; ++y) {
            auto line = own.empty() ? from(y) : own.data() + size_t(y) * w;
            rows.span(r.left, r.right, r.top + y,
                      [&](uint32_t *p, int x, int n) { std::copy_n(line + (x - r.left), n, p); });
        }
        return true;
    }
    case Op::Line:
        line(d, r);
        return true;
    case Op::Oval:
        oval(d, r);
        return true;
    case Op::Box:
        box(d, r);
        return true;
    case Op::Round:
        roundBox(d, r, cmd.dx, cmd.dy);
        return true;
    case Op::Text:
        text(d, {r.left, r.top}, cmd.text);
        return true;
    }
    return false;
}
} // namespace yours::platform
