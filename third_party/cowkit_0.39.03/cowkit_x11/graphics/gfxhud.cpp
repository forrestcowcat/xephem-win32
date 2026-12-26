/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_x11/graphics (0.37.35.08): the graphics options of Forrest Cowcat's Qt port of Consed
 * (performance display, HDR switch, shadows, anti-aliasing, vertical sync) for windows shown by
 * cowkit_x11 or by cowkit_motif's XPresenter. His design; no Consed code is used. No Qt, no X.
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
#include "gfxscene.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>

namespace cowkit::graphics {

namespace {

#include "hudfont.inc"

const int64_t kMs = 1000 * 1000;
const int64_t kModeAnim = 320 * kMs, kHdrAnim = 450 * kMs, kDoubleClick = 300 * kMs;
const int64_t kNoticeIn = 160 * kMs, kNoticeStay = 5000 * kMs, kNoticeOut = 300 * kMs;

const uint32_t kPurple = 0xa020f0, kGreen = 0x32be5a, kGray = 0x9a9a9a;
uint32_t textApi = 0xffdc00, textFps = 0x00ff78, textGpu = 0xff8c3c;   // setTextColors()

std::vector<View*>& views()
{
    static std::vector<View*> v;
    return v;
}

// ---- options

std::string lower(std::string s)
{
    for (char& c : s)
        if (c >= 'A' && c <= 'Z')
            c = char(c - 'A' + 'a');
    return s;
}

bool isOn(const std::string& v)
{
    const std::string s = lower(v);
    return s == "on" || s == "1" || s == "yes" || s == "true";
}

struct Name { const char* name; const char* env; };
const Name kNames[] = {
    {"hud", "COWKIT_GRAPHICS_HUD"}, {"hdrswitch", "COWKIT_GRAPHICS_HDRSWITCH"}, {"hdr", "COWKIT_GRAPHICS_HDR"},
    {"shadows", "COWKIT_GRAPHICS_SHADOWS"}, {"vsync", "COWKIT_GRAPHICS_VSYNC"},
    {"draw", "COWKIT_GRAPHICS_DRAW"}, {"msaa", "COWKIT_GRAPHICS_MSAA"},
};

bool assign(Options& o, const std::string& name, const std::string& v)
{
    if (name == "api") o.api = lower(v) == "auto" ? std::string() : lower(v);
    else if (name == "hud") o.hud = isOn(v);
    else if (name == "hdrswitch") o.hdrSwitch = isOn(v);
    else if (name == "hdr") o.hdr = isOn(v);
    else if (name == "shadows") o.shadows = isOn(v);
    else if (name == "vsync") o.vsync = isOn(v);
    else if (name == "draw") o.gpu = lower(v) == "gpu";
    else if (name == "msaa") {
        const int n = std::atoi(v.c_str());
        o.msaa = n >= 8 ? 8 : n >= 4 ? 4 : n >= 2 ? 2 : 0;
    }
    else return false;
    return true;
}

unsigned optionsGeneration = 1;
bool canGpu = true;

Options& theOptions()
{
    static Options o = [] {
        Options i;
        for (const Name& n : kNames)
            if (const char* v = std::getenv(n.env))
                if (*v)
                    assign(i, n.name, v);
        setGpuDrawing(i.gpu && canGpu);
        return i;
    }();
    return o;
}

std::function<void(const std::string&, const std::string&)>& keeper()
{
    static std::function<void(const std::string&, const std::string&)> f;
    return f;
}

std::string& product()
{
    static std::string s = "This program";
    return s;
}

// ---- text

struct BuiltIn : TextPainter {
    int ascent(bool) override { return 11; }
    int height(bool) override { return 13; }
    int width(const std::string& t, bool) override { return int(t.size()) * 7; }
    void draw(std::vector<uint8_t>& mask, int w, int h, int x, int y, const std::string& t, bool b) override
    {
        for (unsigned char c : t) {
            if (c >= 32 && c < 127)
                for (int row = 0; row < 13; ++row) {
                    const int yy = y - 11 + row;
                    const unsigned bits = b ? bold[c - 32][row] : regular[c - 32][row];
                    for (int i = 0; i < 8 && yy >= 0 && yy < h; ++i)
                        if ((bits & (0x80u >> i)) && x + i >= 0 && x + i < w)
                            mask[size_t(yy) * size_t(w) + size_t(x + i)] = 255;
                }
            x += 7;
        }
    }
};

TextPainter* givenPainter = nullptr;

TextPainter& text()
{
    static BuiltIn b;
    return givenPainter ? *givenPainter : b;
}

// ---- small pictures

inline int mul(int a, int b) { const int t = a * b + 128; return (t + (t >> 8)) >> 8; }

inline uint32_t premul(uint32_t rgb, int a)
{
    return (uint32_t(a) << 24) | (uint32_t(mul(int((rgb >> 16) & 255), a)) << 16) | (uint32_t(mul(int((rgb >> 8) & 255), a)) << 8) |
           uint32_t(mul(int(rgb & 255), a));
}

inline uint32_t scaled(uint32_t p, int k)
{
    return (uint32_t(mul(int(p >> 24), k)) << 24) | (uint32_t(mul(int((p >> 16) & 255), k)) << 16) |
           (uint32_t(mul(int((p >> 8) & 255), k)) << 8) | uint32_t(mul(int(p & 255), k));
}

inline uint32_t over(uint32_t s, uint32_t d)
{
    const int k = 255 - int(s >> 24);
    return k == 255 ? d : k == 0 ? s : s + scaled(d, k);
}

inline int clampByte(double v) { return v <= 0.0 ? 0 : v >= 255.0 ? 255 : int(v + 0.5); }

uint32_t shade(uint32_t rgb, double k)   // k < 1 darker, > 1 lighter
{
    uint32_t r = 0;
    for (int s = 16; s >= 0; s -= 8) {
        double c = double((rgb >> s) & 255);
        c = k <= 1.0 ? c * k : c + (255.0 - c) * (k - 1.0);
        r |= uint32_t(clampByte(c)) << s;
    }
    return r;
}

uint32_t mix(uint32_t a, uint32_t b, double t)
{
    uint32_t r = 0;
    for (int s = 16; s >= 0; s -= 8)
        r |= uint32_t(clampByte(double((a >> s) & 255) * (1.0 - t) + double((b >> s) & 255) * t)) << s;
    return r;
}

double ease(int64_t elapsed, int64_t length)
{
    const double t = std::min(1.0, std::max(0.0, double(elapsed) / double(length)));
    return t * t * (3.0 - 2.0 * t);
}

void put(Image& to, const Image& from, int x, int y, int opacity = 255)
{
    for (int j = std::max(0, -y); j < from.h && y + j < to.h; ++j)
        for (int i = std::max(0, -x); i < from.w && x + i < to.w; ++i) {
            uint32_t& d = to.px[size_t(y + j) * size_t(to.w) + size_t(x + i)];
            d = over(scaled(from.px[size_t(j) * size_t(from.w) + size_t(i)], opacity), d);
        }
}

void write(Image& to, int x, int baseline, const std::string& s, bool heavy, uint32_t rgb)
{
    std::vector<uint8_t> mask(size_t(to.w) * size_t(to.h), 0);
    text().draw(mask, to.w, to.h, x, baseline, s, heavy);
    for (size_t i = 0; i < mask.size(); ++i)
        if (mask[i])
            to.px[i] = over(premul(rgb, mask[i]), to.px[i]);
}

int shadowPad(int leg) { return std::max(3, leg / 3); }

// a right triangle as the corner that holds a photo in an album: the right angle at the picture's top
// right or bottom left; its shadow toward the middle.  hover 0..1 lighter; sweep 0..1 a light passing over
// it, < 0 none
Image corner(int leg, bool topRight, uint32_t rgb, double hover, double sweep, bool shadow)
{
    const int pad = shadowPad(leg), size = leg + pad;
    Image im;
    im.reset(size, size);
    if (hover > 0.0)
        rgb = mix(rgb, shade(rgb, 1.35), hover);
    // u, v: the distances from the two legs, so the triangle is u >= 0, v >= 0, u + v <= leg
    auto coverage = [&](double off, int x, int y) {
        int hits = 0;
        for (int j = 0; j < 4; ++j)
            for (int i = 0; i < 4; ++i) {
                const double px = x + (i + 0.5) / 4.0, py = y + (j + 0.5) / 4.0;
                const double u = (topRight ? size - px : px) - off, v = (topRight ? py : size - py) - off;
                hits += u >= (off > 0 ? 0.0 : -1.0) && v >= (off > 0 ? 0.0 : -1.0) && u + v <= leg;
            }
        return hits / 16.0;
    };
    if (shadow) {
        std::vector<double> a(size_t(size) * size_t(size)), b(a.size());
        const double off = std::max(1.0, leg / 12.0);
        for (int y = 0; y < size; ++y)
            for (int x = 0; x < size; ++x)
                a[size_t(y * size + x)] = coverage(off, x, y) * 120.0;
        for (int pass = 0; pass < 2; ++pass) {
            for (int y = 0; y < size; ++y)
                for (int x = 0; x < size; ++x) {
                    double s = 0.0;
                    for (int j = -1; j <= 1; ++j)
                        for (int i = -1; i <= 1; ++i)
                            s += a[size_t(std::min(size - 1, std::max(0, y + j)) * size + std::min(size - 1, std::max(0, x + i)))];
                    b[size_t(y * size + x)] = s / 9.0;
                }
            a.swap(b);
        }
        for (size_t i = 0; i < a.size(); ++i)
            im.px[i] = uint32_t(clampByte(a[i])) << 24;
    }
    for (int y = 0; y < size; ++y)
        for (int x = 0; x < size; ++x) {
            const double c = coverage(0.0, x, y);
            if (c <= 0.0)
                continue;
            const double u = topRight ? size - x - 0.5 : x + 0.5, v = topRight ? y + 0.5 : size - y - 0.5;
            const double d = std::min(1.0, (u + v) / leg);          // 0 the right angle, 1 the long edge
            const double along = 0.5 + (v - u) / (2.0 * leg);       // 0..1 along the long edge
            uint32_t col = d < 0.65 ? mix(shade(rgb, 0.82), rgb, d / 0.65) : mix(rgb, shade(rgb, 1.18), (d - 0.65) / 0.35);
            col = mix(col, 0xffffff, 0.15 * std::max(0.0, 1.0 - std::fabs(along - 0.5) * 2.0));   // the paper's gloss
            if (sweep >= 0.0 && sweep <= 1.0) {
                const double t = 1.0 - std::fabs(along - (-0.2 + 1.4 * sweep)) / 0.25;
                if (t > 0.0)
                    col = mix(col, 0xffffff, t * 0.8 * std::sin(sweep * 3.14159265358979));
            }
            const double edge = leg - (u + v);                      // the edge: a dark line, a light one inside
            if (edge < 1.0)
                col = shade(rgb, 0.57);
            else if (edge < 2.4)
                col = mix(col, 0xffffff, 0.5);
            uint32_t& p = im.px[size_t(y * size + x)];
            p = over(premul(col, clampByte(c * 255.0)), p);
        }
    return im;
}

std::vector<std::string> wrap(const std::string& s, int width)
{
    std::vector<std::string> lines;
    std::string line, word;
    auto take = [&] {
        if (word.empty())
            return;
        if (!line.empty() && text().width(line + " " + word, false) > width) {
            lines.push_back(line);
            line.clear();
        }
        line += (line.empty() ? "" : " ") + word;
        word.clear();
    };
    for (char c : s) {
        if (c == ' ' || c == '\n')
            take();
        else
            word += c;
    }
    take();
    if (!line.empty())
        lines.push_back(line);
    return lines;
}

bool meets(const Rect& a, const Rect& b)
{
    return a.x < b.x + b.w && b.x < a.x + a.w && a.y < b.y + b.h && b.y < a.y + a.h;
}

Rect both(const Rect& a, const Rect& b)
{
    Rect r;
    r.x = std::max(a.x, b.x);
    r.y = std::max(a.y, b.y);
    r.w = std::min(a.x + a.w, b.x + b.w) - r.x;
    r.h = std::min(a.y + a.h, b.y + b.h) - r.y;
    if (r.w <= 0 || r.h <= 0)
        r = Rect();
    return r;
}

}  // namespace

void Image::reset(int width, int height, uint32_t fill)
{
    w = std::max(0, width);
    h = std::max(0, height);
    px.assign(size_t(w) * size_t(h), fill);
}

const Options& options() { return theOptions(); }

bool optionFromEnvironment(const std::string& name)
{
    for (const Name& n : kNames)
        if (name == n.name) {
            const char* v = std::getenv(n.env);
            return v && *v;
        }
    return false;
}

bool setOption(const std::string& name, const std::string& value)
{
    const std::string before = option(name);
    Options& o = theOptions();
    if (optionFromEnvironment(name))
        return true;
    if (!assign(o, name, value))
        return false;
    if (option(name) != before) {
        ++optionsGeneration;
        setGpuDrawing(o.gpu && canGpu);
        allViews([](View& v) {
            if (!options().hud && v.mode() == View::Floating)
                v.floatOrDock();   // no display, no window of its own
            if (v.onFrame)
                v.onFrame();
        });
    }
    return true;
}

std::string option(const std::string& name)
{
    const Options& o = theOptions();
    auto b = [](bool v) { return std::string(v ? "on" : "off"); };
    return name == "api" ? o.api : name == "hud" ? b(o.hud) : name == "hdrswitch" ? b(o.hdrSwitch) : name == "hdr" ? b(o.hdr) :
           name == "shadows" ? b(o.shadows) : name == "vsync" ? b(o.vsync) :
           name == "draw" ? std::string(o.gpu ? "gpu" : "cpu") : name == "msaa" ? (o.msaa ? std::to_string(o.msaa) : "off") : std::string();
}

void setGpuCapable(bool can)
{
    canGpu = can;
    setGpuDrawing(theOptions().gpu && can);
}

bool gpuCapable() { return canGpu; }

// [patched] 0.37.43.00: see gfxhud.h
static bool canVsync = true;
void setVsyncCapable(bool can) { canVsync = can; }
bool vsyncCapable() { return canVsync; }

void setKeeper(std::function<void(const std::string&, const std::string&)> f) { keeper() = std::move(f); }

void changeOption(const std::string& name, const std::string& value)
{
    if (setOption(name, value) && keeper())
        keeper()(name, option(name));
}

const char* productName() { return product().c_str(); }
void setProductName(const std::string& s) { product() = s; }

void setTextPainter(TextPainter* p)
{
    givenPainter = p;
    ++optionsGeneration;
    allViews([](View& v) {
        if (v.onFrame)
            v.onFrame();
    });
}

void setTextColors(uint32_t api, uint32_t rates, uint32_t gpu)
{
    if (api == textApi && rates == textFps && gpu == textGpu)
        return;
    textApi = api;
    textFps = rates;
    textGpu = gpu;
    ++optionsGeneration;
    allViews([](View& v) {
        if (v.onFrame)
            v.onFrame();
    });
}

void allViews(const std::function<void(View&)>& f)
{
    const std::vector<View*> now = views();
    for (View* v : now)
        if (std::find(views().begin(), views().end(), v) != views().end())
            f(*v);
}

std::function<void(View&, int, int)>& menuHook()
{
    static std::function<void(View&, int, int)> f;
    return f;
}

// 0.37.35.17: was WindowGraphics::prepareDrawn's (gfxwin_win32.cpp); the Qt windows' too now
bool gpuFrame(const std::vector<Placed>& views, const std::vector<const Scene*>& scenes, bool hdr, const Rect* whole, GpuFrame& f)
{
    for (size_t i = 0; i < views.size(); ++i)
        if (i >= scenes.size() || !scenes[i] || !scenes[i]->ok())
            return false;
    f.parts.clear();
    f.overs.clear();
    std::vector<View::Layer> layers;
    for (size_t i = 0; i < views.size(); ++i) {
        const Placed& p = views[i];
        f.parts.push_back({p.view, scenes[i], whole ? *whole : p.at, hdr && p.view->hdrOn()});
        p.view->layers(layers);
        for (size_t k = 0; k < layers.size(); ++k) {
            if (layers[k].image->w <= 0 || layers[k].image->h <= 0)
                continue;
            uint64_t id = 14695981039346656037ull;
            for (uint64_t v : {uint64_t(reinterpret_cast<uintptr_t>(p.view)), uint64_t(k), uint64_t(layers[k].serial)})
                id = (id ^ v) * 1099511628211ull;
            f.overs.push_back({layers[k].image, p.at.x + layers[k].x, p.at.y + layers[k].y, p.at, id | (1ull << 63)});
        }
    }
    f.samples = std::max(1, options().msaa);
    return true;
}

// ---------------------------------------------------------------------------
// View
// ---------------------------------------------------------------------------

View::View() : hdrUser_(options().hdr), generation_(optionsGeneration) { views().push_back(this); }

View::~View() { views().erase(std::remove(views().begin(), views().end(), this), views().end()); }

int64_t View::now() const
{
    return std::chrono::duration_cast<std::chrono::nanoseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}

void View::wake()
{
    dirty_ = true;
    if (onFrame)
        onFrame();
}

void View::setSize(int w, int h)
{
    if (w == w_ && h == h_)
        return;
    w_ = w;
    h_ = h;
    dirty_ = true;
    contentTime_ = -1;
}

void View::setSpot(const Rect& at, int baseline2, int last2, uint32_t rgb1, uint32_t rgb2)
{
    if (place_ == Spot && at.x == spot_.x && at.y == spot_.y && at.w == spot_.w && at.h == spot_.h && baseline2 == spotBase2_ &&
        last2 == spotLast2_ && rgb1 == spotRgb1_ && rgb2 == spotRgb2_)
        return;
    place_ = Spot;
    spot_ = at;
    spotBase2_ = baseline2;
    spotLast2_ = last2;
    spotRgb1_ = rgb1;
    spotRgb2_ = rgb2;
    contentTime_ = -1;
    wake();
}

void View::setPlace(Place p)
{
    if (p != place_) {
        place_ = p;
        wake();
    }
}

void View::setApi(const std::string& s)
{
    if (s != api_) {
        api_ = s;
        contentTime_ = -1;
        dirty_ = true;
    }
}

void View::setNotes(const std::vector<std::string>& l) { notes_ = l; }

void View::remakeNotes()
{
    note_.there = false;
    if (notes_.empty() || mode_ != Shown || modeStart_ >= 0 || place_ == Spot || place_ == BottomRight || !perf_.there)
        return;
    TextPainter& tp = text();
    const int lh = tp.height(true), pad = 4;
    int width = 0;
    for (const std::string& s : notes_)
        width = std::max(width, tp.width(s, true));
    Image im;
    im.reset(width + 2 * pad, int(notes_.size()) * lh + 2 * pad, 150u << 24);
    for (size_t i = 0; i < notes_.size(); ++i)
        write(im, pad, pad + int(i) * lh + tp.ascent(true), notes_[i], true, textGpu);
    const int x = perf_.x + perf_.image.w - im.w, y = perf_.y + perf_.image.h + 2;
    if (x >= 0 && y + im.h <= h_)
        place(note_, std::move(im), x, y);
}

void View::setHdrState(bool possible, const std::string& whyNot)
{
    whyNoHdr_ = whyNot;
    if (possible != hdrPossible_) {
        hdrPossible_ = possible;
        contentTime_ = -1;
        dirty_ = true;
    }
}

bool View::hdrWanted() const { return options().hdrSwitch && hdrUser_; }
bool View::hdrOn() const { return hdrPossible_ && hdrWanted(); }

bool View::visible() const { return w_ > 0 && h_ > 0 && (options().hud || options().hdrSwitch || noticeStart_ >= 0); }

bool View::running() const
{
    return w_ > 0 && h_ > 0 &&
           (modeStart_ >= 0 || narrowStart_ >= 0 || hdrStart_ >= 0 || clickTime_ >= 0 || noticeStart_ >= 0);
}

bool View::ticking() const { return w_ > 0 && h_ > 0 && options().hud && mode_ != Hidden; }

void View::frame(bool drawn)
{
    const int64_t t = now();
    if (drawn)
        frames_.push_back(t);
    while (!frames_.empty() && frames_.front() < t - 10000 * kMs)
        frames_.pop_front();
    if (clickTime_ >= 0 && t - clickTime_ > kDoubleClick) {   // no second click came
        clickTime_ = -1;
        if (mode_ != Floating)
            setMode(mode_ == Shown ? Hidden : Shown, clickX_, clickY_);
    }
    if (modeStart_ >= 0) {
        dirty_ = true;
        if (t - modeStart_ > kModeAnim)
            modeStart_ = -1;
    }
    if (narrowStart_ >= 0) {
        dirty_ = true;
        if (t - narrowStart_ > kModeAnim)
            narrowStart_ = -1;
    }
    if (hdrStart_ >= 0) {
        dirty_ = true;
        if (t - hdrStart_ > kHdrAnim)
            hdrStart_ = -1;
    }
    if (noticeStart_ >= 0) {
        dirty_ = true;
        if (t - noticeStart_ > kNoticeIn + kNoticeStay + kNoticeOut)
            noticeStart_ = -1;
    }
    if (ticking() && (contentTime_ < 0 || t - contentTime_ >= 490 * kMs))
        dirty_ = true;
}

int View::hdrLeg() const { return std::min(w_, h_) < 260 ? 11 : 15; }
int View::perfLeg() const { return 11; }

bool View::inPerfTriangle(int x, int y) const
{
    if (!options().hud || !perf_.there)
        return false;
    const int u = perf_.x + perf_.image.w - 1 - x, v = y - perf_.y;
    return u >= 0 && v >= 0 && u + v <= perfLeg() + 1;
}

bool View::inPerf(int x, int y) const
{
    return options().hud && perf_.there && mode_ == Shown && x >= perf_.x + plateX_ && y >= perf_.y && x < perf_.x + perf_.image.w &&
           y < perf_.y + perf_.image.h;
}

// the plate's left edge, and the arrow's room before it
bool View::inArrow(int x, int y) const
{
    return options().hud && perf_.there && mode_ == Shown && modeStart_ < 0 && y >= perf_.y && y < perf_.y + perf_.image.h &&
           x >= perf_.x + plateTo_ - arrowRoom_ && x < perf_.x + plateTo_ + arrowRoom_;
}

bool View::inHdrCorner(int x, int y) const
{
    if (!options().hdrSwitch || x < 0 || y < 0 || x >= w_ || y >= h_)
        return false;
    const int leg = hdrLeg() + 1;
    return x + (h_ - 1 - y) <= leg || (w_ - 1 - x) + y <= leg;
}

bool View::press(int button, int x, int y)
{
    if (!visible() || button < 1 || button > 3)
        return false;
    const bool tri = inPerfTriangle(x, y), hdr = inHdrCorner(x, y);
    if (noticeStart_ >= 0 && notice_.there && x >= notice_.x && y >= notice_.y && x < notice_.x + notice_.image.w &&
        y < notice_.y + notice_.image.h) {
        noticeStart_ = std::min(noticeStart_, now() - kNoticeIn - kNoticeStay);   // a click: it goes
        taken_ = button;
        wake();
        return true;
    }
    const bool arrow = !tri && !hdr && inArrow(x, y);
    if (!tri && !hdr && !(button == 1 && arrow) && !(button == 3 && inPerf(x, y)))
        return false;
    taken_ = button;
    if (button == 3) {
        if (onMenu)
            onMenu(x, y);
        taken_ = 0;   // the menu may have taken the release
    } else if (button == 1 && hdr && !tri) {
        clickHdr(x, y);
    } else if (button == 1 && arrow) {
        narrowOrWiden();
    } else if (button == 1 && tri) {
        if (clickTime_ >= 0) {
            clickTime_ = -1;
            floatOrDock();
        } else {
            clickTime_ = now();
            clickX_ = x;
            clickY_ = y;
        }
        wake();
    }
    return true;
}

bool View::release(int button, int, int)
{
    if (!taken_ || button != taken_)
        return false;
    taken_ = 0;
    return true;
}

bool View::motion(int x, int y)
{
    const bool p = visible() && inPerfTriangle(x, y), h = visible() && !p && inHdrCorner(x, y);
    const bool a = visible() && !p && !h && inArrow(x, y);
    if (p != hoverPerf_ || h != hoverHdr_ || a != hoverArrow_) {
        hoverArrow_ = a;
        hoverPerf_ = p;
        hoverHdr_ = h;
        wake();
    }
    return taken_ != 0;
}

void View::leave()
{
    if (hovering()) {
        hoverPerf_ = hoverHdr_ = hoverArrow_ = false;
        wake();
    }
}

void View::setMode(Mode m, int x, int y)
{
    if (m == mode_)
        return;
    if ((m == Floating || mode_ == Floating) && onFloat)
        onFloat(m == Floating);
    from_ = mode_;
    mode_ = m;
    modeX_ = x;
    modeY_ = y;
    modeStart_ = now();
    contentTime_ = -1;
    wake();
}

void View::hideOrShow()
{
    if (mode_ != Floating)
        setMode(mode_ == Shown ? Hidden : Shown, -1, -1);
}

void View::floatOrDock() { setMode(mode_ == Floating ? Shown : Floating, -1, -1); }

void View::narrowOrWiden()
{
    narrow_ = !narrow_;
    narrowStart_ = now();
    wake();
}

void View::clickHdr(int x, int y)
{
    if (hdrPossible_) {
        hdrUser_ = !hdrUser_;
        hdrStart_ = now();
        contentTime_ = -1;
    } else {
        noticeText_ = whyNoHdr_.empty() ? std::string("HDR is not available here.") : whyNoHdr_;
        noticeX_ = x;
        noticeY_ = y;
        noticeStart_ = now();
        remakeNotice();
    }
    wake();
}

void View::place(Part& p, Image&& im, int x, int y)
{
    p.image = std::move(im);
    p.x = x;
    p.y = y;
    p.there = true;
    static unsigned serial = 0;
    p.serial = ++serial;
}

// The numbers.  Only the program's frames count: a gap of more than a quarter of a second is the program
// waiting for something to show, not a slow frame.
void View::remakeContent()
{
    const int64_t t = now();
    // [patched] CowKit 0.37.40.00, requested by Forrest Cowcat (2026-12-23 16:25: "修复以nestopia这边为准"): FPS as Nestopia
    // corrected it in the Qt display this one was written after (Nestopia Qt 1.540.67, 0.37.35.55.04's
    // PerfOverlayQt::nFramesPerSecond).  The count of the last second's frames says 61 at a steady 60.1 a second (60
    // intervals of 16.64 ms make 0.998 s); with two frames or more it is now their intervals over the time from the
    // first to the last.  One frame in the last second stays 1 (a program that draws once a second is not idle --
    // here "idle" is shown for 0, which the Qt display does not have).
    int fps = 0;
    {
        int64_t first = 0, last = 0;
        for (auto i = frames_.rbegin(); i != frames_.rend() && *i >= t - 1000 * kMs; ++i) {
            if (fps++ == 0)
                last = *i;
            first = *i;
        }
        if (fps >= 2 && last > first)
            fps = int(double(fps - 1) * double(1000 * kMs) / double(last - first) + 0.5);
    }
    std::vector<int64_t> gaps;
    for (size_t i = 1; i < frames_.size(); ++i)
        if (frames_[i] - frames_[i - 1] < 250 * kMs)
            gaps.push_back(frames_[i] - frames_[i - 1]);
    std::string low = "-";
    if (!gaps.empty()) {   // the mean of the slowest 1 % of the frames of the last 10 seconds
        const size_t worst = std::max<size_t>(1, gaps.size() / 100);
        std::partial_sort(gaps.begin(), gaps.begin() + long(worst), gaps.end(), std::greater<int64_t>());
        double sum = 0.0;
        for (size_t i = 0; i < worst; ++i)
            sum += double(gaps[i]);
        if (sum > 0.0)
            low = std::to_string(int(1e9 * double(worst) / sum + 0.5));
    }
    const int load = gpuLoad();
    idle_ = fps == 0;
    sApi_ = api_.empty() ? std::string("?") : api_;
    sFps_ = idle_ ? std::string("idle") : std::to_string(fps) + " FPS";
    sLow_ = "1% low " + low;
    sGpu_ = load >= 0 ? "GPU " + std::to_string(load) + "%" : std::string("GPU n/a");
    contentTime_ = t;
}

double View::narrowness() const
{
    const double t = narrowStart_ < 0 ? 1.0 : ease(now() - narrowStart_, kModeAnim);
    return narrow_ ? t : 1.0 - t;
}

// The lines on their dark see-through plate, in two columns: the API, and HDR / FPS / 1% low / GPU; where the
// view is low, two lines in three.  Folded, the first column goes, and the API takes the place of "HDR off".  The
// picture keeps its size, so the right columns never move (makeCornerGridImage of rhiPerfOverlay_qt.cpp).
void View::drawContent(Image& to, bool arrow, bool spot) const
{
    TextPainter& tp = text();
    // [patched] 0.37.43.00: in a spot (setSpot): makePlacedImage of rhiPerfOverlay_qt.cpp
    const uint32_t rgbApi = spot ? spotRgb1_ : textApi, rgbFps = spot ? spotRgb2_ : textFps, rgbGpu = spot ? spotRgb1_ : textGpu;
    const std::string sApi = !spot ? sApi_ : sApi_ == "Direct3D 11" ? "D3D11" : sApi_ == "Direct3D 12" ? "D3D12"
                             : sApi_ == "Direct3D 9" ? "D3D9" : sApi_;
    const int lh = tp.height(true), pad = 4, room = h_ - 8, gap = std::max(2, lh / 3);
    int sep = tp.width("  ", true);
    const bool four = !spot && 4 * lh + 2 * pad <= room, hdr = hdrOn();
    auto widest = [&](std::initializer_list<std::string> l) {
        int w = 0;
        for (const std::string& s : l)
            w = std::max(w, tp.width(s, true));
        return w;
    };
    const int right = spot ? 0 : pad + perfLeg(), col1 = tp.width(sApi, true);
    const int col3 = widest({"GPU 100%", "1% low 999", sGpu_, sLow_});
    int col2 = widest({"HDR off", "HDR on", "999 FPS", sFps_, sApi});
    if (four)
        col2 = std::max(col2, col3);
    View* me = const_cast<View*>(this);   // (where things are now)
    me->arrowRoom_ = lh + gap + 1;
    int width = arrowRoom_ + pad + col1 + sep + col2 + (four ? 0 : sep + col3) + right;
    int height = (four ? 4 : 2) * lh + 2 * pad;
    int base[4] = {}, last2 = 0;
    for (int n = 0; n < 4; ++n)
        base[n] = pad + n * lh + tp.ascent(true);
    if (spot) {
        width = std::max(1, spot_.w);
        height = std::max(1, spot_.h);
        base[1] = spotBase2_ - spot_.y;
        base[0] = base[1] - lh;
        last2 = std::max(0, spotLast2_ - spot_.x);
        if (width - col3 - sep - col2 < last2 || width - col3 - 2 * sep - col2 - col1 < 0)
            sep = tp.width(" ", true);
        if (width - col3 - sep - col2 < last2 || width - col3 - 2 * sep - col2 - col1 < 0 || base[0] < tp.ascent(true)) {
            // too little room for the columns: as much as fits, no arrow
            auto fit = [&](int have, std::initializer_list<std::string> l) {
                for (const std::string& s : l)
                    if (tp.width(s, true) <= have)
                        return s;
                return std::string();
            };
            const std::string h = hdr ? "HDR on" : "HDR off";
            const std::string number = idle_ ? std::string("0") : sFps_.substr(0, sFps_.find(' ')), low = sLow_.substr(sLow_.rfind(' ') + 1);
            const std::string line2 = fit(width - last2, {sFps_ + "  " + sLow_, sFps_ + " 1%low " + low, number + "/" + low + " FPS", sFps_});
            // (no room at all in the lower line: the frames a second go into the upper one)
            const std::string line1 = line2.empty() ? fit(width, {sApi + "  " + sFps_ + "  " + sGpu_, sApi + " " + sFps_, sFps_ + " " + sGpu_, sFps_})
                                                    : fit(width, {sApi + "  " + h + "  " + sGpu_, sApi + " " + h + " " + sGpu_, sApi + " " + sGpu_,
                                                  h + " " + sGpu_, sApi, sGpu_});
            to.reset(width, height);
            if (base[0] >= tp.ascent(true))
                write(to, width - tp.width(line1, true), base[0], line1, true, rgbApi);
            write(to, width - tp.width(line2, true), base[1], line2, true, rgbFps);
            me->arrowRoom_ = 0;
            me->plateX_ = me->plateTo_ = width - std::max(tp.width(line1, true), tp.width(line2, true));
            return;
        }
    }
    const int x3 = width - right - col3, x2 = four ? width - right - col2 : x3 - sep - col2, x1 = x2 - sep - col1;
    const double k = narrowness(), phase = narrow_ ? k : 1.0 - k;
    const double glow = narrowStart_ >= 0 ? std::sin(3.14159265358979 * phase) : 0.0;
    me->plateX_ = int(x1 - (spot ? 0 : pad) + (x2 - x1) * k + 0.5);
    me->plateTo_ = narrow_ ? x2 - (spot ? 0 : pad) : x1 - (spot ? 0 : pad);
    to.reset(width, height);

    Image letters;
    letters.reset(width, height);
    auto item = [&](const std::string& s, double x, int line, uint32_t rgb, double alpha) {
        if (alpha <= 0.0)
            return;
        Image one;
        one.reset(width, height);
        write(one, int(x + 0.5), base[line], s, true, rgb);
        put(letters, one, 0, 0, clampByte(alpha * 255.0));
    };
    if (four) {
        item(sFps_, x2, 1, rgbFps, 1.0);
        item(sLow_, x2, 2, rgbFps, 1.0);
        item(sGpu_, x2, 3, rgbGpu, 1.0);
    } else {
        item(sGpu_, x3, 0, rgbGpu, 1.0);
        item(sLow_, x3, 1, rgbFps, 1.0);
        item(sFps_, x2, 1, rgbFps, 1.0);
    }
    item(hdr ? "HDR on" : "HDR off", x2, 0, rgbApi, hdr ? 1.0 : 1.0 - k);
    item(sApi, x1 + (hdr ? sep * 0.75 : x2 - x1) * k, 0, rgbApi, hdr ? 1.0 - k : 1.0);
    if (glow > 0.0) {   // a light passing over the letters
        const double from = narrow_ ? x1 : width, end = narrow_ ? width : x1, at = from + (end - from) * phase;
        for (int y = 0; y < height; ++y)
            for (int x = 0; x < width; ++x) {
                const double l = 1.0 - std::fabs(x - at) / (lh * 1.5);
                uint32_t& p = letters.px[size_t(y) * size_t(width) + size_t(x)];
                if (l > 0.0 && (p >> 24))
                    p = over(scaled(premul(0xffffff, clampByte(l * glow * 110.0)), int(p >> 24)), p);
            }
    }
    for (int y = 0; y < height; ++y)
        for (int x = std::max(0, plateX_); x < width; ++x) {
            const size_t i = size_t(y) * size_t(width) + size_t(x);
            to.px[i] = over(letters.px[i], spot ? 0u : 150u << 24);
        }
    if (arrow) {        // its point toward the side the plate's edge goes to
        const int middle = spot ? base[0] : height / 2;   // between the lines
        const int left = plateX_ - gap - lh, half = std::max(2, lh / 4), alpha = clampByte(150.0 + 90.0 * glow);
        for (int x = 0; x < lh; ++x) {
            const double spread = half * (narrow_ ? x + 1.0 : double(lh - x)) / lh;
            for (int y = middle - half - 1; y <= middle + half + 1; ++y) {
                const double in = std::min(1.0, std::max(0.0, spread + 0.5 - std::fabs(y - (spot ? double(middle) : height / 2.0))));
                if (in > 0.0 && left + x >= 0 && y >= 0 && y < height)
                    to.px[size_t(y) * size_t(width) + size_t(left + x)] = premul(rgbApi, clampByte(in * alpha));
            }
        }
    }
}

void View::remakePerf()
{
    const int leg = perfLeg();
    const uint32_t colors[] = {kPurple, textApi, kGray};
    const Image tri = corner(leg, true, colors[mode_], hoverPerf_ ? 1.0 : 0.0, -1.0, options().shadows);
    Image im;
    const double t = modeStart_ >= 0 ? ease(now() - modeStart_, kModeAnim) : 1.0;
    const bool full = mode_ == Shown, wasFull = from_ == Shown;
    const bool moving = modeStart_ >= 0 && t < 1.0 && full != wasFull;
    if (full || wasFull || (place_ == BottomRight && content_.h == 0))
        drawContent(content_, hoverArrow_, place_ == Spot);
    const int px = place_ == Spot ? spot_.x + spot_.w : place_ == TopCenter ? (w_ + content_.w - arrowRoom_) / 2 : w_ - (options().hdrSwitch ? hdrLeg() + 4 : 0) - 4;
    // [patched] 0.37.43.00, requested by Forrest Cowcat: at the bottom (hidden: the triangle stays where it was)
    const int py = place_ == Spot ? spot_.y : place_ == BottomRight ? std::max(4, h_ - 4 - std::max(content_.h, tri.h)) : 4;
    if (full || moving) {
        im = content_;
        if (moving) {   // a circle opens from the mouse, or closes toward it, a ring of light at its edge
            const int ox = modeX_ < 0 ? im.w : modeX_ - (px - im.w), oy = modeX_ < 0 ? 0 : modeY_ - py;
            const double far = std::hypot(double(std::max(ox, im.w - ox)), double(std::max(oy, im.h - oy))) + 4.0;
            const double r = far * (full ? t : 1.0 - t);
            for (int y = 0; y < im.h; ++y)
                for (int x = 0; x < im.w; ++x) {
                    const double d = std::hypot(double(x - ox), double(y - oy));
                    uint32_t& p = im.px[size_t(y) * size_t(im.w) + size_t(x)];
                    const double in = std::min(1.0, std::max(0.0, r - d + 0.5)), ring = std::max(0.0, 1.0 - std::fabs(r - d) / 3.0);
                    p = scaled(p, clampByte(in * 255.0));
                    p = over(premul(0xd8c8ff, clampByte(ring * 170.0)), p);
                }
        }
    } else
        im.reset(tri.w, tri.h);
    put(im, tri, im.w - tri.w, 0, hoverPerf_ ? 220 : 150);
    const int w = im.w;
    place(perf_, std::move(im), px - w, py);
}

void View::remakeCorners()
{
    const int leg = hdrLeg();
    const bool on = hdrOn();
    const double t = hdrStart_ >= 0 ? ease(now() - hdrStart_, kHdrAnim) : 1.0;
    const uint32_t rgb = mix(on ? kGray : kGreen, on ? kGreen : kGray, t);
    const double hover = hoverHdr_ ? 1.0 : 0.0, sweep = hdrStart_ >= 0 && on ? t : -1.0;
    Image a = corner(leg, false, rgb, hover, sweep, options().shadows), b = corner(leg, true, rgb, hover, sweep, options().shadows);
    const int size = a.w;
    place(cornerBL_, std::move(a), 0, h_ - size);
    place(cornerTR_, std::move(b), w_ - size, 0);
}

// "HDR Unavailable" and why: glass, at the mouse; goes by itself
void View::remakeNotice()
{
    TextPainter& tp = text();
    const int width = std::min(330, std::max(160, w_ - 16)), left = 46, lh = tp.height(false);
    const std::vector<std::string> lines = wrap(noticeText_, width - left - 12);
    const int height = 14 + tp.height(true) + 5 + int(lines.size()) * lh + 14;
    const int64_t e = now() - noticeStart_;
    const double alpha = e < kNoticeIn ? ease(e, kNoticeIn) :
                         e < kNoticeIn + kNoticeStay ? 1.0 : 1.0 - ease(e - kNoticeIn - kNoticeStay, kNoticeOut);
    Image im;
    im.reset(width, height);
    const double radius = 10.0;
    for (int y = 0; y < height; ++y)
        for (int x = 0; x < width; ++x) {
            // the distance outside the rounded rectangle, 1.5 pixels in
            const double qx = std::fabs(x + 0.5 - width / 2.0) - (width / 2.0 - 1.5 - radius);
            const double qy = std::fabs(y + 0.5 - height / 2.0) - (height / 2.0 - 1.5 - radius);
            const double d = std::hypot(std::max(qx, 0.0), std::max(qy, 0.0)) + std::min(std::max(qx, qy), 0.0) - radius;
            const double in = std::min(1.0, std::max(0.0, 0.5 - d));
            if (in <= 0.0 && d > 1.2)
                continue;
            uint32_t c = mix(0x1a202c, 0x0c0f16, double(y) / height);
            const double glow = std::max(0.0, 1.0 - std::hypot(x - 40.0, double(y)) / (width * 0.7));
            c = mix(c, 0x6ec8ff, glow * 0.2);
            uint32_t p = premul(c, clampByte(in * 242.0));
            const double line = std::max(0.0, 1.0 - std::fabs(d) / 1.1);
            p = over(premul(mix(0x6ec8ff, 0xa020f0, double(x + y) / (width + height)), clampByte(line * 215.0)), p);
            im.px[size_t(y) * size_t(width) + size_t(x)] = p;
        }
    const Image tr = corner(14, true, kGray, 0.0, -1.0, false), bl = corner(14, false, kGray, 0.0, -1.0, false);
    put(im, bl, 12, 18);
    put(im, tr, 16, 13);
    int y = 14 + tp.ascent(true);
    write(im, left, y, "HDR Unavailable", true, 0xffd678);
    y += tp.height(true) + 5 - tp.ascent(true) + tp.ascent(false);
    for (const std::string& s : lines) {
        write(im, left, y, s, false, 0xdee6f0);
        y += lh;
    }
    if (e < kNoticeIn + kNoticeStay) {   // how long it stays: a thin line, running out
        const double left01 = 1.0 - double(std::max<int64_t>(0, e - kNoticeIn)) / double(kNoticeStay);
        const int len = int((width - 28) * left01);
        for (int j = height - 6; j < height - 4; ++j)
            for (int i = 0; i < len; ++i) {
                uint32_t& p = im.px[size_t(j) * size_t(width) + size_t(14 + i)];
                p = over(premul(mix(0x6ec8ff, 0xa020f0, double(i) / width), 160), p);
            }
    }
    if (alpha < 1.0)
        for (uint32_t& p : im.px)
            p = scaled(p, clampByte(alpha * 255.0));
    int px = noticeX_ + 14, py = noticeY_ + 16;   // below right of the mouse, kept in the view
    if (px + width > w_)
        px = noticeX_ - 14 - width;
    if (py + height > h_)
        py = noticeY_ - 16 - height;
    px = std::max(0, std::min(px, w_ - width));
    py = std::max(0, std::min(py, h_ - height));
    place(notice_, std::move(im), px, py);
}

void View::remake()
{
    if (generation_ != optionsGeneration) {
        generation_ = optionsGeneration;
        contentTime_ = -1;
        dirty_ = true;
        if (optHud_ != options().hud) {   // (the display was switched on or off for every view)
            optHud_ = options().hud;
            if (mode_ == Floating && onFloat)
                onFloat(false);
            mode_ = from_ = Shown;
            modeStart_ = clickTime_ = -1;
        }
    }
    if (!dirty_)
        return;
    dirty_ = false;
    if (options().hud) {
        if (contentTime_ < 0 || now() - contentTime_ >= 490 * kMs)
            remakeContent();
        remakePerf();
        remakeNotes();
    } else
        perf_.there = note_.there = false;
    if (options().hdrSwitch)
        remakeCorners();
    else
        cornerBL_.there = cornerTR_.there = false;
    if (noticeStart_ >= 0)
        remakeNotice();
    else
        notice_.there = false;
}

void View::layers(std::vector<Layer>& to)
{
    to.clear();
    if (w_ <= 0 || h_ <= 0)
        return;
    remake();
    for (const Part* p : {&cornerBL_, &cornerTR_, &perf_, &note_, &notice_})
        if (p->there)
            to.push_back({&p->image, p->x, p->y, p->serial});
}

const Image& View::floatImage()
{
    remake();
    if (contentTime_ < 0 || now() - contentTime_ >= 490 * kMs)
        remakeContent();
    Image whole;                                 // as wide as the plate and the arrow's room are now
    drawContent(whole, floatArrow_, false);
    const int left = std::max(0, plateX_ - arrowRoom_);
    float_.reset(whole.w - left, whole.h);
    put(float_, whole, -left, 0);
    for (uint32_t& p : float_.px)
        p = over(p, 0xff10141c);
    put(float_, corner(perfLeg(), true, kGreen, hoverFloat_ ? 1.0 : 0.0, -1.0, options().shadows),
        float_.w - perfLeg() - shadowPad(perfLeg()), 0, 220);
    return float_;
}

bool View::onFloatTriangle(int x, int y) const { return x < float_.w && y >= 0 && float_.w - 1 - x + y <= perfLeg() + 2; }
void View::setFloatHover(bool b) { hoverFloat_ = b; }
bool View::onFloatArrow(int x, int y) const { return x >= 0 && x < arrowRoom_ + 4 && y >= 0 && y < float_.h; }
void View::setFloatArrow(bool b) { floatArrow_ = b; }

// ---------------------------------------------------------------------------
// Composer
// ---------------------------------------------------------------------------

void Composer::copy(const uint32_t* px, int stride, Rect r, const std::vector<Placed>& placed, bool hdr)
{
    r = both(r, Rect{0, 0, w_, h_});
    if (r.w <= 0)
        return;
    const uint32_t top = hdr ? 0u : 0xff000000u;
    for (int y = r.y; y < r.y + r.h; ++y) {
        const uint32_t* s = px + size_t(y) * size_t(stride) + r.x;
        uint32_t* d = out_.data() + size_t(y) * size_t(w_) + r.x;
        for (int x = 0; x < r.w; ++x)
            d[x] = (s[x] & 0xffffffu) | top;
    }
    if (!hdr)
        return;
    for (const Placed& p : placed) {
        const Rect v = both(r, p.at);
        if (v.w <= 0)
            continue;
        uint32_t* d = out_.data() + size_t(v.y) * size_t(w_) + v.x;
        const uint32_t mark = p.view->hdrOn() ? 0xff000000u : 0u;
        for (int y = 0; y < v.h; ++y, d += w_)
            for (int x = 0; x < v.w; ++x)
                d[x] = (d[x] & 0xffffffu) | mark;
    }
}

const uint32_t* Composer::compose(const uint32_t* px, int w, int h, int stride, const Rect* dirty, int n,
                                  const std::vector<Placed>& placed, bool hdr)
{
    changed_.clear();
    all_ = n < 0 || w != w_ || h != h_ || hdr != hdr_ || placed.size() != shown_.size();
    for (size_t i = 0; !all_ && i < placed.size(); ++i) {
        const Rect &a = placed[i].at, &b = shown_[i].at;
        all_ = placed[i].view != shown_[i].view || a.x != b.x || a.y != b.y || a.w != b.w || a.h != b.h ||
               (hdr && shown_[i].serials.size() > 0 && shown_[i].serials[0] != unsigned(placed[i].view->hdrOn()));
    }
    w_ = w;
    h_ = h;
    hdr_ = hdr;
    const Rect whole{0, 0, w, h};
    if (all_) {
        out_.resize(size_t(w) * size_t(h));
        shown_.clear();
        for (const Placed& p : placed)
            shown_.push_back({p.view, p.at, {}, {}});
        changed_.push_back(whole);
    } else
        for (int i = 0; i < n; ++i) {
            const Rect r = both(dirty[i], whole);
            if (r.w > 0)
                changed_.push_back(r);
        }
    for (const Rect& r : changed_)
        copy(px, stride, r, placed, hdr);
    const size_t fresh = changed_.size();
    std::vector<View::Layer> layers;
    for (size_t i = 0; i < placed.size(); ++i) {
        Shown& s = shown_[i];
        const Rect at = both(placed[i].at, whole);
        placed[i].view->layers(layers);
        std::vector<unsigned> serials{unsigned(placed[i].view->hdrOn())};
        std::vector<Rect> rects;
        for (const View::Layer& l : layers) {
            serials.push_back(l.serial);
            rects.push_back(both(Rect{placed[i].at.x + l.x, placed[i].at.y + l.y, l.image->w, l.image->h}, at));
        }
        bool again = serials != s.serials;
        for (size_t k = 0; !again && k < rects.size(); ++k)
            for (size_t f = 0; !again && f < fresh; ++f)
                again = meets(rects[k], changed_[f]);
        if (!again)
            continue;
        for (const auto* list : {&s.rects, &rects})   // the picture itself again, where they were and will be
            for (const Rect& r : *list)
                if (r.w > 0) {
                    copy(px, stride, r, placed, hdr);
                    if (!all_)
                        changed_.push_back(r);
                }
        for (size_t k = 0; k < layers.size(); ++k) {
            const Rect& r = rects[k];
            const Image& im = *layers[k].image;
            const int lx = placed[i].at.x + layers[k].x, ly = placed[i].at.y + layers[k].y;
            for (int y = r.y; y < r.y + r.h; ++y)
                for (int x = r.x; x < r.x + r.w; ++x) {
                    const uint32_t p = im.px[size_t(y - ly) * size_t(im.w) + size_t(x - lx)];
                    if (!(p >> 24))
                        continue;
                    uint32_t& d = out_[size_t(y) * size_t(w) + size_t(x)];
                    d = (over(p, d | 0xff000000u) & 0xffffffu) | (hdr ? 0u : 0xff000000u);
                }
        }
        s.serials = serials;
        s.rects = rects;
    }
    return out_.data();
}

}  // namespace cowkit::graphics
