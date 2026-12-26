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

#include "cowkit_juce/juce_gui_basics/layout/Viewport_qt.h"

#include "cowkit_juce/juce_gui_basics/components/ComponentFunctions_qt.h"

#include "cowkit_juce/juce_events/messages/Basics_qt.h"
#include "cowkit_juce/juce_gui_basics/keyboard/ModifierKeys_qt.h"

#include <QEvent>
#include <QSignalBlocker>
#include <QWheelEvent>

#include <algorithm>
#include <cmath>
#include <memory>

namespace cowkit::juce {

  namespace {
    // JUCE's rescaleMouseWheelDistance: 14 x the single step per wheel unit, at least one pixel.
    int rescaleMouseWheelDistance(float distance, int single_step_size) {
      if (distance == 0.0f)
        return 0;

      distance *= 14.0f * static_cast<float>(single_step_size);
      return roundToInt(distance < 0 ? std::min(distance, -1.0f) : std::max(distance, 1.0f));
    }

    // JUCE's Rectangle::contains (edges included; empty rectangles too, which QRect::contains refuses)
    bool containsRect(const QRect& outer, const QRect& inner) {
      return outer.x() <= inner.x() && outer.y() <= inner.y() &&
             outer.x() + outer.width() >= inner.x() + inner.width() &&
             outer.y() + outer.height() >= inner.y() + inner.height();
    }
  }

  Viewport::Viewport(const QString& name, QWidget* parent) : QWidget(parent), content_holder_(this),
      vertical_scroll_bar_(true, this), horizontal_scroll_bar_(false, this) {
    setObjectName(name);
    // (JUCE: setWantsKeyboardFocus (true); the keys are not here, see the header)
    setFocusPolicy(Qt::NoFocus);
    // (0.26.0: JUCE's empty bounds when made, the viewport's and its content holder's; see
    // startWithEmptyBounds)
    startWithEmptyBounds(this);
    startWithEmptyBounds(&content_holder_);
    content_holder_.show();

    // JUCE's recreateScrollbars: the bars are children (addChildComponent: hidden until
    // updateVisibleArea shows them) and the Viewport listens to them
    for (ScrollBar* bar : { &vertical_scroll_bar_, &horizontal_scroll_bar_ }) {
      bar->setFocusPolicy(Qt::NoFocus);
      bar->setVisible(false);
      bar->addListener(this);
    }
    resized();
  }

  Viewport::~Viewport() {
    deleteOrRemoveContentComp();
  }

  void Viewport::visibleAreaChanged(const QRect&) { }
  void Viewport::viewedComponentChanged(QWidget*) { }

  void Viewport::deleteOrRemoveContentComp() {
    if (content_ == nullptr)
      return;

    content_->removeEventFilter(this);
    if (delete_content_) {
      std::unique_ptr<QWidget> old_content(content_.data());
      content_ = nullptr;
    }
    else {
      content_->hide();
      content_->setParent(nullptr);
      content_ = nullptr;
    }
  }

  void Viewport::setViewedComponent(QWidget* new_viewed_component, bool delete_component_when_no_longer_needed) {
    if (content_.data() == new_viewed_component)
      return;

    deleteOrRemoveContentComp();
    content_ = new_viewed_component;
    delete_content_ = delete_component_when_no_longer_needed;

    if (content_ != nullptr) {
      content_->setParent(&content_holder_);
      content_->show();
      setViewPosition(QPoint());
      // (JUCE: addComponentListener; here the content's Move and Resize events)
      content_->installEventFilter(this);
    }

    viewedComponentChanged(content_);
    updateVisibleArea();
  }

  bool Viewport::canScrollVertically() const {
    return content_->y() < 0 || content_->geometry().bottom() + 1 > height();
  }

  bool Viewport::canScrollHorizontally() const {
    return content_->x() < 0 || content_->geometry().right() + 1 > width();
  }

  QPoint Viewport::viewportPosToCompPos(QPoint position) const {
    QRect content_bounds = content_->geometry();
    return QPoint(std::max(std::min(0, content_holder_.width() - content_bounds.width()), std::min(0, -position.x())),
                  std::max(std::min(0, content_holder_.height() - content_bounds.height()), std::min(0, -position.y())));
  }

  void Viewport::setViewPosition(int x_pixels_offset, int y_pixels_offset) {
    setViewPosition(QPoint(x_pixels_offset, y_pixels_offset));
  }

  void Viewport::setViewPosition(QPoint new_position) {
    // JUCE: the content moved; its componentMovedOrResized updates the visible area at once. Qt sends
    // a hidden widget's Move event only when it is shown, so the update is called here too (a second
    // one, from the event, finds nothing changed).
    if (content_ != nullptr) {
      QPoint position = viewportPosToCompPos(new_position);
      if (content_->pos() != position) {
        content_->move(position);
        updateVisibleArea();
      }
    }
  }

  void Viewport::setViewPositionProportionately(double x, double y) {
    if (content_ != nullptr) {
      setViewPosition(std::max(0, roundToInt(x * (content_->width() - width()))),
                      std::max(0, roundToInt(y * (content_->height() - height()))));
    }
  }

  void Viewport::resized() {
    updateVisibleArea();
  }

  void Viewport::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    resized();
  }

  bool Viewport::eventFilter(QObject* watched, QEvent* event) {
    if (watched == content_.data() && (event->type() == QEvent::Move || event->type() == QEvent::Resize))
      updateVisibleArea();
    return QWidget::eventFilter(watched, event);
  }

  void Viewport::setScrollBarsShown(bool show_vertical, bool show_horizontal, bool allow_vertical, bool allow_horizontal) {
    allow_scrolling_without_scrollbar_v_ = allow_vertical;
    allow_scrolling_without_scrollbar_h_ = allow_horizontal;

    if (show_v_scrollbar_ != show_vertical || show_h_scrollbar_ != show_horizontal) {
      show_v_scrollbar_ = show_vertical;
      show_h_scrollbar_ = show_horizontal;
      updateVisibleArea();
    }
  }

  void Viewport::setScrollBarPosition(bool vertical_scrollbar_on_right, bool horizontal_scrollbar_at_bottom) {
    v_scrollbar_right_ = vertical_scrollbar_on_right;
    h_scrollbar_bottom_ = horizontal_scrollbar_at_bottom;
    resized();
  }

  void Viewport::setScrollBarThickness(int thickness) {
    // JUCE: 0 or less means the look-and-feel's default (LookAndFeel_V4: 8)
    int new_thickness = thickness <= 0 ? 8 : thickness;
    if (scroll_bar_thickness_ != new_thickness) {
      scroll_bar_thickness_ = new_thickness;
      updateVisibleArea();
    }
  }

  void Viewport::setSingleStepSizes(int step_x, int step_y) {
    if (single_step_x_ != step_x || single_step_y_ != step_y) {
      single_step_x_ = step_x;
      single_step_y_ = step_y;
      updateVisibleArea();
    }
  }

  void Viewport::scrollBarMoved(ScrollBar* scroll_bar, double new_range_start) {
    int new_range_start_int = roundToInt(new_range_start);
    if (scroll_bar == &horizontal_scroll_bar_)
      setViewPosition(new_range_start_int, getViewPositionY());
    else if (scroll_bar == &vertical_scroll_bar_)
      setViewPosition(getViewPositionX(), new_range_start_int);
  }

  // ---- JUCE's updateVisibleArea ----

  void Viewport::updateVisibleArea() {
    int scrollbar_width = getScrollBarThickness();
    bool can_show_any_bars = width() > scrollbar_width && height() > scrollbar_width;
    bool can_show_h_bar = show_h_scrollbar_ && can_show_any_bars;
    bool can_show_v_bar = show_v_scrollbar_ && can_show_any_bars;

    bool h_bar_visible = false, v_bar_visible = false;
    QRect content_area;

    for (int i = 3; --i >= 0;) {
      // (autoHides: true, JUCE's default)
      h_bar_visible = false;
      v_bar_visible = false;
      content_area = rect();

      if (content_ != nullptr && !containsRect(content_area, content_->geometry())) {
        QRect content = content_->geometry();
        int content_right = content.x() + content.width();
        int content_bottom = content.y() + content.height();
        h_bar_visible = can_show_h_bar && (h_bar_visible || content.x() < 0 || content_right > content_area.width());
        v_bar_visible = can_show_v_bar && (v_bar_visible || content.y() < 0 || content_bottom > content_area.height());

        if (v_bar_visible)
          content_area.setWidth(width() - scrollbar_width);
        if (h_bar_visible)
          content_area.setHeight(height() - scrollbar_width);

        if (!containsRect(content_area, content_->geometry())) {
          h_bar_visible = can_show_h_bar && (h_bar_visible || content_right > content_area.width());
          v_bar_visible = can_show_v_bar && (v_bar_visible || content_bottom > content_area.height());
        }
      }

      if (v_bar_visible)
        content_area.setWidth(width() - scrollbar_width);
      if (h_bar_visible)
        content_area.setHeight(height() - scrollbar_width);

      if (!v_scrollbar_right_ && v_bar_visible)
        content_area.moveLeft(scrollbar_width);   // (JUCE's Rectangle::setX moves it, the width kept)
      if (!h_scrollbar_bottom_ && h_bar_visible)
        content_area.moveTop(scrollbar_width);

      if (content_ == nullptr) {
        content_holder_.setGeometry(content_area);
        break;
      }

      QRect old_content_bounds = content_->geometry();
      content_holder_.setGeometry(content_area);

      // if the content changed its size, the bars may change: round again
      if (old_content_bounds == content_->geometry())
        break;
    }

    QRect content_bounds;
    if (content_ != nullptr)
      content_bounds = content_->geometry();

    QPoint visible_origin = -content_bounds.topLeft();

    ScrollBar& hbar = horizontal_scroll_bar_;
    ScrollBar& vbar = vertical_scroll_bar_;

    hbar.setGeometry(content_area.x(), h_scrollbar_bottom_ ? content_area.height() : 0, content_area.width(),
                     scrollbar_width);
    hbar.setRangeLimits(0.0, content_bounds.width());
    hbar.setCurrentRange(visible_origin.x(), content_area.width());
    hbar.setSingleStepSize(single_step_x_);

    if (can_show_h_bar && !h_bar_visible)
      visible_origin.setX(0);

    vbar.setGeometry(v_scrollbar_right_ ? content_area.width() : 0, content_area.y(), scrollbar_width,
                     content_area.height());
    vbar.setRangeLimits(0.0, content_bounds.height());
    vbar.setCurrentRange(visible_origin.y(), content_area.height());
    vbar.setSingleStepSize(single_step_y_);

    if (can_show_v_bar && !v_bar_visible)
      visible_origin.setY(0);

    // (the visibility after the ranges, as JUCE: no flicker at the edges)
    hbar.setVisible(h_bar_visible);
    vbar.setVisible(v_bar_visible);

    if (content_ != nullptr) {
      QPoint new_content_comp_pos = viewportPosToCompPos(visible_origin);
      if (content_->pos() != new_content_comp_pos) {
        content_->move(new_content_comp_pos);   // (JUCE: this updates the visible area again, re-entrantly)
        updateVisibleArea();
        return;
      }
    }

    QRect visible_area(visible_origin.x(), visible_origin.y(),
                       std::min(content_bounds.width() - visible_origin.x(), content_area.width()),
                       std::min(content_bounds.height() - visible_origin.y(), content_area.height()));

    if (last_visible_area_ != visible_area) {
      last_visible_area_ = visible_area;
      visibleAreaChanged(visible_area);
    }

    hbar.handleUpdateNowIfNeeded();
    vbar.handleUpdateNowIfNeeded();
  }

  // ---- the mouse wheel ----

  void Viewport::wheelEvent(QWheelEvent* event) {
    mouseWheelMove(event, MouseWheelDetails::fromQt(event));
  }

  void Viewport::mouseWheelMove(QWheelEvent* event, const MouseWheelDetails& wheel) {
    // JUCE: a wheel the viewport does not use goes to the parent (Component::mouseWheelMove)
    if (useMouseWheelMoveIfNeeded(event, wheel))
      event->accept();
    else
      event->ignore();
  }

  bool Viewport::useMouseWheelMoveIfNeeded(QWheelEvent* event, const MouseWheelDetails& wheel) {
    Qt::KeyboardModifiers modifiers = event->modifiers();
    // (JUCE: isAltDown, isCtrlDown, isCommandDown -- Command is Qt's Control on the Mac)
    if (modifiers & (Qt::AltModifier | Qt::ControlModifier | Qt::MetaModifier))
      return false;

    // (JUCE's isVisible: the bar's own flag, Qt's !isHidden)
    bool can_scroll_vert = allow_scrolling_without_scrollbar_v_ || !vertical_scroll_bar_.isHidden();
    bool can_scroll_horz = allow_scrolling_without_scrollbar_h_ || !horizontal_scroll_bar_.isHidden();
    if (!can_scroll_horz && !can_scroll_vert)
      return false;

    int delta_x = rescaleMouseWheelDistance(wheel.deltaX, single_step_x_);
    int delta_y = rescaleMouseWheelDistance(wheel.deltaY, single_step_y_);
    QPoint position = getViewPosition();

    if (delta_x != 0 && delta_y != 0 && can_scroll_horz && can_scroll_vert) {
      position.rx() -= delta_x;
      position.ry() -= delta_y;
    }
    else if (can_scroll_horz && (delta_x != 0 || (modifiers & Qt::ShiftModifier) || !can_scroll_vert))
      position.rx() -= delta_x != 0 ? delta_x : delta_y;
    else if (can_scroll_vert && delta_y != 0)
      position.ry() -= delta_y;

    if (position != getViewPosition()) {
      setViewPosition(position);
      return true;
    }
    return false;
  }

} // namespace cowkit::juce
