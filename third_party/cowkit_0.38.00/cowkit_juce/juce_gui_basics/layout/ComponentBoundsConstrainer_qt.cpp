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

#include "cowkit_juce/juce_gui_basics/layout/ComponentBoundsConstrainer_qt.h"

#include "cowkit_juce/juce_gui_basics/components/ComponentFunctions_qt.h"
#include "cowkit_juce/juce_gui_basics/desktop/Displays_qt.h"
#include "cowkit_juce/juce_events/messages/Basics_qt.h"

#include <QWidget>

#include <algorithm>
#include <cmath>

namespace cowkit::juce {

  namespace {
    int limitInt(int low, int high, int value) {
      return value < low ? low : (high < value ? high : value);
    }

    // (JUCE's Rectangle<int>: right / bottom are x + width / y + height; the setters keep the other edge)
    int right(const QRect& r) { return r.x() + r.width(); }
    int bottom(const QRect& r) { return r.y() + r.height(); }
    void setLeft(QRect& r, int left) {
      int new_width = std::max(0, right(r) - left);
      r = QRect(left, r.y(), new_width, r.height());
    }
    void setTop(QRect& r, int top) {
      int new_height = std::max(0, bottom(r) - top);
      r = QRect(r.x(), top, r.width(), new_height);
    }
    void setRight(QRect& r, int new_right) {
      int x = std::min(r.x(), new_right);
      r = QRect(x, r.y(), new_right - x, r.height());
    }
    void setBottom(QRect& r, int new_bottom) {
      int y = std::min(r.y(), new_bottom);
      r = QRect(r.x(), y, r.width(), new_bottom - y);
    }
    bool isEmpty(const QRect& r) { return r.width() <= 0 || r.height() <= 0; }
  }

  void ComponentBoundsConstrainer::setMinimumSize(int minimum_width, int minimum_height) noexcept {
    min_w_ = minimum_width;
    min_h_ = minimum_height;
    if (min_w_ > max_w_)
      max_w_ = min_w_;
    if (min_h_ > max_h_)
      max_h_ = min_h_;
  }

  void ComponentBoundsConstrainer::setMaximumSize(int maximum_width, int maximum_height) noexcept {
    max_w_ = std::max(min_w_, maximum_width);
    max_h_ = std::max(min_h_, maximum_height);
  }

  void ComponentBoundsConstrainer::setSizeLimits(int minimum_width, int minimum_height,
                                                 int maximum_width, int maximum_height) noexcept {
    min_w_ = std::max(0, minimum_width);
    min_h_ = std::max(0, minimum_height);
    max_w_ = std::max(min_w_, maximum_width);
    max_h_ = std::max(min_h_, maximum_height);
  }

  void ComponentBoundsConstrainer::setMinimumOnscreenAmounts(int minimum_when_off_the_top,
                                                             int minimum_when_off_the_left,
                                                             int minimum_when_off_the_bottom,
                                                             int minimum_when_off_the_right) noexcept {
    min_off_top_ = minimum_when_off_the_top;
    min_off_left_ = minimum_when_off_the_left;
    min_off_bottom_ = minimum_when_off_the_bottom;
    min_off_right_ = minimum_when_off_the_right;
  }

  void ComponentBoundsConstrainer::setFixedAspectRatio(double width_over_height) noexcept {
    aspect_ratio_ = std::max(0.0, width_over_height);
  }

  void ComponentBoundsConstrainer::checkBounds(QRect& bounds, const QRect& old, const QRect& limits,
                                               bool is_stretching_top, bool is_stretching_left,
                                               bool is_stretching_bottom, bool is_stretching_right) {
    if (is_stretching_left)
      setLeft(bounds, limitInt(right(old) - max_w_, right(old) - min_w_, bounds.x()));
    else
      bounds.setWidth(limitInt(min_w_, max_w_, bounds.width()));

    if (is_stretching_top)
      setTop(bounds, limitInt(bottom(old) - max_h_, bottom(old) - min_h_, bounds.y()));
    else
      bounds.setHeight(limitInt(min_h_, max_h_, bounds.height()));

    if (isEmpty(bounds))
      return;

    if (min_off_top_ > 0) {
      int limit = limits.y() + std::min(min_off_top_ - bounds.height(), 0);
      if (bounds.y() < limit) {
        if (is_stretching_top)
          setTop(bounds, limits.y());
        else
          bounds.moveTop(limit);
      }
    }

    if (min_off_left_ > 0) {
      int limit = limits.x() + std::min(min_off_left_ - bounds.width(), 0);
      if (bounds.x() < limit) {
        if (is_stretching_left)
          setLeft(bounds, limits.x());
        else
          bounds.moveLeft(limit);
      }
    }

    if (min_off_bottom_ > 0) {
      int limit = bottom(limits) - std::min(min_off_bottom_, bounds.height());
      if (bounds.y() > limit) {
        if (is_stretching_bottom)
          setBottom(bounds, bottom(limits));
        else
          bounds.moveTop(limit);
      }
    }

    if (min_off_right_ > 0) {
      int limit = right(limits) - std::min(min_off_right_, bounds.width());
      if (bounds.x() > limit) {
        if (is_stretching_right)
          setRight(bounds, right(limits));
        else
          bounds.moveLeft(limit);
      }
    }

    if (aspect_ratio_ > 0.0) {
      bool adjust_width;
      if ((is_stretching_top || is_stretching_bottom) && !(is_stretching_left || is_stretching_right))
        adjust_width = true;
      else if ((is_stretching_left || is_stretching_right) && !(is_stretching_top || is_stretching_bottom))
        adjust_width = false;
      else {
        double old_ratio = old.height() > 0 ? std::abs(old.width() / static_cast<double>(old.height())) : 0.0;
        double new_ratio = std::abs(bounds.width() / static_cast<double>(bounds.height()));
        adjust_width = old_ratio > new_ratio;
      }

      if (adjust_width) {
        bounds.setWidth(roundToInt(bounds.height() * aspect_ratio_));
        if (bounds.width() > max_w_ || bounds.width() < min_w_) {
          bounds.setWidth(limitInt(min_w_, max_w_, bounds.width()));
          bounds.setHeight(roundToInt(bounds.width() / aspect_ratio_));
        }
      }
      else {
        bounds.setHeight(roundToInt(bounds.width() / aspect_ratio_));
        if (bounds.height() > max_h_ || bounds.height() < min_h_) {
          bounds.setHeight(limitInt(min_h_, max_h_, bounds.height()));
          bounds.setWidth(roundToInt(bounds.height() * aspect_ratio_));
        }
      }
    }
  }

  void ComponentBoundsConstrainer::setBoundsForComponent(QWidget* component, QRect target_bounds,
                                                         bool is_stretching_top, bool is_stretching_left,
                                                         bool is_stretching_bottom, bool is_stretching_right) {
    if (component == nullptr)
      return;

    QRect limits;
    QRect bounds = target_bounds;
    // (JUCE's peer frame size: the window's frame, top / left / bottom / right)
    int frame_top = 0, frame_left = 0, frame_bottom = 0, frame_right = 0;

    if (QWidget* parent = component->parentWidget())
      limits = QRect(0, 0, parent->width(), parent->height());
    else {
      if (component->isWindow()) {
        QRect frame = component->frameGeometry();
        QRect inside = component->geometry();
        frame_left = inside.x() - frame.x();
        frame_top = inside.y() - frame.y();
        frame_right = right(frame) - right(inside);
        frame_bottom = bottom(frame) - bottom(inside);
      }
      QPoint centre(target_bounds.x() + target_bounds.width() / 2, target_bounds.y() + target_bounds.height() / 2);
      // (JUCE's display for the point: here the one a 1 x 1 rectangle there overlaps most)
      QRect screen_bounds = getDisplayUserAreaForRect(QRect(centre, QSize(1, 1)));
      // (getLocalArea (nullptr, screen) + position: the screen area in the parent's coordinates, which for a
      // window are the screen's)
      limits = screen_bounds;
    }

    // (border.addTo: grown by the frame)
    bounds = QRect(bounds.x() - frame_left, bounds.y() - frame_top,
                   bounds.width() + frame_left + frame_right, bounds.height() + frame_top + frame_bottom);
    QRect old = component->geometry();
    old = QRect(old.x() - frame_left, old.y() - frame_top,
                old.width() + frame_left + frame_right, old.height() + frame_top + frame_bottom);

    checkBounds(bounds, old, limits, is_stretching_top, is_stretching_left, is_stretching_bottom, is_stretching_right);

    bounds = QRect(bounds.x() + frame_left, bounds.y() + frame_top,
                   std::max(0, bounds.width() - frame_left - frame_right),
                   std::max(0, bounds.height() - frame_top - frame_bottom));
    applyBoundsToComponent(*component, bounds);
  }

  void ComponentBoundsConstrainer::checkComponentBounds(QWidget* component) {
    if (component)
      setBoundsForComponent(component, component->geometry(), false, false, false, false);
  }

  void ComponentBoundsConstrainer::applyBoundsToComponent(QWidget& component, QRect bounds) {
    setBounds(&component, bounds);
  }

} // namespace cowkit::juce
