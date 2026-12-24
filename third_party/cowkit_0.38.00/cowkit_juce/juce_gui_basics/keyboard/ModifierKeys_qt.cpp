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

#include <cowkit_juce/juce_gui_basics/keyboard/ModifierKeys_qt.h>

#include <QGuiApplication>
#include <QMouseEvent>

#if defined(_WIN32)
  // (0.32.1: windows.h's min / max macros break std::min / std::max and numeric_limits<>::max; MSVC found it,
  // Vital 1.0.6.63 on Windows)
  #ifndef NOMINMAX
    #define NOMINMAX
  #endif
  #include <windows.h>
#endif

namespace cowkit::juce {

  ModifierKeys ModifierKeys::fromQt(Qt::KeyboardModifiers keys, Qt::MouseButtons buttons) noexcept {
    int flags = 0;
    if (keys & Qt::ShiftModifier)
      flags |= shiftModifier;
    if (keys & Qt::AltModifier)
      flags |= altModifier;
#if defined(Q_OS_MACOS) || defined(Q_OS_IOS)
    // (Qt's ControlModifier is the cmd key here, MetaModifier the ctrl key)
    if (keys & Qt::ControlModifier)
      flags |= commandModifier;
    if (keys & Qt::MetaModifier)
      flags |= ctrlModifier;
#else
    if (keys & Qt::ControlModifier)
      flags |= ctrlModifier;
#endif
    if (buttons & Qt::LeftButton)
      flags |= leftButtonModifier;
    if (buttons & Qt::RightButton)
      flags |= rightButtonModifier;
    if (buttons & Qt::MiddleButton)
      flags |= middleButtonModifier;
    return ModifierKeys(flags);
  }

  ModifierKeys ModifierKeys::fromMouseEvent(const QMouseEvent* event) {
    Qt::MouseButtons buttons = event->buttons();
    if (event->type() == QEvent::MouseButtonRelease)
      buttons |= event->button();
    return fromQt(event->modifiers(), buttons);
  }

  int ModifierKeys::getNumMouseButtonsDown() const noexcept {
    int num = 0;
    if (isLeftButtonDown())
      ++num;
    if (isRightButtonDown())
      ++num;
    if (isMiddleButtonDown())
      ++num;
    return num;
  }

  ModifierKeys ModifierKeys::getCurrentModifiers() {
    return fromQt(QGuiApplication::keyboardModifiers(), QGuiApplication::mouseButtons());
  }

  ModifierKeys ModifierKeys::getCurrentModifiersRealtime() {
    Qt::MouseButtons buttons = QGuiApplication::mouseButtons();
#if defined(_WIN32)
    buttons = Qt::NoButton;
    if (GetAsyncKeyState(VK_LBUTTON) & 0x8000)
      buttons |= Qt::LeftButton;
    if (GetAsyncKeyState(VK_RBUTTON) & 0x8000)
      buttons |= Qt::RightButton;
    if (GetAsyncKeyState(VK_MBUTTON) & 0x8000)
      buttons |= Qt::MiddleButton;
#endif
    return fromQt(QGuiApplication::queryKeyboardModifiers(), buttons);
  }

} // namespace cowkit::juce
