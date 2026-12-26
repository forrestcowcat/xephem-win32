/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_juce: things JUCE has and Qt does not, written from scratch. Class and function names
 * follow JUCE (Raw Material Software) so that ported code keeps its call sites; no JUCE code is used.
 * This file (_qt) needs Qt's own types (QPainterPath, QWidget): Qt 6 (Gui, Widgets).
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

// JUCE's MouseInputSource (0.21.0): the mouse source's unbounded movement and cursor, for one component.
// In JUCE a component's MouseEvent carries its mouse source (e.source), which a component asks to hide the
// cursor and to move without bounds while it is dragged: JUCE then hides the cursor, puts it back in the
// middle of the component whenever it comes within 2 pixels of the edge of the monitor's user area, and adds
// the distance it was put back to the positions the component is given, so that a drag never stops at the
// edge of the screen. Qt has nothing of the kind.
//
// Here the component keeps a MouseInputSource of its own and hands its Qt mouse events through it, as
// JUCE's window hands them to its source (the press, the moves and the release of the component that holds
// the mouse); the source gives the component an event whose position is JUCE's MouseEvent::position (the
// unbounded movement's offset added), then does what JUCE's source does after that event:
//
//   void Widget::mousePressEvent(QMouseEvent* e) {
//     source_.handleMousePress(e, [this](QMouseEvent* juce_event) { Base::mousePressEvent(juce_event); });
//   }
//   (the same for mouseMoveEvent and mouseReleaseEvent; a double click's press too)
//
// JUCE's code (juce_MouseInputSource.cpp, MouseInputSourceInternal) is followed function by function:
//   - a press: first, if the source was last somewhere else, a move there (given to the component as a
//     move event with no button, as JUCE's mouseMove; Qt gives a component without mouse tracking none),
//     then the press with its position as it is (no offset); the source is dragging while a button is down
//   - a move while dragging: JUCE's mouseDrag with the position plus the offset, then, with the unbounded
//     movement on, handleUnboundedDrag: outside the monitor's user area reduced by 2 the offset grows by
//     the distance to the component's centre and the cursor is put there; with the cursor kept visible
//     until off screen (keep_cursor_visible_until_offscreen), back inside it the cursor is put where the
//     unbounded position is and the offset is cleared
//   - a move to the screen position it was last at is no event (JUCE: newScreenPos != lastScreenPos)
//   - the release of the last button: the position plus the offset (the release's own position, JUCE's
//     sendMouseUp; the last position kept is the last drag's), then the unbounded movement is turned off
//   - enableUnboundedMouseMovement: only while dragging; turned off, the cursor goes back within the
//     component's screen bounds (unless it was kept visible and never went off screen) and the offset is
//     cleared; either way the cursor is shown again (revealCursor)
//   - the cursor: with the unbounded movement on (and not kept visible, or off screen) it is none whatever
//     the component asks; hideCursor shows none until the next move; showMouseCursor shows the one given;
//     JUCE shows the component's own again on each move (revealCursor). Qt: the component's cursor is set
//     to Qt::BlankCursor or the one given, and the component's own (as it was when the source first changed
//     it) is put back for JUCE's revealCursor. JUCE's cursor is the window's; here it is the component's
//     (the component holds the mouse while dragging, so the window shows it).
//
// The monitor's user area is the one of the screen the component's screen bounds overlap most (JUCE's
// Displays::getDisplayForRect: on a tie the later screen), Qt's availableGeometry; the cursor is moved
// with QCursor::setPos (JUCE's setRawMousePosition), to the nearest whole point. The component's screen
// bounds come from the events (the global position less the local one), so they are right for a
// component in a window that is not on screen as well (Vital's widget tree behind its own window). Both
// can be replaced, for tests (monitor_area, set_raw_mouse_position). Screen positions are Qt's (logical,
// as JUCE's scaled ones). Touch: not handled (JUCE's canDoUnboundedMovement is false for touch; this
// source is a mouse).

#include <QCursor>
#include <QPointF>
#include <QRect>

#include <functional>

QT_FORWARD_DECLARE_CLASS(QMouseEvent)
QT_FORWARD_DECLARE_CLASS(QWidget)

namespace cowkit::juce {

  class MouseInputSource {
    public:
      explicit MouseInputSource(QWidget* component);
      ~MouseInputSource();

      MouseInputSource(const MouseInputSource&) = delete;
      MouseInputSource& operator=(const MouseInputSource&) = delete;

      // ---- the component's Qt mouse events, handed through (see the top of this file) ----
      void handleMousePress(QMouseEvent* event, const std::function<void(QMouseEvent*)>& send);
      void handleMouseMove(QMouseEvent* event, const std::function<void(QMouseEvent*)>& send);
      void handleMouseRelease(QMouseEvent* event, const std::function<void(QMouseEvent*)>& send);

      // ---- JUCE's MouseInputSource ----
      bool isMouse() const { return true; }
      bool isTouch() const { return false; }
      bool canDoUnboundedMovement() const { return !isTouch(); }
      bool isDragging() const { return dragging_; }
      void enableUnboundedMouseMovement(bool is_enabled, bool keep_cursor_visible_until_offscreen = false);
      bool isUnboundedMouseMovementEnabled() const { return unbounded_; }
      void hideCursor();
      void revealCursor();
      void showMouseCursor(const QCursor& cursor);
      void setScreenPosition(QPointF new_position);

      // (what the source keeps, for tests: the last screen position and the unbounded movement's offset)
      QPointF lastScreenPosition() const { return last_screen_position_; }
      QPointF unboundedMouseOffset() const { return unbounded_offset_; }

      // the platform, replaceable for tests: the monitor's user area for the component's screen bounds, and
      // moving the cursor
      std::function<QRect(const QRect& component_screen_bounds)> monitor_area;
      std::function<void(QPointF)> set_raw_mouse_position;

    private:
      // (JUCE's showMouseCursor: own = the component's own cursor)
      void showCursor(bool own, const QCursor& cursor);
      void handleUnboundedDrag();
      QRect componentScreenBounds() const;
      void send(QMouseEvent* event, QPointF screen_position, const std::function<void(QMouseEvent*)>& send);

      QWidget* component_;
      bool dragging_ = false;
      bool unbounded_ = false;
      bool cursor_visible_until_offscreen_ = false;
      QPointF last_screen_position_;
      QPointF unbounded_offset_;
      // (the component's top left on the screen, from the last event)
      QPoint component_screen_origin_;
      // (the component's own cursor, kept the first time the source changes it)
      bool own_cursor_kept_ = false;
      bool own_cursor_set_ = false;
      QCursor own_cursor_;
  };

} // namespace cowkit::juce
