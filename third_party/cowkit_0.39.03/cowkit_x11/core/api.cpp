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
// api.cpp -- cowkit_x11's own functions (include/cowkit_x11.h).
#include "cowx11.h"

#include "../include/cowkit_x11.h"

#include <chrono>
#include <vector>

// (0.37.5) the test driver's hook, called from the wait below (include/cowkit_x11.h)
namespace {
CowkitX11TestHook testHook = nullptr;
void* testHookClosure = nullptr;
int testHookInterval = 300;
std::chrono::steady_clock::time_point testHookNext;
bool testHookRunning = false;
}

extern "C" const char* CowkitX11PresentInfo(void)
{
    return cowx11::be::presentInfo();
}

// [patched] 0.37.42.00, requested by Forrest Cowcat: Qt windows of the program's own before the display is opened
extern "C" void CowkitX11BeforeWidgets(void)
{
    cowx11::be::beforeWidgets();
}

// [patched] 0.37.10, requested by Forrest Cowcat: the user's saved choice of how windows are presented
extern "C" void CowkitX11SetSettings(const char* organization, const char* application)
{
    cowx11::be::setSettings(organization, application);
}

extern "C" const char* CowkitX11SavedPresenter(void)
{
    static std::string saved;
    saved = cowx11::be::savedPresenter();
    return saved.c_str();
}

extern "C" void CowkitX11SetSavedPresenter(const char* key)
{
    cowx11::be::setSavedPresenter(key);
}

extern "C" const char* CowkitX11PresenterKeys(void)
{
    return cowx11::be::presenterKeys();
}

extern "C" int CowkitX11TestGrabScreen(int x, int y, int w, int h, unsigned int* out)
{
    if (!out)
        return 0;
    std::vector<uint32_t> px((size_t)(w > 0 ? w : 0) * (size_t)(h > 0 ? h : 0));
    if (px.empty() || !cowx11::be::grabScreen(x, y, w, h, px.data()))
        return 0;
    for (size_t i = 0; i < px.size(); ++i)
        out[i] = px[i];
    return 1;
}

extern "C" void CowkitX11SetTestHook(CowkitX11TestHook hook, void* closure, int interval_ms)
{
    testHook = hook;
    testHookClosure = closure;
    testHookInterval = interval_ms > 0 ? interval_ms : 300;
    testHookNext = std::chrono::steady_clock::now() + std::chrono::milliseconds(testHookInterval);
}

extern "C" void CowkitX11WaitForEvents(int timeout_ms)
{
    if (!testHook || testHookRunning) {
        cowx11::be::wait(timeout_ms);
        return;
    }
    // with a driver: wait no longer than until its next turn, then give it its turn
    auto now = std::chrono::steady_clock::now();
    long long left = std::chrono::duration_cast<std::chrono::milliseconds>(testHookNext - now).count();
    if (left < 0)
        left = 0;
    int t = timeout_ms;
    if (t < 0 || t > left)
        t = static_cast<int>(left);
    cowx11::be::wait(t);
    if (std::chrono::steady_clock::now() >= testHookNext && cowx11::g.dpy) {
        testHookRunning = true;
        testHook(cowx11::g.dpy, testHookClosure);
        testHookRunning = false;
        testHookNext = std::chrono::steady_clock::now() + std::chrono::milliseconds(testHookInterval);
    }
}

// ---- input as if the user gave it (tests, 3b-M3). The event goes in where the windowing system's
// would (core/events.cpp, be::deliver): the X side then finds the window from the screen position.

using namespace cowx11;

static be::Event testEvent(be::Ev type)
{
    be::Event e;
    e.type = type;
    e.test = true;
    g.testInput = true;
    Win* t = topAtRoot(g.rootX, g.rootY);
    if (!t && g.pointerGrab.active)
        t = topOf(win(g.pointerGrab.w));
    e.top = t ? t->id : g.root;   // none of ours: the root (deliver then finds no window under it)
    if (t) {
        e.x = g.rootX - t->x;
        e.y = g.rootY - t->y;
    }
    e.rootX = g.rootX;
    e.rootY = g.rootY;
    e.state = g.buttonState | g.modState;
    e.time = be::timeNow();
    if (!environmentValue("COWKIT_X11_TRACE").empty())
        fprintf(stderr, "cowkit_x11: test input at %d,%d in top-level 0x%lx (%d,%d %dx%d)\n", g.rootX, g.rootY,
                e.top, t ? t->x : 0, t ? t->y : 0, t ? t->w : 0, t ? t->h : 0);
    return e;
}

extern "C" void CowkitX11TestMotion(int root_x, int root_y)
{
    if (!g.dpy)
        return;
    g.testInput = true;
    g.rootX = root_x;
    g.rootY = root_y;
    be::Event e = testEvent(be::Ev::Motion);
    be::deliver(e);
}

extern "C" void CowkitX11TestButton(int button, int press)
{
    if (!g.dpy)
        return;
    be::Event e = testEvent(press ? be::Ev::Press : be::Ev::Release);
    e.button = button;
    be::deliver(e);
}

extern "C" void CowkitX11TestKey(unsigned long keysym, unsigned int state, int press)
{
    if (!g.dpy)
        return;
    be::Event e = testEvent(press ? be::Ev::KeyDown : be::Ev::KeyUp);
    e.state = g.buttonState | state;
    e.keysym = keysym;
    be::deliver(e);
}

extern "C" void CowkitX11TestEnd(void)
{
    g.testInput = false;
}

extern "C" void CowkitX11TestSetSystemClipboard(const char* utf8)
{
    if (!g.dpy || !utf8)
        return;
    be::setClipboardTextAsOther(0, utf8);
}

extern "C" char* CowkitX11TestGetSystemClipboard(void)
{
    std::string text;
    if (!g.dpy || !be::clipboardText(0, text))
        return nullptr;
    char* out = (char*)malloc(text.size() + 1);
    if (out)
        memcpy(out, text.c_str(), text.size() + 1);
    return out;
}

// [patched] 0.37.44.00, requested by Forrest Cowcat: see cowkit_x11.h
static int (*wantsTextNow)(unsigned long top) = nullptr;

extern "C" void CowkitX11SetWantsText(int (*wants)(unsigned long top)) { wantsTextNow = wants; }

namespace cowx11 {
namespace be {
bool wantsText(unsigned long top) { return wantsTextNow && wantsTextNow(top); }
}  // namespace be
}  // namespace cowx11
