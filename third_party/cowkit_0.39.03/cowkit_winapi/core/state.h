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
#pragma once
#include "backend.h"
#include <algorithm>
#include <cstdio>
#include <functional>
#include <map>
#include <memory>
#include <set>
#include <vector>
namespace yours {
inline void missing(const char *s) {
    static std::set<std::string> seen;
    if (seen.insert(s).second)
        std::fprintf(stderr, "NOT PORTED YET: %s\n", s);
}
struct Window {
    SCROLLINFO bars[2]{{sizeof(SCROLLINFO),0,0,100,0,0,0},{sizeof(SCROLLINFO),0,0,100,0,0,0}};
    int scrollAxis = -1, scrollOffset = 0;
    HMENU menu{};
    int bar{};              // the menu bar's height: none for a menu without entries, until DrawMenuBar finds some
    HCURSOR cursor{};
    bool thumbDrag = false;
    std::shared_ptr<struct Control> control;
    std::vector<std::shared_ptr<struct Hook>> hooks; // SetWindowSubclass, the newest last
    bool still{}; // WM_SETREDRAW FALSE
    bool tip{};   // a tool tip: over the others, never the keyboard's or the mouse's
    std::shared_ptr<struct Bitmap> surface;
    UINT classStyle{};
    HWND id{}, parent{}, owner{};
    WNDPROC proc{};
    std::wstring title, cls;
    DWORD style{}, ex{};
    LONG_PTR data{}, cid{};
    HBRUSH bg{};
    std::map<std::wstring, HANDLE> props;
    std::vector<HWND> children;
    RECT area{}, invalid{};
    RECT normal{};                 // where it was before it was maximized or minimized
    std::map<int, LONG_PTR> extra; // SetWindowLongPtrW with an index of its own: cbWndExtra, DWLP_...
    HICON icon[2]{};               // WM_SETICON: small, big
    bool initialGeometrySent{}, erase{}, dying{}, message{}, cancelling{}, needsErase{};
};
using Ref = std::shared_ptr<Window>;
extern std::map<HWND, Ref> live;
extern std::vector<HWND> roots;
extern HWND focused, captured, active;
extern DWORD error;
inline Ref get(HWND h) {
    auto i = live.find(h);
    return i == live.end() ? nullptr : i->second;
}
inline bool empty(RECT r) { return r.left >= r.right || r.top >= r.bottom; }
inline RECT intersection(RECT a, RECT b) {
    return {std::max(a.left, b.left), std::max(a.top, b.top), std::min(a.right, b.right),
            std::min(a.bottom, b.bottom)};
}
constexpr int menuHeight=23;
void fitBar(HWND h);
bool reachable(HWND h);
inline int inset(HWND h) { auto w=get(h); return w ? w->bar : 0; }
bool bindMenu(HWND,HMENU);
bool menuInput(HWND,UINT,WPARAM,LPARAM);
void keyState(UINT,WPARAM);
void releaseKeys(); // another program has the keyboard: what is let go there is not seen here (CowKit 0.38.03)
constexpr int barWidth = 17;
HDC frameDC(HWND);
bool updateRegion(HRGN,RECT,RECT);
bool scrollInput(HWND,UINT,LPARAM);
void paintScroll(HWND);
int barUnder(HWND,POINT); // the bar of a window under a point of its client area: SB_HORZ, SB_VERT, or -1
bool frameInput(HWND,UINT,LPARAM); // the mouse over a bar at the edge: WM_NC... messages
inline LPARAM clientSize(HWND h) {
    RECT r{};
    GetClientRect(h,&r);
    return MAKELPARAM(r.right,r.bottom);
}
void registerControls();
HWND hitChild(HWND, POINT);
bool acceptsPointerFocus(HWND);
bool wantsText(HWND);       // the phone's keyboard is for this window: an EDIT, or YOURS.WantsText (CowKit 0.38.04)
bool caretBox(HWND, RECT *); // where an EDIT's caret is, in its top-level window
UINT pointerMessage(HWND, UINT, POINT);
void key(HWND, UINT, UINT, wchar_t, bool right = false); // right: that one of the two Shift, Ctrl, Alt
void afterMessage(const Ref &, UINT, WPARAM, LPARAM, LRESULT); // WH_CALLWNDPROCRET
void claimThread();   // this thread has the windows; PostMessageW from another one goes round by a queue of its own
void postSockets();   // WSAAsyncSelect: what the sockets have to say, into the queue
std::vector<int> socketFds(); // those worth waking up for
int socketWait();             // ms after which to ask them again; -1: no need
void post(HWND, UINT, WPARAM, LPARAM);
bool waiting(HWND, UINT, WPARAM); // such a message is in the queue
HWND openPopup(HWND owner, RECT screen, std::function<void(HWND, HDC)> paint); // a menu, a list: over everything, drawn by paint
void pointerAt(POINT, HWND root); // the top-level window whose event told us
HWND pointerRoot();
void pointerAway();  // it has left the program's windows
bool pointerHere();
void leaveTracked(HWND now, bool frame = false); // WM_MOUSELEAVE for the window that asked for it, unless it is now
LRESULT callWindow(const Ref &, UINT, WPARAM, LPARAM); // through the subclasses to the window's own procedure
bool redrawable(HWND); // neither it nor a parent has WM_SETREDRAW FALSE
std::string systemPath(LPCWSTR);           // a file name for the system, whichever way it is written
std::wstring shownPath(const std::string &); // and one for the program: with a drive where it wants that (core/drives.cpp)
std::wstring wideName(const std::string &);
DWORD givePath(const std::wstring &, LPWSTR, DWORD);
BOOL closeFile(HANDLE);
HWND nextTab(HWND dialog, HWND from, bool back); // from nullptr: the first
void dialogGone(HWND);
HHOOK cbtHook(HOOKPROC);     // WH_CBT: windows made and gone
BOOL cbtUnhook(HHOOK);
bool cbt(int code, WPARAM, LPARAM); // true: a hook forbids it
bool iconPixels(HICON, int &w, int &h, const uint32_t *&argb);
bool paintPicture(HDC, int x, int y, int w, int h, int sw, int sh, const uint32_t *argb);
void physicalKey(UINT vk, bool down, bool right = false); // for GetAsyncKeyState and DirectInput, before the message is taken
void physicalNone();
int wordOrder(const wchar_t *, size_t, const wchar_t *, size_t, bool sameCase);
bool keyIsDown(UINT vk);
UINT scanCode(UINT vk, bool &extended);
const wchar_t *scanName(UINT scan, bool extended);
DWORD uiThread();
void forget(HWND);
extern bool bySystem;     // SetWindowPos tells us what the window has already become
POINT leastSize(HWND);     // WM_GETMINMAXINFO: the smallest the user may make it
HWND wheelTarget(HWND root, POINT screen); // who gets WM_MOUSEWHEEL
void movedByUser(HWND);    // or by the window manager: WM_EXITSIZEMOVE follows when it is over
} // namespace yours
