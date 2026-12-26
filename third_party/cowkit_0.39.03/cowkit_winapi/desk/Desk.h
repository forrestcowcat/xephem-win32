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
// Desk.h -- CowKit 0.39.02 (the interface only; what is behind it: NOT PORTED YET), requested by Forrest Cowcat (2026-12-25: "写一份 以后永久能复用"): a desktop for a system that has
// no window manager.  cowkit_originals' androidDesktop_qt, written again without Qt: frames with a title bar (move, resize, minimize,
// maximize, close), stacking, menus over everything, the menu bar at the top, the wallpaper.
//
// It knows no Android and no program.  In: windows and their pictures, the mouse.  Out: one finished screen, and what the user did to
// a window (DeskOwner).  It never calls a window procedure and never waits.  One thread.
#pragma once
#include "Picture.h"
#include <functional>
#include <memory>
#include <string>
#include <vector>
namespace yours::desk {
// ---- what a program says about itself, once.  Nothing of it is written into the desk
struct DeskConfig {
    std::wstring name;            // "XEphem": in the desk's own menus
    Picture wallpaper{};          // copied.  none: the plain colour.  Fitted to the screen's short side, in the middle
    uint32_t colour = 0x202833;
    enum class Theme { Light, Dark } theme = Theme::Dark;
    int percent = 200;            // UI Size: 100, 125, 150, 175, 200
};
enum class Kind {
    Framed, // a title bar and edges.  A dialog too
    Bare,   // its own frame, or none: WS_POPUP
    Popup   // a menu, a list, a tip: over every other, never the active one
};
enum class State { Normal, Minimized, Maximized };
struct Window {                   // what the program wants; asked for again whenever it changes
    std::wstring title;
    Rect area{};                  // of the client area
    Size least{}, most{};         // of the client area; 0: no limit
    Kind kind = Kind::Framed;
    State state = State::Normal;
    Id owner = 0;                 // stays over it, goes down and comes back with it
    bool visible = false, enabled = true; // enabled false: a modal dialog has it; a click there flashes the dialog's title
    bool canSize = true, canMinimize = true, canMaximize = true, canClose = true;
};
// ---- what the user did, for the program.  Called from inside pointer() and command(); the desk may be called back from there
struct Mouse {
    enum class What { Move, Down, Up, Wheel, WheelSide } what = What::Move;
    enum Button { Left = 1, Right = 2, Middle = 4 };
    int button = 0;               // Down, Up: which
    int held = 0;                 // all that are down after this
    int wheel = 0;                // 120: one step, away from the user or to the right
    Point at{};                   // Desk
};
class DeskOwner {
  public:
    virtual ~DeskOwner() = default;
    virtual void mouse(Id, const Mouse &, Point inWindow) = 0; // Down and Up as they are: two quick clicks are made one by the program's side
    virtual void mouseLeft() = 0;                              // over none of the program's windows now
    virtual void closeAsked(Id) = 0;                           // the frame's X: nothing is closed until the program does it
    virtual void changed(Id, Rect area, State) = 0;            // the user moved, sized, minimized; while a drag goes on, many times; sizeDone(): it is over
    virtual void sizeDone(Id) = 0;
    virtual void activated(Id now, Id before) = 0;             // 0: none
    virtual void repaint() = 0;                                // the screen is to be made again (draw()), as soon as convenient
    virtual void percentChosen(int percent) = 0;               // UI Size, from the desk's menu: keep it; the caller then calls screen()
};
// ---- the menu bar's entries that are not the desk's own (Touch, Zoom, Keyboard: DeskTouch3dr.h)
struct MenuEntry {
    int command = 0;              // 0: a line between, or a heading of `under`
    std::wstring text;
    bool checked = false, enabled = true;
    std::vector<MenuEntry> under;
};
class Desk {
  public:
    Desk(DeskConfig, DeskOwner &);
    ~Desk();
    Desk(const Desk &) = delete;
    Desk &operator=(const Desk &) = delete;
    // ---- the screen.  Again after the phone was turned, a window of DeX was sized, the keyboard came up.  Frames are brought back into
    // it, a maximized one follows it
    void screen(Size desk);
    Size size() const;
    Rect workArea() const;        // without the menu bar: where a maximized window goes
    // ---- windows.  An Id the desk does not know is a new one, on top
    void set(Id, const Window &);
    Window window(Id) const;      // as it is now: the user may have moved or minimized it
    void picture(Id, const Picture &, const Rect *changed = nullptr); // copied; its size / the client area's = its scale; nullptr: all of it
    void icon(Id, const Picture &);
    void raise(Id);               // and make it the active one, unless it is a Popup
    void remove(Id);
    Id active() const;
    Id under(Point) const;        // the window whose client area is there; 0: a frame, the desk
    void capture(Id);             // all of the mouse to this one, 0: as usual
    // ---- the mouse, from a finger (Touch.h) or a real one.  Frames, the desk's menus and minimized windows take what is theirs
    void pointer(const Mouse &);
    void avoid(Rect);             // minimized windows keep out of here (the middle button's quarter circle)
    // ---- the menu bar: Windows and UI Size are the desk's; the rest comes from outside
    void menu(std::vector<MenuEntry>, std::function<void(int command)> chosen);
    // ---- the finished screen: `view` of the desk, drawn `scale` times as large (zoom).  Only what has changed since the last call is
    // drawn again; what that was comes back in `changed` (pixels of `to`; empty: nothing).  false: `to` is of the wrong size
    struct Target { uint32_t *pixels = nullptr; int w = 0, h = 0, stride = 0; };
    bool draw(const Target &to, Rect view, double scale, std::vector<Rect> &changed);
  private:
    struct Inside;
    std::unique_ptr<Inside> inside;
};
} // namespace yours::desk
