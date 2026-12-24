/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_x11: libX11 for programs that link against X, with no X server: windows, drawing and
 * input through a backend (Qt 6 in cowkit_x11/qt; a Win32 GDI one is planned). Written from
 * scratch; the libX11 source files that do not talk to an X server are compiled as they are, and
 * these files take the place of the ones that do, one file each, under the same names.
 * Its first use: porting Consed to Windows with its own Motif code unchanged (the Consed 29 Motif
 * line, tier 3b). Consed was written by David Gordon in Phil Green's group at the University of
 * Washington (Department of Genome Sciences). With thanks to the University of Washington, and
 * to Phil Green, David Gordon and Brent Ewing, whose permission to port Consed made all of this
 * possible. Consed first came to its author in Gerard McNeil's bioinformatics course at York
 * College, City University of New York -- a course its author then dropped.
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
// xraster.cpp -- X's own pixel rules where they are exact and a painting library's are not
// (tier 3b M4.5, requested by Forrest Cowcat). Found by tests/xdifftest.c, which compares cowkit_x11's
// pixels with a real X server's: QPainter's aliased lines and polygon edges pick other pixels than
// the X server does. So the pixels are chosen here, on the X side, the X server's way, and every
// backend only fills the runs of pixels it is given (be::fillRects: the GC's function, plane mask,
// fill style and clipping as for any fill). The rules are those of the X.Org server (MIT licence)
// in VcXsrv, which tier 2 built: fb/fbseg.c, fb/fbbits.h (POLYLINE), fb/fbline.c, mi/miline.h,
// mi/mipolyrect.c; polygons by the protocol's rule as mi/mipoly.c applies it.
//
//   zero-width lines: fb's Bresenham. Its tie-breaking "bias" (miline.h) is 0 in practice: the X.Org
//     server sets DEFAULTZEROLINEBIAS in miScreenInit, but a real server (Xvfb 21.1, the same code as
//     VcXsrv's) draws every octant as with bias 0 -- xdifftest's thin_lines case shows it pixel for
//     pixel, and bias 0 is the only setting that matches. So: on an exact tie the minor axis steps.
//     The last point of a polyline only
//     with a cap other than CapNotLast, and -- on the server's fast path (solid line, solid fill,
//     one clip rectangle) -- not when the polyline ends where it began; each segment of
//     XDrawSegments with its last point; dashes counted pixel by pixel along the line, going on
//     from segment to segment of a polyline, starting again for each segment of XDrawSegments.
//   polygons: a pixel (x, y) is inside when the point (x, y) is, left and top edges inside, right
//     and bottom edges outside (both fill rules).
#include "cowx11.h"
#include "scenetap.h"   // [patched] 0.37.35.10

#include <algorithm>

namespace cowx11 {

namespace {

// pixels gathered into runs (a row or a column of pixels next to each other), so the backend fills
// few rectangles. A line never repeats a pixel, so merging never hides a second GXxor.
struct Runs {
    std::vector<be::Rect>& out;
    bool open = false;
    be::Rect r = { 0, 0, 0, 0 };
    explicit Runs(std::vector<be::Rect>& o) : out(o) {}
    void add(int x, int y)
    {
        if (open) {
            if (r.h == 1 && y == r.y && x == r.x + r.w) { r.w++; return; }
            if (r.h == 1 && y == r.y && x == r.x - 1) { r.x--; r.w++; return; }
            if (r.w == 1 && x == r.x && y == r.y + r.h) { r.h++; return; }
            if (r.w == 1 && x == r.x && y == r.y - 1) { r.y--; r.h++; return; }
            out.push_back(r);
        }
        r = { x, y, 1, 1 };
        open = true;
    }
    void flush()
    {
        if (open)
            out.push_back(r);
        open = false;
    }
};

const int kXDecreasing = 4, kYDecreasing = 2, kYMajor = 1;
const unsigned kBias = 0;   // what the real server does (see above), not miline.h's DEFAULTZEROLINEBIAS

struct Dash {
    bool on = false;            // a dashed line
    bool doubleDash = false;    // LineDoubleDash: the gaps in the background colour
    int length = 4;             // the GC's one dash value: on and off alike (X: a list of two equal values)
};

// one zero-width segment, fbSegment + fbBresSolid / fbBresDash
void zeroSegment(int x1, int y1, int x2, int y2, bool drawLast, int& dashOffset, const Dash& dash, Runs& fg, Runs& bg)
{
    int adx = x2 - x1, ady = y2 - y1, sdx = 1, sdy = 1, octant = 0;
    if (adx < 0) { adx = -adx; sdx = -1; octant |= kXDecreasing; }
    if (ady < 0) { ady = -ady; sdy = -1; octant |= kYDecreasing; }
    bool xAxis;
    int e, e1, e2, len;
    if (adx > ady) {
        xAxis = true;
        e1 = ady << 1;
        e2 = e1 - (adx << 1);
        e = e1 - adx;
        len = adx;
    } else {
        xAxis = false;
        e1 = adx << 1;
        e2 = e1 - (ady << 1);
        e = e1 - ady;
        octant |= kYMajor;
        len = ady;
    }
    e -= (int)((kBias >> octant) & 1);   // FIXUP_ERROR
    int e3 = e2 - e1;
    e -= e1;
    if (drawLast)
        len++;
    // the dash state at the first pixel (FbDashInit), the list being { length, length }
    int dashLen = dash.length > 0 ? dash.length : 1;
    bool even = true;
    int remain = dashLen;
    if (dash.on) {
        int off = dashOffset % (2 * dashLen);
        if (off < 0)
            off += 2 * dashLen;
        if (off >= dashLen) {
            off -= dashLen;
            even = false;
        }
        remain = dashLen - off;
    }
    dashOffset += len;
    int x = x1, y = y1;
    while (len-- > 0) {
        if (!dash.on || even)
            fg.add(x, y);
        else if (dash.doubleDash)
            bg.add(x, y);
        if (xAxis) {
            x += sdx;
            e += e1;
            if (e >= 0) { y += sdy; e += e3; }
        } else {
            y += sdy;
            e += e1;
            if (e >= 0) { x += sdx; e += e3; }
        }
        if (dash.on && --remain == 0) {
            remain = dashLen;
            even = !even;
        }
    }
}

Dash dashOf(const be::PaintState& st)
{
    Dash d;
    d.on = st.lineStyle != LineSolid;
    d.doubleDash = st.lineStyle == LineDoubleDash;
    d.length = st.dashLength;
    return d;
}

// fbPolyLine: the fast path (POLYLINE in fbbits.h) for solid lines filled solid with one clip
// rectangle, fbZeroLine otherwise; they differ only in the last point of a closed polyline
bool serverFastPath(const be::PaintState& st)
{
    return st.lineStyle == LineSolid && st.fillStyle == FillSolid && (st.noClip || st.clip.size() == 1);
}

void fillRuns(const be::PaintState& st, const std::vector<be::Rect>& fg, const std::vector<be::Rect>& bg)
{
    if (!fg.empty())
        be::fillRects(st, fg.data(), (int)fg.size());
    if (!bg.empty()) {
        be::PaintState b = st;
        b.fg = st.bg;
        be::fillRects(b, bg.data(), (int)bg.size());
    }
}

// [patched] 0.37.35.02, found while porting XEphem (its Windows interface's XCanvas, checked against
// Xvfb by tests/xcanvas_test.cpp): two things the server does segment by segment.
// (1) LineDoubleDash: fbBresDash puts the foreground and background pixels of one segment as it
// walks, and the segments one after the other -- where segments cross, the later one's pixel is the
// one left, foreground or background.  So for double dashes each segment's runs are filled at once.
void flushSegment(const be::PaintState& st, const Dash& dash, Runs& fg, Runs& bg,
                  std::vector<be::Rect>& fgr, std::vector<be::Rect>& bgr)
{
    if (!dash.doubleDash)
        return;
    fg.flush();
    bg.flush();
    fillRuns(st, fgr, bgr);
    fgr.clear();
    bgr.clear();
}

// (2) fbbits.h POLYLINE leaves out a closed polyline's last point only while it draws the last
// segment itself; a segment with an end outside the composite clip's extents goes to fbSegment,
// which draws the last point whenever the cap asks for it (so GXxor rectangles reaching past the
// window's edge lose their first corner, as on the server).  The extents, in drawable coordinates
// (isClipped: inside means ul <= p <= lr).
bool insideClipExtents(const be::PaintState& st, const be::Point& p)
{
    int x0 = 0, y0 = 0;   // the composite clip: the clip rectangle within the drawable (its surface)
    int x1 = st.surface ? be::surfaceWidth(st.surface) : 0;
    int y1 = st.surface ? be::surfaceHeight(st.surface) : 0;
    if (!st.noClip && !st.clip.empty()) {
        x0 = std::max(x0, st.clip[0].x); y0 = std::max(y0, st.clip[0].y);
        x1 = std::min(x1, st.clip[0].x + st.clip[0].w); y1 = std::min(y1, st.clip[0].y + st.clip[0].h);
    }
    int x = p.x + st.ox, y = p.y + st.oy;
    return x >= x0 && y >= y0 && x < x1 && y < y1;
}

}  // namespace

void drawZeroWidthLines(const be::PaintState& st, const be::Point* p, int n)
{
    if (n <= 0)
        return;
    scene::Tap tap(st);   // [patched] 0.37.35.10
    tap.lines(p, n);
    std::vector<be::Rect> fgr, bgr;
    Runs fg(fgr), bg(bgr);
    Dash dash = dashOf(st);
    bool capLast = st.capStyle != CapNotLast;
    if (n == 1) {
        return;                                    // fbZeroLine: no segment, nothing drawn
    } else {
        bool fast = serverFastPath(st);
        int off = fast ? 0 : st.dashOffset;
        for (int i = 1; i < n; ++i) {
            bool last = i == n - 1;
            bool drawLast = last && capLast;
            if (last && fast && p[i].x == p[0].x && p[i].y == p[0].y
                && insideClipExtents(st, p[i - 1]) && insideClipExtents(st, p[i]))   // 0.37.35.02
                drawLast = false;                  // POLYLINE: a closed polyline's first point is not drawn twice
            zeroSegment(p[i - 1].x, p[i - 1].y, p[i].x, p[i].y, drawLast, off, dash, fg, bg);
            flushSegment(st, dash, fg, bg, fgr, bgr);   // 0.37.35.02
        }
    }
    fg.flush();
    bg.flush();
    fillRuns(st, fgr, bgr);
}

void drawZeroWidthSegments(const be::PaintState& st, const be::Seg* s, int n)
{
    scene::Tap tap(st);   // [patched] 0.37.35.10
    tap.segments(s, n);
    std::vector<be::Rect> fgr, bgr;
    Runs fg(fgr), bg(bgr);
    Dash dash = dashOf(st);
    bool capLast = st.capStyle != CapNotLast;
    for (int i = 0; i < n; ++i) {
        int off = st.dashOffset;                   // each segment starts the dashes again
        zeroSegment(s[i].x1, s[i].y1, s[i].x2, s[i].y2, capLast, off, dash, fg, bg);
        flushSegment(st, dash, fg, bg, fgr, bgr);   // 0.37.35.02
    }
    fg.flush();
    bg.flush();
    fillRuns(st, fgr, bgr);
}

// mipolyrect.c: solid JoinMiter wide outlines are four filled rectangles; everything else a closed
// polyline of five points (zero width here; wide ones go to the backend's own lines)
bool drawRectangleOutlines(const be::PaintState& st, const be::Rect* r, int n)
{
    if (st.lineStyle == LineSolid && st.joinStyle == JoinMiter && st.lineWidth != 0) {
        // [patched] 0.37.16, requested by Forrest Cowcat: a 0 x 0 rectangle is a wide line of length 0 for
        // the X server (its cap decides what shows): the whole call goes to mipolyrect.c itself (midraw.cpp)
        for (int i = 0; i < n; ++i)
            if (r[i].w == 0 && r[i].h == 0)
                return false;
        std::vector<be::Rect> out;
        int o2 = st.lineWidth, o1 = o2 >> 1, o3 = o2 - o1;
        for (int i = 0; i < n; ++i) {
            int x = r[i].x, y = r[i].y, w = r[i].w, h = r[i].h;
            if (w == 0 && h == 0) {
                continue;   // not reached since 0.37.16 (handed to mipolyrect.c above)
            } else if (h < o2 || w < o1) {
                be::Rect t;
                if (h == 0) { t.x = x; t.w = w; } else { t.x = x - o1; t.w = w + o2; }
                if (w == 0) { t.y = y; t.h = h; } else { t.y = y - o1; t.h = h + o2; }
                out.push_back(t);
            } else {
                out.push_back({ x - o1, y - o1, w + o2, o2 });
                out.push_back({ x - o1, y + o3, o2, h - o2 });
                out.push_back({ x + w - o1, y + o3, o2, h - o2 });
                out.push_back({ x - o1, y + h - o1, w + o2, o2 });
            }
        }
        scene::Tap tap(st);   // [patched] 0.37.35.10
        tap.rects(out.data(), (int)out.size());
        if (!out.empty())
            be::fillRects(st, out.data(), (int)out.size());
        return true;
    }
    if (st.lineWidth != 0)
        return false;                              // wide, dashed or not mitred: the backend's lines
    for (int i = 0; i < n; ++i) {
        be::Point p[5] = { { r[i].x, r[i].y }, { r[i].x + r[i].w, r[i].y }, { r[i].x + r[i].w, r[i].y + r[i].h },
                           { r[i].x, r[i].y + r[i].h }, { r[i].x, r[i].y } };
        drawZeroWidthLines(st, p, 5);
    }
    return true;
}

// X's polygon fill: scan each row y at the point y itself; a pixel x is in when xl <= x < xr for a
// span [xl, xr) between edge crossings (even-odd: pairs; winding: where the count is not 0).
// Crossings are exact (integer vertices: x = ceil of a fraction).
void fillPolygonSpans(const be::PaintState& st, const be::Point* p, int n)
{
    if (n < 3)
        return;
    scene::Tap tap(st);   // [patched] 0.37.35.10
    tap.polygon(p, n);
    int ymin = p[0].y, ymax = p[0].y;
    for (int i = 1; i < n; ++i) {
        ymin = std::min(ymin, p[i].y);
        ymax = std::max(ymax, p[i].y);
    }
    std::vector<be::Rect> out;
    std::vector<std::pair<long long, int>> xs;     // ceil(crossing x), direction
    bool winding = st.fillRule == WindingRule;
    for (int y = ymin; y < ymax; ++y) {
        xs.clear();
        for (int i = 0; i < n; ++i) {
            const be::Point& a = p[i];
            const be::Point& b = p[(i + 1) % n];
            if (a.y == b.y)
                continue;
            int lo = std::min(a.y, b.y), hi = std::max(a.y, b.y);
            if (y < lo || y >= hi)
                continue;
            // x = a.x + (y - a.y) * (b.x - a.x) / (b.y - a.y), rounded up
            long long num = (long long)a.x * (b.y - a.y) + (long long)(y - a.y) * (b.x - a.x);
            long long den = b.y - a.y;
            if (den < 0) { num = -num; den = -den; }
            long long c = num >= 0 ? (num + den - 1) / den : -((-num) / den);
            xs.push_back({ c, b.y > a.y ? 1 : -1 });
        }
        std::sort(xs.begin(), xs.end());
        if (!winding) {
            for (size_t k = 0; k + 1 < xs.size(); k += 2)
                if (xs[k + 1].first > xs[k].first)
                    out.push_back({ (int)xs[k].first, y, (int)(xs[k + 1].first - xs[k].first), 1 });
        } else {
            int count = 0;
            for (size_t k = 0; k + 1 < xs.size(); ++k) {
                count += xs[k].second;
                if (count != 0 && xs[k + 1].first > xs[k].first)
                    out.push_back({ (int)xs[k].first, y, (int)(xs[k + 1].first - xs[k].first), 1 });
            }
        }
    }
    if (!out.empty())
        be::fillRects(st, out.data(), (int)out.size());
}

}  // namespace cowx11
