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

// JUCE's Viewport (CowKit 0.15.0): a QWidget that shows a part of another widget (the viewed
// component), with JUCE 6.0.5's rules, names and numbers, so that code ported from JUCE keeps its
// calls and behaves the same. Written from JUCE's behaviour, no JUCE code used.
//
// Not Qt's QScrollArea: in JUCE the viewed component's own position is the scroll position (the
// Viewport moves it, and puts it back where the scroll bars say whenever something moves or resizes
// it), the scroll bars are the Viewport's own children that hide when everything fits, the view
// position is what the last update found (getViewPosition is lastVisibleArea's), and
// visibleAreaChanged is called each time that area changes. QScrollArea keeps its own position and
// bars and moves the widget only on its own events; ported code that sets its content's bounds, or
// reads the view position, behaves differently on it.
//
// What it does as JUCE does: a content holder the size of the area not taken by the bars (it clips
// the content); setViewedComponent (deleting the old content if it was handed over); the view
// position clamped to the content (viewportPosToCompPos); updateVisibleArea on resizing, on the
// content moving or resizing, on the bars' settings changing (which bars may show, thickness, single
// steps, their side) -- deciding which bars show (setScrollBarsShown: "if needed"), setting their
// ranges (JUCE's ScrollBar: double ranges, the visible range kept inside the total, hidden when it
// covers it all) and calling visibleAreaChanged when the area changed; scrolling when a bar moves
// (scrollBarMoved: roundToInt of its start); the mouse wheel (Viewport::useMouseWheelMoveIfNeeded:
// 14 x single step per JUCE wheel unit, at least one pixel; not with Alt / Ctrl / Command; vertical
// unless only horizontal can scroll or Shift is held; a wheel it does not use goes to the parent);
// the wheel on a scroll bar (ScrollBar::mouseWheelMove: 10 x the delta, at least 1, times the single
// step); the default bar thickness of LookAndFeel_V4 (8).
//
// The scroll bars are cowkit::juce::ScrollBar (JUCE's ScrollBar rules on a QScrollBar, drawn by Qt's style),
// and the Viewport is their listener, as JUCE's (scrollBarMoved).
//
// Not here (nothing ported uses them yet): the keyboard (JUCE's Viewport takes up / down / page /
// home / end keys for its visible bars when it has the focus: this one takes no focus), scrolling
// by dragging the content (setScrollOnDragEnabled, for touch screens), autoScroll,
// createScrollBarComponent (custom bars).

#include "cowkit_juce/juce_gui_basics/mouse/MouseWheelDetails_qt.h"
#include "cowkit_juce/juce_gui_basics/layout/ScrollBar_qt.h"

#include <QPointer>
#include <QRect>
#include <QWidget>

QT_FORWARD_DECLARE_CLASS(QWheelEvent)

namespace cowkit::juce {

  class Viewport : public QWidget, private ScrollBar::Listener {
    public:
      explicit Viewport(const QString& name = QString(), QWidget* parent = nullptr);
      ~Viewport() override;

      // JUCE: the old content is deleted if it was handed over (deleteComponentWhenNoLongerNeeded),
      // else taken out; the new one goes into the content holder at view position 0, 0.
      void setViewedComponent(QWidget* new_viewed_component, bool delete_component_when_no_longer_needed = true);
      QWidget* getViewedComponent() const { return content_.data(); }

      void setViewPosition(int x_pixels_offset, int y_pixels_offset);
      void setViewPosition(QPoint new_position);
      void setViewPositionProportionately(double proportion_x, double proportion_y);

      QPoint getViewPosition() const { return last_visible_area_.topLeft(); }
      int getViewPositionX() const { return last_visible_area_.x(); }
      int getViewPositionY() const { return last_visible_area_.y(); }
      int getViewWidth() const { return last_visible_area_.width(); }
      int getViewHeight() const { return last_visible_area_.height(); }
      int getMaximumVisibleWidth() const { return content_holder_.width(); }
      int getMaximumVisibleHeight() const { return content_holder_.height(); }
      bool canScrollVertically() const;
      bool canScrollHorizontally() const;

      void setScrollBarsShown(bool show_vertical_scrollbar_if_needed, bool show_horizontal_scrollbar_if_needed,
                              bool allow_vertical_scrolling_without_scrollbar = false,
                              bool allow_horizontal_scrolling_without_scrollbar = false);
      bool isVerticalScrollBarShown() const { return show_v_scrollbar_; }
      bool isHorizontalScrollBarShown() const { return show_h_scrollbar_; }
      void setScrollBarPosition(bool vertical_scrollbar_on_right, bool horizontal_scrollbar_at_bottom);
      void setScrollBarThickness(int thickness);
      int getScrollBarThickness() const { return scroll_bar_thickness_; }
      void setSingleStepSizes(int step_x, int step_y);

      ScrollBar& getVerticalScrollBar() { return vertical_scroll_bar_; }
      ScrollBar& getHorizontalScrollBar() { return horizontal_scroll_bar_; }

      // JUCE's callbacks: override them.
      virtual void visibleAreaChanged(const QRect& new_visible_area);
      virtual void viewedComponentChanged(QWidget* new_component);
      // JUCE's mouseWheelMove; the Qt wheel event comes here with JUCE's MouseWheelDetails. The
      // default uses it to scroll (useMouseWheelMoveIfNeeded) or passes it to the parent.
      virtual void mouseWheelMove(QWheelEvent* event, const MouseWheelDetails& wheel);
      bool useMouseWheelMoveIfNeeded(QWheelEvent* event, const MouseWheelDetails& wheel);

      // JUCE's resized: updates the visible area.
      virtual void resized();

      Viewport(const Viewport&) = delete;
      Viewport& operator=(const Viewport&) = delete;

    protected:
      void resizeEvent(QResizeEvent* event) override;
      void wheelEvent(QWheelEvent* event) override;
      bool eventFilter(QObject* watched, QEvent* event) override;

    private:
      void updateVisibleArea();
      QPoint viewportPosToCompPos(QPoint position) const;
      void deleteOrRemoveContentComp();
      void scrollBarMoved(ScrollBar* scroll_bar, double new_range_start) override;

      QWidget content_holder_;
      QPointer<QWidget> content_;
      bool delete_content_ = true;
      ScrollBar vertical_scroll_bar_;
      ScrollBar horizontal_scroll_bar_;
      QRect last_visible_area_;
      int scroll_bar_thickness_ = 8;
      int single_step_x_ = 16;
      int single_step_y_ = 16;
      bool show_v_scrollbar_ = true;
      bool show_h_scrollbar_ = true;
      bool v_scrollbar_right_ = true;
      bool h_scrollbar_bottom_ = true;
      bool allow_scrolling_without_scrollbar_v_ = false;
      bool allow_scrolling_without_scrollbar_h_ = false;
  };

} // namespace cowkit::juce
