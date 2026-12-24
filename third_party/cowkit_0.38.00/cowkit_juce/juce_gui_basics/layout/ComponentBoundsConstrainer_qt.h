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

// JUCE's ComponentBoundsConstrainer (CowKit 0.32.0): limits on a widget's size and place (smallest,
// largest, how much must stay on the screen, a fixed width / height ratio), with JUCE 6.0.5's checkBounds
// arithmetic, so that code ported from JUCE (Vital's BorderBoundsConstrainer, the plug-in window) keeps its
// calls and sizes. Written from JUCE's behaviour, no JUCE code used.
//
// QRect here as JUCE's Rectangle<int>: right / bottom are x + width / y + height (CowKit's RectangleFunctions).
// setBoundsForComponent: limits are the parent's size, or for a widget with no parent the work area of the
// screen at the target's centre in the widget's own coordinates; the window frame (JUCE's peer frame size)
// counts for a top-level widget, as Qt's frame margins.

#include <QRect>

QT_FORWARD_DECLARE_CLASS(QWidget)

namespace cowkit::juce {

  class ComponentBoundsConstrainer {
    public:
      ComponentBoundsConstrainer() noexcept { }
      virtual ~ComponentBoundsConstrainer() { }

      void setMinimumWidth(int minimum_width) noexcept { min_w_ = minimum_width; }
      int getMinimumWidth() const noexcept { return min_w_; }
      void setMaximumWidth(int maximum_width) noexcept { max_w_ = maximum_width; }
      int getMaximumWidth() const noexcept { return max_w_; }
      void setMinimumHeight(int minimum_height) noexcept { min_h_ = minimum_height; }
      int getMinimumHeight() const noexcept { return min_h_; }
      void setMaximumHeight(int maximum_height) noexcept { max_h_ = maximum_height; }
      int getMaximumHeight() const noexcept { return max_h_; }

      void setMinimumSize(int minimum_width, int minimum_height) noexcept;
      void setMaximumSize(int maximum_width, int maximum_height) noexcept;
      void setSizeLimits(int minimum_width, int minimum_height, int maximum_width, int maximum_height) noexcept;
      void setMinimumOnscreenAmounts(int minimum_when_off_the_top, int minimum_when_off_the_left,
                                     int minimum_when_off_the_bottom, int minimum_when_off_the_right) noexcept;
      int getMinimumWhenOffTheTop() const noexcept { return min_off_top_; }
      int getMinimumWhenOffTheLeft() const noexcept { return min_off_left_; }
      int getMinimumWhenOffTheBottom() const noexcept { return min_off_bottom_; }
      int getMinimumWhenOffTheRight() const noexcept { return min_off_right_; }

      void setFixedAspectRatio(double width_over_height) noexcept;
      double getFixedAspectRatio() const noexcept { return aspect_ratio_; }

      virtual void checkBounds(QRect& bounds, const QRect& previous_bounds, const QRect& limits,
                               bool is_stretching_top, bool is_stretching_left,
                               bool is_stretching_bottom, bool is_stretching_right);
      virtual void resizeStart() { }
      virtual void resizeEnd() { }

      void setBoundsForComponent(QWidget* component, QRect target_bounds,
                                 bool is_stretching_top, bool is_stretching_left,
                                 bool is_stretching_bottom, bool is_stretching_right);
      void checkComponentBounds(QWidget* component);
      virtual void applyBoundsToComponent(QWidget& component, QRect bounds);

    private:
      int min_w_ = 0;
      int max_w_ = 0x3fffffff;
      int min_h_ = 0;
      int max_h_ = 0x3fffffff;
      int min_off_top_ = 0;
      int min_off_left_ = 0;
      int min_off_bottom_ = 0;
      int min_off_right_ = 0;
      double aspect_ratio_ = 0.0;
  };

} // namespace cowkit::juce
