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

// StringFunctionsTest (CowKit 0.14.0): JUCE's String(double), String(double, decimal places) and
// String::getDoubleValue. (The comparison with JUCE 6.0.5 itself, 12 million cases, is TESTS.md D6.)

#include "cowkit_juce/juce_core/text/StringFunctions_qt.h"

#include <QObject>
#include <QTest>

#include <clocale>
#include <cwctype>
#include <string>

#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>

namespace {
  bool isNanByBits(double value) {
    std::uint64_t bits = 0;
    std::memcpy(&bits, &value, sizeof(bits));
    return (bits & 0x7ff0000000000000ull) == 0x7ff0000000000000ull && (bits & 0x000fffffffffffffull) != 0;
  }
  bool isInfinityByBits(double value) {
    std::uint64_t bits = 0;
    std::memcpy(&bits, &value, sizeof(bits));
    return bits == 0x7ff0000000000000ull;
  }
}

class StringFunctionsTest : public QObject {
  Q_OBJECT

  private slots:
    // 0.35.0: getIntValue / getFloatValue as JUCE's (also compared with JUCE's on random text, not shipped)
    void intAndFloatValuesAsJuce() {
      using cowkit::juce::getIntValue;
      using cowkit::juce::getFloatValue;
      QCOMPARE(getIntValue("  42xyz"), 42);
      QCOMPARE(getIntValue("\t-7"), -7);
      QCOMPARE(getIntValue("+5"), 5);
      QCOMPARE(getIntValue("- 5"), 0);
      QCOMPARE(getIntValue(""), 0);
#if !defined(_WIN32)
      QCOMPARE(getIntValue("4294967297"), 1);   // (atoi: the 64-bit long cut to 32 bits)
#else
      QCOMPARE(getIntValue("4294967297"), 2147483647);   // (atoi: the 32-bit long's end)
#endif
      QCOMPARE(getIntValue(QString(QChar(0xa0)) + "5"), 0);
      QCOMPARE(getFloatValue("1.5e1"), 15.0f);
      QCOMPARE(getFloatValue("bpm"), 0.0f);
    }

    void createStringFromDataAsJuce() {
      // (0.25.0) String::createStringFromData
      QCOMPARE(cowkit::juce::createStringFromData(QByteArray()), QString());
      QCOMPARE(cowkit::juce::createStringFromData(QByteArray("\xe9", 1)), QString(QChar(0xe9)));   // one byte: 0-255
      QCOMPARE(cowkit::juce::createStringFromData(QByteArray("\0", 1)), QString());
      QCOMPARE(cowkit::juce::createStringFromData(QByteArray("{\"a\":1}")), QStringLiteral("{\"a\":1}"));
      QCOMPARE(cowkit::juce::createStringFromData(QByteArray("\xef\xbb\xbfok")), QStringLiteral("ok"));
      QCOMPARE(cowkit::juce::createStringFromData(QByteArray("\xc3\xa9t\xc3\xa9")), QString::fromUtf8("\u00e9t\u00e9"));
      // (UTF-16 with its mark, both orders; an odd last byte dropped; a 0 unit ends it)
      QCOMPARE(cowkit::juce::createStringFromData(QByteArray("\xff\xfeh\0i\0!", 7)), QStringLiteral("hi"));
      QCOMPARE(cowkit::juce::createStringFromData(QByteArray("\xfe\xff\0h\0\0\0i", 8)), QStringLiteral("h"));
      // (not UTF-8 by JUCE's test: Windows-1252, its unused bytes U+0007)
      QCOMPARE(cowkit::juce::createStringFromData(QByteArray("\x80\x81\xe9x")),
               QString(QChar(0x20ac)) + QChar(0x0007) + QChar(0xe9) + QChar('x'));
      // (JUCE takes an over-long form; JUCE keeps the bytes, so a 0 it decodes to is a character and the
      // text goes on -- only a 0 byte ends it)
      QCOMPARE(cowkit::juce::createStringFromData(QByteArray("ab\xc1\x81" "cd")), QStringLiteral("abAcd"));
      QCOMPARE(cowkit::juce::createStringFromData(QByteArray("ab\xc0\x80" "cd")),
               QStringLiteral("ab") + QChar(0) + QStringLiteral("cd"));
      QCOMPARE(cowkit::juce::createStringFromData(QByteArray("ab\0cd", 5)), QStringLiteral("ab"));
      // (negative control: Qt's fromUtf8 has no fallback)
      QVERIFY(cowkit::juce::createStringFromData(QByteArray("\x80\x81\xe9x")) != QString::fromUtf8("\x80\x81\xe9x"));
    }

    void fromUTF8AsJuce() {
      QCOMPARE(cowkit::juce::fromUTF8(QByteArray("caf\xc3\xa9")), QString::fromUtf8("caf\u00e9"));
      // (no check first: a lead byte without its continuation is the value of what is there)
      QCOMPARE(cowkit::juce::fromUTF8(QByteArray("a\xc3" "b")), QString(QChar('a')) + QChar(0x03) + QChar('b'));
      QCOMPARE(cowkit::juce::fromUTF8(QByteArray("a\0b", 3)), QStringLiteral("a"));
    }

    void trimAsJuce() {
      // (0.19.0) only space and 9 to 13 go; other Unicode spaces stay
      QCOMPARE(cowkit::juce::trim(QString(" \t\n Macro 1 \r\x0b\x0c")), QString("Macro 1"));
      QCOMPARE(cowkit::juce::trim(QString::fromUtf8("\u00a0x\u2003")), QString::fromUtf8("\u00a0x\u2003"));
      QCOMPARE(cowkit::juce::trim(QString("   ")), QString());
      QCOMPARE(cowkit::juce::trim(QString()), QString());
      QCOMPARE(cowkit::juce::trim(QString("a b")), QString("a b"));
    }

    void fromDouble() {
      QCOMPARE(cowkit::juce::stringFromDouble(0.0), QString("0"));
      QCOMPARE(cowkit::juce::stringFromDouble(1.0), QString("1"));
      QCOMPARE(cowkit::juce::stringFromDouble(-12.0), QString("-12"));
      QCOMPARE(cowkit::juce::stringFromDouble(0.5), QString("0.5"));
      QCOMPARE(cowkit::juce::stringFromDouble(0.1f), QString("0.1"));
      QCOMPARE(cowkit::juce::stringFromDouble(1e20), QString("1e+20"));
      QCOMPARE(cowkit::juce::stringFromDouble(12.345678, 5), QString("12.34568"));
      QCOMPARE(cowkit::juce::stringFromDouble(50.0, 5), QString("50.00000"));
      QCOMPARE(cowkit::juce::stringFromDouble(-0.5, 2), QString("-0.50"));
    }

    void floatAsJuce() {
      // (JUCE's String(float) writes the float as its String(double) does)
      QCOMPARE(cowkit::juce::stringFromDouble(4.0f), QString("4"));
      QCOMPARE(cowkit::juce::stringFromDouble(static_cast<double>(0.25f)), QString("0.25"));
    }

    void hugeIsCut() {
      // JUCE writes into 48 characters: a huge number in fixed form is cut there
      QString text = cowkit::juce::stringFromDouble(1e60, 2);
      QCOMPARE(text, QString("999999999999999949387135297074018866963645011013"));
      QCOMPARE(text.size(), 48);
    }

    void toDouble() {
      QCOMPARE(cowkit::juce::getDoubleValue("0.25"), 0.25);
      QCOMPARE(cowkit::juce::getDoubleValue("  -12.5 Hz"), -12.5);
      QCOMPARE(cowkit::juce::getDoubleValue("+3"), 3.0);
      QCOMPARE(cowkit::juce::getDoubleValue("1e3"), 1000.0);
      QCOMPARE(cowkit::juce::getDoubleValue("2.5E-2x"), 0.025000000000000001);
      QCOMPARE(cowkit::juce::getDoubleValue("abc"), 0.0);
      QCOMPARE(cowkit::juce::getDoubleValue(""), 0.0);
      QCOMPARE(cowkit::juce::getDoubleValue("50%"), 50.0);
      // (0.14.2: by its bits -- std::isnan is folded to false under -ffast-math, which Vital builds with)
      QVERIFY(isNanByBits(cowkit::juce::getDoubleValue("nan")));
      QVERIFY(isInfinityByBits(cowkit::juce::getDoubleValue("inf")));
      // (JUCE 6.0.5 reads "-inf" as +infinity: its sign is lost; kept, as JUCE)
      QVERIFY(isInfinityByBits(cowkit::juce::getDoubleValue("-inf")));
    }

    void caseAsciiOnly() {
      // 0.17.0: JUCE's toLowerCase / toUpperCase change A-Z / a-z only (towlower / towupper in the C
      // locale); QString's would change the accented, Greek and Cyrillic letters too
      QString mixed = QString::fromUtf8("AbC xY \xc3\x89\xc3\xa9 \xce\xa9\xcf\x89 \xd0\x96\xd0\xb6 1-_");
      QCOMPARE(cowkit::juce::toLowerCase(mixed), QString::fromUtf8("abc xy \xc3\x89\xc3\xa9 \xce\xa9\xcf\x89 \xd0\x96\xd0\xb6 1-_"));
      QCOMPARE(cowkit::juce::toUpperCase(mixed), QString::fromUtf8("ABC XY \xc3\x89\xc3\xa9 \xce\xa9\xcf\x89 \xd0\x96\xd0\xb6 1-_"));
      QCOMPARE(cowkit::juce::toLowerCase(QString()), QString());
    }

    void caseAsThisCLibrary() {
      // 0.17.0: the same as this platform's towlower / towupper in the C locale, the locale JUCE runs
      // in (QApplication sets the user's; this test puts the C locale back for the comparison). On
      // Windows this shows whether MSVC's C library agrees.
      std::string saved = setlocale(LC_CTYPE, nullptr);
      setlocale(LC_CTYPE, "C");
      int differences = 0;
      for (int c = 1; c < 0x3000; ++c) {
        if (c >= 0xd800 && c < 0xe000)
          continue;
        QString one(QChar(static_cast<char16_t>(c)));
        if (cowkit::juce::toLowerCase(one)[0].unicode() != static_cast<char16_t>(towlower(static_cast<wint_t>(c))))
          ++differences;
        if (cowkit::juce::toUpperCase(one)[0].unicode() != static_cast<char16_t>(towupper(static_cast<wint_t>(c))))
          ++differences;
      }
      setlocale(LC_CTYPE, saved.c_str());
      QCOMPARE(differences, 0);
    }

    // (0.34.0) StringArray::addLines
    void addLinesAsJuce() {
      QStringList lines;
      QCOMPARE(cowkit::juce::addLines(lines, ""), 0);
      QCOMPARE(cowkit::juce::addLines(lines, "a\nb\r\nc\rd"), 4);
      QCOMPARE(lines, QStringList({ "a", "b", "c", "d" }));
      lines.clear();
      QCOMPARE(cowkit::juce::addLines(lines, "x\n"), 2);   // (a last empty line)
      QCOMPARE(lines, QStringList({ "x", "" }));
      lines.clear();
      QCOMPARE(cowkit::juce::addLines(lines, "\r\n\n\r\r"), 5);
      QCOMPARE(lines, QStringList({ "", "", "", "", "" }));
      lines.clear();
      QCOMPARE(cowkit::juce::addLines(lines, QString("ab") + QChar(0) + "cd"), 1);   // (ends at a 0)
      QCOMPARE(lines, QStringList({ "ab" }));
    }

    void notTheLocale() {
      // (the C locale's '.', whatever the program's locale: JUCE's own parsing)
      QLocale::setDefault(QLocale(QLocale::German));
      QCOMPARE(cowkit::juce::getDoubleValue("1.5"), 1.5);
      QCOMPARE(cowkit::juce::stringFromDouble(1.5, 1), QString("1.5"));
      QLocale::setDefault(QLocale::c());
    }
};

int runStringFunctionsTest(int argc, char** argv) {
  StringFunctionsTest test;
  return QTest::qExec(&test, argc, argv);
}

#include "string_functions_test.moc"
