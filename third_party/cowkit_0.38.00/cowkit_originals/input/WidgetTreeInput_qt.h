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

#pragma once

// WidgetTreeInputQt (CowKit 0.8.0): passes a QWindow's input on to a widget tree that is never put
// on the screen. For windows that draw a QWidget interface themselves (on the GPU, through QRhi, or
// into a backing store) but keep QWidget for layout, hit-testing, focus and the components' own
// event handling -- as JUCE's OpenGLContext kept its components.
//
// The widget tree is shown with Qt::WA_DontShowOnScreen: Qt lays it out, finds the widget under the
// mouse (childAt) and keeps its focus as for a shown window, but puts nothing on the screen. The
// input goes to it the way Qt's own windows pass it to their widgets:
//  - mouse: the widget under the first button pressed gets every move and release until the last
//    button is released (Qt's implicit grab, and JUCE's rule), in its own coordinates; presses a
//    widget ignores go on to its parent and disabled widgets get none (Qt's own delivery does
//    that: the event is handed to it); moves without buttons only to widgets with mouse tracking.
//  - entering and leaving in Qt's order (Leave from the widget left out to the widget both are in,
//    then Enter from there in to the widget entered), with WA_UnderMouse; Leave for all when the
//    mouse leaves the window.
//  - the wheel to the widget under the mouse; keys to the focused widget; a press gives the focus
//    as Qt's ClickFocus does.
//  - when the window has the focus the widget tree is Qt's active window (hasFocus, FocusIn /
//    FocusOut and QApplication::focusWidget are true ones), set with Qt's private
//    QApplicationPrivate::setActiveWindow (the public QApplication::setActiveWindow is deprecated
//    since Qt 6.5); focusObject() is the focused widget, for the window's QWindow::focusObject (Qt's
//    input methods and shortcuts then talk to it).
//  - tooltips after the mouse rests for the style's wake-up delay (a move starts it again); the
//    cursor of the widget the mouse is over (of the pressed one while dragging); drag and drop to
//    the first widget that accepts drops.
// Not passed on: Qt's hover events (WA_Hover), touch and tablet events.
//
// Use: make it with the window and the widget tree; in the window's event(), give it every event
// first and return true when it says it took it; return focusObject() (when not null) from the
// window's focusObject(). The window's size is the window's business (the tree is not resized here).

#include <QObject>
#include <QPointF>
#include <QPointer>
#include <QTimer>

QT_FORWARD_DECLARE_CLASS(QDropEvent)
QT_FORWARD_DECLARE_CLASS(QEvent)
QT_FORWARD_DECLARE_CLASS(QKeyEvent)
QT_FORWARD_DECLARE_CLASS(QMouseEvent)
QT_FORWARD_DECLARE_CLASS(QWheelEvent)
QT_FORWARD_DECLARE_CLASS(QWidget)
QT_FORWARD_DECLARE_CLASS(QWindow)

namespace cowkit::originals {

class WidgetTreeInputQt : public QObject {
  public:
    WidgetTreeInputQt(QWindow* window, QWidget* content);
    ~WidgetTreeInputQt() override;

    // Input events (mouse, wheel, keys, Enter, Leave, drag and drop) are passed on; true for those.
    bool handleEvent(QEvent* event);
    // The focused widget of the tree, or null.
    QObject* focusObject() const;
    // 0.37.3: JUCE's OpenGLContext::setComponentPaintingEnabled. Off: Qt's own painting of the tree
    // (update() -> the backing store -> every widget's paintEvent) is not done -- for windows that draw
    // the widgets themselves (QWidget::render, as JUCE's OpenGL images): the tree is never on the screen,
    // so that painting is work nobody sees. Rendering a widget with QWidget::render still paints it.
    // On by default (as before 0.37.3).
    void setComponentPaintingEnabled(bool enabled);
    bool isComponentPaintingEnabled() const { return component_painting_; }

    QWidget* content() const { return content_; }
    QWidget* mouseDownWidget() const { return mouse_down_; }
    QWidget* hoveredWidget() const { return hovered_; }

    WidgetTreeInputQt(const WidgetTreeInputQt&) = delete;
    WidgetTreeInputQt& operator=(const WidgetTreeInputQt&) = delete;

  protected:
    bool eventFilter(QObject* watched, QEvent* event) override;

  private:
    QWidget* widgetAt(const QPointF& position) const;
    void forwardMouse(QMouseEvent* event);
    void forwardWheel(QWheelEvent* event);
    void forwardKey(QKeyEvent* event);
    void forwardDrag(QDropEvent* event);
    void dragLeave();
    void updateHover(QWidget* hovered, const QPointF& position);
    void leaveAll();
    void updateCursor();
    void setClickFocus(QWidget* clicked);
    void showToolTip();
    void hideToolTip();
    void focusWindowChanged(QWindow* focus_window);
    void focusWidgetChanged(QWidget* old_focus, QWidget* new_focus);

    QWindow* window_;
    QWidget* content_;
    QPointer<QWidget> mouse_down_;      // the widget the buttons were pressed on: it gets the drags
    QPointer<QWidget> hovered_;         // the widget under the mouse
    QPointer<QWidget> drag_target_;     // the widget a drag and drop is over
    bool component_painting_ = true;    // (0.37.3: setComponentPaintingEnabled)
    bool drag_accepted_ = false;        // whether it took the drag (DragEnter accepted)
    int cursor_shape_ = 0;              // (Qt::CursorShape) the cursor last set on the window
    QPointF last_mouse_position_;
    QTimer tool_tip_timer_;
};

} // namespace cowkit::originals
