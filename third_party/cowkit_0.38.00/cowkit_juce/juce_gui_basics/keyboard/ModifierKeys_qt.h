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

// JUCE's ModifierKeys (CowKit 0.12.0): the keys (shift, ctrl, alt, command) and the mouse buttons
// held down, in one value, with JUCE's flags and names, so that code testing e.mods (isPopupMenu,
// isCommandDown, ...) keeps its tests. Qt keeps the two apart (Qt::KeyboardModifiers,
// Qt::MouseButtons); fromQt puts them together.
//
// As JUCE: "command" is ctrl on Windows and Linux and the cmd key on the Mac; a popup-menu click is
// a right click, and on the Mac also a click with ctrl held. Qt on the Mac calls the cmd key
// Qt::ControlModifier and ctrl Qt::MetaModifier; fromQt takes that into account. On Windows and
// Linux Qt's MetaModifier (the Windows key) is not one of JUCE's modifiers and is left out.
//
// JUCE's mouseUp gets the buttons as they were before the release (the released one still down);
// fromMouseEvent does the same for a QMouseEvent of type MouseButtonRelease.

#include <QtGlobal>
#include <Qt>

QT_FORWARD_DECLARE_CLASS(QMouseEvent)

namespace cowkit::juce {

  class ModifierKeys {
    public:
      enum Flags {
        noModifiers = 0,
        shiftModifier = 1,
        ctrlModifier = 2,
        altModifier = 4,
        leftButtonModifier = 16,
        rightButtonModifier = 32,
        middleButtonModifier = 64,
#if defined(Q_OS_MACOS) || defined(Q_OS_IOS)
        commandModifier = 8,
        popupMenuClickModifier = rightButtonModifier | ctrlModifier,
#else
        commandModifier = ctrlModifier,
        popupMenuClickModifier = rightButtonModifier,
#endif
        allKeyboardModifiers = shiftModifier | ctrlModifier | altModifier | commandModifier,
        allMouseButtonModifiers = leftButtonModifier | rightButtonModifier | middleButtonModifier,
        ctrlAltCommandModifiers = ctrlModifier | altModifier | commandModifier
      };

      ModifierKeys() = default;
      ModifierKeys(int flags) noexcept : flags_(flags) { }

      static ModifierKeys fromQt(Qt::KeyboardModifiers keys, Qt::MouseButtons buttons) noexcept;
      // The event's keys and buttons; for a release, with the released button (JUCE's mouseUp).
      static ModifierKeys fromMouseEvent(const QMouseEvent* event);

      bool isCommandDown() const noexcept { return testFlags(commandModifier); }
      bool isPopupMenu() const noexcept { return testFlags(popupMenuClickModifier); }
      bool isLeftButtonDown() const noexcept { return testFlags(leftButtonModifier); }
      bool isRightButtonDown() const noexcept { return testFlags(rightButtonModifier); }
      bool isMiddleButtonDown() const noexcept { return testFlags(middleButtonModifier); }
      bool isAnyMouseButtonDown() const noexcept { return testFlags(allMouseButtonModifiers); }
      bool isAnyModifierKeyDown() const noexcept {
        return testFlags(shiftModifier | ctrlModifier | altModifier | commandModifier);
      }
      bool isShiftDown() const noexcept { return testFlags(shiftModifier); }
      bool isCtrlDown() const noexcept { return testFlags(ctrlModifier); }
      bool isAltDown() const noexcept { return testFlags(altModifier); }

      ModifierKeys withOnlyMouseButtons() const noexcept { return ModifierKeys(flags_ & allMouseButtonModifiers); }
      ModifierKeys withoutMouseButtons() const noexcept { return ModifierKeys(flags_ & ~allMouseButtonModifiers); }
      ModifierKeys withoutFlags(int raw_flags_to_clear) const noexcept { return ModifierKeys(flags_ & ~raw_flags_to_clear); }
      ModifierKeys withFlags(int raw_flags_to_set) const noexcept { return ModifierKeys(flags_ | raw_flags_to_set); }
      bool operator==(const ModifierKeys other) const noexcept { return flags_ == other.flags_; }
      bool operator!=(const ModifierKeys other) const noexcept { return flags_ != other.flags_; }
      int getRawFlags() const noexcept { return flags_; }
      bool testFlags(int flags_to_test) const noexcept { return (flags_ & flags_to_test) != 0; }
      int getNumMouseButtonsDown() const noexcept;

      // JUCE's ModifierKeys::currentModifiers: the keys and buttons as the last input event left
      // them (QGuiApplication::keyboardModifiers and mouseButtons).
      static ModifierKeys getCurrentModifiers();
      // JUCE's ModifierKeys::getCurrentModifiersRealtime (0.30.0, requested by Forrest Cowcat: Vital's preset
      // menu opens its other menu when Alt is held, and its computer keyboard reads the keys): the keys as
      // they are now, asked of the system (QGuiApplication::queryKeyboardModifiers; JUCE: X11's
      // XQueryPointer, Windows' GetKeyState). The mouse buttons: Windows as JUCE (GetAsyncKeyState);
      // elsewhere as the last input event left them (QGuiApplication::mouseButtons -- Qt cannot ask X11 or
      // Wayland for them; JUCE asks X11).
      static ModifierKeys getCurrentModifiersRealtime();

    private:
      int flags_ = 0;
  };

} // namespace cowkit::juce
