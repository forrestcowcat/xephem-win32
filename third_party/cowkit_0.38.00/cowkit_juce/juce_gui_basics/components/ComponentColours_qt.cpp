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

#include <cowkit_juce/juce_gui_basics/components/ComponentColours_qt.h>
#include <cowkit_juce/juce_gui_basics/lookandfeel/LookAndFeel_qt.h>

#include <QEvent>
#include <QHash>
#include <QVariant>
#include <QWidget>

namespace cowkit::juce {

  namespace {
    // The colours are kept on the widget itself, as one dynamic property.
    const char* const kColoursProperty = "cowkit_colours";

    using ColourMap = QHash<int, QColor>;

    ColourMap colours(const QWidget* component) {
      return component->property(kColoursProperty).value<ColourMap>();
    }
  } // namespace

  void setColour(QWidget* component, int colourID, const QColor& colour) {
    ColourMap map = colours(component);
    map.insert(colourID, colour);
    component->setProperty(kColoursProperty, QVariant::fromValue(map));
  }

  bool isColourChangeEvent(const QEvent* event) {
    if (event == nullptr || event->type() != QEvent::DynamicPropertyChange)
      return false;
    return static_cast<const QDynamicPropertyChangeEvent*>(event)->propertyName() == kColoursProperty;
  }

  void removeColour(QWidget* component, int colourID) {
    ColourMap map = colours(component);
    if (map.remove(colourID) == 0)
      return;
    component->setProperty(kColoursProperty, QVariant::fromValue(map));
  }

  bool isColourSpecified(const QWidget* component, int colourID) {
    return colours(component).contains(colourID);
  }

  // JUCE's Component::findColour: the widget's own colour; else, with inheritFromParent, the parent's
  // (unless the widget's own look-and-feel has the colour: then that is used); else the colour of the
  // look-and-feel that applies to the widget where the search stopped (0.9.0: before, the default
  // look-and-feel's colour, as no widget had a look-and-feel of its own).
  QColor findColour(const QWidget* component, int colourID, bool inheritFromParent) {
    const QWidget* widget = component;
    for (;;) {
      ColourMap map = colours(widget);
      auto found = map.constFind(colourID);
      if (found != map.constEnd())
        return found.value();

      const QWidget* parent = widget->isWindow() ? nullptr : widget->parentWidget();
      LookAndFeel* own = getOwnLookAndFeel(widget);
      if (inheritFromParent && parent != nullptr && (own == nullptr || !own->isColourSpecified(colourID))) {
        widget = parent;
        continue;
      }
      return getLookAndFeel(widget).findColour(colourID);
    }
  }

  // (on the default look-and-feel, LookAndFeel::getDefaultLookAndFeel)
  void setDefaultLookAndFeelColour(int colourID, const QColor& colour) {
    LookAndFeel::getDefaultLookAndFeel().setColour(colourID, colour);
  }

  void removeDefaultLookAndFeelColour(int colourID) {
    LookAndFeel::getDefaultLookAndFeel().removeColour(colourID);
  }

  QColor findDefaultLookAndFeelColour(int colourID) {
    return LookAndFeel::getDefaultLookAndFeel().findColour(colourID);
  }

} // namespace cowkit::juce
