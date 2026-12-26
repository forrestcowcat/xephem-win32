/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_x11: libX11 for programs that link against X, with no X server: windows, drawing and
 * input through a backend (Qt 6 in cowkit_x11/qt; Win32 in cowkit_x11/win32). Written from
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
// backend.h -- cowkit_x11's backend interface: what the X side (Xlib/*.cpp) asks of the
// scenetap.cpp -- see scenetap.h.  CowKit 0.37.35.10, requested by Forrest Cowcat.
#include "scenetap.h"
#include "backend_draw.h"

#include <algorithm>
#include <unordered_map>
#include <unordered_set>

namespace cowx11 {
namespace scene {

namespace gfx = cowkit::graphics;

namespace {

struct Kept { const void* key; be::Rect at; std::unique_ptr<Scene> scene; };
struct Store {
    std::unordered_set<be::Surface> plain;
    std::unordered_map<be::Surface, std::vector<Kept>> scenes;
    std::function<void(be::Surface, std::vector<Area>&)> areas;
    std::vector<Area> found;
    int depth = 0;                    // Taps at work
    unsigned generation = 0;
};
Store& store()
{
    static Store* s = new Store;      // no destructor at exit
    if (s->generation != gfx::gpuDrawing.generation) {
        s->generation = gfx::gpuDrawing.generation;
        s->scenes.clear();
    }
    return *s;
}

gfx::Rect meet(const be::Rect& a, const be::Rect& b)
{
    const int x0 = std::max(a.x, b.x), y0 = std::max(a.y, b.y);
    const int x1 = std::min(a.x + a.w, b.x + b.w), y1 = std::min(a.y + a.h, b.y + b.h);
    return x1 > x0 && y1 > y0 ? gfx::Rect{x0, y0, x1 - x0, y1 - y0} : gfx::Rect{};
}

// its pixels as they are now
void take(Scene& s, be::Surface surface, const be::Rect& at, const gfx::Rect& r)
{
    const be::SurfaceBits b = be::surfaceBits(surface);
    const gfx::Rect k = meet({r.x, r.y, r.w, r.h}, {0, 0, b.width, b.height});
    if (k.w > 0 && b.pixels)
        s.picture(k.x - at.x, k.y - at.y, k.w, k.h, b.pixels + size_t(k.y) * size_t(b.stride) + k.x, b.stride,
                  {{0, 0, at.w, at.h}});
}

Scene* keep(be::Surface surface, const void* key, const be::Rect& at)
{
    std::vector<Kept>& v = store().scenes[surface];
    for (Kept& k : v)
        if (k.key == key) {
            if (k.at.w == at.w && k.at.h == at.h && k.at.x == at.x && k.at.y == at.y)
                return k.scene.get();
            k.at = at;                // moved or another size: from its pixels, until it is drawn again
            k.scene.reset(new Scene(at.w, at.h));
            take(*k.scene, surface, at, {at.x, at.y, at.w, at.h});
            return k.scene.get();
        }
    v.push_back({key, at, std::unique_ptr<Scene>(new Scene(at.w, at.h))});
    take(*v.back().scene, surface, at, {at.x, at.y, at.w, at.h});
    return v.back().scene.get();
}

be::Rect wholeOf(be::Surface s) { return {0, 0, be::surfaceWidth(s), be::surfaceHeight(s)}; }

bool hasOwn(be::Surface s) { return store().plain.count(s) == 0; }

}  // namespace

void plain(be::Surface s) { store().plain.insert(s); }
void resized(be::Surface s) { store().scenes.erase(s); }

void gone(be::Surface s)
{
    store().scenes.erase(s);
    store().plain.erase(s);
}

void setAreas(std::function<void(be::Surface, std::vector<Area>&)> f) { store().areas = std::move(f); }

const Scene* of(be::Surface s)
{
    return on() && s && hasOwn(s) ? keep(s, nullptr, wholeOf(s)) : nullptr;
}

const Scene* of(be::Surface top, const void* key, const be::Rect& at)
{
    return on() && top ? keep(top, key, at) : nullptr;
}

void Tap::begin()
{
    Store& s = store();
    if (s.depth || !st_.surface || st_.clipAll)
        return;
    std::vector<Area> one(1, Area{nullptr, {}});
    std::vector<Area>* list = &one;
    if (hasOwn(st_.surface))
        one[0].at = wholeOf(st_.surface);
    else {
        if (!s.areas)
            return;
        s.areas(st_.surface, s.found);
        list = &s.found;
    }
    for (const Area& a : *list) {
        Target t{nullptr, a.at, {}};
        if (st_.noClip)
            t.clips.push_back({0, 0, a.at.w, a.at.h});
        else
            for (const be::Rect& c : st_.clip) {
                gfx::Rect r = meet(c, a.at);
                if (r.w > 0)
                    t.clips.push_back({r.x - a.at.x, r.y - a.at.y, r.w, r.h});
            }
        if (t.clips.empty())
            continue;
        t.scene = keep(st_.surface, a.key, a.at);
        targets_.push_back(std::move(t));
    }
    if (targets_.empty())
        return;
    busy_ = true;
    ++s.depth;
    pen_.rgb = st_.fg & 0xffffffu;
    pen_.back = st_.bg & 0xffffffu;
    if (st_.function == 10)               // GXinvert
        pen_.rgb = pen_.back = 0xffffffu;
    pen_.invert = st_.function == 6 || st_.function == 10;
    pen_.width = st_.lineWidth;
    pen_.style = st_.lineStyle;
    pen_.cap = st_.capStyle;
    pen_.join = st_.joinStyle;
    pen_.dash = st_.dashLength;
    pen_.dashOffset = st_.dashOffset;
    pen_.winding = st_.fillRule == 1;
    pen_.chord = st_.arcMode == 0;
}

void Tap::end()
{
    if (later_)
        for (Target& t : targets_)
            for (const gfx::Rect& c : t.clips) {
                const gfx::Rect r = meet({ax0_, ay0_, ax1_ - ax0_, ay1_ - ay0_}, {c.x + t.at.x, c.y + t.at.y, c.w, c.h});
                if (r.w > 0)
                    take(*t.scene, st_.surface, t.at, r);
            }
    --store().depth;
}

void Tap::after(int x, int y, int w, int h)
{
    if (w <= 0 || h <= 0)
        return;
    x += st_.ox;
    y += st_.oy;
    if (!later_) {
        ax0_ = x;
        ay0_ = y;
        ax1_ = x + w;
        ay1_ = y + h;
        later_ = true;
    } else {
        ax0_ = std::min(ax0_, x);
        ay0_ = std::min(ay0_, y);
        ax1_ = std::max(ax1_, x + w);
        ay1_ = std::max(ay1_, y + h);
    }
}

// a pen the scene's shapes can have
bool Tap::simple() const
{
    return (st_.function == 3 || pen_.invert) && (st_.planeMask & 0xffffffu) == 0xffffffu && st_.fillStyle == 0 &&
           !st_.clipMask && !st_.textMask && !later_;
}

void Tap::doLines(const be::Point* p, int n)
{
    if (n <= 0)
        return;
    if (!simple()) {
        int x0 = p[0].x, y0 = p[0].y, x1 = x0, y1 = y0;
        for (int i = 1; i < n; ++i) {
            x0 = std::min(x0, p[i].x);
            y0 = std::min(y0, p[i].y);
            x1 = std::max(x1, p[i].x);
            y1 = std::max(y1, p[i].y);
        }
        const int m = 1 + st_.lineWidth * 6;      // a mitre's reach
        after(x0 - m, y0 - m, x1 - x0 + 2 * m + 1, y1 - y0 + 2 * m + 1);
        return;
    }
    std::vector<int> v;
    for (const Target& t : targets_) {
        v.clear();
        for (int i = 0; i < n; ++i) {
            v.push_back(p[i].x + st_.ox - t.at.x);
            v.push_back(p[i].y + st_.oy - t.at.y);
        }
        t.scene->lines(v.data(), n, pen_, t.clips);
    }
}

void Tap::doSegments(const be::Seg* s, int n)
{
    if (!simple()) {
        for (int i = 0; i < n; ++i) {
            const be::Point p[2] = {{s[i].x1, s[i].y1}, {s[i].x2, s[i].y2}};
            doLines(p, 2);
        }
        return;
    }
    std::vector<int> v;
    for (const Target& t : targets_) {
        const int ox = st_.ox - t.at.x, oy = st_.oy - t.at.y;
        v.clear();
        for (int i = 0; i < n; ++i)
            v.insert(v.end(), {s[i].x1 + ox, s[i].y1 + oy, s[i].x2 + ox, s[i].y2 + oy});
        t.scene->segments(v.data(), n, pen_, t.clips);
    }
}

void Tap::doOutlines(const be::Rect* r, int n)
{
    for (int i = 0; i < n; ++i) {
        const be::Point p[5] = {{r[i].x, r[i].y}, {r[i].x + r[i].w, r[i].y}, {r[i].x + r[i].w, r[i].y + r[i].h},
                                {r[i].x, r[i].y + r[i].h}, {r[i].x, r[i].y}};
        doLines(p, 5);
    }
}

void Tap::doArcs(const be::Arc* a, int n, bool fill)
{
    for (int i = 0; i < n; ++i) {
        if (!simple()) {
            const int m = 1 + (fill ? 0 : st_.lineWidth);
            after(a[i].x - m, a[i].y - m, a[i].w + 2 * m + 1, a[i].h + 2 * m + 1);
            continue;
        }
        for (const Target& t : targets_) {
            const int x = a[i].x + st_.ox - t.at.x, y = a[i].y + st_.oy - t.at.y;
            if (fill)
                t.scene->fillArc(x, y, a[i].w, a[i].h, a[i].angle1, a[i].angle2, pen_, t.clips);
            else
                t.scene->arc(x, y, a[i].w, a[i].h, a[i].angle1, a[i].angle2, pen_, t.clips);
        }
    }
}

void Tap::doPolygon(const be::Point* p, int n)
{
    bool taken = simple();
    std::vector<int> v;
    for (size_t k = 0; taken && k < targets_.size(); ++k) {
        const Target& t = targets_[k];
        v.clear();
        for (int i = 0; i < n; ++i) {
            v.push_back(p[i].x + st_.ox - t.at.x);
            v.push_back(p[i].y + st_.oy - t.at.y);
        }
        taken = t.scene->polygon(v.data(), n, pen_, t.clips);
    }
    if (taken || n < 3)
        return;
    int x0 = p[0].x, y0 = p[0].y, x1 = x0, y1 = y0;
    for (int i = 1; i < n; ++i) {
        x0 = std::min(x0, p[i].x);
        y0 = std::min(y0, p[i].y);
        x1 = std::max(x1, p[i].x);
        y1 = std::max(y1, p[i].y);
    }
    after(x0, y0, x1 - x0 + 1, y1 - y0 + 1);
}

void Tap::doRects(const be::Rect* r, int n)
{
    // through one mask, text or a clip mask: its bits are the coverage
    const be::Surface mask = st_.textMask ? st_.textMask : st_.clipMask;
    const bool plainPen = (st_.function == 3 || pen_.invert) && (st_.planeMask & 0xffffffu) == 0xffffffu &&
                          st_.fillStyle == 0 && !later_;
    if (plainPen && mask && !(st_.textMask && st_.clipMask)) {
        const int mx = st_.textMask ? st_.textMaskX : st_.clipMaskX, my = st_.textMask ? st_.textMaskY : st_.clipMaskY;
        const int mw = st_.textMask ? st_.textMaskW : be::surfaceWidth(mask);
        const int mh = st_.textMask ? st_.textMaskH : be::surfaceHeight(mask);
        std::vector<uint32_t> bits;
        std::vector<uint8_t> a;
        for (int i = 0; i < n; ++i) {
            const gfx::Rect k = meet({r[i].x + st_.ox, r[i].y + st_.oy, r[i].w, r[i].h}, {mx, my, mw, mh});
            if (k.w <= 0)
                continue;
            bits.resize(size_t(k.w) * size_t(k.h));
            a.resize(bits.size());
            be::getPixels(mask, k.x - mx, k.y - my, k.w, k.h, bits.data());
            for (size_t b = 0; b < bits.size(); ++b)
                a[b] = (bits[b] & 1u) ? 255 : 0;
            for (const Target& t : targets_)
                t.scene->mask(k.x - t.at.x, k.y - t.at.y, k.w, k.h, a.data(), pen_, t.clips);
        }
        return;
    }
    if (!simple()) {
        for (int i = 0; i < n; ++i)
            after(r[i].x, r[i].y, r[i].w, r[i].h);
        return;
    }
    std::vector<gfx::Rect> v;
    for (const Target& t : targets_) {
        v.clear();
        for (int i = 0; i < n; ++i)
            v.push_back({r[i].x + st_.ox - t.at.x, r[i].y + st_.oy - t.at.y, r[i].w, r[i].h});
        t.scene->rects(v.data(), n, pen_, t.clips);
    }
}

void Tap::doCoverage(int x, int y, int w, int h, const uint8_t* a)
{
    if (!simple()) {
        after(x, y, w, h);
        return;
    }
    for (const Target& t : targets_)
        t.scene->mask(x + st_.ox - t.at.x, y + st_.oy - t.at.y, w, h, a, pen_, t.clips);
}

void Tap::doPicture(int x, int y, int w, int h, const uint32_t* px)
{
    if (w <= 0 || h <= 0)
        return;
    if (st_.function != 3 || (st_.planeMask & 0xffffffu) != 0xffffffu || st_.clipMask || later_) {
        after(x, y, w, h);
        return;
    }
    for (const Target& t : targets_)
        t.scene->picture(x + st_.ox - t.at.x, y + st_.oy - t.at.y, w, h, px, w, t.clips);
}

// sx, sy: on the source's surface
void Tap::doCopy(be::Surface src, int sx, int sy, int w, int h, int dx, int dy)
{
    if (w <= 0 || h <= 0)
        return;
    const Scene* from = nullptr;
    be::Rect at{};
    if (st_.function == 3 && (st_.planeMask & 0xffffffu) == 0xffffffu && !st_.clipMask && !later_ && src) {
        std::vector<Area> list;
        if (hasOwn(src))
            list.push_back({nullptr, wholeOf(src)});
        else if (store().areas)
            store().areas(src, list);
        for (const Area& a : list) {
            const gfx::Rect k = meet({sx, sy, w, h}, hasOwn(src) ? wholeOf(src) : be::Rect{sx, sy, w, h});
            const gfx::Rect in = meet({k.x, k.y, k.w, k.h}, a.at);
            if (k.w > 0 && in.w == k.w && in.h == k.h) {      // all of it is in this one
                from = keep(src, a.key, a.at);
                at = a.at;
                break;
            }
        }
    }
    if (!from || !from->ok()) {
        after(dx, dy, w, h);
        return;
    }
    for (const Target& t : targets_)
        t.scene->copy(*from, {sx - at.x, sy - at.y, w, h}, dx + st_.ox - t.at.x - (sx - at.x), dy + st_.oy - t.at.y - (sy - at.y),
                      t.clips);
}

}  // namespace scene
}  // namespace cowx11
