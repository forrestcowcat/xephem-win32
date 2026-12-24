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
#include "MouseInputSource_qt.h"

#include <cowkit_juce/juce_events/messages/Basics_qt.h>
#include <cowkit_juce/juce_gui_basics/desktop/Displays_qt.h>

#include <QMouseEvent>
#include <QWidget>

#include <algorithm>

namespace cowkit::juce {

  namespace {
    // JUCE's Rectangle<float>::contains (Point): the right and bottom edges are outside
    bool contains(const QRectF& r, QPointF p) {
      return p.x() >= r.x() && p.y() >= r.y() && p.x() < r.x() + r.width() && p.y() < r.y() + r.height();
    }

    // JUCE's Rectangle<int>::reduced (dx, dy)
    QRect reduced(const QRect& r, int dx, int dy) {
      return QRect(r.x() + dx, r.y() + dy, std::max(0, r.width() - 2 * dx), std::max(0, r.height() - 2 * dy));
    }

    // JUCE's Rectangle<float>::getConstrainedPoint: jlimit to x .. x + w (both ends in)
    QPointF constrained(const QRectF& r, QPointF p) {
      return QPointF(std::clamp(p.x(), r.x(), r.x() + r.width()), std::clamp(p.y(), r.y(), r.y() + r.height()));
    }

  } // namespace

  MouseInputSource::MouseInputSource(QWidget* component) : component_(component) {
    monitor_area = getDisplayUserAreaForRect;
    set_raw_mouse_position = [](QPointF position) {
      QCursor::setPos(roundToInt(position.x()), roundToInt(position.y()));
    };
  }

  MouseInputSource::~MouseInputSource() = default;

  QRect MouseInputSource::componentScreenBounds() const {
    return QRect(component_screen_origin_, component_->size());
  }

  void MouseInputSource::send(QMouseEvent* event, QPointF screen_position,
                              const std::function<void(QMouseEvent*)>& send_event) {
    QPointF local = screen_position - QPointF(component_screen_origin_);
    QPointF scene = event->scenePosition() + (local - event->position());
    QMouseEvent juce_event(event->type(), local, scene, screen_position, event->button(), event->buttons(),
                           event->modifiers(), event->pointingDevice());
    juce_event.setTimestamp(event->timestamp());
    juce_event.setAccepted(event->isAccepted());
    send_event(&juce_event);
    event->setAccepted(juce_event.isAccepted());
  }

  void MouseInputSource::handleMousePress(QMouseEvent* event, const std::function<void(QMouseEvent*)>& send_event) {
    QPointF global = event->globalPosition();
    component_screen_origin_ = QPoint(roundToInt(global.x() - event->position().x()),
                                      roundToInt(global.y() - event->position().y()));
    // (JUCE: a second button pressed while one is down is no event for the component: Qt's goes on as it
    // is, and the component's own handling leaves it, as JUCE's components see nothing)
    if (dragging_) {
      send_event(event);
      return;
    }
    // (JUCE first moves the source to the press's position: a mouseMove if it was elsewhere, given to the
    // component as a move with no button, then the cursor shown again)
    if (global != last_screen_position_) {
      last_screen_position_ = global;
      QPointF local = global - QPointF(component_screen_origin_);
      QMouseEvent move(QEvent::MouseMove, local, event->scenePosition() + (local - event->position()), global,
                       Qt::NoButton, Qt::NoButton, event->modifiers(), event->pointingDevice());
      move.setTimestamp(event->timestamp());
      send_event(&move);
      revealCursor();
    }
    dragging_ = true;
    send(event, global, send_event);
  }

  void MouseInputSource::handleMouseMove(QMouseEvent* event, const std::function<void(QMouseEvent*)>& send_event) {
    QPointF global = event->globalPosition();
    component_screen_origin_ = QPoint(roundToInt(global.x() - event->position().x()),
                                      roundToInt(global.y() - event->position().y()));
    // (JUCE's setScreenPos: the same screen position again is nothing)
    if (global == last_screen_position_)
      return;

    last_screen_position_ = global;
    if (dragging_) {
      send(event, global + unbounded_offset_, send_event);
      if (unbounded_)
        handleUnboundedDrag();
    }
    else
      send(event, global, send_event);

    revealCursor();
  }

  void MouseInputSource::handleMouseRelease(QMouseEvent* event, const std::function<void(QMouseEvent*)>& send_event) {
    QPointF global = event->globalPosition();
    component_screen_origin_ = QPoint(roundToInt(global.x() - event->position().x()),
                                      roundToInt(global.y() - event->position().y()));
    // (JUCE: only the release of the last button is the mouseUp; no move to the release's position)
    if (!dragging_ || event->buttons() != Qt::NoButton) {
      send_event(event);
      return;
    }
    // (JUCE changes the buttons before sending the mouseUp: the source is not dragging in it)
    dragging_ = false;
    send(event, global + unbounded_offset_, send_event);
    enableUnboundedMouseMovement(false, false);
  }

  void MouseInputSource::enableUnboundedMouseMovement(bool is_enabled, bool keep_cursor_visible_until_offscreen) {
    bool enable = is_enabled && dragging_;
    cursor_visible_until_offscreen_ = keep_cursor_visible_until_offscreen;

    if (enable != unbounded_) {
      if (!enable && (!cursor_visible_until_offscreen_ || !unbounded_offset_.isNull())) {
        // when released, return the mouse to within the component's bounds (JUCE)
        setScreenPosition(constrained(QRectF(componentScreenBounds()), last_screen_position_));
      }

      unbounded_ = enable;
      unbounded_offset_ = QPointF();
      revealCursor();
    }
  }

  void MouseInputSource::handleUnboundedDrag() {
    QRectF monitor = QRectF(reduced(monitor_area(componentScreenBounds()), 2, 2));

    if (!contains(monitor, last_screen_position_)) {
      QRect bounds = componentScreenBounds();
      // (JUCE's Rectangle<float>::getCentre)
      QPointF centre(bounds.x() + bounds.width() / 2.0, bounds.y() + bounds.height() / 2.0);
      unbounded_offset_ += last_screen_position_ - centre;
      setScreenPosition(centre);
    }
    else if (cursor_visible_until_offscreen_ && !unbounded_offset_.isNull() &&
             contains(monitor, last_screen_position_ + unbounded_offset_)) {
      set_raw_mouse_position(last_screen_position_ + unbounded_offset_);
      unbounded_offset_ = QPointF();
    }
  }

  void MouseInputSource::hideCursor() {
    showCursor(false, QCursor(Qt::BlankCursor));
  }

  void MouseInputSource::revealCursor() {
    showCursor(true, QCursor());
  }

  void MouseInputSource::showMouseCursor(const QCursor& cursor) {
    showCursor(false, cursor);
  }

  void MouseInputSource::showCursor(bool own, const QCursor& cursor) {
    QCursor shown = cursor;
    if (unbounded_ && (!unbounded_offset_.isNull() || !cursor_visible_until_offscreen_)) {
      own = false;
      shown = QCursor(Qt::BlankCursor);
    }

    if (own) {
      if (own_cursor_kept_) {
        if (own_cursor_set_)
          component_->setCursor(own_cursor_);
        else
          component_->unsetCursor();
        own_cursor_kept_ = false;
      }
      return;
    }

    if (!own_cursor_kept_) {
      own_cursor_set_ = component_->testAttribute(Qt::WA_SetCursor);
      own_cursor_ = component_->cursor();
      own_cursor_kept_ = true;
    }
    component_->setCursor(shown);
  }

  void MouseInputSource::setScreenPosition(QPointF new_position) {
    set_raw_mouse_position(new_position);
  }

} // namespace cowkit::juce
