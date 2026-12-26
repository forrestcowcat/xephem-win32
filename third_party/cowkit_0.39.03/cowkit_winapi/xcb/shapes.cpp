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
// Lines, ellipses and rectangles.  Wide lines and ellipses come from the X.Org server's mi code (cowkit_x11/core/mi,
// MIT, unchanged) as spans; one-pixel lines are GDI's own kind: the last point is not drawn.
#include "../../cowkit_x11/core/mi/mibridge.h"
#include "platform.h"
#include <cmath>
namespace yours::platform {
namespace {
struct Paint {
    const Draw &d;
    Rows rows{d};
    void row(int x0, int x1, int y, uint32_t c) { rows.fill(x0, x1, y, c, d.rop == R2_XORPEN); }
};
void spans(void *p, int n, const int *xy, const int *w, unsigned long c) {
    for (int i = 0; i < n; ++i)
        static_cast<Paint *>(p)->row(xy[2 * i], xy[2 * i] + w[i], xy[2 * i + 1], uint32_t(c));
}
void rects(void *p, int n, const int *r, unsigned long c) {
    for (; n--; r += 4)
        for (int y = 0; y < r[3]; ++y)
            static_cast<Paint *>(p)->row(r[0], r[0] + r[2], r[1] + y, uint32_t(c));
}
void thin(Paint &p, int x, int y, int x1, int y1, uint32_t c) {
    int dx = std::abs(x1 - x), dy = -std::abs(y1 - y), sx = x < x1 ? 1 : -1, sy = y < y1 ? 1 : -1, e = dx + dy;
    if (!dy) {
        if (sx > 0)
            p.row(x, x1, y, c);
        else
            p.row(x1 + 1, x + 1, y, c);
        return;
    }
    while (x != x1 || y != y1) {
        p.row(x, x + 1, y, c);
        int t = 2 * e;
        if (t >= dy) {
            e += dy;
            x += sx;
        }
        if (t <= dx) {
            e += dx;
            y += sy;
        }
    }
}
void lines(void *p, int n, const int *xy, unsigned long c) {
    for (int i = 0; i + 1 < n; ++i)
        thin(*static_cast<Paint *>(p), xy[2 * i], xy[2 * i + 1], xy[2 * i + 2], xy[2 * i + 3], uint32_t(c));
}
// X's numbers: LineSolid 0, CapRound 2, JoinRound 1 / JoinMiter 0, FillSolid 0, GXcopy 3, ArcPieSlice 1
CowkitMiParams params(const Draw &d, COLORREF c, int width) {
    CowkitMiParams m{};
    m.lineWidth = width;
    m.capStyle = 2;
    m.joinStyle = 1;
    m.alu = 3;
    m.arcMode = 1;
    m.fg = pixel(c);
    m.drawW = d.image->w;
    m.drawH = d.image->h;
    return m;
}
} // namespace
void line(const Draw &d, RECT r) {
    if (!d.pen)
        return;
    Paint p{d};
    if (d.width <= 1)
        return thin(p, r.left, r.top, r.right, r.bottom, pixel(d.ink));
    auto m = params(d, d.ink, d.width);
    CowkitMiSink sink{&p, spans, rects, lines};
    int xy[]{r.left, r.top, r.right, r.bottom};
    cowkitMiWideLines(&m, &sink, 2, xy);
}
void oval(const Draw &d, RECT r) {
    if (empty(r))
        return;
    Paint p{d};
    CowkitMiSink sink{&p, spans, rects, lines};
    int at[]{r.left, r.top, r.right - r.left - (d.pen ? 1 : 0), r.bottom - r.top - (d.pen ? 1 : 0), 0, 360 * 64};
    if (d.brush) {
        auto m = params(d, d.fill, 0);
        cowkitMiFillArcs(&m, &sink, 1, at);
    }
    if (d.pen) {
        auto m = params(d, d.ink, std::max(1, d.width));
        cowkitMiArcs(&m, &sink, 1, at);
    }
}
void box(const Draw &d, RECT r) {
    if (empty(r))
        return;
    Paint p{d};
    int pen = d.pen ? std::max(1, d.width) : 0, lo = pen / 2, hi = pen - lo - (pen ? 1 : 0);
    // GDI's pen is centred on the outline, whose right and bottom are one pixel in.
    RECT out{r.left - lo, r.top - lo, r.right + hi, r.bottom + hi};
    RECT in = pen ? RECT{out.left + pen, out.top + pen, out.right - pen, out.bottom - pen} : r;
    for (int y = out.top; y < out.bottom; ++y) {
        bool inner = y >= in.top && y < in.bottom && in.left < in.right;
        if (!inner) {
            if (pen)
                p.row(out.left, out.right, y, pixel(d.ink));
            continue;
        }
        if (pen) {
            p.row(out.left, in.left, y, pixel(d.ink));
            p.row(in.right, out.right, y, pixel(d.ink));
        }
        if (d.brush)
            p.row(in.left, in.right, y, pixel(d.fill));
    }
}
void roundBox(const Draw &d, RECT r, int cx, int cy) {
    if (empty(r))
        return;
    Paint p{d};
    // How far row y of a rounded box is in from its sides; -1: outside
    auto inset = [&](RECT q, double a, double b, int y) {
        if (y < q.top || y >= q.bottom || q.left >= q.right)
            return -1;
        a = std::max(0., std::min(a, (q.right - q.left) / 2.));
        b = std::max(0., std::min(b, (q.bottom - q.top) / 2.));
        double mid = y + .5, off = mid < q.top + b ? q.top + b - mid : mid > q.bottom - b ? mid - q.bottom + b : 0;
        return off > 0 ? int(a - a * std::sqrt(std::max(0., 1 - off * off / (b * b))) + .5) : 0;
    };
    int pen = d.pen ? std::max(1, d.width) : 0;
    double a = std::abs(cx) / 2., b = std::abs(cy) / 2.;
    RECT in{r.left + pen, r.top + pen, r.right - pen, r.bottom - pen};
    for (int y = r.top; y < r.bottom; ++y) {
        int o = inset(r, a, b, y), i = inset(in, a - pen, b - pen, y);
        int l = r.left + o, e = r.right - o;
        if (i < 0) {
            if (pen)
                p.row(l, e, y, pixel(d.ink));
            continue;
        }
        int il = std::min(e, std::max(l + pen, in.left + i)), ie = std::max(il, std::min(e - pen, in.right - i));
        if (pen) {
            p.row(l, il, y, pixel(d.ink));
            p.row(ie, e, y, pixel(d.ink));
        }
        if (d.brush)
            p.row(il, ie, y, pixel(d.fill));
    }
}
} // namespace yours::platform
