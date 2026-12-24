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

#include <string_view>

namespace cowkit::juce {

  // "Natural" order: runs of digits compare as numbers ("track 2" before "track 10"; with a
  // leading zero they compare digit by digit), any run of whitespace counts as one separator,
  // letters and digits sort after other characters, and otherwise characters compare by code
  // point (case-insensitively unless is_case_sensitive). Character classes come from the C
  // library (iswspace, iswdigit, iswalnum, towupper), so the result follows the platform, as in
  // the JUCE String::compareNatural this replaces.
  // Returns < 0, 0 or > 0.
  int compareNatural(std::u32string_view a, std::u32string_view b, bool is_case_sensitive = false) noexcept;

} // namespace cowkit::juce
