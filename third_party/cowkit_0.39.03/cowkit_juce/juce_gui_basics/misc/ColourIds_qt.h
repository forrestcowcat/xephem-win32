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

// JUCE's PopupMenu, ListBox and TextEditor colour IDs (CowKit 0.36.0): only the IDs, JUCE's numbers. CowKit has
// none of the three widgets -- the menus are Qt's (QMenu; a ComboBox's list is QComboBox's), Vital's text
// fields are Qt's QLineEdit, and the two lists of AudioDeviceSelectorComponent are QListWidgets of its own --
// but those read their colours under these IDs, and a program sets them (Vital's About page does).

namespace cowkit::juce {

  struct PopupMenu {
    enum ColourIds {
      backgroundColourId = 0x1000700,
      textColourId = 0x1000600,
      headerTextColourId = 0x1000601,
      highlightedBackgroundColourId = 0x1000900,
      highlightedTextColourId = 0x1000800
    };
  };

  struct ListBox {
    enum ColourIds {
      backgroundColourId = 0x1002800,
      outlineColourId = 0x1002810,
      textColourId = 0x1002820
    };
  };

  struct TextEditor {
    enum ColourIds {
      backgroundColourId = 0x1000200,
      textColourId = 0x1000201,
      highlightColourId = 0x1000202,
      highlightedTextColourId = 0x1000203,
      outlineColourId = 0x1000205,
      focusedOutlineColourId = 0x1000206,
      shadowColourId = 0x1000207
    };
  };

} // namespace cowkit::juce
