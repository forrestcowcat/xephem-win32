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

#include "cowkit_juce/juce_core/text/NaturalStringCompare.h"

#include <cstddef>
#include <cwctype>

namespace cowkit::juce {

  namespace {
    // Reads the string like a null-terminated one: past the end it gives 0.
    class Cursor {
      public:
        explicit Cursor(std::u32string_view text) noexcept : text_(text) { }
        char32_t peek() const noexcept { return position_ < text_.size() ? text_[position_] : 0; }
        char32_t next() noexcept {
          char32_t c = peek();
          ++position_;
          return c;
        }
        bool atEnd() const noexcept { return peek() == 0; }

      private:
        std::u32string_view text_;
        std::size_t position_ = 0;
    };

    // The cast to wint_t matches what JUCE does (on Windows wint_t is 16 bits).
    bool isSpace(char32_t c) noexcept { return std::iswspace(static_cast<std::wint_t>(c)) != 0; }
    bool isDigit(char32_t c) noexcept { return std::iswdigit(static_cast<std::wint_t>(c)) != 0; }
    bool isAlphaNumeric(char32_t c) noexcept { return std::iswalnum(static_cast<std::wint_t>(c)) != 0; }
    char32_t upper(char32_t c) noexcept { return static_cast<char32_t>(std::towupper(static_cast<std::wint_t>(c))); }

    // Numbers without leading zeros: the longer run of digits is bigger; same length, the first
    // differing digit decides.
    int compareNumbersByLength(Cursor a, Cursor b) noexcept {
      int first_difference = 0;
      for (;;) {
        char32_t ca = a.next();
        char32_t cb = b.next();
        bool digit_a = isDigit(ca);
        bool digit_b = isDigit(cb);
        if (!digit_a && !digit_b)
          return first_difference;
        if (!digit_a)
          return -1;
        if (!digit_b)
          return 1;
        if (first_difference == 0 && ca != cb)
          first_difference = ca < cb ? -1 : 1;
      }
    }

    // Numbers with a leading zero: digit by digit, like decimals.
    int compareNumbersByDigits(Cursor a, Cursor b) noexcept {
      for (;;) {
        char32_t ca = a.next();
        char32_t cb = b.next();
        bool digit_a = isDigit(ca);
        bool digit_b = isDigit(cb);
        if (!digit_a && !digit_b)
          return 0;
        if (!digit_a)
          return -1;
        if (!digit_b)
          return 1;
        if (ca != cb)
          return ca < cb ? -1 : 1;
      }
    }
  } // namespace

  int compareNatural(std::u32string_view a, std::u32string_view b, bool is_case_sensitive) noexcept {
    Cursor s1(a);
    Cursor s2(b);
    bool first = true;

    for (;;) {
      bool space1 = isSpace(s1.peek());
      bool space2 = isSpace(s2.peek());

      if (!first && space1 != space2) {
        if (s1.atEnd())
          return -1;
        if (s2.atEnd())
          return 1;
        return space2 ? 1 : -1;
      }
      first = false;

      while (isSpace(s1.peek()))
        s1.next();
      while (isSpace(s2.peek()))
        s2.next();

      if (isDigit(s1.peek()) && isDigit(s2.peek())) {
        int result = (s1.peek() == U'0' || s2.peek() == U'0') ? compareNumbersByDigits(s1, s2)
                                                               : compareNumbersByLength(s1, s2);
        if (result != 0)
          return result;
      }

      char32_t c1 = s1.next();
      char32_t c2 = s2.next();
      if (c1 != c2 && !is_case_sensitive) {
        c1 = upper(c1);
        c2 = upper(c2);
      }

      if (c1 == c2) {
        if (c1 == 0)
          return 0;
        continue;
      }

      bool alpha1 = isAlphaNumeric(c1);
      bool alpha2 = isAlphaNumeric(c2);
      if (alpha2 && !alpha1)
        return -1;
      if (alpha1 && !alpha2)
        return 1;
      return c1 < c2 ? -1 : 1;
    }
  }

} // namespace cowkit::juce
