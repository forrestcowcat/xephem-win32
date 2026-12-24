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

#include <QPoint>
#include <QRect>

#include <algorithm>

namespace cowkit::juce {
  // JUCE's Rectangle<int> functions for QRect (0.18.0), with JUCE's arithmetic. QRect's own right()
  // and bottom() are the last pixel inside (x + width - 1); JUCE's getRight / getBottom are x + width,
  // and its with... functions keep or clamp sizes their own way, so ported code calls these.

  // Rectangle::getRight / getBottom: x + width, y + height
  inline int getRight(const QRect& r) { return r.x() + r.width(); }
  inline int getBottom(const QRect& r) { return r.y() + r.height(); }

  // Rectangle::getCentreX / getCentreY / getCentre: x + width / 2 (integer division)
  inline int getCentreX(const QRect& r) { return r.x() + r.width() / 2; }
  inline int getCentreY(const QRect& r) { return r.y() + r.height() / 2; }
  inline QPoint getCentre(const QRect& r) { return QPoint(getCentreX(r), getCentreY(r)); }

  // Rectangle::withLeft / withRight / withTop / withBottom: one edge moved, the opposite one kept; the
  // size does not go below 0 (withRight / withBottom also move the corner up to a new edge before it)
  inline QRect withLeft(const QRect& r, int new_left) {
    return QRect(new_left, r.y(), std::max(0, r.x() + r.width() - new_left), r.height());
  }
  inline QRect withRight(const QRect& r, int new_right) {
    return QRect(std::min(r.x(), new_right), r.y(), std::max(0, new_right - r.x()), r.height());
  }
  inline QRect withTop(const QRect& r, int new_top) {
    return QRect(r.x(), new_top, r.width(), std::max(0, r.y() + r.height() - new_top));
  }
  inline QRect withBottom(const QRect& r, int new_bottom) {
    return QRect(r.x(), std::min(r.y(), new_bottom), r.width(), std::max(0, new_bottom - r.y()));
  }

  // Rectangle::withWidth / withHeight: the size set, not below 0
  inline QRect withWidth(const QRect& r, int new_width) { return QRect(r.x(), r.y(), std::max(0, new_width), r.height()); }
  inline QRect withHeight(const QRect& r, int new_height) { return QRect(r.x(), r.y(), r.width(), std::max(0, new_height)); }

  // Rectangle::removeFromTop / Bottom / Left / Right: the strip taken off r (at most its size) and returned
  inline QRect removeFromTop(QRect& r, int amount) {
    QRect strip(r.x(), r.y(), r.width(), std::min(amount, r.height()));
    r = QRect(r.x(), r.y() + strip.height(), r.width(), r.height() - strip.height());
    return strip;
  }
  inline QRect removeFromBottom(QRect& r, int amount) {
    amount = std::min(amount, r.height());
    QRect strip(r.x(), r.y() + r.height() - amount, r.width(), amount);
    r = QRect(r.x(), r.y(), r.width(), r.height() - amount);
    return strip;
  }
  inline QRect removeFromLeft(QRect& r, int amount) {
    QRect strip(r.x(), r.y(), std::min(amount, r.width()), r.height());
    r = QRect(r.x() + strip.width(), r.y(), r.width() - strip.width(), r.height());
    return strip;
  }
  inline QRect removeFromRight(QRect& r, int amount) {
    amount = std::min(amount, r.width());
    QRect strip(r.x() + r.width() - amount, r.y(), amount, r.height());
    r = QRect(r.x(), r.y(), r.width() - amount, r.height());
    return strip;
  }

  // Rectangle::expanded / reduced: the corner moved by the amount, the size not below 0
  inline QRect expanded(const QRect& r, int delta_x, int delta_y) {
    return QRect(r.x() - delta_x, r.y() - delta_y, std::max(0, r.width() + delta_x * 2), std::max(0, r.height() + delta_y * 2));
  }
  inline QRect expanded(const QRect& r, int delta) { return expanded(r, delta, delta); }
  inline QRect reduced(const QRect& r, int delta_x, int delta_y) { return expanded(r, -delta_x, -delta_y); }
  inline QRect reduced(const QRect& r, int delta) { return expanded(r, -delta, -delta); }

  // Rectangle::translated
  inline QRect translated(const QRect& r, int delta_x, int delta_y) {
    return QRect(r.x() + delta_x, r.y() + delta_y, r.width(), r.height());
  }

  // Rectangle::isEmpty (a width or height of 0 or less) and getUnion (an empty one gives the other)
  inline bool isEmpty(const QRect& r) { return r.width() <= 0 || r.height() <= 0; }
  inline QRect getUnion(const QRect& r, const QRect& other) {
    if (isEmpty(other))
      return r;
    if (isEmpty(r))
      return other;
    int new_x = std::min(r.x(), other.x());
    int new_y = std::min(r.y(), other.y());
    return QRect(new_x, new_y, std::max(getRight(r), getRight(other)) - new_x,
                 std::max(getBottom(r), getBottom(other)) - new_y);
  }
} // namespace cowkit::juce
