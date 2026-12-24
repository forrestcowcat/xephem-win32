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

// JUCE's BubbleComponent (CowKit 0.14.0): only its names -- where a bubble goes beside the thing it
// points at, and its two colour IDs, JUCE's numbers -- which Vital uses for its own popup (Vital draws
// its bubbles itself and never makes a JUCE BubbleComponent). The bubble component itself is not here.

namespace cowkit::juce {

  struct BubbleComponent {
    enum BubblePlacement {
      above = 1,
      below = 2,
      left = 4,
      right = 8
    };

    enum ColourIds {
      backgroundColourId = 0x1000af0,
      outlineColourId = 0x1000af1
    };
  };

} // namespace cowkit::juce
