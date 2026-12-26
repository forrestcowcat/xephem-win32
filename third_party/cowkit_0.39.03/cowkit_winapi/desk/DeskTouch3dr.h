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
// DeskTouch3dr.h -- CowKit 0.39.02 (the interface only; what is behind it: NOT PORTED YET), requested by Forrest Cowcat: the third one between Desk, Touch and Host, which do not know
// each other.  It turns Glass into Desk and back, so the zoom is here and nowhere else: 100% to 400%, the joystick, the quarter circle of
// the middle button, the pointer drawn on the screen, and the menus Touch, Zoom and Keyboard.  From androidZoom_qt,
// androidMiddleButton_qt and the two Qt 3drs of cowkit_originals/android.
#pragma once
#include "Desk.h"
#include "Host.h"
#include "Touch.h"
#include <map>
namespace yours::desk {
struct ViewConfig {               // cowkit_originals' numbers.  Glass pixels
    double most = 4.0, step = 1.25;
    double joystick = 260, joystickMargin = 24, joystickSpeed = 2400;
    double corner = 0;            // the quarter circle's radius; 0: from the wallpaper, as on the S23+
};
class DeskTouch3dr final : public HostEvents, private TouchOut {
  public:
    // What is for the program's windows and not the desk's: YOURS' platform layer takes it
    struct Program {
        std::function<void(const Key &)> key;
        std::function<bool()> wantsText;        // the keyboard is to come up: the click went into a field that can be typed in
        std::function<Rect()> caret;            // Desk
        std::function<void(bool shown)> shown;
        std::function<void()> quit;
    };
    DeskTouch3dr(Desk &, Host &, Program, ViewConfig = {});
    ~DeskTouch3dr() override;
    // ---- once a round, after Host::pump(): what waits (a tap, the joystick held) and one picture if anything has changed
    void round();
    int wait() const;             // for pump()
    void again();                 // DeskOwner::repaint() comes here
    // ---- the zoom, for the menu and for tests
    double zoom() const;
    void zoom(double, GlassPoint anchor); // the point of the desk there stays there
    Point desk(GlassPoint) const;
    GlassPoint glass(Point) const;
    Point pointerAt() const;
    void pointerTo(Point);        // SetCursorPos
    void pointerLooks(const Picture &, Point hot); // SetCursor; an empty one: the arrow
    // ---- what the user chose, to be kept with the program's settings: "touch", "speed", "firm", "size"
    std::map<std::string, std::string> settings() const;
    void settings(const std::map<std::string, std::string> &);
    // ---- HostEvents
    void screen(int w, int h, Edges keepClear, double dotsPerInch) override;
    void fingers(const std::vector<Finger> &, int64_t ms) override;
    void fingersGone(int64_t ms) override;
    void mouse(int buttonsHeld, GlassPoint, int wheelUp, int wheelSide) override;
    void key(const Key &) override;
    void back() override;
    void shown(bool) override;
    void focus(bool) override;
    void lost() override;
    void quit() override;
  private:
    Place placeOf(GlassPoint) override;
    void moveBy(double dx, double dy) override;
    void moveTo(GlassPoint) override;
    void button(int which, bool down) override;
    void wheel(int up, int side) override;
    void pinch(Finger::Phase, double ratio, GlassPoint middle) override;
    void joystick(Finger::Phase, GlassPoint) override;
    void corner(bool held) override;
    void click() override;
    struct Inside;
    std::unique_ptr<Inside> inside;
};
} // namespace yours::desk
