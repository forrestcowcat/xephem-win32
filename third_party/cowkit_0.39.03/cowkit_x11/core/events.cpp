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
// events.cpp -- X events on cowkit_x11: the queue (libX11's own, dpy->head ... dpy->tail, so that
// libX11's PutBEvent.c and the like work on it), and the windowing system's input turned into X
// events: which window gets them, grabs, focus, enter / leave.
#include "cowx11.h"

#include <X11/keysym.h>

extern "C" long const _Xevent_to_mask[];   // libX11's evtomask.c

namespace cowx11 {

Time now()
{
    return (Time)be::timeNow();
}

bool selects(const Win* w, long mask)
{
    return w && (w->eventMask & mask) != 0;
}

// [patched] qt3b_m3_01 (requested by Forrest Cowcat): COWKIT_X11_TRACE=1 prints every event
// cowkit_x11 queues (stderr), for finding where input went
static void traceEvent(const XEvent& ev)
{
    static int on = -1;
    if (on < 0) {
        std::string v = environmentValue("COWKIT_X11_TRACE");
        on = (!v.empty() && v != "0") ? 1 : 0;
    }
    if (!on)
        return;
    static const char* const names[] = { "", "", "KeyPress", "KeyRelease", "ButtonPress", "ButtonRelease",
        "MotionNotify", "EnterNotify", "LeaveNotify", "FocusIn", "FocusOut", "KeymapNotify", "Expose",
        "GraphicsExpose", "NoExpose", "VisibilityNotify", "CreateNotify", "DestroyNotify", "UnmapNotify",
        "MapNotify", "MapRequest", "ReparentNotify", "ConfigureNotify", "ConfigureRequest", "GravityNotify",
        "ResizeRequest", "CirculateNotify", "CirculateRequest", "PropertyNotify", "SelectionClear",
        "SelectionRequest", "SelectionNotify", "ColormapNotify", "ClientMessage", "MappingNotify" };
    int t = ev.type & 0x7f;
    fprintf(stderr, "cowkit_x11: %-16s window 0x%lx", t < 35 ? names[t] : "?", ev.xany.window);
    if (t == EnterNotify || t == LeaveNotify)
        fprintf(stderr, " mode %d detail %d", ev.xcrossing.mode, ev.xcrossing.detail);
    else if (t == ButtonPress || t == ButtonRelease)
        fprintf(stderr, " button %u at %d,%d", ev.xbutton.button, ev.xbutton.x, ev.xbutton.y);
    else if (t == KeyPress || t == KeyRelease)
        fprintf(stderr, " keycode %u state 0x%x", ev.xkey.keycode, ev.xkey.state);
    else if (t == FocusIn || t == FocusOut)
        fprintf(stderr, " detail %d", ev.xfocus.detail);
    fprintf(stderr, "\n");
}

void enqueue(XEvent& ev)
{
    traceEvent(ev);
    if (clipboardEvent(ev))
        return;   // [patched] qt3b_m4_01: the clipboard bridge's own (core/clipboard.cpp)
    Display* dpy = g.dpy;
    // [patched] qt3b_m4_01 (requested by Forrest Cowcat): an event's serial is the request it came
    // after. cowkit_x11 carries out every request at once and counted none, so every event had the
    // serial NextRequest() gave before it, and Xt took a SelectionClear for the clipboard as older
    // than its XtOwnSelection (Selection.c: ctx->serial > event serial) and kept believing it owned
    // CLIPBOARD. Each event now counts as one request carried out.
    dpy->request++;
    dpy->last_request_read = dpy->request;
    ev.xany.serial = dpy->request;
    ev.xany.display = dpy;
    _XQEvent* q = dpy->qfree;
    if (q)
        dpy->qfree = q->next;
    else if (!(q = (_XQEvent*)Xmalloc(sizeof(_XQEvent))))
        return;
    q->next = nullptr;
    q->event = ev;
    q->qserial_num = dpy->next_event_serial_num++;
    if (dpy->tail)
        dpy->tail->next = q;
    else
        dpy->head = q;
    dpy->tail = q;
    dpy->qlen++;
}

void pump(bool wait)
{
    clipboardWork();   // [patched] qt3b_m4_01: the clipboard bridge's waiting steps
    be::pump(wait);
    clipboardWork();
}

void dropWindowFromInput(Win* w)
{
    auto inside = [w](Window x) {
        for (Win* a = win(x); a; a = win(a->parent))
            if (a == w)
                return true;
        return false;
    };
    if (g.pointerGrab.active && inside(g.pointerGrab.w))
        g.pointerGrab = Grab();
    if (g.keyboardGrab.active && inside(g.keyboardGrab.w))
        g.keyboardGrab = Grab();
    if (g.focus != None && g.focus != PointerRoot && inside(g.focus)) {
        // RevertToParent: the closest viewable ancestor; the others as X says
        Window to = None;
        if (g.revertTo == RevertToParent) {
            for (Win* a = win(w->parent); a; a = win(a->parent))
                if (a->id == g.root || (viewable(a) && a != w)) { to = a->id; break; }
            g.revertTo = RevertToNone;
        } else if (g.revertTo == RevertToPointerRoot) {
            to = PointerRoot;
        }
        g.focus = to;
        g.focusInSent = false;
    }
    if (g.pointerWin != None && inside(g.pointerWin))
        g.pointerWin = None;
    updatePointerShape();   // [patched] qt3b_m3_01: a pointer grab it held is let go in the windowing system too
    for (size_t i = 0; i < g.buttonGrabs.size();)
        if (g.buttonGrabs[i].w == w->id)
            g.buttonGrabs.erase(g.buttonGrabs.begin() + (long)i);
        else
            ++i;
    for (size_t i = 0; i < g.keyGrabs.size();)
        if (g.keyGrabs[i].w == w->id)
            g.keyGrabs.erase(g.keyGrabs.begin() + (long)i);
        else
            ++i;
}

// ---- where the pointer is

// the deepest viewable window containing a point given in top-level (surface) coordinates
static Win* windowAt(Win* top, int x, int y)
{
    Win* w = top;
    for (;;) {
        Win* hit = nullptr;
        for (auto it = w->kids.rbegin(); it != w->kids.rend(); ++it) {
            Win* c = win(*it);
            if (!c || !c->mapped)
                continue;
            int cx, cy;
            originOnSurface(c, cx, cy);
            if (x >= cx - c->bw && y >= cy - c->bw && x < cx + c->w + c->bw && y < cy + c->h + c->bw) {
                hit = c;
                break;
            }
        }
        if (!hit)
            return w;
        w = hit;
    }
}

// [patched] qt3b_m3_01 (requested by Forrest Cowcat): the top-level window at a screen point,
// topmost first by the root's stacking order; override-redirect windows (menus, tooltips) are
// above the others, as the windowing system keeps them. nullptr: none of ours.
Win* topAtRoot(int rx, int ry)
{
    Win* root = win(g.root);
    if (!root)
        return nullptr;
    for (int pass = 0; pass < 2; ++pass)
        for (auto it = root->kids.rbegin(); it != root->kids.rend(); ++it) {
            Win* t = win(*it);
            if (!t || !t->mapped || t->inputOnly || t->overrideRedirect != (pass == 0))
                continue;
            if (rx >= t->x && ry >= t->y && rx < t->x + t->w && ry < t->y + t->h)
                return t;
        }
    return nullptr;
}

static bool isAncestor(const Win* a, const Win* d)   // a is d, or above it
{
    for (const Win* x = d; x; x = win(x->parent))
        if (x == a)
            return true;
    return false;
}

static Window childToward(const Win* ancestor, const Win* d)   // ancestor's child on the way down to d
{
    for (const Win* x = d; x; x = win(x->parent))
        if (x->parent == ancestor->id)
            return x->id;
    return None;
}

// fill the pointer fields every device event has, for the window it is reported on
static void pointerFields(XEvent& ev, Win* to, Win* source)
{
    int wx, wy;
    rootPosition(to, wx, wy);
    ev.xbutton.root = g.root;
    ev.xbutton.window = to->id;
    ev.xbutton.subwindow = (source && source != to) ? childToward(to, source) : None;
    ev.xbutton.x_root = g.rootX;
    ev.xbutton.y_root = g.rootY;
    ev.xbutton.x = g.rootX - wx;
    ev.xbutton.y = g.rootY - wy;
    ev.xbutton.same_screen = True;
}

// X's event propagation: from the source window up to the first window that selects the event,
// stopped by do_not_propagate_mask. false: nobody wanted it.
static bool propagate(XEvent& ev, Win* source, long mask, Win* stopAt = nullptr)
{
    for (Win* w = source; w; w = win(w->parent)) {
        if (selects(w, mask)) {
            pointerFields(ev, w, source);
            enqueue(ev);
            return true;
        }
        if ((w->dontPropagate & mask) || w == stopAt || w->parent == None)
            return false;
    }
    return false;
}

static void crossing(int type, Win* w, int detail, unsigned int state, Time t)
{
    long m = type == EnterNotify ? EnterWindowMask : LeaveWindowMask;
    // [patched] qt3b_m3_01 (requested by Forrest Cowcat): while the pointer is grabbed, crossings
    // still happen (Motif arms a menu item when the pointer comes into it, button held or not); the
    // window that would get one gets it if the grab is owner_events, and anyway if the grab asked
    // for crossings -- as the X server reports them, still about that window
    const Grab& pg = g.pointerGrab;
    bool wanted = selects(w, m);
    if (pg.active && win(pg.w))
        wanted = (pg.ownerEvents && wanted) || (pg.mask & m) != 0;
    if (!wanted)
        return;
    XEvent ev;
    memset(&ev, 0, sizeof ev);
    ev.xcrossing.type = type;
    pointerFields(ev, w, nullptr);
    ev.xcrossing.subwindow = None;
    ev.xcrossing.time = t;
    ev.xcrossing.mode = NotifyNormal;
    ev.xcrossing.detail = detail;
    ev.xcrossing.focus = False;
    ev.xcrossing.state = state;
    enqueue(ev);
}

// LeaveNotify / EnterNotify from the window the pointer was in to the one it is in now
static void crossings(Win* from, Win* to, unsigned int state, Time t);

static void movePointerTo(Win* to, unsigned int state, Time t)
{
    Win* from = win(g.pointerWin);
    if (from == to)
        return;
    g.pointerWin = to ? to->id : None;
    crossings(from, to, state, t);
    updatePointerShape();
}

static void crossings(Win* from, Win* to, unsigned int state, Time t)
{
    if (from && to && isAncestor(to, from)) {            // out of a child into an ancestor
        crossing(LeaveNotify, from, NotifyAncestor, state, t);
        for (Win* a = win(from->parent); a && a != to; a = win(a->parent))
            crossing(LeaveNotify, a, NotifyVirtual, state, t);
        crossing(EnterNotify, to, NotifyInferior, state, t);
    } else if (from && to && isAncestor(from, to)) {     // into a child
        crossing(LeaveNotify, from, NotifyInferior, state, t);
        std::vector<Win*> path;
        for (Win* a = win(to->parent); a && a != from; a = win(a->parent))
            path.push_back(a);
        for (auto it = path.rbegin(); it != path.rend(); ++it)
            crossing(EnterNotify, *it, NotifyVirtual, state, t);
        crossing(EnterNotify, to, NotifyAncestor, state, t);
    } else {                                            // across
        Win* common = nullptr;
        if (from && to)
            for (Win* a = win(from->parent); a && !common; a = win(a->parent))
                if (isAncestor(a, to))
                    common = a;
        if (from) {
            crossing(LeaveNotify, from, NotifyNonlinear, state, t);
            for (Win* a = win(from->parent); a && a != common && a->id != g.root; a = win(a->parent))
                crossing(LeaveNotify, a, NotifyNonlinearVirtual, state, t);
        }
        if (to) {
            std::vector<Win*> path;
            for (Win* a = win(to->parent); a && a != common && a->id != g.root; a = win(a->parent))
                path.push_back(a);
            for (auto it = path.rbegin(); it != path.rend(); ++it)
                crossing(EnterNotify, *it, NotifyNonlinearVirtual, state, t);
            crossing(EnterNotify, to, NotifyNonlinear, state, t);
        }
    }
}

static void focusEvent(int type, Win* w, int detail)
{
    if (w->id == g.focus)
        g.focusInSent = type == FocusIn;
    if (!selects(w, FocusChangeMask))
        return;
    XEvent ev;
    memset(&ev, 0, sizeof ev);
    ev.xfocus.type = type;
    ev.xfocus.window = w->id;
    ev.xfocus.mode = NotifyNormal;
    ev.xfocus.detail = detail;
    enqueue(ev);
}

void unlinkEvent(_XQEvent* prev, _XQEvent* q)
{
    Display* dpy = g.dpy;
    if (prev)
        prev->next = q->next;
    else
        dpy->head = q->next;
    if (dpy->tail == q)
        dpy->tail = prev;
    q->next = dpy->qfree;
    dpy->qfree = q;
    dpy->qlen--;
}

bool eventMatchesMask(const XEvent* ev, long mask)
{
    const long allPointers = PointerMotionMask | PointerMotionHintMask | ButtonMotionMask;
    const long allButtons = Button1MotionMask | Button2MotionMask | Button3MotionMask | Button4MotionMask | Button5MotionMask;
    int t = ev->type;
    if (t < 0 || t >= GenericEvent || !(_Xevent_to_mask[t] & mask))
        return false;
    return t != MotionNotify || (mask & allPointers) || (mask & allButtons & (long)ev->xmotion.state);
}

// X's rule: an active pointer grab with a cursor shows that cursor; otherwise the window under the
// pointer shows its own cursor, or its parent's ... (None: inherit). The root's is the arrow.
// [patched] qt3b_m3_01 (requested by Forrest Cowcat): an active XGrabPointer is also the windowing
// system's pointer grab, so clicks outside the program's windows still reach the grab window (X
// sends them there: Motif then takes its menus down). Implicit grabs (a button held) need none:
// the windowing system already keeps the pointer for the window the button went down in.
static void syncPointerGrab()
{
    static be::Top grabbed = nullptr;
    be::Top want = nullptr;
    const Grab& pg = g.pointerGrab;
    if (pg.active && !pg.implicitGrab)
        if (Win* t = topOf(win(pg.w)))
            want = t->top;
    if (want == grabbed)
        return;
    grabbed = want;
    be::grabPointer(want);
}

static std::map<Window, int> shownShapes;   // what each top-level window shows now
void updatePointerShape()
{
    syncPointerGrab();
    Win* under = win(g.pointerWin);
    Win* top = topOf(under);
    if (!top || !top->top)
        return;
    Cursor c = None;
    if (g.pointerGrab.active && g.pointerGrab.cursor != None)
        c = g.pointerGrab.cursor;
    else
        for (Win* w = under; w && w->id != g.root; w = win(w->parent))
            if (w->cursor != None) {
                c = w->cursor;
                break;
            }
    int glyph = -1;
    if (c != None) {
        auto it = g.cursorGlyphs.find(c);
        if (it != g.cursorGlyphs.end() && it->second >= 0)
            glyph = it->second;
    }
    auto s = shownShapes.find(top->id);
    if (s != shownShapes.end() && s->second == glyph)
        return;
    shownShapes[top->id] = glyph;
    be::setTopCursor(top->top, glyph);
}

void pointerShapeChanged() { shownShapes.clear(); }   // [patched] 0.37.35.08

void setFocus(Window focus, int revertTo)
{
    g.revertTo = revertTo;
    if (focus == g.focus)
        return;
    if (Win* old = win(g.focus))
        focusEvent(FocusOut, old, NotifyNonlinear);
    g.focus = focus;
    g.focusInSent = false;
    if (Win* nw = win(focus)) {
        focusEvent(FocusIn, nw, NotifyNonlinear);
        // [patched] qt3b_m3_01 (requested by Forrest Cowcat): the keys must come to that window's
        // top-level window too: activate it (not an override-redirect one, a menu: those never
        // take the keys from the windowing system; X's keyboard grab sends the keys to them)
        Win* t = topOf(nw);
        if (t && t->top && !t->overrideRedirect && t->id != g.activeTop)
            be::activateTop(t->top);
    }
}

}  // namespace cowx11

// ---- the backend's events
namespace cowx11 {
namespace be {

static unsigned int buttonMask(int b)
{
    return (b >= 1 && b <= 5) ? (Button1Mask << (b - 1)) : 0;
}

void deliver(const Event& e)
{
    if (e.type == Ev::ClipboardChanged) {   // [patched] qt3b_m4_01: another program's text
        systemClipboardChanged(e.x);
        return;
    }
    Win* top = win(e.top);
    if (!top)
        return;
    Time t = (Time)e.time;
    g.lastTime = t;
    switch (e.type) {
    case Ev::Exposure:
        return;   // the surface keeps the window's pixels: the backend shows them by itself
    case Ev::Configure:
        topConfigured(top, e.x, e.y, e.w, e.h);
        return;
    case Ev::Close: {
        // WM_DELETE_WINDOW if the window takes it (WM_PROTOCOLS); otherwise, as a window manager
        // would, the window is destroyed (X would kill the client: NOT PORTED YET)
        Atom wmProtocols = internAtom("WM_PROTOCOLS", false), wmDelete = internAtom("WM_DELETE_WINDOW", false);
        auto it = top->props.find(wmProtocols);
        if (it != top->props.end() && it->second.format == 32) {
            const long* a = (const long*)it->second.data.data();
            for (size_t i = 0; i < it->second.nItems(); ++i)
                if ((Atom)a[i] == wmDelete) {
                    XEvent ev;
                    memset(&ev, 0, sizeof ev);
                    ev.xclient.type = ClientMessage;
                    ev.xclient.window = top->id;
                    ev.xclient.message_type = wmProtocols;
                    ev.xclient.format = 32;
                    ev.xclient.data.l[0] = (long)wmDelete;
                    ev.xclient.data.l[1] = (long)t;
                    ev.xclient.send_event = True;
                    enqueue(ev);
                    return;
                }
        }
        destroyWindow(top);
        return;
    }
    case Ev::FocusGot:
        // [patched] qt3b_m3_01 (requested by Forrest Cowcat): no second FocusIn when XSetInputFocus
        // already gave the focus to a window in this top-level window (and asked for it to be activated)
        g.activeTop = top->id;
        if (g.focus == PointerRoot || g.focus == None || !win(g.focus) || topOf(win(g.focus)) != top) {
            if (Win* old = win(g.focus))
                if (g.focusInSent)
                    focusEvent(FocusOut, old, NotifyNonlinear);
            g.focus = top->id;
            g.revertTo = RevertToPointerRoot;
            focusEvent(FocusIn, top, NotifyNonlinear);
        } else if (!g.focusInSent) {
            focusEvent(FocusIn, win(g.focus), NotifyNonlinear);
        }
        return;
    case Ev::FocusLost:
        if (g.activeTop == top->id)
            g.activeTop = None;
        if (Win* f = win(g.focus))
            if (topOf(f) == top) {
                focusEvent(FocusOut, f, NotifyNonlinear);
                g.focus = PointerRoot;
                g.focusInSent = false;
            }
        return;
    default:
        break;
    }

    // a test drives the input (CowkitX11Test*): the real pointer (Qt's Enter after a window
    // under it goes, at wherever the real cursor is) must not move the test's pointer
    if (g.testInput && !e.test)
        return;

    // device events: the pointer's place first
    // [patched] qt3b_m3_01 (requested by Forrest Cowcat): the pointer's window is found from its
    // screen position among all top-level windows, as an X server does, not from the window the
    // windowing system reported it to: Qt keeps sending the pointer to the window a button went
    // down in (a press in the menu bar, the release over the menu that opened), and a pointer grab
    // (XGrabPointer, below) sends it all to the grab window. Key events carry no position: they
    // keep the pointer where it was (they used to move it to 0,0).
    bool keyEvent = e.type == Ev::KeyDown || e.type == Ev::KeyUp;
    if (!keyEvent) {
        g.rootX = e.rootX;
        g.rootY = e.rootY;
    }
    g.modState = e.state & (ShiftMask | LockMask | ControlMask | Mod1Mask | Mod2Mask | Mod3Mask | Mod4Mask | Mod5Mask);
    Win* under = nullptr;
    if (keyEvent) {
        under = win(g.pointerWin);
    } else if (Win* at = topAtRoot(g.rootX, g.rootY)) {
        under = windowAt(at, g.rootX - at->x, g.rootY - at->y);
    }
    if (e.type == Ev::PointerOut && under)
        return;   // it left one of our windows for another one: that one's PointerIn / Motion moves it
    Grab& pg = g.pointerGrab;
    // [patched] 0.37.35.08, requested by Forrest Cowcat: on a performance display or the HDR switch
    if (!keyEvent && graphicsMouse(e, under)) {
        movePointerTo(under, e.state, t);
        return;
    }

    switch (e.type) {
    case Ev::PointerIn:
    case Ev::Motion:
        movePointerTo(under, e.state, t);   // [patched] qt3b_m3_01: also while grabbed (crossing())
        if (e.type == Ev::Motion) {
            XEvent ev;
            memset(&ev, 0, sizeof ev);
            ev.xmotion.type = MotionNotify;
            ev.xmotion.time = t;
            ev.xmotion.state = e.state;
            ev.xmotion.is_hint = NotifyNormal;
            long mask = PointerMotionMask;
            if (e.state & (Button1Mask | Button2Mask | Button3Mask | Button4Mask | Button5Mask)) {
                mask |= ButtonMotionMask;
                for (int b = 1; b <= 5; ++b)
                    if (e.state & buttonMask(b))
                        mask |= Button1MotionMask << (b - 1);
            }
            Win* gw = win(pg.w);
            if (pg.active && gw) {
                if (pg.ownerEvents && topOf(under) && propagate(ev, under, mask))
                    break;
                if (pg.mask & mask) {
                    pointerFields(ev, gw, nullptr);
                    enqueue(ev);
                }
            } else {
                propagate(ev, under, mask);
            }
        }
        break;
    case Ev::PointerOut:
        movePointerTo(nullptr, e.state, t);
        break;
    case Ev::Press:
    case Ev::Release: {
        bool press = e.type == Ev::Press;
        XEvent ev;
        memset(&ev, 0, sizeof ev);
        ev.xbutton.type = press ? ButtonPress : ButtonRelease;
        ev.xbutton.time = t;
        ev.xbutton.state = e.state;
        ev.xbutton.button = (unsigned int)e.button;
        long mask = press ? ButtonPressMask : ButtonReleaseMask;
        if (press)
            g.buttonState |= buttonMask(e.button);
        else
            g.buttonState &= ~buttonMask(e.button);
        if (press && !pg.active) {
            // a passive grab (XGrabButton) on the way down, outermost first
            std::vector<Win*> chain;
            for (Win* a = under; a && a->id != g.root; a = win(a->parent))
                chain.insert(chain.begin(), a);
            for (Win* a : chain) {
                for (const PassiveGrab& pgr : g.buttonGrabs)
                    if (pgr.w == a->id && (pgr.button == AnyButton || pgr.button == (unsigned)e.button) &&
                        (pgr.modifiers == AnyModifier || pgr.modifiers == (e.state & 0xff))) {
                        pg.w = a->id; pg.ownerEvents = pgr.ownerEvents; pg.mask = pgr.mask; pg.cursor = pgr.cursor;
                        pg.active = true; pg.implicitGrab = true;
                        break;
                    }
                if (pg.active)
                    break;
            }
        }
        Win* gw = win(pg.w);
        if (pg.active && gw) {
            if (!(pg.ownerEvents && topOf(under) && propagate(ev, under, mask)) && (pg.mask & mask)) {
                pointerFields(ev, gw, nullptr);
                enqueue(ev);
            }
        } else {
            // the window that takes the press gets the pointer until the last button goes up
            for (Win* w = under; w; w = win(w->parent)) {
                if (selects(w, mask)) {
                    pointerFields(ev, w, under);
                    enqueue(ev);
                    if (press) {
                        pg.cursor = None;
                        pg.w = w->id; pg.ownerEvents = (w->eventMask & OwnerGrabButtonMask) != 0;
                        pg.mask = w->eventMask; pg.active = true; pg.implicitGrab = true;
                    }
                    break;
                }
                if ((w->dontPropagate & mask) || w->parent == None)
                    break;
            }
        }
        if (!press && pg.implicitGrab && (g.buttonState & (Button1Mask | Button2Mask | Button3Mask | Button4Mask | Button5Mask)) == 0) {
            pg = Grab();
            movePointerTo(under, g.buttonState | g.modState, t);
            updatePointerShape();
        } else if (press && pg.active) {
            updatePointerShape();
        }
        break;
    }
    case Ev::KeyDown:
    case Ev::KeyUp: {
        bool shifted = false;
        unsigned int keycode = keycodeOf(e.keysym, shifted);
        if (!keycode)
            break;
        XEvent ev;
        memset(&ev, 0, sizeof ev);
        ev.xkey.type = e.type == Ev::KeyDown ? KeyPress : KeyRelease;
        ev.xkey.time = t;
        ev.xkey.state = e.state;
        ev.xkey.keycode = keycode;
        long mask = e.type == Ev::KeyDown ? KeyPressMask : KeyReleaseMask;
        // X: the window under the pointer if it is inside the focus window, else the focus window
        Win* f = win(g.focus);
        Win* source = under;
        if (f && f->id != g.root && !isAncestor(f, under))
            source = f;
        Grab& kgr = g.keyboardGrab;
        // [patched] qt3b_m3_01 (requested by Forrest Cowcat): passive key grabs (XGrabKey; Xt's
        // XtGrabKey, Motif's menu accelerators and mnemonics). X: the outermost window on the way
        // down to the window the key goes to that grabs this key with exactly these modifiers takes
        // the keyboard until the key goes up.
        if (e.type == Ev::KeyDown && !kgr.active) {
            std::vector<Win*> chain;
            for (Win* a = source; a && a->id != g.root; a = win(a->parent))
                chain.insert(chain.begin(), a);
            unsigned int mods = e.state & 0xff;
            for (Win* a : chain) {
                for (const PassiveKeyGrab& k : g.keyGrabs)
                    if (k.w == a->id && (k.keycode == AnyKey || k.keycode == keycode) &&
                        (k.modifiers == AnyModifier || k.modifiers == mods)) {
                        kgr.w = a->id; kgr.ownerEvents = k.ownerEvents; kgr.active = true;
                        kgr.implicitGrab = false; kgr.passiveKey = keycode;
                        break;
                    }
                if (kgr.active)
                    break;
            }
        }
        Win* kg = win(kgr.w);
        if (kgr.active && kg) {
            // [patched] qt3b_m3_01: owner_events: where the key would go without the grab (the
            // focus rule above), not the window under the pointer
            if (!(kgr.ownerEvents && topOf(source) && propagate(ev, source, mask, f))) {
                pointerFields(ev, kg, nullptr);
                enqueue(ev);
            }
            if (e.type == Ev::KeyUp && kgr.passiveKey == keycode)
                kgr = Grab();
            break;
        }
        propagate(ev, source, mask, f);
        break;
    }
    default:
        break;
    }
}

}  // namespace be
}  // namespace cowx11
