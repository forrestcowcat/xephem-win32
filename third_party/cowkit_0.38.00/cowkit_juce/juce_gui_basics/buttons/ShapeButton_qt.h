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

#include <cowkit_juce/juce_gui_basics/buttons/Button_qt.h>

#include <QColor>
#include <QMargins>
#include <QPainterPath>

namespace cowkit::juce {
  // JUCE's ShapeButton (0.18.0): a Button that draws a path, scaled to fit inside it (less the border
  // and half the outline; 4% smaller each way while it is down), filled with the colour for its state
  // (normal / over / down; the "on" colours when it is on and shouldUseOnColours), then outlined.
  // A disabled button is drawn as normal. setShape with resizeNowToFitThisShape moves the shape to
  // the corner and sizes the button to it as JUCE does (4 more each way with hasShadow). JUCE's
  // BorderSize<int> is QMargins here; its component effect is Qt's graphicsEffect (2 smaller when set).
  class ShapeButton : public Button {
    public:
      ShapeButton(const QString& name, const QColor& normal_colour, const QColor& over_colour,
                  const QColor& down_colour, QWidget* parent = nullptr);
      ~ShapeButton() override;

      void setShape(const QPainterPath& new_shape, bool resize_now_to_fit_this_shape,
                    bool maintain_shape_proportions, bool has_drop_shadow);
      void setColours(const QColor& normal_colour, const QColor& over_colour, const QColor& down_colour);
      void setOnColours(const QColor& normal_colour_on, const QColor& over_colour_on, const QColor& down_colour_on);
      void shouldUseOnColours(bool should_use);
      void setOutline(const QColor& outline_colour, float outline_width);
      void setBorderSize(const QMargins& border);

      // (for checks: the shape, and the area and colour paintButton uses)
      const QPainterPath& getShape() const { return shape_; }
      QRectF getShapeArea(bool should_draw_button_as_down) const;
      QColor getFillColour(bool should_draw_button_as_highlighted, bool should_draw_button_as_down) const;

      void paintButton(QPainter& g, bool should_draw_button_as_highlighted, bool should_draw_button_as_down) override;

    private:
      QColor normal_colour_, over_colour_, down_colour_;
      QColor normal_colour_on_, over_colour_on_, down_colour_on_;
      QColor outline_colour_;
      bool use_on_colours_ = false;
      bool maintain_shape_proportions_ = false;
      float outline_width_ = 0.0f;
      QPainterPath shape_;
      QMargins border_;
  };
} // namespace cowkit::juce
