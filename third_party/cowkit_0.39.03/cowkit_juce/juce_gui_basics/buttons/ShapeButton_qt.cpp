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

#include <cowkit_juce/juce_gui_basics/buttons/ShapeButton_qt.h>
#include <cowkit_juce/juce_graphics/contexts/GraphicsFunctions_qt.h>
#include <cowkit_juce/juce_graphics/geometry/PathFunctions_qt.h>

#include <QPainter>
#include <QTransform>

namespace cowkit::juce {
  ShapeButton::ShapeButton(const QString& name, const QColor& normal_colour, const QColor& over_colour,
                           const QColor& down_colour, QWidget* parent) :
      Button(name, parent),
      normal_colour_(normal_colour), over_colour_(over_colour), down_colour_(down_colour),
      normal_colour_on_(normal_colour), over_colour_on_(over_colour), down_colour_on_(down_colour) { }

  ShapeButton::~ShapeButton() = default;

  void ShapeButton::setColours(const QColor& normal_colour, const QColor& over_colour, const QColor& down_colour) {
    normal_colour_ = normal_colour;
    over_colour_ = over_colour;
    down_colour_ = down_colour;
  }

  void ShapeButton::setOnColours(const QColor& normal_colour_on, const QColor& over_colour_on,
                                 const QColor& down_colour_on) {
    normal_colour_on_ = normal_colour_on;
    over_colour_on_ = over_colour_on;
    down_colour_on_ = down_colour_on;
  }

  void ShapeButton::shouldUseOnColours(bool should_use) {
    use_on_colours_ = should_use;
  }

  void ShapeButton::setOutline(const QColor& outline_colour, float outline_width) {
    outline_colour_ = outline_colour;
    outline_width_ = outline_width;
  }

  void ShapeButton::setBorderSize(const QMargins& border) {
    border_ = border;
  }

  void ShapeButton::setShape(const QPainterPath& new_shape, bool resize_now_to_fit_this_shape,
                             bool maintain_shape_proportions, bool has_drop_shadow) {
    shape_ = new_shape;
    maintain_shape_proportions_ = maintain_shape_proportions;

    if (resize_now_to_fit_this_shape) {
      // (JUCE: the bounds as floats, 4 more each way with a shadow; the shape moved to the corner; the
      // size cut down to whole numbers, plus 1)
      QRectF new_bounds = getBounds(shape_);
      if (has_drop_shadow)
        new_bounds = expanded(new_bounds, 4.0f);

      shape_ = QTransform::fromTranslate(-static_cast<float>(new_bounds.x()), -static_cast<float>(new_bounds.y())).map(shape_);
      resize(1 + static_cast<int>(static_cast<float>(new_bounds.width()) + outline_width_) + border_.left() + border_.right(),
             1 + static_cast<int>(static_cast<float>(new_bounds.height()) + outline_width_) + border_.top() + border_.bottom());
    }

    update();
  }

  QRectF ShapeButton::getShapeArea(bool should_draw_button_as_down) const {
    QRectF r = reduced(QRectF(rect().marginsRemoved(border_)), outline_width_ * 0.5f);
    if (graphicsEffect() != nullptr)
      r = reduced(r, 2.0f);

    if (should_draw_button_as_down) {
      static constexpr float kSizeReductionWhenPressed = 0.04f;
      r = reduced(r, kSizeReductionWhenPressed * static_cast<float>(r.width()),
                  kSizeReductionWhenPressed * static_cast<float>(r.height()));
    }
    return r;
  }

  QColor ShapeButton::getFillColour(bool should_draw_button_as_highlighted, bool should_draw_button_as_down) const {
    bool on = getToggleState() && use_on_colours_;
    if (should_draw_button_as_down)
      return on ? down_colour_on_ : down_colour_;
    if (should_draw_button_as_highlighted)
      return on ? over_colour_on_ : over_colour_;
    return on ? normal_colour_on_ : normal_colour_;
  }

  void ShapeButton::paintButton(QPainter& g, bool should_draw_button_as_highlighted, bool should_draw_button_as_down) {
    if (!isEnabled()) {
      should_draw_button_as_highlighted = false;
      should_draw_button_as_down = false;
    }

    QRectF r = getShapeArea(should_draw_button_as_down);
    QTransform transform = getTransformToScaleToFit(shape_, r, maintain_shape_proportions_);
    QPainterPath placed = transform.map(shape_);

    fillPath(g, placed, getFillColour(should_draw_button_as_highlighted, should_draw_button_as_down));

    if (outline_width_ > 0.0f) {
      // (PathStrokeType (outlineWidth): mitered, flat ends; the stroke is of the placed shape, as JUCE
      // strokes the path with the transform)
      strokePath(g, placed, outline_width_, outline_colour_);
    }
  }
} // namespace cowkit::juce
