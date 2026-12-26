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

#include <cowkit_juce/juce_gui_basics/lookandfeel/LookAndFeel_qt.h>

#include <QCoreApplication>
#include <QSet>
#include <QVariant>
#include <QWidget>

namespace cowkit::juce {

  namespace {
    const char* const kLookAndFeelProperty = "cowkit_look_and_feel";

    // the look-and-feels that exist: a widget's pointer to one that was deleted is not followed
    QSet<const LookAndFeel*>& liveLookAndFeels() {
      static QSet<const LookAndFeel*> live;
      return live;
    }

    LookAndFeel*& defaultOverride() {
      static LookAndFeel* look_and_feel = nullptr;
      return look_and_feel;
    }

    LookAndFeel& builtInDefault() {
      static LookAndFeel look_and_feel;
      return look_and_feel;
    }
  } // namespace

  void sendLookAndFeelChange(QWidget* component) {
    QEvent event(lookAndFeelChangedEvent());
    QCoreApplication::sendEvent(component, &event);
    const QList<QWidget*> children = component->findChildren<QWidget*>(Qt::FindDirectChildrenOnly);
    for (QWidget* child : children)
      sendLookAndFeelChange(child);
  }

  LookAndFeel::LookAndFeel() {
    liveLookAndFeels().insert(this);
  }

  LookAndFeel::~LookAndFeel() {
    liveLookAndFeels().remove(this);
    if (defaultOverride() == this)
      defaultOverride() = nullptr;
  }

  void LookAndFeel::setColour(int colourID, const QColor& colour) {
    colours_.insert(colourID, colour);
  }

  QColor LookAndFeel::findColour(int colourID) const {
    auto found = colours_.constFind(colourID);
    if (found != colours_.constEnd())
      return found.value();
    return QColor(0, 0, 0);
  }

  bool LookAndFeel::isColourSpecified(int colourID) const {
    return colours_.contains(colourID);
  }

  void LookAndFeel::removeColour(int colourID) {
    colours_.remove(colourID);
  }

  LookAndFeel& LookAndFeel::getDefaultLookAndFeel() {
    LookAndFeel* look_and_feel = defaultOverride();
    return look_and_feel ? *look_and_feel : builtInDefault();
  }

  void LookAndFeel::setDefaultLookAndFeel(LookAndFeel* new_default) {
    defaultOverride() = new_default;
  }

  LookAndFeel* getOwnLookAndFeel(const QWidget* component) {
    auto* look_and_feel = reinterpret_cast<LookAndFeel*>(component->property(kLookAndFeelProperty).value<quintptr>());
    if (look_and_feel && liveLookAndFeels().contains(look_and_feel))
      return look_and_feel;
    return nullptr;
  }

  void setLookAndFeel(QWidget* component, LookAndFeel* look_and_feel) {
    if (getOwnLookAndFeel(component) == look_and_feel)
      return;
    if (look_and_feel)
      component->setProperty(kLookAndFeelProperty, QVariant::fromValue(reinterpret_cast<quintptr>(look_and_feel)));
    else
      component->setProperty(kLookAndFeelProperty, QVariant());
    sendLookAndFeelChange(component);
    component->update();
  }

  LookAndFeel& getLookAndFeel(const QWidget* component) {
    for (const QWidget* widget = component; widget != nullptr; widget = widget->isWindow() ? nullptr : widget->parentWidget()) {
      if (LookAndFeel* look_and_feel = getOwnLookAndFeel(widget))
        return *look_and_feel;
    }
    return LookAndFeel::getDefaultLookAndFeel();
  }

  QEvent::Type lookAndFeelChangedEvent() {
    static const QEvent::Type type = static_cast<QEvent::Type>(QEvent::registerEventType());
    return type;
  }

} // namespace cowkit::juce
