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

// JUCE's ResizableCornerComponent (CowKit 0.32.0): the corner a window is dragged bigger or smaller by,
// through a ComponentBoundsConstrainer (resizeStart when pressed, setBoundsForComponent while dragged,
// stretching the bottom and right, resizeEnd when let go). Written from JUCE 6.0.5's behaviour, no JUCE
// code used.
// - The drag distance is the mouse's on the screen since the press (JUCE's distance from the drag start
//   keeps the press where it was on the screen, so the corner moving with the window does not count).
// - JUCE's hitTest (only the lower-right half, with a quarter of the height more) -> the widget's mask, so
//   that a click above it goes to what is behind, as in JUCE; the mask follows the size.
// - The cursor: JUCE's BottomRightCornerResizeCursor -> Qt::SizeFDiagCursor.
// - NOT PORTED YET: paint (the look-and-feel's drawCornerResizer). (Vital draws its window with OpenGL
//   and never paints components, so its corner is never painted.)

#include <QPoint>
#include <QPointer>
#include <QRect>
#include <QWidget>

QT_FORWARD_DECLARE_CLASS(QMouseEvent)
QT_FORWARD_DECLARE_CLASS(QResizeEvent)

namespace cowkit::juce {

  class ComponentBoundsConstrainer;

  class ResizableCornerComponent : public QWidget {
    public:
      ResizableCornerComponent(QWidget* component_to_resize, ComponentBoundsConstrainer* constrainer);
      ~ResizableCornerComponent() override;

      // (JUCE's hitTest)
      bool hitTest(int x, int y) const;

    protected:
      void mousePressEvent(QMouseEvent* e) override;
      void mouseMoveEvent(QMouseEvent* e) override;
      void mouseReleaseEvent(QMouseEvent* e) override;
      void resizeEvent(QResizeEvent* e) override;

    private:
      void updateMask();

      QPointer<QWidget> component_;
      ComponentBoundsConstrainer* constrainer_;
      QRect original_bounds_;
      QPointF mouse_down_screen_;
      bool dragging_ = false;
  };

} // namespace cowkit::juce
