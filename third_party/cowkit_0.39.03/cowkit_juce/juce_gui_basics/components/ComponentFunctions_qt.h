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

// The parts of JUCE's Component that QWidget has no function for (CowKit 0.12.0).

#include <QEvent>
#include <QPointer>
#include <QWidget>

namespace cowkit::juce {

  // Component::findParentComponentOfClass: the nearest widget the component sits in that is a
  // TargetClass (dynamic_cast, so TargetClass may be another base of the widget), or null. As far as
  // the component's window: in JUCE a component on the desktop has no parent, while a Qt window
  // (a dialog, the port's off-screen widget tree) may still have a parent widget.
  template <class TargetClass>
  TargetClass* findParentComponentOfClass(const QWidget* component) {
    if (component == nullptr || component->isWindow())
      return nullptr;
    for (QWidget* parent = component->parentWidget(); parent != nullptr; parent = parent->parentWidget()) {
      if (TargetClass* target = dynamic_cast<TargetClass*>(parent))
        return target;
      if (parent->isWindow())
        break;
    }
    return nullptr;
  }

  // Component::setAlwaysOnTop / isAlwaysOnTop / toFront / addChildComponent / addAndMakeVisible for
  // widgets inside a window (0.13.0). JUCE keeps a child marked "always on top" above its siblings
  // that are not: setting the mark brings it to the front; toFront puts a child that is not marked
  // under the marked ones; a child added goes under the marked ones as well. Qt's raise and setParent
  // put a widget at the very top; these keep JUCE's order (Qt's stacking order is the order of the
  // parent's children, the last at the top). addChildComponent keeps the child's own visibility, as
  // JUCE (QWidget::setParent hides it), and does nothing when the child is already in the parent.
  // (For a window, JUCE's always-on-top is the window's: not these; Qt::WindowStaysOnTopHint.)
  void setAlwaysOnTop(QWidget* component, bool should_stay_on_top);
  bool isAlwaysOnTop(const QWidget* component);
  void toFront(QWidget* component);
  void addChildComponent(QWidget* parent, QWidget* child);
  void addAndMakeVisible(QWidget* parent, QWidget* child);

  // A Component's bounds when it is made (0.26.0, requested by Forrest Cowcat): JUCE's start empty,
  // (0, 0, 0, 0), and resized() is called only when setBounds changes the size later. A QWidget made
  // without a parent starts 640 x 480 (100 x 30 with one), and keeps that when it is put into a parent; a
  // widget the code never gives bounds to then covers its parent's other children and takes their
  // clicks. This gives the widget JUCE's empty bounds without a resize or move event (Qt would deliver one
  // when the widget is first shown, which JUCE does not). WA_Resized stays set, as setGeometry sets it: a
  // child without it is sized to its size hint when shown (Qt's adjustSize), which JUCE never does. For
  // the widgets that stand for JUCE Components; CowKit's Button, Slider, ScrollBar and Viewport call it
  // when they are made.
  void startWithEmptyBounds(QWidget* component);
  // Component::setBounds (0.28.0): setGeometry, and the move and resize events at once even when the widget is
  // hidden -- JUCE calls moved () and resized () as soon as the bounds change, shown or not; Qt keeps them for
  // a hidden widget until it is shown (a resized that sets something the caller sets again after it, as
  // Vital's text editors' fonts, then comes last). Moved before resized, as both. Only what changed.
  void setBounds(QWidget* component, const QRect& bounds);
  // Component::removeChildComponent (0.14.0): the child out of its parent (setParent(nullptr), hidden
  // as Qt does), then its parentHierarchyChanged.
  void removeChildComponent(QWidget* parent, QWidget* child);
  // Component::getLocalPoint / getLocalArea (0.31.0, requested by Forrest Cowcat: Vital's ModulationManager
  // lays itself over the sections and places knobs and meters by the sliders in them, which are not its
  // children; FullInterface does the same): a point or rectangle in source's coordinates, given in
  // target's. As JUCE: through the widgets' positions up to a common ancestor and down again when the two
  // are in one window (whole numbers, nothing through the screen); through the screen when they are in
  // different windows. A null source is the screen. (Qt's mapTo needs target to be an ancestor.)
  QPoint getLocalPoint(const QWidget* target, const QWidget* source, QPoint point);
  QRect getLocalArea(const QWidget* target, const QWidget* source, const QRect& area);

  // Component::parentHierarchyChanged (0.14.0). Qt tells a widget only that its own parent changed
  // (QEvent::ParentChange); JUCE tells a component and all the components inside it whenever it is
  // put into or taken out of a parent (internalHierarchyChanged), so that a component deep inside can
  // find the parents it looks for. addChildComponent, addAndMakeVisible and removeChildComponent send
  // the event parentHierarchyChangedEvent() (a plain QEvent, sent at once) to the child and then to
  // the widgets inside it, as JUCE: a widget first, then its children from the top one down, each with
  // its own children; it stops when a widget is deleted while handling it. A widget that wants
  // JUCE's parentHierarchyChanged handles that event in event(). (A plain setParent sends only Qt's
  // ParentChange.) JUCE's ComponentListener::componentParentHierarchyChanged: not here.
  QEvent::Type parentHierarchyChangedEvent();
  void sendParentHierarchyChanged(QWidget* component);

  // Component::setInterceptsMouseClicks (0.17.0, requested by Forrest Cowcat: Vital uses it in six
  // places Qt has no setting for). Whether the widget itself takes mouse clicks, and whether the
  // widgets inside it do; where neither does, the click goes to what is behind (JUCE's hitTest).
  //   (true, true)    as a widget is: the attribute and any mask this function set taken off
  //   (false, false)  nothing in it takes clicks: Qt's WA_TransparentForMouseEvents (which covers the
  //                   children too, as JUCE does then)
  //   (false, true)   only its children take clicks: the widget's mask is kept the union of its children
  //                   that do (shown, not WA_TransparentForMouseEvents; a child's own mask counted),
  //                   remade when a child is added, removed, moved, resized, shown or hidden. Qt's
  //                   childAt and its mouse delivery follow the mask. (A mask also limits what Qt
  //                   paints of the widget itself on screen, which JUCE's setting does not: for a
  //                   widget drawn some other way -- off screen, by the GPU -- that does not matter;
  //                   QWidget::render draws the whole of it with IgnoreMask.)
  //   (true, false)   NOT PORTED YET (no ported code uses it yet): treated as (true, true).
  void setInterceptsMouseClicks(QWidget* component, bool allow_clicks, bool allow_clicks_on_children);

  // Component::BailOutChecker: whether the widget has been deleted since the checker was made (for
  // ListenerList::callChecked, while calling code that may delete it).
  class BailOutChecker {
    public:
      explicit BailOutChecker(QWidget* component) : safe_pointer_(component) { }
      bool shouldBailOut() const noexcept { return safe_pointer_.isNull(); }

    private:
      QPointer<QWidget> safe_pointer_;
  };

} // namespace cowkit::juce
