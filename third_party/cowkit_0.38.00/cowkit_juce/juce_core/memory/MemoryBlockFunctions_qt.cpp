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

#include <cowkit_juce/juce_core/memory/MemoryBlockFunctions_qt.h>

#include <cstdint>

namespace cowkit::juce {

  QByteArray loadFromHexString(QStringView hex) {
    QByteArray result;
    result.reserve(hex.size() / 2);

    // (JUCE reads characters; a pair of UTF-16 surrogates is one character there, never a digit and
    // never NUL, so going through the UTF-16 units one by one skips them the same way)
    qsizetype index = 0;
    for (;;) {
      std::uint32_t byte = 0;

      for (int half = 0; half < 2; ++half) {
        byte <<= 4;

        for (;;) {
          char16_t c = index < hex.size() ? hex[index].unicode() : 0;
          ++index;

          if (c >= '0' && c <= '9') { byte |= static_cast<std::uint32_t>(c - '0'); break; }
          if (c >= 'a' && c <= 'z') { byte |= static_cast<std::uint32_t>(c - ('a' - 10)); break; }
          if (c >= 'A' && c <= 'Z') { byte |= static_cast<std::uint32_t>(c - ('A' - 10)); break; }

          if (c == 0)
            return result;
        }
      }

      result.append(static_cast<char>(byte & 0xff));
    }
  }

} // namespace cowkit::juce
