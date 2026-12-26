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
// graphics.cpp -- CowKit 0.37.35.08, requested by Forrest Cowcat: the graphics options (graphics/gfxhud.h) for X
// windows: which windows have the performance display and the HDR switch (CowkitX11GraphicsView), where
// they are in their top-level window, and the mouse on them, which the X program never sees.  The X side only.
#include "scenetap.h"
#include "cowx11.h"

#include "../graphics/gfxhud.h"
#include "../include/cowkit_x11.h"

#include <algorithm>
#include <memory>

namespace gfx = cowkit::graphics;

namespace cowx11 {

namespace {

struct Area {
    Window id = None;
    gfx::View view;
};

std::vector<std::unique_ptr<Area>>& areas()
{
    static std::vector<std::unique_ptr<Area>> a;
    return a;
}
Window pressed = None;                    // the area whose display took the button that is down ...
int pressedButton = 0;                    // ... and which: its release is not the program's either
Window over = None;                       // the area the pointer was last in
bool hand = false;                        // the pointer has the hand
void (*keeperC)(const char*, const char*) = nullptr;

Area* areaOf(Window id)
{
    for (auto& a : areas())
        if (a->id == id)
            return a.get();
    return nullptr;
}

// the part of w that can be seen in the windows around it (a scrolled window's), on its top-level's surface
bool seen(const Win* w, gfx::Rect& r)
{
    if (!viewable(w))
        return false;
    int x, y;
    originOnSurface(w, x, y);
    int x2 = x + w->w, y2 = y + w->h;
    for (const Win* p = w; !isTopLevel(p);) {
        p = win(p->parent);
        if (!p || p->id == g.root)
            break;
        int px, py;
        originOnSurface(p, px, py);
        x = std::max(x, px);
        y = std::max(y, py);
        x2 = std::min(x2, px + p->w);
        y2 = std::min(y2, py + p->h);
    }
    r.x = x;
    r.y = y;
    r.w = x2 - x;
    r.h = y2 - y;
    return r.w > 0 && r.h > 0;
}

Win* topOfArea(Window id)
{
    Win* w = win(id);
    Win* t = w ? topOf(w) : nullptr;
    return t && t->top ? t : nullptr;
}

// the program's menu: a ClientMessage to the area's window (an X call from in here could come in the
// middle of the program's own)
void askMenu(Window id, int x, int y)
{
    if (!win(id))
        return;
    XEvent ev;
    memset(&ev, 0, sizeof ev);
    ev.xclient.type = ClientMessage;
    ev.xclient.window = id;
    ev.xclient.message_type = internAtom("COWKIT_GRAPHICS_MENU", false);
    ev.xclient.format = 32;
    ev.xclient.data.l[0] = x;
    ev.xclient.data.l[1] = y;
    ev.xclient.data.l[2] = (long)g.lastTime;
    ev.xclient.send_event = True;
    enqueue(ev);
}

// the area a window is, or is in
Area* areaAt(Win* under)
{
    for (Win* w = under; w && w->id != g.root; w = win(w->parent))
        if (Area* a = areaOf(w->id))
            return a;
    return nullptr;
}

void leave()
{
    if (Area* a = areaOf(over))
        a->view.leave();
    over = None;
    if (hand) {
        hand = false;
        if (Win* t = topOf(win(g.pointerWin)))
            if (t->top)
                be::setTopCursor(t->top, -1);
        pointerShapeChanged();
        updatePointerShape();
    }
}

}  // namespace

bool graphicsMouse(const be::Event& e, Win* under)
{
    if (areas().empty())
        return false;
    const bool button = e.type == be::Ev::Press || e.type == be::Ev::Release;
    if (button && (e.button < 1 || e.button > 3))
        return false;   // the wheel is the picture's
    if (e.type == be::Ev::Release && pressed != None && e.button == pressedButton) {
        if (Area* a = areaOf(pressed))
            a->view.release(e.button, 0, 0);
        pressed = None;
        return true;
    }
    // while a menu is up or the program drags, the mouse is the program's
    Area* a = g.pointerGrab.active || e.type == be::Ev::PointerOut ? nullptr : areaAt(under);
    if (over != None && (!a || a->id != over))
        leave();
    if (!a || !a->view.visible())
        return false;
    gfx::Rect r;
    Win* t = topOfArea(a->id);
    if (!t || !seen(win(a->id), r))
        return false;
    const int x = g.rootX - t->x - r.x, y = g.rootY - t->y - r.y;
    if (e.type == be::Ev::Press) {
        const Window id = a->id;
        if (!a->view.press(e.button, x, y))
            return false;
        pressed = id;
        pressedButton = e.button;
        return true;
    }
    if (e.type != be::Ev::Motion)
        return false;
    over = a->id;
    const bool taken = a->view.motion(x, y), on = a->view.hovering();
    if (on != hand) {
        hand = on;
        be::setTopCursor(t->top, on ? 60 : -1);   // XC_hand2
        pointerShapeChanged();
        if (!on)
            updatePointerShape();
    }
    return taken || on;
}

void graphicsGone(Win* w)
{
    if (over == w->id) {
        over = None;
        hand = false;
    }
    auto& all = areas();
    for (size_t i = 0; i < all.size(); ++i)
        if (all[i]->id == w->id) {
            if (all[i]->view.mode() == gfx::View::Floating)
                all[i]->view.floatOrDock();   // its own small window goes
            all[i]->view.onFrame = nullptr;
            all.erase(all.begin() + (long)i);
            return;
        }
}

void graphicsTopGone(Win* top)
{
    for (auto& a : areas())
        if (a->view.mode() == gfx::View::Floating && topOf(win(a->id)) == top)
            a->view.floatOrDock();
}

namespace be {

void graphicsViews(unsigned long top, std::vector<gfx::Placed>& out)
{
    out.clear();
    for (auto& a : areas()) {
        Win* w = win(a->id);
        gfx::Rect r;
        if (w && topOf(w) && topOf(w)->id == top && seen(w, r))
            out.push_back({ &a->view, r });
    }
}

// [patched] 0.37.35.10: the views on a top-level window's surface, for core/scenetap.h
static struct SceneAreas {
    SceneAreas()
    {
        scene::setAreas([](Surface s, std::vector<scene::Area>& out) {
            out.clear();
            for (auto& a : areas()) {
                Win* t = topOfArea(a->id);
                gfx::Rect r;
                if (t && topSurface(t->top) == s && seen(win(a->id), r))
                    out.push_back({ &a->view, { r.x, r.y, r.w, r.h } });
            }
        });
    }
} sceneAreas;

void graphicsMenu(gfx::View* v, int rootX, int rootY)
{
    for (auto& a : areas())
        if (&a->view == v) {
            askMenu(a->id, rootX, rootY);
            return;
        }
}

}  // namespace be
}  // namespace cowx11

using namespace cowx11;

extern "C" int CowkitX11GraphicsView(unsigned long window, int mode)
{
    Win* w = win(window);
    if (!w)
        return 0;
    Area* a = areaOf(window);
    if (mode == COWKIT_X11_GRAPHICS_NONE) {
        if (a)
            graphicsGone(w);
        if (Win* t = topOfArea(window))
            be::graphicsFrame(t->top);
        return 1;
    }
    if (!a) {
        areas().push_back(std::make_unique<Area>());
        a = areas().back().get();
        a->id = window;
        a->view.onFrame = [window] {
            if (Win* t = topOfArea(window))
                be::graphicsFrame(t->top);
        };
        a->view.onMenu = [window](int x, int y) {
            Win *me = win(window), *t = topOfArea(window);
            gfx::Rect r;
            if (me && t && seen(me, r))
                askMenu(window, t->x + r.x + x, t->y + r.y + y);
        };
        a->view.onFloat = [window](bool on) {
            Win *me = win(window), *t = topOfArea(window);
            Area* mine = areaOf(window);
            gfx::Rect r;
            if (mine && t && (seen(me, r) || !on))
                be::graphicsFloat(t->top, &mine->view, on, t->x + r.x + 24, t->y + r.y + 24);
        };
    }
    a->view.setPlace(mode == COWKIT_X11_GRAPHICS_CENTER ? gfx::View::TopCenter
                      : mode == COWKIT_X11_GRAPHICS_BOTTOM ? gfx::View::BottomRight : gfx::View::TopRight);   // [patched] 0.37.43.00
    if (a->view.onFrame)
        a->view.onFrame();
    return 1;
}

// [patched] 0.37.44.00, requested by Forrest Cowcat: an X font's own bitmaps (core/fontdata.inc) for the displays
namespace {
struct XFontPainter : gfx::TextPainter {
    const GlyphFontData* f = nullptr;
    const GlyphInfo* of(unsigned char c) const
    {
        const GlyphInfo* i = &f->glyphs[c];
        return i->exists ? i : f->defaultChar >= 0 && f->defaultChar < 256 && f->glyphs[f->defaultChar].exists ? &f->glyphs[f->defaultChar] : nullptr;
    }
    int ascent(bool) override { return f->ascent; }
    int height(bool) override { return f->ascent + f->descent; }
    int width(const std::string& t, bool) override
    {
        int w = 0;
        for (unsigned char c : t)
            if (const GlyphInfo* i = of(c))
                w += i->width;
        return w;
    }
    void draw(std::vector<uint8_t>& mask, int w, int h, int x, int y, const std::string& t, bool) override
    {
        for (unsigned char c : t) {
            const GlyphInfo* i = of(c);
            if (!i)
                continue;
            const int left = x + i->xoff, top = y - i->yoff - i->h, bytes = (i->w + 7) / 8;
            const unsigned char* bits = f->bits + i->offset;
            for (int r = 0; r < i->h; ++r)
                for (int b = 0; b < i->w; ++b)
                    if ((bits[r * bytes + b / 8] & (0x80 >> (b % 8))) && left + b >= 0 && left + b < w && top + r >= 0 && top + r < h)
                        mask[size_t(top + r) * size_t(w) + size_t(left + b)] = 255;
            x += i->width;
        }
    }
};
}  // namespace

extern "C" int CowkitX11SetGraphicsFont(unsigned long font)
{
    static XFontPainter painter;
    if (!font) {
        gfx::setTextPainter(nullptr);
        return 1;
    }
    const FontRec* r = fontRec(font);
    if (!r || !r->font)
        return 0;
    painter.f = static_cast<const GlyphFontData*>(r->font);
    gfx::setTextPainter(&painter);
    return 1;
}

extern "C" int CowkitX11GraphicsSpot(unsigned long window, int x, int y, int w, int h, int baseline, int left, unsigned long rgb1,
                                    unsigned long rgb2)
{
    Area* a = areaOf(window);
    if (!a || w <= 0 || h <= 0)
        return 0;
    a->view.setSpot({ x, y, w, h }, baseline, left, uint32_t(rgb1 & 0xffffff), uint32_t(rgb2 & 0xffffff));
    return 1;
}

extern "C" int CowkitX11GraphicsState(unsigned long window)
{
    const Area* a = areaOf(window);
    if (!a)
        return 0;
    const gfx::View& v = a->view;
    return COWKIT_X11_GRAPHICS_VIEW | (v.mode() == gfx::View::Shown ? COWKIT_X11_GRAPHICS_SHOWN : 0) |
           (v.mode() == gfx::View::Floating ? COWKIT_X11_GRAPHICS_FLOATING : 0) | (v.hdrOn() ? COWKIT_X11_GRAPHICS_HDR_ON : 0) |
           (v.narrow() ? COWKIT_X11_GRAPHICS_NARROW : 0) | (v.hdrPossible() ? COWKIT_X11_GRAPHICS_HDR_POSSIBLE : 0);
}

extern "C" void CowkitX11GraphicsDo(unsigned long window, const char* what)
{
    Area* a = areaOf(window);
    const std::string s = what ? what : "";
    if (!a)
        return;
    if (s == "hide")
        a->view.hideOrShow();
    else if (s == "float")
        a->view.floatOrDock();
    else if (s == "column")
        a->view.narrowOrWiden();
    else if (s == "hdr") {
        gfx::Rect r;
        if (seen(win(window), r))
            a->view.clickHdr(r.w / 2, r.h / 3);
    }
}

extern "C" const char* CowkitX11GraphicsOption(const char* name)
{
    static std::string v;
    v = name && std::string(name) == "candraw" ? (gfx::gpuCapable() ? "on" : "off")
        : name && std::string(name) == "canvsync" ? (gfx::vsyncCapable() ? "on" : "off")   // [patched] 0.37.43.00
        : gfx::option(name ? name : "");
    return v.c_str();
}

static void preferNow()
{
    be::preferPresenter(gfx::options().api.c_str());
}

extern "C" int CowkitX11SetGraphicsOption(const char* name, const char* value)
{
    const int ok = gfx::setOption(name ? name : "", value ? value : "");
    preferNow();
    return ok;
}

extern "C" void CowkitX11ChangeGraphicsOption(const char* name, const char* value)
{
    gfx::changeOption(name ? name : "", value ? value : "");
}

extern "C" int CowkitX11GraphicsOptionForced(const char* name)
{
    return gfx::optionFromEnvironment(name ? name : "");
}

extern "C" void CowkitX11SetGraphicsKeeper(void (*f)(const char* name, const char* value))
{
    keeperC = f;
    gfx::setKeeper([](const std::string& n, const std::string& v) {
        if (keeperC)
            keeperC(n.c_str(), v.c_str());
    });
}

extern "C" void CowkitX11SetGraphicsColors(unsigned long api, unsigned long rates, unsigned long gpu)
{
    gfx::setTextColors(uint32_t(api & 0xffffff), uint32_t(rates & 0xffffff), uint32_t(gpu & 0xffffff));
}

extern "C" void CowkitX11SetTitleColors(int dark, unsigned long caption, unsigned long text)
{
    be::titleColors(dark != 0, uint32_t(caption & 0xffffff), uint32_t(text & 0xffffff));
}

extern "C" void CowkitX11SetProgramName(const char* name)
{
    gfx::setProductName(name ? name : "");
}
