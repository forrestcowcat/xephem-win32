/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_juce: things JUCE has and Qt does not, written from scratch. Class and function names
 * follow JUCE (Raw Material Software) so that ported code keeps its call sites; no JUCE code is used.
 * This file uses only the C++ standard library.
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

namespace cowkit::juce {

  // 0.35.0 (the standalone's MIDI devices and MidiMessageCollector): JUCE's Time, the one function used.
  class Time {
    public:
      // JUCE's getMillisecondCounterHiRes: milliseconds, with the fractions, of a clock that only goes forward
      // from an unspecified start (JUCE: Windows' performance counter, Linux's CLOCK_MONOTONIC, macOS's
      // mach_absolute_time). Here the standard library's steady clock, which is that same clock on each.
      static double getMillisecondCounterHiRes() noexcept;
  };

} // namespace cowkit::juce
