/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_x11/graphics (0.37.35.10): a drawing kept as shapes, for a graphics card
 * to draw smoothly, where the program draws by X's rules. For Forrest Cowcat. No Qt, no X.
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
// gfxhud.cpp -- see gfxhud.h.  CowKit 0.37.35.08, requested by Forrest Cowcat.
#include "gfxhud.h"
// gfxscene.cpp -- see gfxscene.h.  CowKit 0.37.35.10, requested by Forrest Cowcat.
#include "gfxscene.h"

#include <algorithm>
#include <cmath>
#include <unordered_map>

namespace cowkit::graphics {

namespace {

constexpr double kPi = 3.14159265358979323846;
constexpr size_t kMaxWeight = 6000000;   // vertices (and picture pixels / 16) a scene may have

struct P { double x, y; };

Rect both(const Rect& a, const Rect& b)
{
    const int x0 = std::max(a.x, b.x), y0 = std::max(a.y, b.y);
    const int x1 = std::min(a.x + a.w, b.x + b.w), y1 = std::min(a.y + a.h, b.y + b.h);
    return x1 > x0 && y1 > y0 ? Rect{x0, y0, x1 - x0, y1 - y0} : Rect{};
}
bool inside(const Rect& a, const Rect& b)
{
    return a.x >= b.x && a.y >= b.y && a.x + a.w <= b.x + b.w && a.y + a.h <= b.y + b.h;
}

void tri(std::vector<float>& o, P a, P b, P c)
{
    for (const P& p : {a, b, c}) {
        o.push_back(float(p.x));
        o.push_back(float(p.y));
    }
}
void quad(std::vector<float>& o, P a, P b, P c, P d)
{
    tri(o, a, b, c);
    tri(o, a, c, d);
}

// steps for an arc of this radius and angle that no eye can tell from a curve
int stepsFor(double r, double angle)
{
    const double one = r > 0.3 ? std::acos(1.0 - 0.06 / std::max(r, 0.12)) : 1.0;
    return std::max(2, std::min(720, int(std::ceil(std::fabs(angle) / (2.0 * one)))));
}

void pie(std::vector<float>& o, P c, double r, double from, double to)
{
    const int n = stepsFor(r, to - from);
    P last{c.x + r * std::cos(from), c.y + r * std::sin(from)};
    for (int i = 1; i <= n; ++i) {
        const double t = from + (to - from) * i / n;
        const P p{c.x + r * std::cos(t), c.y + r * std::sin(t)};
        tri(o, c, last, p);
        last = p;
    }
}

enum { CapNotLastX, CapButtX, CapRoundX, CapProjectingX };
enum { JoinMiterX, JoinRoundX, JoinBevelX };

// a line of points, w wide, no dashes
void stroke(std::vector<float>& o, std::vector<P> p, double w, bool thin, int cap, int join, bool invert)
{
    size_t n = 0;                                  // no points twice
    for (size_t i = 0; i < p.size(); ++i)
        if (n == 0 || std::fabs(p[i].x - p[n - 1].x) + std::fabs(p[i].y - p[n - 1].y) > 1e-6)
            p[n++] = p[i];
    p.resize(n);
    const double h = w / 2;
    if (n == 0)
        return;
    if (n == 1) {
        if (thin || cap == CapProjectingX)
            quad(o, {p[0].x - h, p[0].y - h}, {p[0].x + h, p[0].y - h}, {p[0].x + h, p[0].y + h}, {p[0].x - h, p[0].y + h});
        else if (cap == CapRoundX)
            pie(o, p[0], h, 0, 2 * kPi);
        return;
    }
    const bool closed = n > 3 && std::fabs(p[0].x - p[n - 1].x) + std::fabs(p[0].y - p[n - 1].y) < 1e-6;
    std::vector<P> d(n - 1);
    for (size_t i = 0; i + 1 < n; ++i) {
        const double x = p[i + 1].x - p[i].x, y = p[i + 1].y - p[i].y, l = std::hypot(x, y);
        d[i] = {x / l, y / l};
    }
    for (size_t i = 0; i + 1 < n; ++i) {
        const bool first = i == 0 && !closed, last = i + 2 == n && !closed;
        double e0 = 0, e1 = 0;                     // how far it goes past its ends
        if (thin) {
            // the pixels at its ends are the line's too; within a line that is what joins the pieces
            // (not when inverting: twice is not at all)
            e0 = first || !invert ? h : 0;
            e1 = last || !invert ? h : 0;
        } else {
            e0 = first && cap == CapProjectingX ? h : 0;
            e1 = last && cap == CapProjectingX ? h : 0;
        }
        const P a{p[i].x - d[i].x * e0, p[i].y - d[i].y * e0}, b{p[i + 1].x + d[i].x * e1, p[i + 1].y + d[i].y * e1};
        const P s{-d[i].y * h, d[i].x * h};
        quad(o, {a.x + s.x, a.y + s.y}, {b.x + s.x, b.y + s.y}, {b.x - s.x, b.y - s.y}, {a.x - s.x, a.y - s.y});
    }
    if (thin)
        return;
    for (size_t i = closed ? 0 : 1; i + 1 < n; ++i) {
        const P &a = d[i == 0 ? n - 2 : i - 1], &b = d[i];
        const double turn = a.x * b.y - a.y * b.x, dot = a.x * b.x + a.y * b.y;
        if (std::fabs(turn) < 1e-9 && dot > 0)
            continue;
        const double s = turn > 0 ? -h : h;        // the outer side
        const P u{p[i].x - a.y * s, p[i].y + a.x * s}, v{p[i].x - b.y * s, p[i].y + b.x * s};
        if (join == JoinRoundX) {
            double t0 = std::atan2(u.y - p[i].y, u.x - p[i].x), t1 = std::atan2(v.y - p[i].y, v.x - p[i].x);
            while (t1 - t0 > kPi) t1 -= 2 * kPi;
            while (t0 - t1 > kPi) t1 += 2 * kPi;
            pie(o, p[i], h, t0, t1);
            continue;
        }
        tri(o, p[i], u, v);
        if (join == JoinMiterX && dot > -0.98163) {   // X: down to 11 degrees between the lines
            const double k = s / (1 + dot);
            tri(o, u, {p[i].x - (a.y + b.y) * k, p[i].y + (a.x + b.x) * k}, v);
        }
    }
    if (cap == CapRoundX && !closed) {
        const double t0 = std::atan2(d[0].y, d[0].x), t1 = std::atan2(d[n - 2].y, d[n - 2].x);
        pie(o, p[0], h, t0 + kPi / 2, t0 + 3 * kPi / 2);
        pie(o, p[n - 1], h, t1 - kPi / 2, t1 + kPi / 2);
    }
}

// the same with the pen's dashes: on goes to o, the gaps of LineDoubleDash to gaps
void strokeDashed(std::vector<float>& o, std::vector<float>& gaps, const std::vector<P>& p, const ScenePen& pen)
{
    const bool thin = pen.width <= 1;
    const double w = thin ? 1.12 : pen.width;       // a little more than one pixel: soft edges look thinner
    if (pen.style == 0 || pen.dash <= 0) {
        stroke(o, p, w, thin, pen.cap, pen.join, pen.invert);
        return;
    }
    double left = std::fmod(double(pen.dashOffset), 2.0 * pen.dash);
    if (left < 0)
        left += 2.0 * pen.dash;
    bool on = left < pen.dash;
    left = on ? pen.dash - left : 2.0 * pen.dash - left;
    std::vector<P> run(1, p.empty() ? P{0, 0} : p[0]);
    auto flush = [&] {
        if (run.size() > 1 && (on || pen.style == 2))
            stroke(on ? o : gaps, run, w, false, CapButtX, thin ? JoinBevelX : pen.join, pen.invert);
    };
    for (size_t i = 1; i < p.size(); ++i) {
        P a = p[i - 1];
        double l = std::hypot(p[i].x - a.x, p[i].y - a.y);
        while (l > left) {
            const double k = left / l;
            a = {a.x + (p[i].x - a.x) * k, a.y + (p[i].y - a.y) * k};
            l -= left;
            run.push_back(a);
            flush();
            run.assign(1, a);
            on = !on;
            left = pen.dash;
        }
        left -= l;
        run.push_back(p[i]);
    }
    flush();
}

std::vector<P> arcPoints(int x, int y, int w, int h, int a1, int a2)
{
    a2 = std::max(-360 * 64, std::min(360 * 64, a2));
    const double rx = w / 2.0, ry = h / 2.0, cx = x + 0.5 + rx, cy = y + 0.5 + ry;
    const double t0 = a1 / 64.0 * kPi / 180, dt = a2 / 64.0 * kPi / 180;
    const int n = std::max(1, stepsFor(std::max(rx, ry), dt));
    std::vector<P> p;
    for (int i = 0; i <= n; ++i) {
        const double t = t0 + dt * i / n;
        p.push_back({cx + rx * std::cos(t), cy - ry * std::sin(t)});
    }
    if (std::abs(a2) == 360 * 64)
        p.back() = p.front();
    return p;
}

bool convex(const std::vector<P>& p)
{
    int sign = 0, flips = 0;
    double dir = 0;
    for (size_t i = 0, n = p.size(); i < n; ++i) {
        const P &a = p[i], &b = p[(i + 1) % n], &c = p[(i + 2) % n];
        const double t = (b.x - a.x) * (c.y - b.y) - (b.y - a.y) * (c.x - b.x);
        const int s = t > 1e-9 ? 1 : t < -1e-9 ? -1 : 0;
        if (s && sign && s != sign)
            return false;
        if (s)
            sign = s;
        const double dx = b.x - a.x;               // round once only: x turns back twice
        if (dx != 0) {
            if (dir != 0 && (dx > 0) != (dir > 0))
                ++flips;
            dir = dx;
        }
    }
    return flips <= 2;
}

// any polygon in slices between the heights where something happens
void slices(std::vector<float>& o, const std::vector<P>& p, bool winding)
{
    struct Edge { P a, b; int dir; };
    std::vector<Edge> e;
    std::vector<double> ys;
    const size_t n = p.size();
    for (size_t i = 0; i < n; ++i) {
        const P &a = p[i], &b = p[(i + 1) % n];
        ys.push_back(a.y);
        if (a.y < b.y)
            e.push_back({a, b, 1});
        else if (b.y < a.y)
            e.push_back({b, a, -1});
    }
    auto at = [](const Edge& k, double y) { return k.a.x + (k.b.x - k.a.x) * (y - k.a.y) / (k.b.y - k.a.y); };
    if (e.size() <= 400)
        for (size_t i = 0; i < e.size(); ++i)
            for (size_t j = i + 1; j < e.size(); ++j) {
                const double y0 = std::max(e[i].a.y, e[j].a.y), y1 = std::min(e[i].b.y, e[j].b.y);
                if (y1 - y0 < 1e-9)
                    continue;
                const double d0 = at(e[i], y0) - at(e[j], y0), d1 = at(e[i], y1) - at(e[j], y1);
                if ((d0 > 1e-9 && d1 < -1e-9) || (d0 < -1e-9 && d1 > 1e-9))
                    ys.push_back(y0 + (y1 - y0) * d0 / (d0 - d1));
            }
    std::sort(ys.begin(), ys.end());
    std::sort(e.begin(), e.end(), [](const Edge& a, const Edge& b) { return a.a.y < b.a.y; });
    std::vector<const Edge*> live;
    std::vector<std::pair<double, const Edge*>> row;
    size_t next = 0;
    for (size_t i = 0; i + 1 < ys.size(); ++i) {
        const double y0 = ys[i], y1 = ys[i + 1];
        if (y1 - y0 < 1e-7)
            continue;
        const double mid = (y0 + y1) / 2;
        while (next < e.size() && e[next].a.y < mid)
            live.push_back(&e[next++]);
        live.erase(std::remove_if(live.begin(), live.end(), [mid](const Edge* k) { return k->b.y <= mid; }), live.end());
        row.clear();
        for (const Edge* k : live)
            row.push_back({at(*k, mid), k});
        std::sort(row.begin(), row.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
        int count = 0;
        for (size_t k = 0; k + 1 < row.size(); ++k) {
            count += winding ? row[k].second->dir : 1;
            if (winding ? count == 0 : count % 2 == 0)
                continue;
            const Edge &l = *row[k].second, &r = *row[k + 1].second;
            quad(o, {at(l, y0), y0}, {at(r, y0), y0}, {at(r, y1), y1}, {at(l, y1), y1});
        }
    }
}

struct Slot { int x, y; };
struct AtlasState {
    SceneAtlas atlas;
    std::unordered_map<uint64_t, Slot> where;
    int x = 0, y = 0, rowH = 0;
    void reset()
    {
        atlas.texels.assign(size_t(SceneAtlas::W) * SceneAtlas::H, 0);
        ++atlas.round;
        atlas.added.clear();
        where.clear();
        x = y = rowH = 0;
    }
    // where the mask is; false: no room
    bool find(uint64_t hash, int w, int h, const std::vector<uint8_t>& a, Slot& s)
    {
        const auto i = where.find(hash);
        if (i != where.end()) {
            s = i->second;
            return true;
        }
        if (!atlas.round)
            reset();
        if (w > SceneAtlas::W)
            return false;
        if (x + w > SceneAtlas::W) {
            y += rowH;
            x = rowH = 0;
        }
        if (y + h > SceneAtlas::H)
            return false;
        s = {x, y};
        for (int j = 0; j < h; ++j)
            std::copy_n(a.data() + size_t(j) * size_t(w), w, atlas.texels.data() + size_t(y + j) * SceneAtlas::W + x);
        atlas.added.push_back({x, y, w, h});
        x += w;
        rowH = std::max(rowH, h);
        where.emplace(hash, s);
        return true;
    }
};
AtlasState& atlasState()
{
    static AtlasState* s = new AtlasState;   // no destructor at exit
    return *s;
}

int16_t s16(int v) { return int16_t(std::max(-32768, std::min(32767, v))); }

}  // namespace

GpuDrawing gpuDrawing;

void setGpuDrawing(bool on)
{
    if (on != gpuDrawing.on) {
        gpuDrawing.on = on;
        ++gpuDrawing.generation;
    }
}

const SceneAtlas& sceneAtlas() { return atlasState().atlas; }

void Scene::clear()
{
    items_.clear();
    weight_ = 0;
    overflow_ = false;
    ++serial_;
}

void Scene::cover(const Rect& r)
{
    if (r.w <= 0)
        return;
    if (r.x <= 0 && r.y <= 0 && r.x + r.w >= w_ && r.y + r.h >= h_) {
        clear();
        return;
    }
    // the ones before it: what a program draws again and again (numbers under the mouse) is there
    const size_t n = items_.size(), from = n > 2000 ? n - 2000 : 0;
    const auto keep = std::remove_if(items_.begin() + std::ptrdiff_t(from), items_.end(), [&](const Item& i) { return inside(i.clip, r); });
    items_.erase(keep, items_.end());
}

void Scene::put(Item&& i)
{
    ++serial_;
    if (overflow_)
        return;
    if (i.invert) {                       // a rubber band drawn again goes away
        const size_t n = items_.size();
        for (size_t k = n; k-- > 0 && n - k <= 64;) {
            const Item& o = items_[k];
            if (o.invert && o.rgb == i.rgb && o.clip.x == i.clip.x && o.clip.y == i.clip.y && o.clip.w == i.clip.w &&
                o.clip.h == i.clip.h && o.dx == i.dx && o.dy == i.dy &&
                (o.shape == i.shape || (o.shape->xy == i.shape->xy && o.shape->hash == i.shape->hash && !o.shape->picture && !i.shape->picture))) {
                items_.erase(items_.begin() + std::ptrdiff_t(k));
                return;
            }
        }
    }
    weight_ += 6 + i.shape->xy.size() / 2 + (i.shape->picture ? i.shape->picture->px.size() / 16 : 0);
    if (weight_ > kMaxWeight) {           // what went since is still counted: count again
        weight_ = 0;
        for (const Item& k : items_)
            weight_ += 6 + k.shape->xy.size() / 2 + (k.shape->picture ? k.shape->picture->px.size() / 16 : 0);
        if (weight_ > kMaxWeight / 2) {
            items_.clear();
            overflow_ = true;
            return;
        }
    }
    items_.push_back(std::move(i));
}

void Scene::add(std::shared_ptr<Shape> s, uint32_t rgb, bool invert, const Clips& clips)
{
    if (!s->xy.empty()) {
        s->x0 = s->y0 = 1e30f;
        s->x1 = s->y1 = -1e30f;
        for (size_t i = 0; i + 1 < s->xy.size(); i += 2) {
            s->x0 = std::min(s->x0, s->xy[i]);
            s->x1 = std::max(s->x1, s->xy[i]);
            s->y0 = std::min(s->y0, s->xy[i + 1]);
            s->y1 = std::max(s->y1, s->xy[i + 1]);
        }
    } else if (!s->picture && s->a.empty())
        return;
    auto whole = [](float v) { return int(std::max(-1e6f, std::min(1e6f, v))); };
    const int bx = whole(std::floor(s->x0)), by = whole(std::floor(s->y0));
    const Rect box = both(Rect{bx, by, whole(std::ceil(s->x1)) - bx, whole(std::ceil(s->y1)) - by}, Rect{0, 0, w_, h_});
    for (const Rect& c : clips) {
        const Rect r = both(box, c);
        if (r.w > 0)
            put(Item{s, 0, 0, r, rgb & 0xffffff, invert});
    }
}

void Scene::rects(const Rect* r, int n, const ScenePen& pen, const Clips& clips)
{
    auto s = std::make_shared<Shape>();
    s->xy.reserve(size_t(n) * 12);
    for (int i = 0; i < n; ++i)
        if (r[i].w > 0 && r[i].h > 0) {
            const double x0 = r[i].x, y0 = r[i].y, x1 = x0 + r[i].w, y1 = y0 + r[i].h;
            quad(s->xy, {x0, y0}, {x1, y0}, {x1, y1}, {x0, y1});
        }
    if (n == 1 && !pen.invert)
        for (const Rect& c : clips)
            cover(both(r[0], c));
    add(std::move(s), pen.rgb, pen.invert, clips);
}

void Scene::lines(const int* xy, int n, const ScenePen& pen, const Clips& clips)
{
    auto s = std::make_shared<Shape>(), gaps = std::make_shared<Shape>();
    std::vector<P> p;
    p.reserve(size_t(n));
    for (int i = 0; i < n; ++i)
        p.push_back({xy[2 * i] + 0.5, xy[2 * i + 1] + 0.5});
    strokeDashed(s->xy, gaps->xy, p, pen);
    add(std::move(gaps), pen.back, pen.invert, clips);
    add(std::move(s), pen.rgb, pen.invert, clips);
}

void Scene::segments(const int* v, int n, const ScenePen& pen, const Clips& clips)
{
    // a few at a time: small shapes are found again when something is drawn over them
    for (int from = 0; from < n; from += 16) {
        auto s = std::make_shared<Shape>(), gaps = std::make_shared<Shape>();
        for (int i = from; i < n && i < from + 16; ++i)
            strokeDashed(s->xy, gaps->xy, {{v[4 * i] + 0.5, v[4 * i + 1] + 0.5}, {v[4 * i + 2] + 0.5, v[4 * i + 3] + 0.5}}, pen);
        add(std::move(gaps), pen.back, pen.invert, clips);
        add(std::move(s), pen.rgb, pen.invert, clips);
    }
}

void Scene::arc(int x, int y, int w, int h, int a1, int a2, const ScenePen& pen, const Clips& clips)
{
    auto s = std::make_shared<Shape>(), gaps = std::make_shared<Shape>();
    ScenePen p = pen;
    p.join = JoinMiterX;
    strokeDashed(s->xy, gaps->xy, arcPoints(x, y, w, h, a1, a2), p);
    add(std::move(gaps), pen.back, pen.invert, clips);
    add(std::move(s), pen.rgb, pen.invert, clips);
}

void Scene::fillArc(int x, int y, int w, int h, int a1, int a2, const ScenePen& pen, const Clips& clips)
{
    if (w <= 0 || h <= 0)
        return;
    auto s = std::make_shared<Shape>();
    const std::vector<P> p = arcPoints(x, y, w, h, a1, a2);
    const bool whole = std::abs(a2) >= 360 * 64;
    const P c = pen.chord && !whole ? p[0] : P{x + 0.5 + w / 2.0, y + 0.5 + h / 2.0};
    for (size_t i = 0; i + 1 < p.size(); ++i)
        tri(s->xy, c, p[i], p[i + 1]);
    add(std::move(s), pen.rgb, pen.invert, clips);
}

bool Scene::polygon(const int* xy, int n, const ScenePen& pen, const Clips& clips)
{
    if (n > 4000)
        return false;
    if (n < 3)
        return true;
    std::vector<P> p;
    for (int i = 0; i < n; ++i)
        if (p.empty() || p.back().x != xy[2 * i] + 0.5 || p.back().y != xy[2 * i + 1] + 0.5)
            p.push_back({xy[2 * i] + 0.5, xy[2 * i + 1] + 0.5});
    while (p.size() > 1 && p.back().x == p[0].x && p.back().y == p[0].y)
        p.pop_back();
    if (p.size() < 3)
        return true;
    auto s = std::make_shared<Shape>();
    if (convex(p))
        for (size_t i = 1; i + 1 < p.size(); ++i)
            tri(s->xy, p[0], p[i], p[i + 1]);
    else
        slices(s->xy, p, pen.winding);
    add(std::move(s), pen.rgb, pen.invert, clips);
    return true;
}

void Scene::mask(int x, int y, int w, int h, const uint8_t* a, const ScenePen& pen, const Clips& clips)
{
    if (w <= 0 || h <= 0)
        return;
    auto s = std::make_shared<Shape>();
    s->w = w;
    s->h = h;
    s->a.assign(a, a + size_t(w) * size_t(h));
    uint64_t f = 14695981039346656037ull ^ (uint64_t(uint32_t(w)) << 32 | uint32_t(h));
    for (uint8_t b : s->a)
        f = (f ^ b) * 1099511628211ull;
    s->hash = f ? f : 1;
    s->x0 = float(x);
    s->y0 = float(y);
    s->x1 = float(x + w);
    s->y1 = float(y + h);
    add(std::move(s), pen.rgb, pen.invert, clips);
}

void Scene::picture(int x, int y, int w, int h, const uint32_t* px, int stride, const Clips& clips)
{
    static uint64_t serial;
    const Rect want = both(Rect{x, y, w, h}, Rect{0, 0, w_, h_});
    if (want.w <= 0)
        return;
    auto pic = std::make_shared<ScenePicture>();
    pic->id = ++serial;
    pic->w = want.w;
    pic->h = want.h;
    pic->px.reserve(size_t(want.w) * size_t(want.h));
    for (int j = 0; j < want.h; ++j) {
        const uint32_t* row = px + std::ptrdiff_t(want.y - y + j) * stride + (want.x - x);
        pic->px.insert(pic->px.end(), row, row + want.w);
    }
    auto s = std::make_shared<Shape>();
    s->picture = std::move(pic);
    s->x0 = float(want.x);
    s->y0 = float(want.y);
    s->x1 = float(want.x + want.w);
    s->y1 = float(want.y + want.h);
    for (const Rect& c : clips)
        cover(both(want, c));
    add(std::move(s), 0, false, clips);
}

void Scene::copy(const Scene& from, const Rect& src, int dx, int dy, const Clips& clips)
{
    const Rect to = both(Rect{src.x + dx, src.y + dy, src.w, src.h}, Rect{0, 0, w_, h_});
    if (to.w <= 0)
        return;
    const std::vector<Item> items = from.items_;   // from may be this one
    const bool lost = from.overflow_;
    for (const Rect& c : clips) {
        const Rect r = both(to, c);
        if (r.w <= 0)
            continue;
        cover(r);
        if (lost)
            overflow_ = true;
        if (items_.capacity() < items_.size() + items.size())
            items_.reserve(items_.size() + items.size());
        for (const Item& i : items) {
            const Rect k = both(Rect{i.clip.x + dx, i.clip.y + dy, i.clip.w, i.clip.h}, r);
            if (k.w > 0)
                put(Item{i.shape, i.dx + dx, i.dy + dy, k, i.rgb, i.invert});
        }
    }
    ++serial_;
}

bool Scene::mesh(SceneMesh& m) const
{
    AtlasState& as = atlasState();
    for (int attempt = 0; attempt < 2; ++attempt) {
        m.clear();
        m.vertices.reserve(weight_);
        bool full = false;
        for (const Item& i : items_) {
            const Shape& s = *i.shape;
            SceneVertex v{};
            v.rgba[0] = uint8_t(i.rgb >> 16);
            v.rgba[1] = uint8_t(i.rgb >> 8);
            v.rgba[2] = uint8_t(i.rgb);
            v.rgba[3] = 255;
            v.clip[0] = s16(i.clip.x);
            v.clip[1] = s16(i.clip.y);
            v.clip[2] = s16(i.clip.x + i.clip.w);
            v.clip[3] = s16(i.clip.y + i.clip.h);
            if (m.batches.empty() || m.batches.back().picture != s.picture || m.batches.back().invert != i.invert)
                m.batches.push_back({int(m.vertices.size()), 0, s.picture, i.invert});
            const size_t before = m.vertices.size();
            if (!s.xy.empty()) {
                v.u = v.v = -1;
                for (size_t k = 0; k + 1 < s.xy.size(); k += 2) {
                    v.x = s.xy[k] + float(i.dx);
                    v.y = s.xy[k + 1] + float(i.dy);
                    m.vertices.push_back(v);
                }
            } else {
                Slot at{0, 0};
                if (!s.picture && !as.find(s.hash, s.w, s.h, s.a, at)) {
                    full = true;
                    break;
                }
                const float x0 = s.x0 + float(i.dx), y0 = s.y0 + float(i.dy), w = s.x1 - s.x0, h = s.y1 - s.y0;
                static const float corner[6][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 0}, {1, 1}, {0, 1}};
                for (const auto& c : corner) {
                    v.x = x0 + c[0] * w;
                    v.y = y0 + c[1] * h;
                    v.u = float(at.x) + c[0] * w;
                    v.v = float(at.y) + c[1] * h;
                    m.vertices.push_back(v);
                }
            }
            m.batches.back().count += int(m.vertices.size() - before);
        }
        if (!full)
            return true;
        as.reset();                                // old text out, then once more
    }
    return false;
}

}  // namespace cowkit::graphics
