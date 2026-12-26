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
// Touch.h -- CowKit 0.39.02 (the interface only; what is behind it: NOT PORTED YET), requested by Forrest Cowcat: a touch screen as a mouse, by the rules of cowkit_originals'
// androidInput_qt, without Qt.  Fingers go in, mouse events and gestures come out (TouchOut).  It has no clock and no timer of its own:
// the time comes with every call, so that a test plays an hour of touches in a millisecond.  It does not know the desk.
//
//   Touchpad       one finger moves the pointer; a tap: left click (a quarter second later: a drag may follow); a tap, then touch and
//                  move: drag; two fingers' tap: right click; three: middle; two moving: the wheel; two pinching: zoom
//   Direct         the finger is the mouse where it touches; held still for half a second: right click, with a short click of the motor
//   Both           a finger on the corner (bottom left) and another one: the middle button; a finger on the joystick moves the view
#pragma once
#include "Picture.h"
#include <memory>
#include <vector>
namespace yours::desk {
enum class TouchMode { Touchpad, Direct };
struct TouchConfig {              // the numbers are androidInput_qt's, as tried on the S23+
    TouchMode mode = TouchMode::Touchpad;
    double speed = 1.0;           // Pointer Speed
    bool firmPress = false;       // Touchpad: a finger pressed harder is a left click
    double tapMove = 10, pinchStart = 24, wheelPerPixel = 3; // Glass
    int tapMs = 300, dragAfterTapMs = 250, longPressMs = 500;
};
struct Finger {
    int id = 0;                   // the same from down to up
    enum class Phase { Down, Moved, Still, Up } phase = Phase::Down;
    GlassPoint at{};
    double pressure = 0;          // 1: an ordinary touch; 0: the screen does not say
    double contact = 0;           // the area under the finger, Glass pixels squared; 0: it does not say
};
class TouchOut {
  public:
    enum class Place { Desk, Joystick, Corner };
    virtual ~TouchOut() = default;
    virtual Place placeOf(GlassPoint) = 0;                   // asked once, when a finger comes down
    virtual void moveBy(double dx, double dy) = 0;           // Touchpad: the pointer, Glass pixels
    virtual void moveTo(GlassPoint) = 0;                     // Direct
    virtual void button(int which, bool down) = 0;           // Mouse::Left, Right, Middle: where the pointer is
    virtual void wheel(int up, int side) = 0;                // 120: a step
    virtual void pinch(Finger::Phase, double ratio, GlassPoint middle) = 0; // ratio: of the fingers' distance at Down
    virtual void joystick(Finger::Phase, GlassPoint) = 0;
    virtual void corner(bool held) = 0;                      // drawn lighter, and the motor clicks
    virtual void click() = 0;                                // the motor, once, short
};
class Touch {
  public:
    explicit Touch(TouchOut &);
    ~Touch();
    Touch(const Touch &) = delete;
    Touch &operator=(const Touch &) = delete;
    void set(const TouchConfig &); // at any time; what is held is let go
    const TouchConfig &config() const;
    void fingers(const std::vector<Finger> &, int64_t ms); // all that are down, and those just lifted
    void cancel(int64_t ms);      // Android took the touch away (a call, its own gesture): every button is let go, nothing is clicked
    int wait(int64_t ms) const;   // call tick() after so long (a tap or a long press is being waited for); -1: no need
    void tick(int64_t ms);
  private:
    struct Inside;
    std::unique_ptr<Inside> inside;
};
} // namespace yours::desk
