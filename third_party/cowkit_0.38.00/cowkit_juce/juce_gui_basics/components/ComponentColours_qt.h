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

#include <QtGlobal>
#include <QColor>

QT_FORWARD_DECLARE_CLASS(QWidget)
QT_FORWARD_DECLARE_CLASS(QEvent)

namespace cowkit::juce {

  // JUCE's component colours: a widget keeps colours under integer IDs, and findColour looks
  // the ID up on the widget and, with inheritFromParent, on the widgets it sits in, as far as
  // its window (a JUCE component on the desktop has no parent), as long as the widget's own
  // look-and-feel does not have it. When none has it, the colour of the look-and-feel that
  // applies (LookAndFeel_qt.h: the widget's own, a parent's, or the default one), and opaque
  // black when that has none either, as JUCE. For use on the GUI thread.
  void setColour(QWidget* component, int colourID, const QColor& colour);
  void removeColour(QWidget* component, int colourID);
  bool isColourSpecified(const QWidget* component, int colourID);
  QColor findColour(const QWidget* component, int colourID, bool inheritFromParent = false);
  // Component::colourChanged (0.36.0): setColour / removeColour change a property of the widget, and Qt
  // sends the widget a QEvent::DynamicPropertyChange for it; this tells that event from others. A widget
  // that does something when its colours change (JUCE's ComboBox copies its text colour to its label)
  // looks for it in event().
  bool isColourChangeEvent(const QEvent* event);

  // LookAndFeel::getDefaultLookAndFeel().setColour: the colours every widget falls back on
  // (since 0.9.0 they are kept by the default LookAndFeel object).
  void setDefaultLookAndFeelColour(int colourID, const QColor& colour);
  void removeDefaultLookAndFeelColour(int colourID);
  QColor findDefaultLookAndFeelColour(int colourID);

} // namespace cowkit::juce
