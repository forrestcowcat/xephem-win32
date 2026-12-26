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

#include <cowkit_juce/juce_core/text/StringFunctions_qt.h>

#include <clocale>
#include <cstdint>
#include <cstdlib>
#include <limits>
#include <locale>
#include <sstream>
#include <string>
#include <type_traits>

#if defined(_WIN32)
#include <locale.h>
#else
#include <locale.h>
#if defined(__APPLE__)
#include <xlocale.h>
#endif
#endif

namespace cowkit::juce {

  QString stringFromDouble(double number, int decimal_places) {
    std::ostringstream stream;
    stream.imbue(std::locale::classic());
    if (decimal_places > 0) {
      stream.setf(std::ios_base::fixed);
      stream.precision(static_cast<std::streamsize>(decimal_places));
    }
    stream << number;
    // (JUCE writes into a 48-character buffer: what does not fit is cut off -- only for numbers of
    // more than about 40 digits in fixed form)
    std::string text = stream.str();
    constexpr size_t kCharsNeededForDouble = 48;
    if (text.size() > kCharsNeededForDouble)
      text.resize(kCharsNeededForDouble);
    return QString::fromStdString(text);
  }

  namespace {
    double strtodInCLocale(const char* text) {
#if defined(_WIN32)
      static _locale_t locale = _create_locale(LC_ALL, "C");
      return _strtod_l(text, nullptr, locale);
#else
      static locale_t locale = newlocale(LC_ALL_MASK, "C", nullptr);
      return strtod_l(text, nullptr, locale);
#endif
    }

    bool isDigit(QChar c) { return c >= QLatin1Char('0') && c <= QLatin1Char('9'); }
    QChar at(const QString& text, int i) { return i < text.size() ? text[i] : QChar(); }
    bool is(QChar c, char lower) { return c == QLatin1Char(lower) || c == QChar(QLatin1Char(lower)).toUpper(); }
  }

  double getDoubleValue(const QString& text) {
    constexpr int kMaxSignificantDigits = 17 + 1;
    std::string buffer;
    int i = 0;
    // (0.35.0: JUCE's white space in the C locale, space and 9-13; up to 0.34.0 Qt's, which also took the
    // no-break and other Unicode spaces -- JUCE's reads 0 from " 5" with U+00A0 in front)
    while (i < text.size() && (text[i] == QLatin1Char(' ') || (text[i].unicode() >= 9 && text[i].unicode() <= 13)))
      ++i;

    QChar c = at(text, i);
    if (c == QLatin1Char('-')) {
      buffer += '-';
      c = at(text, ++i);
    }
    else if (c == QLatin1Char('+')) {
      c = at(text, ++i);
    }

    // (0.14.2: under GCC's -ffast-math -- Vital is built with it -- infinity came out as the largest finite
    // number, even made from its bits; CMakeLists.txt builds this file with -fno-finite-math-only)
    if (is(c, 'n') && is(at(text, i + 1), 'a') && is(at(text, i + 2), 'n'))
      return std::numeric_limits<double>::quiet_NaN();
    if (is(c, 'i') && is(at(text, i + 1), 'n') && is(at(text, i + 2), 'f'))
      return std::numeric_limits<double>::infinity();

    int num_sig_figs = 0;
    bool decimal_point_found = false;
    int extra_exponent = 0;
    for (;;) {
      QChar ch = at(text, i);
      if (isDigit(ch)) {
        int digit = ch.unicode() - '0';
        ++i;
        if (decimal_point_found) {
          if (num_sig_figs >= kMaxSignificantDigits)
            continue;
        }
        else {
          if (num_sig_figs >= kMaxSignificantDigits) {
            ++extra_exponent;
            continue;
          }
          if (num_sig_figs == 0 && digit == 0)
            continue;
        }
        buffer += static_cast<char>('0' + digit);
        num_sig_figs++;
      }
      else if (!decimal_point_found && ch == QLatin1Char('.')) {
        ++i;
        buffer += '.';
        decimal_point_found = true;
      }
      else
        break;
    }

    auto write_exponent_digits = [&buffer](int exponent) {
      int divisor = 100;
      while (divisor > 1) {
        int digit = exponent / divisor;
        buffer += static_cast<char>('0' + digit);
        exponent -= digit * divisor;
        divisor /= 10;
      }
      buffer += static_cast<char>('0' + exponent);
    };

    c = at(text, i);
    if ((c == QLatin1Char('e') || c == QLatin1Char('E')) && num_sig_figs > 0) {
      buffer += 'e';
      bool positive = true;
      QChar sign = at(text, ++i);
      if (sign == QLatin1Char('-')) {
        positive = false;
        ++i;
      }
      else if (sign == QLatin1Char('+'))
        ++i;

      int exponent = 0;
      while (isDigit(at(text, i))) {
        int digit = at(text, i).unicode() - '0';
        ++i;
        if (digit != 0 || exponent != 0)
          exponent = exponent * 10 + digit;
      }
      exponent = extra_exponent + (positive ? exponent : -exponent);
      if (exponent < 0)
        buffer += '-';
      exponent = std::abs(exponent);
      if (exponent > std::numeric_limits<double>::max_exponent10)
        return std::numeric_limits<double>::quiet_NaN();
      write_exponent_digits(exponent);
    }
    else if (extra_exponent > 0) {
      buffer += 'e';
      write_exponent_digits(extra_exponent);
    }

    return strtodInCLocale(buffer.c_str());
  }

  QString toLowerCase(const QString& text) {
    QString result = text;
    for (QChar& c : result) {
      if (c >= QLatin1Char('A') && c <= QLatin1Char('Z'))
        c = QChar(c.unicode() + ('a' - 'A'));
    }
    return result;
  }

  QString toUpperCase(const QString& text) {
    QString result = text;
    for (QChar& c : result) {
      if (c >= QLatin1Char('a') && c <= QLatin1Char('z'))
        c = QChar(c.unicode() - ('a' - 'A'));
    }
    return result;
  }

  QString trim(const QString& text) {
    auto is_white = [](QChar character) {
      return character == QLatin1Char(' ') || (character.unicode() >= 9 && character.unicode() <= 13);
    };
    qsizetype start = 0;
    qsizetype end = text.size();
    while (start < end && is_white(text[start]))
      ++start;
    while (end > start && is_white(text[end - 1]))
      --end;
    return text.mid(start, end - start);
  }

  namespace {
    // (JUCE's CharPointer_UTF8::getAndAdvance: the lead byte's high bits give up to three more bytes;
    // a byte that is not a continuation ends the character early and is not used)
    std::uint32_t readUtf8Character(const unsigned char*& data, const unsigned char* end) {
      std::uint32_t n = *data++;
      if (n < 0x80)
        return n;

      std::uint32_t mask = 0x7f;
      std::uint32_t bit = 0x40;
      int num_extra_values = 0;
      while ((n & bit) != 0 && bit > 0x8) {
        mask >>= 1;
        ++num_extra_values;
        bit >>= 1;
      }

      n &= mask;
      while (--num_extra_values >= 0) {
        if (data >= end)
          break;
        std::uint32_t next_byte = *data;
        if ((next_byte & 0xc0) != 0x80)
          break;
        ++data;
        n <<= 6;
        n |= (next_byte & 0x3f);
      }
      return n;
    }

    // (JUCE's CharPointer_UTF8::isValidString: stops at a 0 byte; lead bytes of up to four more bytes,
    // the sequence's continuation bytes there and complete, and a sequence of three more bytes no more
    // than U+10FFFF. Over-long forms and surrogates pass.)
    bool isValidUtf8(const unsigned char* data, int max_bytes_to_read) {
      const unsigned char* end = data + max_bytes_to_read;
      while (--max_bytes_to_read >= 0 && *data != 0) {
        unsigned char byte = *data++;

        if (byte >= 0x80) {
          int bit = 0x40;
          int num_extra_values = 0;

          while ((byte & bit) != 0) {
            if (bit < 8)
              return false;

            ++num_extra_values;
            bit >>= 1;

            if (bit == 8) {
              if (num_extra_values > max_bytes_to_read)
                return false;
              const unsigned char* lead = data - 1;
              if (readUtf8Character(lead, end) > 0x10ffff)
                return false;
            }
          }

          if (num_extra_values == 0)
            return false;

          max_bytes_to_read -= num_extra_values;
          if (max_bytes_to_read < 0)
            return false;

          while (--num_extra_values >= 0) {
            if ((*data++ & 0xc0) != 0x80)
              return false;
          }
        }
      }

      return true;
    }

    // a JUCE character into the QString: below U+10000 one unit (a surrogate too, as JUCE keeps it), up to
    // U+10FFFF a surrogate pair; above that (JUCE's decoder can give up to 0x7FFFFFFF from bytes it has
    // not checked) U+FFFD, there is no such character in a QString
    void appendCharacter(QString& text, std::uint32_t character) {
      if (character > 0x10ffff)
        text.append(QChar(0xfffd));
      else if (character >= 0x10000) {
        character -= 0x10000;
        text.append(QChar(static_cast<char16_t>(0xd800 + (character >> 10))));
        text.append(QChar(static_cast<char16_t>(0xdc00 + (character & 0x3ff))));
      }
      else
        text.append(QChar(static_cast<char16_t>(character)));
    }

    // (JUCE's CharacterFunctions::getUnicodeCharFromWindows1252Codepage, its table as it is)
    std::uint32_t windows1252Character(unsigned char c) {
      if (c < 0x80 || c >= 0xa0)
        return c;

      static const std::uint16_t kLookup[] = { 0x20AC, 0x0007, 0x201A, 0x0192, 0x201E, 0x2026, 0x2020, 0x2021,
                                               0x02C6, 0x2030, 0x0160, 0x2039, 0x0152, 0x0007, 0x017D, 0x0007,
                                               0x0007, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2013, 0x2014,
                                               0x02DC, 0x2122, 0x0161, 0x203A, 0x0153, 0x0007, 0x017E, 0x0178 };
      return kLookup[c - 0x80];
    }

    // (JUCE's String (CharPointer_UTF8 start, CharPointer_UTF8 end) keeps the bytes as they are; what
    // JUCE then reads from them, character by character up to a 0 byte, is what goes into the QString --
    // a 0 an over-long form decodes to is a character there, and the text goes on after it)
    QString decodeUtf8(const unsigned char* start, const unsigned char* end) {
      QString result;
      const unsigned char* position = start;
      while (position < end && *position != 0)
        appendCharacter(result, readUtf8Character(position, end));
      return result;
    }
  } // namespace

  QString fromUTF8(const QByteArray& data) {
    const unsigned char* start = reinterpret_cast<const unsigned char*>(data.constData());
    return decodeUtf8(start, start + data.size());
  }

  QString createStringFromData(const QByteArray& bytes) {
    const unsigned char* data = reinterpret_cast<const unsigned char*>(bytes.constData());
    qsizetype size = bytes.size();
    QString result;

    if (size <= 0)
      return result;

    // (JUCE's charToString: the byte as a character 0-255; a 0 is the empty string)
    if (size == 1) {
      if (data[0] != 0)
        appendCharacter(result, data[0]);
      return result;
    }

    bool big_endian = data[0] == 0xfe && data[1] == 0xff;
    bool little_endian = data[0] == 0xff && data[1] == 0xfe;
    if (big_endian || little_endian) {
      qsizetype num_chars = size / 2 - 1;
      result.reserve(num_chars);
      for (qsizetype i = 0; i < num_chars; ++i) {
        unsigned char first = data[2 + 2 * i];
        unsigned char second = data[3 + 2 * i];
        std::uint32_t unit = big_endian ? ((static_cast<std::uint32_t>(first) << 8) | second)
                                        : ((static_cast<std::uint32_t>(second) << 8) | first);
        if (unit == 0)
          break;
        result.append(QChar(static_cast<char16_t>(unit)));
      }
      return result;
    }

    const unsigned char* start = data;
    if (size >= 3 && data[0] == 0xef && data[1] == 0xbb && data[2] == 0xbf) {
      start += 3;
      size -= 3;
    }

    const unsigned char* end = start + size;
    if (isValidUtf8(start, static_cast<int>(size)))
      return decodeUtf8(start, end);

    for (const unsigned char* position = start; position < end; ++position) {
      std::uint32_t character = windows1252Character(*position);
      if (character == 0)
        break;
      appendCharacter(result, character);
    }
    return result;
  }

  int addLines(QStringList& dest, const QString& text) {
    int num_lines = 0;
    qsizetype end = text.indexOf(QChar(0));
    if (end < 0)
      end = text.size();
    qsizetype position = 0;
    bool finished = end == 0;

    while (!finished) {
      qsizetype start_of_line = position;
      for (;;) {
        qsizetype end_of_line = position;
        char16_t c = position < end ? text[position].unicode() : 0;
        ++position;
        if (c == 0)
          finished = true;
        else if (c == '\r') {
          if (position < end && text[position] == u'\n')
            ++position;
        }
        else if (c != '\n')
          continue;

        dest.append(text.mid(start_of_line, end_of_line - start_of_line));
        ++num_lines;
        break;
      }
    }
    return num_lines;
  }

  // (JUCE 6.0.5's getIntValue is atoi of the UTF-8 bytes, in the C locale: white space (space, 9-13), a sign, the
  // digits; past the C library's long it stops at the long's end (Linux / macOS: 64 bits, then cut to the int's 32;
  // Windows: 32 bits, so the int's own ends))
  int getIntValue(const QString& text) {
    QByteArray bytes = text.toUtf8();
    qsizetype i = 0;
    while (i < bytes.size() && (bytes[i] == ' ' || (bytes[i] >= 9 && bytes[i] <= 13)))
      ++i;
    bool negative = false;
    if (i < bytes.size() && (bytes[i] == '-' || bytes[i] == '+')) {
      negative = bytes[i] == '-';
      ++i;
    }
#if defined(_WIN32)
    using Long = std::int32_t;
#else
    using Long = std::int64_t;
#endif
    using ULong = std::make_unsigned_t<Long>;
    const ULong limit = negative ? static_cast<ULong>(std::numeric_limits<Long>::max()) + 1u
                                 : static_cast<ULong>(std::numeric_limits<Long>::max());
    ULong value = 0;
    bool overflow = false;
    for (; i < bytes.size() && bytes[i] >= '0' && bytes[i] <= '9'; ++i) {
      ULong digit = static_cast<ULong>(bytes[i] - '0');
      if (overflow || value > (limit - digit) / 10u)
        overflow = true;
      else
        value = value * 10u + digit;
    }
    if (overflow)
      value = limit;
    // (the long, then cut to an int as the C library's atoi does: the low 32 bits)
    ULong as_long_bits = negative ? ULong(0) - value : value;
    return static_cast<int>(static_cast<std::uint32_t>(as_long_bits));
  }

  float getFloatValue(const QString& text) {
    return static_cast<float>(getDoubleValue(text));
  }

} // namespace cowkit::juce
