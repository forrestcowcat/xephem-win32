/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_juce: things JUCE has and Qt does not, written from scratch. Class and function names
 * follow JUCE (Raw Material Software) so that ported code keeps its call sites; no JUCE code is used.
 * This file (_qt) needs Qt's own types: Qt 6 (Core, Widgets).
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

#include "cowkit_juce/juce_gui_basics/keyboard/ModifierKeys_qt.h"

#include <QWidget>

namespace cowkit::juce {

  // 0.35.0 (the standalone's computer keyboard): JUCE's KeyPress, the part used -- a key code with modifiers and
  // the character typed, and isKeyCurrentlyDown.
  // isKeyCurrentlyDown (key code: a character, as JUCE's -- 'a', ';', spaceKey):
  // - Windows: as JUCE's, GetAsyncKeyState of the virtual key (a-z as A-Z; , + - . ; : / ? [ ] as their OEM keys;
  //   anything else as the number it is -- so '\'' asks for virtual key 0x27, as JUCE's does).
  // - elsewhere: JUCE keeps the keys its windows saw go down and up; here the same from the Qt application's key
  //   events (every one, before it reaches its widget), by Qt's key (Qt::Key_A for 'a' and 'A'); the keys are
  //   forgotten when the application stops being the active one.
  class KeyPress {
    public:
      static const int spaceKey;

      KeyPress() = default;
      KeyPress(int key_code, ModifierKeys modifiers = {}, int text_character = 0) :
          key_code_(key_code), modifiers_(modifiers), text_character_(text_character) { }

      int getKeyCode() const noexcept { return key_code_; }
      ModifierKeys getModifiers() const noexcept { return modifiers_; }
      int getTextCharacter() const noexcept { return text_character_; }

      static bool isKeyCurrentlyDown(int key_code);

    private:
      int key_code_ = 0;
      ModifierKeys modifiers_;
      int text_character_ = 0;
  };

  // 0.35.0: JUCE's KeyListener. A component hands its key events to its listeners (Qt: its keyPressEvent /
  // keyReleaseEvent, which a child that did not take the key passes up): keyPressed for a key going down,
  // keyStateChanged for any key going down or up. True means used.
  class KeyListener {
    public:
      virtual ~KeyListener() = default;
      virtual bool keyPressed(const KeyPress& key, QWidget* origin) = 0;
      virtual bool keyStateChanged(bool is_key_down, QWidget* origin) { (void)is_key_down; (void)origin; return false; }
  };

} // namespace cowkit::juce
