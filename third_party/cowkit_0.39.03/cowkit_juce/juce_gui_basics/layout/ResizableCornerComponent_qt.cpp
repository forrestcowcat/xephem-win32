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

#include "cowkit_juce/juce_gui_basics/layout/ResizableCornerComponent_qt.h"

#include "cowkit_juce/juce_gui_basics/layout/ComponentBoundsConstrainer_qt.h"
#include "cowkit_juce/juce_gui_basics/components/ComponentFunctions_qt.h"
#include "cowkit_juce/juce_events/messages/Basics_qt.h"

#include <QMouseEvent>
#include <QRegion>
#include <QResizeEvent>

namespace cowkit::juce {

  ResizableCornerComponent::ResizableCornerComponent(QWidget* component_to_resize,
                                                     ComponentBoundsConstrainer* constrainer) :
      component_(component_to_resize), constrainer_(constrainer) {
    startWithEmptyBounds(this);
    setCursor(Qt::SizeFDiagCursor);
    updateMask();
  }

  ResizableCornerComponent::~ResizableCornerComponent() = default;

  bool ResizableCornerComponent::hitTest(int x, int y) const {
    if (width() <= 0)
      return false;

    int y_at_x = height() - (height() * x / width());
    return y >= y_at_x - height() / 4;
  }

  void ResizableCornerComponent::updateMask() {
    // (the pixels hitTest takes, row by row; none -> a region outside the widget: an empty mask is no mask)
    QRegion region;
    for (int y = 0; y < height(); ++y) {
      int first = -1;
      for (int x = 0; x < width(); ++x) {
        if (hitTest(x, y)) {
          first = x;
          break;
        }
      }
      if (first >= 0) {
        int last = first;
        while (last + 1 < width() && hitTest(last + 1, y))
          ++last;
        region += QRect(first, y, last - first + 1, 1);
      }
    }
    if (region.isEmpty())
      region = QRegion(-1, -1, 1, 1);
    setMask(region);
  }

  void ResizableCornerComponent::resizeEvent(QResizeEvent* e) {
    QWidget::resizeEvent(e);
    updateMask();
  }

  void ResizableCornerComponent::mousePressEvent(QMouseEvent* e) {
    // (JUCE's mouse source: only the first button's press starts it)
    if (dragging_ || component_ == nullptr)
      return;

    dragging_ = true;
    original_bounds_ = component_->geometry();
    mouse_down_screen_ = e->globalPosition();

    if (constrainer_)
      constrainer_->resizeStart();
  }

  void ResizableCornerComponent::mouseMoveEvent(QMouseEvent* e) {
    if (!dragging_ || component_ == nullptr)
      return;

    QPointF delta = e->globalPosition() - mouse_down_screen_;
    QRect r(original_bounds_.topLeft(), QSize(original_bounds_.width() + roundToInt(delta.x()),
                                               original_bounds_.height() + roundToInt(delta.y())));

    if (constrainer_)
      constrainer_->setBoundsForComponent(component_, r, false, false, true, true);
    else
      setBounds(component_, r);
  }

  void ResizableCornerComponent::mouseReleaseEvent(QMouseEvent* e) {
    if (!dragging_ || e->buttons() != Qt::NoButton)
      return;

    dragging_ = false;
    if (constrainer_)
      constrainer_->resizeEnd();
  }

} // namespace cowkit::juce
