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

// JUCE's LookAndFeel, as far as the look-and-feel object itself and how a widget finds its own go
// (CowKit 0.9.0). A LookAndFeel keeps colours under integer IDs (setColour, findColour,
// isColourSpecified); a widget is given one with setLookAndFeel, and getLookAndFeel finds the one
// that applies to it: its own, else the nearest one set on a widget it sits in (up to its window),
// else the default look-and-feel. findColour (ComponentColours_qt.h) ends there, as JUCE's
// Component::findColour.
//
// The drawing functions of JUCE's LookAndFeel_V4 (drawRotarySlider, drawComboBox, ...) are not
// here: a program's own look-and-feel (Vital's DefaultLookAndFeel and the ones derived from it)
// declares the ones its widgets call, with Qt's types, as virtual functions of its own class.
//
// JUCE's Component::lookAndFeelChanged: a widget whose look-and-feel changes -- set on it, or on a
// widget it sits in -- gets an event of type lookAndFeelChangedEvent(), and so do the widgets in it.
//
// A widget keeps a pointer to its look-and-feel, not the object: as JUCE (which keeps a weak
// reference), a look-and-feel that is deleted is no longer found, and the widget falls back on the
// next one. For use on the GUI thread.

#include <QColor>
#include <QEvent>
#include <QHash>
#include <QtGlobal>

QT_FORWARD_DECLARE_CLASS(QWidget)

namespace cowkit::juce {

  class LookAndFeel {
    public:
      LookAndFeel();
      virtual ~LookAndFeel();

      void setColour(int colourID, const QColor& colour);
      // The colour under the ID, or opaque black when it has none (JUCE: black, after an assertion).
      QColor findColour(int colourID) const;
      bool isColourSpecified(int colourID) const;
      // (not in JUCE's LookAndFeel: for removeDefaultLookAndFeelColour)
      void removeColour(int colourID);

      // The look-and-feel widgets fall back on. By default an empty one CowKit keeps (its colours are
      // the ones setDefaultLookAndFeelColour sets); setDefaultLookAndFeel(nullptr) goes back to it.
      static LookAndFeel& getDefaultLookAndFeel();
      static void setDefaultLookAndFeel(LookAndFeel* new_default);

      LookAndFeel(const LookAndFeel&) = delete;
      LookAndFeel& operator=(const LookAndFeel&) = delete;

    private:
      QHash<int, QColor> colours_;
  };

  // Component::setLookAndFeel / getLookAndFeel. setLookAndFeel(widget, nullptr) takes the widget's own
  // away.
  void setLookAndFeel(QWidget* component, LookAndFeel* look_and_feel);
  LookAndFeel& getLookAndFeel(const QWidget* component);
  // The one set on the widget itself, or null (JUCE keeps it in Component::lookAndFeel).
  LookAndFeel* getOwnLookAndFeel(const QWidget* component);

  // The type of the event sent for JUCE's lookAndFeelChanged (a plain QEvent).
  QEvent::Type lookAndFeelChangedEvent();
  // Component::sendLookAndFeelChange (public since 0.36.0): the event to the widget and every widget in it
  void sendLookAndFeelChange(QWidget* component);

} // namespace cowkit::juce
