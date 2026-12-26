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

#include <cowkit_juce/juce_gui_basics/components/ComponentFunctions_qt.h>

#include <QChildEvent>
#include <QCoreApplication>
#include <QList>
#include <QMoveEvent>
#include <QResizeEvent>
#include <QRegion>
#include <QVariant>

#include <algorithm>

namespace cowkit::juce {

  namespace {
    const char* const kAlwaysOnTopProperty = "cowkit_always_on_top";

    // The marked siblings back on top, in their order (JUCE keeps them at the end of the list).
    void raiseMarkedSiblings(QWidget* component) {
      QWidget* parent = component->parentWidget();
      if (parent == nullptr)
        return;
      QList<QWidget*> marked;
      for (QObject* child : parent->children()) {
        QWidget* widget = qobject_cast<QWidget*>(child);
        if (widget && widget != component && !widget->isWindow() && isAlwaysOnTop(widget))
          marked.append(widget);
      }
      for (QWidget* widget : marked)
        widget->raise();
    }
  }

  bool isAlwaysOnTop(const QWidget* component) {
    return component->property(kAlwaysOnTopProperty).toBool();
  }

  void setAlwaysOnTop(QWidget* component, bool should_stay_on_top) {
    if (should_stay_on_top == isAlwaysOnTop(component))
      return;
    component->setProperty(kAlwaysOnTopProperty, should_stay_on_top);
    if (should_stay_on_top)
      toFront(component);
  }

  void toFront(QWidget* component) {
    component->raise();
    if (!isAlwaysOnTop(component))
      raiseMarkedSiblings(component);
  }

  void addChildComponent(QWidget* parent, QWidget* child) {
    if (child->parentWidget() == parent)
      return;
    bool shown = child->testAttribute(Qt::WA_WState_ExplicitShowHide) && !child->isHidden();
    // (JUCE takes it out of its old parent first, which tells it too)
    QPointer<QWidget> safe_child(child);
    if (child->parentWidget()) {
      removeChildComponent(child->parentWidget(), child);
      if (safe_child.isNull())
        return;
    }
    child->setParent(parent);
    // (a child Qt was not told to hide would show with its parent; JUCE's stays invisible.) 0.14.3: Qt's
    // own setVisible, not the widget's override: JUCE's addChildComponent does not call setVisible, and a
    // class that overrides it (Vital's Overlay tells its listeners there) must not hear of this.
    child->QWidget::setVisible(shown);
    if (!isAlwaysOnTop(child))
      raiseMarkedSiblings(child);
    sendParentHierarchyChanged(child);
  }

  void startWithEmptyBounds(QWidget* component) {
    // (WA_Resized and WA_Moved stay set, as setGeometry leaves them: without WA_Resized Qt sizes a child
    // to its size hint when it is shown -- adjustSize, the size of its children -- which JUCE never does)
    component->setGeometry(0, 0, 0, 0);
    component->setAttribute(Qt::WA_PendingResizeEvent, false);
    component->setAttribute(Qt::WA_PendingMoveEvent, false);
  }

  void setBounds(QWidget* component, const QRect& bounds) {
    QRect before = component->geometry();
    bool move_was_pending = component->testAttribute(Qt::WA_PendingMoveEvent);
    bool resize_was_pending = component->testAttribute(Qt::WA_PendingResizeEvent);
    // (JUCE: a negative width or height is 0; Qt's setGeometry does not always see to it)
    component->setGeometry(QRect(bounds.x(), bounds.y(), std::max(0, bounds.width()), std::max(0, bounds.height())));
    QRect after = component->geometry();

    // (a widget Qt has not made yet gets both marked pending whatever changed: one this call marked for nothing
    // is unmarked again; one marked before stays)
    if (after.topLeft() == before.topLeft() && !move_was_pending)
      component->setAttribute(Qt::WA_PendingMoveEvent, false);
    if (after.size() == before.size() && !resize_was_pending)
      component->setAttribute(Qt::WA_PendingResizeEvent, false);

    // (what Qt kept for later -- the widget is hidden -- is sent now)
    if (after.topLeft() != before.topLeft() && component->testAttribute(Qt::WA_PendingMoveEvent)) {
      component->setAttribute(Qt::WA_PendingMoveEvent, false);
      QMoveEvent move(after.topLeft(), before.topLeft());
      QCoreApplication::sendEvent(component, &move);
    }
    if (after.size() != before.size() && component->testAttribute(Qt::WA_PendingResizeEvent)) {
      component->setAttribute(Qt::WA_PendingResizeEvent, false);
      QResizeEvent resize(after.size(), before.size());
      QCoreApplication::sendEvent(component, &resize);
    }
  }

  void removeChildComponent(QWidget* parent, QWidget* child) {
    if (child == nullptr || child->parentWidget() != parent)
      return;
    // 0.14.3: Qt's setParent hides a shown widget through its virtual hide(), which calls an override
    // of setVisible; JUCE's removeChildComponent does not call setVisible. So it is hidden first with
    // Qt's own setVisible (a widget without a parent must not stay shown: it would be a window).
    child->QWidget::setVisible(false);
    child->setParent(nullptr);
    sendParentHierarchyChanged(child);
  }

  QEvent::Type parentHierarchyChangedEvent() {
    static const QEvent::Type type = static_cast<QEvent::Type>(QEvent::registerEventType());
    return type;
  }

  void sendParentHierarchyChanged(QWidget* component) {
    QPointer<QWidget> safe_component(component);
    QEvent event(parentHierarchyChangedEvent());
    QCoreApplication::sendEvent(component, &event);
    if (safe_component.isNull())
      return;

    // (the children, the top one first: JUCE goes down its list from the end)
    QList<QPointer<QWidget>> children;
    for (QObject* child : component->children()) {
      QWidget* widget = qobject_cast<QWidget*>(child);
      if (widget && !widget->isWindow())
        children.append(widget);
    }
    for (int i = static_cast<int>(children.size()); --i >= 0;) {
      if (children[i].isNull())
        continue;
      sendParentHierarchyChanged(children[i]);
      if (safe_component.isNull())
        return;
    }
  }

  void addAndMakeVisible(QWidget* parent, QWidget* child) {
    addChildComponent(parent, child);
    child->setVisible(true);
  }

  namespace {
    constexpr const char* kClicksOnChildrenOnlyName = "cowkit_clicks_on_children_only";

    // keeps its widget's mask the union of the children that take clicks
    class ClicksOnChildrenOnly : public QObject {
      public:
        explicit ClicksOnChildrenOnly(QWidget* widget) : QObject(widget), widget_(widget) {
          setObjectName(kClicksOnChildrenOnlyName);
          widget_->installEventFilter(this);
          for (QObject* child : widget_->children()) {
            if (QWidget* child_widget = qobject_cast<QWidget*>(child))
              child_widget->installEventFilter(this);
          }
          update();
        }

        void release() {
          widget_->removeEventFilter(this);
          for (QObject* child : widget_->children()) {
            if (QWidget* child_widget = qobject_cast<QWidget*>(child))
              child_widget->removeEventFilter(this);
          }
          widget_->clearMask();
        }

        bool eventFilter(QObject* watched, QEvent* event) override {
          QEvent::Type type = event->type();
          if (watched == widget_) {
            if (type == QEvent::ChildAdded) {
              if (QWidget* child = qobject_cast<QWidget*>(static_cast<QChildEvent*>(event)->child())) {
                child->installEventFilter(this);
                update();
              }
            }
            else if (type == QEvent::ChildRemoved) {
              if (QObject* child = static_cast<QChildEvent*>(event)->child())
                child->removeEventFilter(this);
              update();
            }
            else if (type == QEvent::Resize || type == QEvent::Show)
              update();
          }
          else if (type == QEvent::Move || type == QEvent::Resize || type == QEvent::Show ||
                   type == QEvent::Hide || type == QEvent::ShowToParent || type == QEvent::HideToParent)
            update();
          return false;
        }

        void update() {
          QRegion region;
          for (QObject* child : widget_->children()) {
            QWidget* child_widget = qobject_cast<QWidget*>(child);
            if (child_widget == nullptr || child_widget->isWindow() || child_widget->isHidden() ||
                child_widget->testAttribute(Qt::WA_TransparentForMouseEvents))
              continue;
            QRegion child_mask = child_widget->mask();
            region += child_mask.isEmpty() ? QRegion(child_widget->geometry()) : child_mask.translated(child_widget->pos());
          }
          // (an empty QRegion would take the mask off: a point outside the widget stands for nothing)
          if (region.isEmpty())
            region = QRegion(-1, -1, 1, 1);
          if (widget_->mask() != region) {
            widget_->setMask(region);
            // (0.31.0) a parent that takes clicks on its children only follows this mask too: JUCE's hitTest
            // asks the children each time, so one such component inside another works at any depth
            if (QWidget* parent = widget_->parentWidget()) {
              QObject* keeper = parent->findChild<QObject*>(kClicksOnChildrenOnlyName, Qt::FindDirectChildrenOnly);
              if (keeper)
                static_cast<ClicksOnChildrenOnly*>(keeper)->update();
            }
          }
        }

      private:
        QWidget* widget_;
    };
  }

  void setInterceptsMouseClicks(QWidget* component, bool allow_clicks, bool allow_clicks_on_children) {
    if (component == nullptr)
      return;

    ClicksOnChildrenOnly* keeper = dynamic_cast<ClicksOnChildrenOnly*>(
        component->findChild<QObject*>(kClicksOnChildrenOnlyName, Qt::FindDirectChildrenOnly));
    bool children_only = !allow_clicks && allow_clicks_on_children;
    if (keeper && !children_only) {
      keeper->release();
      delete keeper;
    }

    component->setAttribute(Qt::WA_TransparentForMouseEvents, !allow_clicks && !allow_clicks_on_children);
    if (children_only && keeper == nullptr)
      new ClicksOnChildrenOnly(component);
  }

  QPoint getLocalPoint(const QWidget* target, const QWidget* source, QPoint point) {
    if (target == source)
      return point;
    if (source == nullptr)
      return target ? target->mapFromGlobal(point) : point;
    if (target == nullptr)
      return source->mapToGlobal(point);

    const QWidget* window = source->window();
    if (window == target->window()) {
      // (as JUCE's convertCoordinate: positions added up to the window and taken off again down to target)
      QPoint in_window = source->mapTo(window, point);
      return target->mapFrom(window, in_window);
    }
    return target->mapFromGlobal(source->mapToGlobal(point));
  }

  QRect getLocalArea(const QWidget* target, const QWidget* source, const QRect& area) {
    return QRect(getLocalPoint(target, source, area.topLeft()), area.size());
  }

} // namespace cowkit::juce
