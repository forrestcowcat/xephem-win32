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
// windows.cpp -- X windows on cowkit_x11: a tree like the server's, top-level windows (children
// of the root) on windows of the windowing system, the rest drawn inside them.
#include "cowx11.h"

#include <algorithm>

namespace cowx11 {

Win* createWindow(Win* parent, int x, int y, int w, int h, int bw, int depth, bool inputOnly, Visual* v)
{
    Win* n = new Win;
    n->id = newId();
    n->parent = parent->id;
    n->x = x; n->y = y;
    n->w = w > 0 ? w : 1;
    n->h = h > 0 ? h : 1;
    n->bw = inputOnly ? 0 : bw;
    n->depth = inputOnly ? 0 : (depth ? depth : parent->depth);
    n->visual = v ? v : &g.visual;
    n->inputOnly = inputOnly;
    n->cmap = g.defaultCmap;
    g.wins[n->id] = n;
    parent->kids.push_back(n->id);

    XEvent ev;
    memset(&ev, 0, sizeof ev);
    ev.xcreatewindow.type = CreateNotify;
    ev.xcreatewindow.parent = parent->id;
    ev.xcreatewindow.window = n->id;
    ev.xcreatewindow.x = x; ev.xcreatewindow.y = y;
    ev.xcreatewindow.width = n->w; ev.xcreatewindow.height = n->h;
    ev.xcreatewindow.border_width = n->bw;
    if (selects(parent, SubstructureNotifyMask))
        enqueue(ev);
    return n;
}

void applyAttributes(Win* w, unsigned long mask, XSetWindowAttributes* a)
{
    if (mask & CWBackPixmap) {
        if (a->background_pixmap == None) w->bgKind = BgNone;
        else if (a->background_pixmap == ParentRelative) w->bgKind = BgParentRelative;
        else { w->bgKind = BgPixmap; w->bgPixmap = a->background_pixmap; }
    }
    if (mask & CWBackPixel) { w->bgKind = BgPixel; w->bgPixel = a->background_pixel; }
    if (mask & CWBorderPixmap) w->borderPixmap = (a->border_pixmap == CopyFromParent) ? None : a->border_pixmap;
    if (mask & CWBorderPixel) { w->borderPixel = a->border_pixel; w->borderPixmap = None; }
    if (mask & CWBitGravity) w->bitGravity = a->bit_gravity;
    if (mask & CWWinGravity) w->winGravity = a->win_gravity;
    if (mask & CWBackingStore) w->backingStore = a->backing_store;
    if (mask & CWSaveUnder) w->saveUnder = a->save_under != 0;
    if (mask & CWEventMask) w->eventMask = a->event_mask;
    if (mask & CWDontPropagate) w->dontPropagate = a->do_not_propagate_mask;
    if (mask & CWOverrideRedirect) w->overrideRedirect = a->override_redirect != 0;
    if (mask & CWColormap) w->cmap = a->colormap == CopyFromParent ? g.defaultCmap : a->colormap;
    if (mask & CWCursor) {
        // [patched] qt3b_m3_01 (requested by Forrest Cowcat): the shape follows at once, as XDefineCursor's
        w->cursor = a->cursor;
        updatePointerShape();
    }
}

void sendStructure(Win* w, XEvent& ev)
{
    // the event goes to the window (StructureNotifyMask) with xany.window = the window itself, and
    // to its parent (SubstructureNotifyMask) with xany.window = the parent; "event" is that field
    Window self = ev.xany.window;
    if (selects(w, StructureNotifyMask)) {
        XEvent e = ev;
        enqueue(e);
    }
    Win* p = win(w->parent);
    if (p && selects(p, SubstructureNotifyMask)) {
        XEvent e = ev;
        e.xany.window = p->id;
        enqueue(e);
    }
    ev.xany.window = self;
}

// paint and expose one window (its inside, not its children's)
static void exposeOne(Win* w)
{
    paintBorder(w);
    paintBackground(w, 0, 0, w->w, w->h);
    if (selects(w, ExposureMask)) {
        Region r = visibleRegion(w, false, false);
        bool visible = r->numRects > 0;
        XDestroyRegion(r);
        if (visible) {
            XEvent ev;
            memset(&ev, 0, sizeof ev);
            ev.xexpose.type = Expose;
            ev.xexpose.window = w->id;
            ev.xexpose.x = 0; ev.xexpose.y = 0;
            ev.xexpose.width = w->w; ev.xexpose.height = w->h;
            ev.xexpose.count = 0;
            enqueue(ev);
        }
    }
}

void exposeTree(Win* w)
{
    if (!w || w->inputOnly || !viewable(w))
        return;
    exposeOne(w);
    std::vector<Window> kids = w->kids;
    for (Window c : kids)
        if (Win* cw = win(c))
            if (cw->mapped)
                exposeTree(cw);
}

void exposeArea(Win* w, int x, int y, int width, int height)
{
    if (!w || w->inputOnly || !viewable(w))
        return;
    if (x < 0) { width += x; x = 0; }
    if (y < 0) { height += y; y = 0; }
    if (x + width > w->w) width = w->w - x;
    if (y + height > w->h) height = w->h - y;
    if (width <= 0 || height <= 0)
        return;
    paintBackground(w, x, y, width, height);
    if (selects(w, ExposureMask)) {
        XEvent ev;
        memset(&ev, 0, sizeof ev);
        ev.xexpose.type = Expose;
        ev.xexpose.window = w->id;
        ev.xexpose.x = x; ev.xexpose.y = y;
        ev.xexpose.width = width; ev.xexpose.height = height;
        enqueue(ev);
    }
    // children the area touches may have been under what went away
    std::vector<Window> kids = w->kids;
    for (Window c : kids) {
        Win* cw = win(c);
        if (!cw || !cw->mapped || cw->inputOnly)
            continue;
        int cx = cw->x, cy = cw->y, cr = cw->x + cw->w + 2 * cw->bw, cb = cw->y + cw->h + 2 * cw->bw;
        if (cx < x + width && cr > x && cy < y + height && cb > y)
            exposeTree(cw);
    }
}

static void applyNormalHints(Win* w)
{
    if (!w->top)
        return;
    auto it = w->props.find(XA_WM_NORMAL_HINTS);
    if (it == w->props.end() || it->second.format != 32 || it->second.nItems() < 9)
        return;
    const long* v = (const long*)it->second.data.data();   // xPropSizeHints: flags, x, y, w, h, min w h, max w h ...
    long flags = v[0];
    int minW = 0, minH = 0, maxW = 0, maxH = 0;
    if (flags & PMinSize) { minW = (int)v[5]; minH = (int)v[6]; }
    if (flags & PMaxSize) { maxW = (int)v[7]; maxH = (int)v[8]; }
    be::setTopMinMax(w->top, minW, minH, maxW, maxH);
}

static std::string latin1ToUtf8(const unsigned char* s, size_t n)
{
    std::string out;
    for (size_t i = 0; i < n && s[i]; ++i) {
        unsigned char c = s[i];
        if (c < 0x80) out += (char)c;
        else { out += (char)(0xc0 | (c >> 6)); out += (char)(0x80 | (c & 0x3f)); }
    }
    return out;
}

static void applyTitle(Win* w)
{
    if (!w->top)
        return;
    static Atom netWmName = internAtom("_NET_WM_NAME", false);
    static Atom utf8 = internAtom("UTF8_STRING", false);
    auto it = w->props.find(netWmName);
    if (it != w->props.end() && it->second.type == utf8 && it->second.format == 8) {
        std::string s((const char*)it->second.data.data(), it->second.data.size());
        be::setTopTitle(w->top, s.c_str());
        return;
    }
    it = w->props.find(XA_WM_NAME);
    if (it != w->props.end() && it->second.format == 8) {
        // STRING is Latin-1; COMPOUND_TEXT of Latin-1 text is the same bytes
        std::string s = (it->second.type == utf8)
            ? std::string((const char*)it->second.data.data(), it->second.data.size())
            : latin1ToUtf8(it->second.data.data(), it->second.data.size());
        be::setTopTitle(w->top, s.c_str());
    }
}

void propertyChanged(Win* w, Atom prop)
{
    if (!isTopLevel(w) || !w->top)
        return;
    if (prop == XA_WM_NAME || prop == internAtom("_NET_WM_NAME", false))
        applyTitle(w);
    else if (prop == XA_WM_NORMAL_HINTS)
        applyNormalHints(w);
}

// Did the program ask for its top-level window's place (WM_NORMAL_HINTS USPosition / PPosition)?
// Override-redirect windows (menus) are always where they say.
static bool hasPosition(Win* w)
{
    if (w->overrideRedirect)
        return true;
    auto it = w->props.find(XA_WM_NORMAL_HINTS);
    if (it == w->props.end() || it->second.format != 32 || it->second.nItems() < 1)
        return false;
    long flags = ((const long*)it->second.data.data())[0];
    return (flags & (USPosition | PPosition)) != 0;
}

void mapWindow(Win* w)
{
    if (!w || w->mapped || w->id == g.root)
        return;
    w->mapped = true;
    if (isTopLevel(w)) {
        if (!w->top) {
            w->top = be::newTop(w->id, w->x, w->y, w->w, w->h, w->overrideRedirect, hasPosition(w));
            applyTitle(w);
            applyNormalHints(w);
        } else {
            be::setTopGeometry(w->top, w->x, w->y, w->w, w->h);
        }
    }
    XEvent ev;
    memset(&ev, 0, sizeof ev);
    ev.xmap.type = MapNotify;
    ev.xmap.window = w->id;
    ev.xmap.event = w->id;
    ev.xmap.override_redirect = w->overrideRedirect;
    sendStructure(w, ev);
    if (viewable(w))
        exposeTree(w);
    if (isTopLevel(w))
        be::showTop(w->top, true);
}

void unmapWindow(Win* w)
{
    if (!w || !w->mapped || w->id == g.root)
        return;
    bool wasViewable = viewable(w);
    w->mapped = false;
    if (isTopLevel(w) && w->top)
        be::showTop(w->top, false);
    else if (wasViewable)
        exposeArea(win(w->parent), w->x, w->y, w->w + 2 * w->bw, w->h + 2 * w->bw);
    XEvent ev;
    memset(&ev, 0, sizeof ev);
    ev.xunmap.type = UnmapNotify;
    ev.xunmap.window = w->id;
    ev.xunmap.event = w->id;
    sendStructure(w, ev);
    dropWindowFromInput(w);
}

void destroyWindow(Win* w)
{
    if (!w || w->id == g.root)
        return;
    std::vector<Window> kids = w->kids;   // inferiors first, as the server does
    for (auto it = kids.rbegin(); it != kids.rend(); ++it)
        destroyWindow(win(*it));
    graphicsGone(w);   // [patched] 0.37.35.08
    if (w->mapped)
        unmapWindow(w);
    XEvent ev;
    memset(&ev, 0, sizeof ev);
    ev.xdestroywindow.type = DestroyNotify;
    ev.xdestroywindow.window = w->id;
    ev.xdestroywindow.event = w->id;
    sendStructure(w, ev);
    dropWindowFromInput(w);
    ownerGone(w->id);
    if (Win* p = win(w->parent))
        p->kids.erase(std::remove(p->kids.begin(), p->kids.end(), w->id), p->kids.end());
    if (w->top)
        be::freeTop(w->top);
    g.wins.erase(w->id);
    delete w;
}

static void restack(Win* w, Window sibling, int mode)
{
    Win* p = win(w->parent);
    if (!p)
        return;
    auto& k = p->kids;
    k.erase(std::remove(k.begin(), k.end(), w->id), k.end());
    auto sib = (sibling != None) ? std::find(k.begin(), k.end(), sibling) : k.end();
    switch (mode) {
    case Above:
        if (sib != k.end()) k.insert(sib + 1, w->id); else k.push_back(w->id);
        break;
    case Below:
        if (sib != k.end()) k.insert(sib, w->id); else k.insert(k.begin(), w->id);
        break;
    default:   // TopIf, BottomIf, Opposite: NOT PORTED YET -- as Above
        k.push_back(w->id);
        break;
    }
    if (isTopLevel(w) && w->top && mode != Below)
        be::raiseTop(w->top);
}

void configureWindow(Win* w, unsigned int mask, XWindowChanges* c)
{
    if (!w || w->id == g.root)
        return;
    int ox = w->x, oy = w->y, ow = w->w, oh = w->h, obw = w->bw;
    if (mask & CWX) w->x = c->x;
    if (mask & CWY) w->y = c->y;
    if (mask & CWWidth) w->w = c->width > 0 ? c->width : 1;
    if (mask & CWHeight) w->h = c->height > 0 ? c->height : 1;
    if (mask & CWBorderWidth) w->bw = c->border_width;
    if (mask & CWStackMode)
        restack(w, (mask & CWSibling) ? c->sibling : None, c->stack_mode);
    bool moved = w->x != ox || w->y != oy || w->bw != obw;
    bool resized = w->w != ow || w->h != oh;

    if (isTopLevel(w)) {
        if (w->top && (moved || resized)) {
            if (resized)
                be::resizeSurface(be::topSurface(w->top), w->w, w->h, (uint32_t)w->bgPixel);
            be::setTopGeometry(w->top, w->x, w->y, w->w, w->h);
            if (resized && viewable(w))
                exposeTree(w);
        }
    } else if (viewable(w) && (moved || resized || (mask & CWStackMode))) {
        Win* p = win(w->parent);
        if (moved || resized)
            exposeArea(p, ox, oy, ow + 2 * obw, oh + 2 * obw);
        exposeTree(w);
    }
    // children follow their win_gravity when the window changes size: NOT PORTED YET (NorthWest only)

    XEvent ev;
    memset(&ev, 0, sizeof ev);
    ev.xconfigure.type = ConfigureNotify;
    ev.xconfigure.window = w->id;
    ev.xconfigure.event = w->id;
    ev.xconfigure.x = w->x; ev.xconfigure.y = w->y;
    ev.xconfigure.width = w->w; ev.xconfigure.height = w->h;
    ev.xconfigure.border_width = w->bw;
    ev.xconfigure.override_redirect = w->overrideRedirect;
    if (Win* p = win(w->parent)) {
        auto it = std::find(p->kids.begin(), p->kids.end(), w->id);
        ev.xconfigure.above = (it != p->kids.begin() && it != p->kids.end()) ? *(it - 1) : None;
    }
    // a top-level window is told as a window manager would tell it: send_event, root coordinates
    ev.xconfigure.send_event = isTopLevel(w);
    sendStructure(w, ev);
}

void topConfigured(Win* t, int x, int y, int width, int height)
{
    if (!t)
        return;
    bool resized = width != t->w || height != t->h;
    if (!resized && x == t->x && y == t->y)
        return;
    t->x = x; t->y = y;
    if (resized) {
        t->w = width > 0 ? width : 1;
        t->h = height > 0 ? height : 1;
        be::resizeSurface(be::topSurface(t->top), t->w, t->h, (uint32_t)t->bgPixel);
    }
    XEvent ev;
    memset(&ev, 0, sizeof ev);
    ev.xconfigure.type = ConfigureNotify;
    ev.xconfigure.window = t->id;
    ev.xconfigure.event = t->id;
    ev.xconfigure.x = t->x; ev.xconfigure.y = t->y;
    ev.xconfigure.width = t->w; ev.xconfigure.height = t->h;
    ev.xconfigure.send_event = True;
    sendStructure(t, ev);
    if (resized && viewable(t))
        exposeTree(t);
}

void reparentWindow(Win* w, Win* np, int x, int y)
{
    if (!w || !np || w->id == g.root)
        return;
    for (Win* a = np; a; a = win(a->parent))   // not into its own inferior
        if (a == w)
            return;
    bool wasMapped = w->mapped;
    if (wasMapped)
        unmapWindow(w);
    if (Win* op = win(w->parent))
        op->kids.erase(std::remove(op->kids.begin(), op->kids.end(), w->id), op->kids.end());
    if (w->top && np->id != g.root) {
        graphicsTopGone(w);   // [patched] 0.37.35.08
        be::freeTop(w->top);
        w->top = nullptr;
    }
    w->parent = np->id;
    w->x = x; w->y = y;
    np->kids.push_back(w->id);
    XEvent ev;
    memset(&ev, 0, sizeof ev);
    ev.xreparent.type = ReparentNotify;
    ev.xreparent.window = w->id;
    ev.xreparent.event = w->id;
    ev.xreparent.parent = np->id;
    ev.xreparent.x = x; ev.xreparent.y = y;
    ev.xreparent.override_redirect = w->overrideRedirect;
    sendStructure(w, ev);
    if (wasMapped)
        mapWindow(w);
}

}  // namespace cowx11
