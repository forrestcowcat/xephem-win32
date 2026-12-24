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

// JUCE's ScrollBar (CowKit 0.15.0): a QScrollBar with juce::ScrollBar's ranges, rules and names (JUCE
// 6.0.5), so that code ported from JUCE -- and a class ported from one derived from JUCE's ScrollBar
// -- keeps its calls and behaves the same. Written from JUCE's behaviour, no JUCE code used.
//
// What it does as JUCE does: the total range and the visible range are doubles; setCurrentRange keeps
// the visible range inside the total one (Range::constrainRange: a visible range longer than the
// total becomes the total); setRangeLimits re-fits the visible range; the listeners
// (Listener::scrollBarMoved, with the visible range's start) are told asynchronously
// (sendNotificationAsync, the default: once, from the event loop; handleUpdateNowIfNeeded delivers it
// now), synchronously, or not at all; the bar hides itself when the visible range covers the whole
// total (autoHide, on by default) and setVisible(false) keeps it hidden (JUCE's userVisibilityFlag);
// the mouse wheel (mouseWheelMove: 10 x the delta, at least 1, times the single step, 0.1 by default
// -- so a wheel notch moves a pixel-ranged bar by less than a pixel, as JUCE); moveScrollbarInSteps /
// InPages, scrollToTop / Bottom.
//
// What is Qt's: the drawing (Qt's style; a port that draws its own bar paints nothing here), and the
// mouse on the bar itself (dragging the thumb, clicking the track or the arrows): Qt's QScrollBar
// moves its integer value, and that becomes the visible range's start, told to the listeners
// asynchronously, as JUCE's dragging does. Qt's integer range and value follow the JUCE ranges
// (rounded): minimum = the total start, maximum = the total end less the visible length, page step =
// the visible length.
//
// Not here: the keyboard (keyPressed), JUCE's button repeat timing and thumb size rules (Qt's),
// setButtonVisibility.

#include "cowkit_juce/juce_core/containers/ListenerList.h"
#include "cowkit_juce/juce_events/messages/Basics_qt.h"
#include "cowkit_juce/juce_gui_basics/mouse/MouseWheelDetails_qt.h"

#include <QScrollBar>

#include <algorithm>

QT_FORWARD_DECLARE_CLASS(QWheelEvent)

namespace cowkit::juce {

  class ScrollBar : public QScrollBar {
    public:
      class Listener {
        public:
          virtual ~Listener() = default;
          virtual void scrollBarMoved(ScrollBar* scroll_bar_that_has_moved, double new_range_start) = 0;
      };

      explicit ScrollBar(bool should_be_vertical, QWidget* parent = nullptr);
      ~ScrollBar() override;

      bool isVertical() const { return orientation() == Qt::Vertical; }

      void setRangeLimits(double new_minimum, double new_maximum, NotificationType notification = sendNotificationAsync);
      double getMinimumRangeLimit() const { return total_range_.start; }
      double getMaximumRangeLimit() const { return total_range_.end; }

      void setCurrentRange(double new_start, double new_size, NotificationType notification = sendNotificationAsync);
      void setCurrentRangeStart(double new_start, NotificationType notification = sendNotificationAsync);
      double getCurrentRangeStart() const { return visible_range_.start; }
      double getCurrentRangeSize() const { return visible_range_.getLength(); }

      void setSingleStepSize(double new_single_step_size) { single_step_size_ = new_single_step_size; }
      double getSingleStepSize() const { return single_step_size_; }
      bool moveScrollbarInSteps(int how_many_steps, NotificationType notification = sendNotificationAsync);
      bool moveScrollbarInPages(int how_many_pages, NotificationType notification = sendNotificationAsync);
      bool scrollToTop(NotificationType notification = sendNotificationAsync);
      bool scrollToBottom(NotificationType notification = sendNotificationAsync);

      void setAutoHide(bool should_hide_when_full_range);
      bool autoHides() const { return autohides_; }

      // JUCE's setVisible: what the owner wants; the bar shows only if, besides, it is needed (autoHide)
      void setVisible(bool should_be_visible) override;

      void addListener(Listener* listener) { listeners_.add(listener); }
      void removeListener(Listener* listener) { listeners_.remove(listener); }

      // JUCE's AsyncUpdater: a notification waiting to be delivered is delivered now
      void handleUpdateNowIfNeeded();
      // JUCE's AsyncUpdater::cancelPendingUpdate (0.17.0): a notification waiting to be delivered is
      // not delivered (one triggered again afterwards is, as in JUCE, when the first would have been)
      void cancelPendingUpdate() { update_pending_ = false; }

      // JUCE's mouseWheelMove; Qt's wheel event comes here with JUCE's MouseWheelDetails
      virtual void mouseWheelMove(QWheelEvent* event, const MouseWheelDetails& wheel);

      ScrollBar(const ScrollBar&) = delete;
      ScrollBar& operator=(const ScrollBar&) = delete;

    protected:
      void wheelEvent(QWheelEvent* event) override;
      bool event(QEvent* event) override;

    private:
      // JUCE's Range<double>: a start and an end, the end never before the start, and its operations
      // written as JUCE writes them (so the doubles come out the same to the last bit)
      struct Range {
        double start = 0.0;
        double end = 0.0;
        Range() = default;
        Range(double start_value, double end_value) : start(start_value), end(std::max(start_value, end_value)) { }
        double getLength() const { return end - start; }
        Range movedToStartAt(double new_start) const { return Range(new_start, end + (new_start - start)); }
        Range movedToEndAt(double new_end) const { return Range(start + (new_end - end), new_end); }
        Range operator+(double amount) const { return Range(start + amount, end + amount); }
        Range operator-(double amount) const { return Range(start - amount, end - amount); }
        bool operator==(const Range& other) const { return start == other.start && end == other.end; }
        bool operator!=(const Range& other) const { return !(*this == other); }
        Range constrainRange(Range range_to_constrain) const;
      };

      bool setCurrentRangeOf(Range new_range, NotificationType notification);
      void triggerAsyncUpdate();
      void handleAsyncUpdate();
      void updateThumbPosition();
      bool getVisibility() const;
      void applyVisibility();

      ListenerList<Listener> listeners_;
      Range total_range_ { 0.0, 1.0 };
      Range visible_range_ { 0.0, 1.0 };
      double single_step_size_ = 0.1;
      bool autohides_ = true;
      bool user_visibility_flag_ = false;   // (JUCE: hidden until setVisible (true))
      bool update_pending_ = false;
      bool syncing_ = false;
  };

} // namespace cowkit::juce
