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
// Paths (W8, CowKit 0.38.08): lines and Bezier curves, filled or drawn.  Curves become short straight lines at once.
#include "../core/drawing.h"
#include <cmath>
namespace yours {
struct Figure {
    std::vector<POINT> p;
    bool closed;
};
struct Path {
    std::vector<Figure> figures;
    bool taking{};
};
namespace {
std::map<HDC, Path> paths;
std::map<HDC, int> modes; // SetPolyFillMode
bool take(HDC h, Path &out) {
    auto i = paths.find(h);
    if (i == paths.end() || i->second.taking)
        return false;
    out = std::move(i->second);
    paths.erase(i);
    return true;
}
} // namespace
// From MoveToEx's place to another one: true, it went into the path and is not drawn
bool pathLine(HDC h, POINT from, POINT to) {
    auto i = paths.find(h);
    if (i == paths.end() || !i->second.taking)
        return false;
    auto &f = i->second.figures;
    if (f.empty() || f.back().closed || f.back().p.back().x != from.x || f.back().p.back().y != from.y)
        f.push_back({{from}, false});
    f.back().p.push_back(to);
    return true;
}
} // namespace yours
using namespace yours;
BOOL BeginPath(HDC h) {
    if (!GetDeviceCaps(h, PLANES))
        return FALSE;
    paths[h] = {{}, true};
    return TRUE;
}
BOOL EndPath(HDC h) {
    auto i = paths.find(h);
    if (i == paths.end() || !i->second.taking)
        return FALSE;
    i->second.taking = false;
    return TRUE;
}
BOOL AbortPath(HDC h) { return paths.erase(h) != 0; }
BOOL CloseFigure(HDC h) {
    auto i = paths.find(h);
    if (i == paths.end() || !i->second.taking)
        return FALSE;
    if (!i->second.figures.empty()) {
        auto &f = i->second.figures.back();
        f.closed = true;
        MoveToEx(h, f.p.front().x, f.p.front().y, nullptr); // where the next line begins
    }
    return TRUE;
}
int SetPolyFillMode(HDC h, int mode) {
    int old = modes.count(h) ? modes[h] : ALTERNATE;
    if (mode == ALTERNATE)
        modes.erase(h);
    else
        modes[h] = mode;
    return old;
}
BOOL PolyBezierTo(HDC h, const POINT *p, DWORD n) {
    if (!p || !n || n % 3)
        return FALSE;
    for (DWORD i = 0; i < n; i += 3) {
        POINT a{};
        MoveToEx(h, 0, 0, &a);
        MoveToEx(h, a.x, a.y, nullptr);
        double size = 0;
        for (int k = 0; k < 3; ++k) {
            auto u = k ? p[i + DWORD(k) - 1] : a, v = p[i + DWORD(k)];
            size += std::hypot(double(v.x) - u.x, double(v.y) - u.y);
        }
        const int steps = std::max(1, std::min(200, int(size / 3)));
        for (int s = 1; s <= steps; ++s) {
            double t = double(s) / steps, q = 1 - t;
            auto at = [&](double w, double x, double y, double z) { return q * q * q * w + 3 * q * q * t * x + 3 * q * t * t * y + t * t * t * z; };
            LineTo(h, int(std::lround(at(a.x, p[i].x, p[i + 1].x, p[i + 2].x))), int(std::lround(at(a.y, p[i].y, p[i + 1].y, p[i + 2].y))));
        }
    }
    return TRUE;
}
BOOL StrokePath(HDC h) {
    Path path;
    if (!take(h, path))
        return FALSE;
    for (auto &f : path.figures) {
        if (f.closed)
            f.p.push_back(f.p.front());
        Polyline(h, f.p.data(), int(f.p.size()));
    }
    return TRUE;
}
BOOL FillPath(HDC h) { // each row's stretches, by the middles of the pixels
    Path path;
    if (!take(h, path))
        return FALSE;
    const bool winding = modes.count(h) && modes[h] == WINDING;
    int top = INT32_MAX, bottom = INT32_MIN;
    for (auto &f : path.figures)
        for (auto &p : f.p) {
            top = std::min(top, int(p.y));
            bottom = std::max(bottom, int(p.y));
        }
    top = std::max(top, -32768);
    bottom = std::min(bottom, 32768);
    std::vector<std::pair<double, int>> cuts;
    for (int y = top; y < bottom; ++y) {
        const double m = y + 0.5;
        cuts.clear();
        for (auto &f : path.figures)
            for (size_t i = 0; i < f.p.size(); ++i) {
                auto a = f.p[i], b = f.p[(i + 1) % f.p.size()]; // an open figure is closed for this
                if ((a.y <= m) != (b.y <= m))
                    cuts.push_back({a.x + (m - a.y) * (double(b.x) - a.x) / (double(b.y) - a.y), a.y < b.y ? 1 : -1});
            }
        std::sort(cuts.begin(), cuts.end());
        int turns = 0;
        for (size_t i = 0; i + 1 < cuts.size(); ++i) {
            turns += winding ? cuts[i].second : 1;
            if (winding ? !turns : !(turns & 1))
                continue;
            int x0 = int(std::ceil(cuts[i].first - 0.5)), x1 = int(std::ceil(cuts[i + 1].first - 0.5));
            if (x1 > x0)
                PatBlt(h, x0, y, x1 - x0, 1, PATCOPY);
        }
    }
    return TRUE;
}
