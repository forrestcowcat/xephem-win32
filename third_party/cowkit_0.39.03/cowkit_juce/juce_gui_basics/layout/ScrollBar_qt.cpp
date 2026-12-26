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

#include "cowkit_juce/juce_gui_basics/layout/ScrollBar_qt.h"

#include "cowkit_juce/juce_gui_basics/components/ComponentFunctions_qt.h"

#include <QPointer>
#include <QTimer>
#include <QWheelEvent>

#include <algorithm>

namespace cowkit::juce {

  ScrollBar::ScrollBar(bool should_be_vertical, QWidget* parent) :
      QScrollBar(should_be_vertical ? Qt::Vertical : Qt::Horizontal, parent) {
    // (0.26.0: JUCE's empty bounds when made, see startWithEmptyBounds)
    startWithEmptyBounds(this);
    // the mouse on the bar (Qt's): its integer value becomes the visible range's start, told to the
    // listeners asynchronously as JUCE's dragging does
    connect(this, &QScrollBar::valueChanged, this, [this](int value) {
      if (!syncing_)
        setCurrentRangeStart(value, sendNotificationAsync);
    });
    updateThumbPosition();
  }

  ScrollBar::~ScrollBar() = default;

  ScrollBar::Range ScrollBar::Range::constrainRange(Range range_to_constrain) const {
    double other_length = range_to_constrain.getLength();
    if (getLength() <= other_length)
      return *this;
    // (JUCE's jlimit (start, end - otherLen, value))
    double upper = end - other_length;
    double value = range_to_constrain.start;
    double limited = value < start ? start : (upper < value ? upper : value);
    return range_to_constrain.movedToStartAt(limited);
  }

  void ScrollBar::setRangeLimits(double new_minimum, double new_maximum, NotificationType notification) {
    Range new_range_limit(new_minimum, new_maximum);
    if (total_range_ != new_range_limit) {
      total_range_ = new_range_limit;
      setCurrentRangeOf(visible_range_, notification);
      updateThumbPosition();
    }
  }

  bool ScrollBar::setCurrentRangeOf(Range new_range, NotificationType notification) {
    Range constrained_range = total_range_.constrainRange(new_range);
    if (visible_range_ == constrained_range)
      return false;

    visible_range_ = constrained_range;
    updateThumbPosition();

    if (notification != dontSendNotification)
      triggerAsyncUpdate();
    if (notification == sendNotificationSync)
      handleUpdateNowIfNeeded();
    return true;
  }

  void ScrollBar::setCurrentRange(double new_start, double new_size, NotificationType notification) {
    setCurrentRangeOf(Range(new_start, new_start + new_size), notification);
  }

  void ScrollBar::setCurrentRangeStart(double new_start, NotificationType notification) {
    setCurrentRangeOf(visible_range_.movedToStartAt(new_start), notification);
  }

  bool ScrollBar::moveScrollbarInSteps(int how_many_steps, NotificationType notification) {
    return setCurrentRangeOf(visible_range_ + how_many_steps * single_step_size_, notification);
  }

  bool ScrollBar::moveScrollbarInPages(int how_many_pages, NotificationType notification) {
    return setCurrentRangeOf(visible_range_ + how_many_pages * visible_range_.getLength(), notification);
  }

  bool ScrollBar::scrollToTop(NotificationType notification) {
    return setCurrentRangeOf(visible_range_.movedToStartAt(getMinimumRangeLimit()), notification);
  }

  bool ScrollBar::scrollToBottom(NotificationType notification) {
    return setCurrentRangeOf(visible_range_.movedToEndAt(getMaximumRangeLimit()), notification);
  }

  void ScrollBar::setAutoHide(bool should_hide_when_full_range) {
    autohides_ = should_hide_when_full_range;
    updateThumbPosition();
  }

  bool ScrollBar::getVisibility() const {
    if (!user_visibility_flag_)
      return false;

    return !autohides_ || (total_range_.getLength() > visible_range_.getLength() && visible_range_.getLength() > 0.0);
  }

  void ScrollBar::setVisible(bool should_be_visible) {
    if (user_visibility_flag_ != should_be_visible) {
      user_visibility_flag_ = should_be_visible;
      applyVisibility();
    }
  }

  void ScrollBar::applyVisibility() {
    // (JUCE: Component::setVisible (getVisibility ()). A JUCE component without a parent shows
    // nowhere; a Qt widget without one shown would be a window of its own, so it waits for its parent.)
    bool visible = getVisibility();
    if (visible && parentWidget() == nullptr)
      return;
    if (visible == isHidden())
      QScrollBar::setVisible(visible);
  }

  bool ScrollBar::event(QEvent* event) {
    bool result = QScrollBar::event(event);
    if (event->type() == QEvent::ParentChange)
      applyVisibility();
    return result;
  }

  void ScrollBar::updateThumbPosition() {
    // Qt's integer bar follows the JUCE ranges
    double length = visible_range_.getLength();
    int minimum = roundToInt(total_range_.start);
    syncing_ = true;
    setRange(minimum, std::max(minimum, roundToInt(total_range_.end - length)));
    setPageStep(std::max(1, roundToInt(length)));
    setValue(roundToInt(visible_range_.start));
    syncing_ = false;

    // (JUCE: Component::setVisible (getVisibility()), whatever the owner last asked)
    applyVisibility();
  }

  void ScrollBar::triggerAsyncUpdate() {
    if (update_pending_)
      return;

    update_pending_ = true;
    QPointer<ScrollBar> self(this);
    QTimer::singleShot(0, this, [self] {
      if (self)
        self->handleUpdateNowIfNeeded();
    });
  }

  void ScrollBar::handleUpdateNowIfNeeded() {
    if (update_pending_) {
      update_pending_ = false;
      handleAsyncUpdate();
    }
  }

  void ScrollBar::handleAsyncUpdate() {
    double start = visible_range_.start;
    listeners_.call([this, start](Listener& listener) { listener.scrollBarMoved(this, start); });
  }

  void ScrollBar::wheelEvent(QWheelEvent* event) {
    mouseWheelMove(event, MouseWheelDetails::fromQt(event));
    event->accept();
  }

  void ScrollBar::mouseWheelMove(QWheelEvent* event, const MouseWheelDetails& wheel) {
    (void)event;
    float increment = 10.0f * (isVertical() ? wheel.deltaY : wheel.deltaX);

    if (increment < 0)
      increment = std::min(increment, -1.0f);
    else if (increment > 0)
      increment = std::max(increment, 1.0f);

    setCurrentRangeOf(visible_range_ - single_step_size_ * increment, sendNotificationAsync);
  }

} // namespace cowkit::juce
