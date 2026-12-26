/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_originals: Forrest Cowcat's own Qt interface parts. WidgetTreeInputQt was first written for
 * his Qt port of Vital (1.0.6.12, RhiWindow) as the port's own code (the original has nothing of
 * it: JUCE did this inside its OpenGLContext); no Vital or JUCE code is used.
 * Needs Qt 6 Widgets (and Qt's private QApplicationPrivate::setActiveWindow, Qt6::WidgetsPrivate).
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

#include "cowkit_originals/input/WidgetTreeInput_qt.h"

#include <QApplication>
#include <QCoreApplication>
#include <QCursor>
#include <QDropEvent>
#include <QEnterEvent>
#include <QHelpEvent>
#include <QGuiApplication>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QStyle>
#include <QToolTip>
#include <QWheelEvent>
#include <QWidget>
#include <QWindow>

// Qt's own: makes a widget the active window, as Qt does when one of its own windows gets the focus.
// The widget tree here is never on the screen, so Qt never does it by itself (see focusWindowChanged).
#include <private/qapplication_p.h>

#include <algorithm>
#include <cmath>
#include <vector>

namespace cowkit::originals {

namespace {
  QPointF toLocal(QWidget* content, QWidget* widget, const QPointF& position) {
    return widget == content ? position : widget->mapFrom(content, position);
  }

  QWidget* parentInTree(QWidget* content, QWidget* widget) {
    return widget == content ? nullptr : widget->parentWidget();
  }
} // namespace

WidgetTreeInputQt::WidgetTreeInputQt(QWindow* window, QWidget* content) :
    window_(window), content_(content) {
  // laid out, hit-tested and focused as if it were shown, but never put on the screen
  content_->setAttribute(Qt::WA_DontShowOnScreen);
  content_->setAttribute(Qt::WA_QuitOnClose, false);
  // (0.36.3: a top level without a frame, so its place and its inside are the same point: on Windows Qt gave
  // the never-shown tree a title bar and borders, and mapToGlobal inside it was that far from where the window
  // drawing it is -- Vital's rhi_window_check on Windows)
  if (content_->isWindow())
    content_->setWindowFlag(Qt::FramelessWindowHint, true);
  content_->show();

  cursor_shape_ = static_cast<int>(Qt::ArrowCursor);
  tool_tip_timer_.setSingleShot(true);
  tool_tip_timer_.setInterval(QApplication::style()->styleHint(QStyle::SH_ToolTip_WakeUpDelay));
  connect(&tool_tip_timer_, &QTimer::timeout, this, &WidgetTreeInputQt::showToolTip);
  connect(qGuiApp, &QGuiApplication::focusWindowChanged, this, &WidgetTreeInputQt::focusWindowChanged);
  connect(qApp, &QApplication::focusChanged, this, &WidgetTreeInputQt::focusWidgetChanged);
}

WidgetTreeInputQt::~WidgetTreeInputQt() {
  hideToolTip();
  if (QApplication::activeWindow() == content_)
    QApplicationPrivate::setActiveWindow(nullptr);
}

QObject* WidgetTreeInputQt::focusObject() const {
  return content_ ? content_->focusWidget() : nullptr;
}

void WidgetTreeInputQt::setComponentPaintingEnabled(bool enabled) {
  if (component_painting_ == enabled || content_ == nullptr)
    return;
  component_painting_ = enabled;
  // (Qt asks the tree's window to paint with UpdateRequest / UpdateLater: the window's backing store then
  // paints every dirty widget)
  if (enabled) {
    content_->window()->removeEventFilter(this);
    // (the requests eaten while it was off leave Qt thinking one is still on its way, and it asks no more:
    // one now paints what changed meanwhile)
    QCoreApplication::postEvent(content_->window(), new QEvent(QEvent::UpdateRequest), Qt::LowEventPriority);
    content_->update();
  }
  else {
    content_->window()->installEventFilter(this);
  }
}

bool WidgetTreeInputQt::eventFilter(QObject* watched, QEvent* event) {
  if (!component_painting_ && content_ && watched == content_->window() &&
      (event->type() == QEvent::UpdateRequest || event->type() == QEvent::UpdateLater))
    return true;
  return QObject::eventFilter(watched, event);
}

bool WidgetTreeInputQt::handleEvent(QEvent* event) {
  switch (event->type()) {
    case QEvent::MouseButtonPress:
    case QEvent::MouseButtonRelease:
    case QEvent::MouseButtonDblClick:
    case QEvent::MouseMove:
      forwardMouse(static_cast<QMouseEvent*>(event));
      return true;
    case QEvent::Wheel:
      forwardWheel(static_cast<QWheelEvent*>(event));
      return true;
    case QEvent::KeyPress:
    case QEvent::KeyRelease:
      forwardKey(static_cast<QKeyEvent*>(event));
      return true;
    case QEvent::Enter: {
      QPointF position = static_cast<QEnterEvent*>(event)->position();
      last_mouse_position_ = position;
      if (!mouse_down_)
        updateHover(widgetAt(position), position);
      updateCursor();
      return true;
    }
    case QEvent::Leave:
      if (!mouse_down_)
        leaveAll();
      return true;
    case QEvent::DragEnter:
    case QEvent::DragMove:
    case QEvent::Drop:
      forwardDrag(static_cast<QDropEvent*>(event));
      return true;
    case QEvent::DragLeave:
      dragLeave();
      return true;
    default:
      return false;
  }
}

QWidget* WidgetTreeInputQt::widgetAt(const QPointF& position) const {
  QPoint point(static_cast<int>(std::floor(position.x())), static_cast<int>(std::floor(position.y())));
  QWidget* widget = content_->childAt(point);
  return widget ? widget : content_;
}

void WidgetTreeInputQt::forwardMouse(QMouseEvent* event) {
  const QPointF position = event->position();
  last_mouse_position_ = position;
  const QEvent::Type type = event->type();
  QWidget* target = nullptr;

  if (type == QEvent::MouseButtonPress || type == QEvent::MouseButtonDblClick) {
    tool_tip_timer_.stop();
    hideToolTip();
    // the widget under the first button pressed gets everything until the last is released
    if (!mouse_down_)
      mouse_down_ = widgetAt(position);
    target = mouse_down_;
    if (type == QEvent::MouseButtonPress) {
      // (0.37.2: only when the window does not have the keyboard already. Asking again on every press made
      // Windows take the focus away and give it back -- Vital's menu, shown on the press, lost its focus that
      // way and closed at once, in FL Studio; Vial.exe hung on the first press.)
      if (QGuiApplication::focusWindow() != window_)
        window_->requestActivate();
      setClickFocus(target);
    }
  }
  else if (mouse_down_) {
    target = mouse_down_;
  }
  else {
    target = widgetAt(position);
    updateHover(target, position);
    if (type == QEvent::MouseMove) {
      if (QToolTip::isVisible())
        showToolTip();       // (one is showing: the next follows the mouse without waiting)
      else
        tool_tip_timer_.start();
    }
  }

  if (target) {
    QMouseEvent forwarded(type, toLocal(content_, target, position), position, event->globalPosition(),
                          event->button(), event->buttons(), event->modifiers(), event->pointingDevice());
    forwarded.setTimestamp(event->timestamp());
    QCoreApplication::sendEvent(target, &forwarded);
    event->setAccepted(forwarded.isAccepted());
  }

  if (type == QEvent::MouseButtonRelease && event->buttons() == Qt::NoButton) {
    mouse_down_ = nullptr;
    if (QRectF(QPointF(0, 0), window_->size()).contains(position))
      updateHover(widgetAt(position), position);
    else
      leaveAll();
  }
  updateCursor();
}

void WidgetTreeInputQt::forwardWheel(QWheelEvent* event) {
  tool_tip_timer_.stop();
  hideToolTip();
  const QPointF position = event->position();
  QWidget* target = widgetAt(position);
  QWheelEvent forwarded(toLocal(content_, target, position), event->globalPosition(), event->pixelDelta(),
                        event->angleDelta(), event->buttons(), event->modifiers(), event->phase(),
                        event->inverted(), event->source(), event->pointingDevice());
  forwarded.setTimestamp(event->timestamp());
  QCoreApplication::sendEvent(target, &forwarded);
  event->setAccepted(forwarded.isAccepted());
}

void WidgetTreeInputQt::forwardKey(QKeyEvent* event) {
  if (event->type() == QEvent::KeyPress) {
    tool_tip_timer_.stop();
    hideToolTip();
  }
  QWidget* target = content_->focusWidget();
  if (target == nullptr)
    target = content_;
  QKeyEvent forwarded(event->type(), event->key(), event->modifiers(), event->nativeScanCode(),
                      event->nativeVirtualKey(), event->nativeModifiers(), event->text(), event->isAutoRepeat(),
                      static_cast<quint16>(event->count()), event->device());
  forwarded.setTimestamp(event->timestamp());
  QCoreApplication::sendEvent(target, &forwarded);
  event->setAccepted(forwarded.isAccepted());
}

void WidgetTreeInputQt::forwardDrag(QDropEvent* event) {
  const QPointF position = event->position();
  QWidget* widget = widgetAt(position);
  while (widget && !(widget->acceptDrops() && widget->isEnabled()))
    widget = parentInTree(content_, widget);

  if (event->type() == QEvent::Drop) {
    if (drag_target_ && drag_accepted_) {
      QDropEvent drop(toLocal(content_, drag_target_, position), event->possibleActions(), event->mimeData(),
                      event->buttons(), event->modifiers());
      QCoreApplication::sendEvent(drag_target_, &drop);
      event->setDropAction(drop.dropAction());
      event->setAccepted(drop.isAccepted());
    }
    else {
      event->ignore();
    }
    drag_target_ = nullptr;
    drag_accepted_ = false;
    return;
  }

  if (widget != drag_target_) {
    dragLeave();
    drag_target_ = widget;
    if (widget) {
      QDragEnterEvent enter(toLocal(content_, widget, position), event->possibleActions(), event->mimeData(),
                            event->buttons(), event->modifiers());
      QCoreApplication::sendEvent(widget, &enter);
      drag_accepted_ = enter.isAccepted();
      event->setDropAction(enter.dropAction());
      event->setAccepted(drag_accepted_);
    }
    else {
      event->ignore();
    }
    return;
  }

  // (Qt: a widget that did not take the drag when it came in gets no moves)
  if (drag_target_ && drag_accepted_) {
    QDragMoveEvent move(toLocal(content_, drag_target_, position), event->possibleActions(), event->mimeData(),
                        event->buttons(), event->modifiers());
    QCoreApplication::sendEvent(drag_target_, &move);
    event->setDropAction(move.dropAction());
    event->setAccepted(move.isAccepted());
  }
  else {
    event->ignore();
  }
}

void WidgetTreeInputQt::dragLeave() {
  if (drag_target_ && drag_accepted_) {
    QDragLeaveEvent leave;
    QCoreApplication::sendEvent(drag_target_, &leave);
  }
  drag_target_ = nullptr;
  drag_accepted_ = false;
}

// Qt's rule for entering and leaving: the widgets from the one left up to (not including) the one
// both are in get Leave, then the widgets from there down to the one entered get Enter.
void WidgetTreeInputQt::updateHover(QWidget* hovered, const QPointF& position) {
  if (hovered == hovered_)
    return;

  std::vector<QWidget*> entered;
  for (QWidget* widget = hovered; widget; widget = parentInTree(content_, widget))
    entered.push_back(widget);

  QWidget* common = nullptr;
  for (QWidget* widget = hovered_; widget; widget = parentInTree(content_, widget)) {
    if (std::find(entered.begin(), entered.end(), widget) != entered.end()) {
      common = widget;
      break;
    }
    widget->setAttribute(Qt::WA_UnderMouse, false);
    QEvent leave(QEvent::Leave);
    QCoreApplication::sendEvent(widget, &leave);
  }

  const QPointF global = window_->mapToGlobal(position);
  for (auto i = entered.rbegin(); i != entered.rend(); ++i) {
    QWidget* widget = *i;
    if (common && (widget == common || widget->isAncestorOf(common)))
      continue;
    widget->setAttribute(Qt::WA_UnderMouse, true);
    QEnterEvent enter(toLocal(content_, widget, position), position, global);
    QCoreApplication::sendEvent(widget, &enter);
  }
  hovered_ = hovered;
}

void WidgetTreeInputQt::leaveAll() {
  tool_tip_timer_.stop();
  hideToolTip();
  for (QWidget* widget = hovered_; widget; widget = parentInTree(content_, widget)) {
    widget->setAttribute(Qt::WA_UnderMouse, false);
    QEvent leave(QEvent::Leave);
    QCoreApplication::sendEvent(widget, &leave);
  }
  hovered_ = nullptr;
}

// The cursor of the widget that has the mouse (QWidget::cursor: its own, or its parent's).
void WidgetTreeInputQt::updateCursor() {
  QWidget* widget = mouse_down_ ? mouse_down_.data() : hovered_.data();
  QCursor cursor = widget ? widget->cursor() : QCursor(Qt::ArrowCursor);
  if (static_cast<int>(cursor.shape()) != cursor_shape_ || cursor.shape() == Qt::BitmapCursor) {
    cursor_shape_ = static_cast<int>(cursor.shape());
    window_->setCursor(cursor);
  }
}

// Qt's ClickFocus: the first widget up from the one clicked that takes the focus by clicking.
void WidgetTreeInputQt::setClickFocus(QWidget* clicked) {
  for (QWidget* widget = clicked; widget; widget = parentInTree(content_, widget)) {
    if (widget->isEnabled() && (widget->focusPolicy() & Qt::ClickFocus) == Qt::ClickFocus) {
      widget->setFocus(Qt::MouseFocusReason);
      return;
    }
  }
}

void WidgetTreeInputQt::showToolTip() {
  QWidget* widget = hovered_;
  if (widget == nullptr || mouse_down_)
    return;
  const QPointF global = window_->mapToGlobal(last_mouse_position_);
  QHelpEvent help(QEvent::ToolTip, toLocal(content_, widget, last_mouse_position_).toPoint(), global.toPoint());
  QCoreApplication::sendEvent(widget, &help);
}

void WidgetTreeInputQt::hideToolTip() {
  if (QToolTip::isVisible())
    QToolTip::hideText();
}

// When the window gets the focus, the widget tree becomes Qt's active window. (Qt has already made a
// window that is not one of its widget windows no active window by the time this is told.)
void WidgetTreeInputQt::focusWindowChanged(QWindow* focus_window) {
  if (focus_window == window_ && QApplication::activeWindow() != content_)
    QApplicationPrivate::setActiveWindow(content_);
}

void WidgetTreeInputQt::focusWidgetChanged(QWidget* old_focus, QWidget* new_focus) {
  (void)old_focus;
  if (new_focus && (new_focus == content_ || content_->isAncestorOf(new_focus)))
    emit window_->focusObjectChanged(new_focus);     // (Qt's input methods follow the focused widget)
}

} // namespace cowkit::originals
