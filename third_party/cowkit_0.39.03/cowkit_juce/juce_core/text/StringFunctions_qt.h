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

// JUCE String's number conversions (CowKit 0.14.0), for code that turns numbers into text and back
// as JUCE does (QString::number and toDouble differ: other rounding, other rules for what is read).
//
//   stringFromDouble(n)       JUCE's String(double) / String(float): a std::ostream's default
//                             (6 significant digits, %g style), in the C locale
//   stringFromDouble(n, d)    String(double, d) with d > 0: fixed, d decimal places (as JUCE, at
//                             most 48 characters: the rest of a huge number is cut off)
//   getDoubleValue(text)      String::getDoubleValue (CharacterFunctions::readDoubleValue): spaces
//                             skipped, a sign, "nan" / "inf", the digits (at most 18 significant; more
//                             in the whole part count as an exponent), one point, an exponent; read in
//                             the C locale; 0 when there is no number; what follows the number ignored
//   toLowerCase(text)         String::toLowerCase (0.17.0): JUCE changes each character with towlower,
//   toUpperCase(text)         String::toUpperCase (0.17.0)    / towupper, which in the C locale JUCE
//                             runs in change only A-Z / a-z: é, Ä, Greek, Cyrillic ... stay as they are
//                             (QString's toLower / toUpper change them)
//   createStringFromData(d)   String::createStringFromData (0.25.0): bytes of unknown encoding as JUCE
//                             reads them (what InputStream::readEntireStreamAsString gives): one byte is
//                             that character (0-255); a UTF-16 byte-order mark (FE FF / FF FE) -> the
//                             16-bit units after it (an odd last byte dropped); a UTF-8 mark (EF BB BF)
//                             is skipped; text JUCE takes for UTF-8 -> decoded as JUCE decodes it (it
//                             also takes over-long forms and encoded surrogates); anything else ->
//                             Windows-1252 (JUCE's table: its five unused bytes become U+0007). A NUL
//                             (a 0 byte, a 0 unit, or a 0 a sequence decodes to) ends the text.
//                             QString::fromUtf8 differs: no marks, no fallback (U+FFFD instead).
//                             Known, kept apart: JUCE keeps the units it reads as characters, so a
//                             surrogate pair from UTF-16 (or two surrogates from UTF-8) stays two
//                             characters there; in the QString they are the same two units, which Qt
//                             reads as one character (it is the same text until it is written out:
//                             toUtf8 writes the character, JUCE the two surrogates)
//   fromUTF8(d)               String::fromUTF8 (0.25.0): the bytes decoded as JUCE decodes UTF-8,
//                             without checking them first (what JUCE's release builds do): a lead byte
//                             whose continuation bytes are missing is the value of what is there; a 0
//                             byte (or a 0 a sequence decodes to) ends the text

#include <QByteArray>
#include <QString>
#include <QStringList>

namespace cowkit::juce {

  QString stringFromDouble(double number, int decimal_places = 0);
  double getDoubleValue(const QString& text);
  // 0.35.0 (the standalone's command line): JUCE 6.0.5's String::getIntValue, which is the C library's atoi of the
  // text's UTF-8 -- after white space (space, 9-13) a sign and the digits ("+5" is 5, "12abc" is 12); a number too
  // big for the C library's long stops at the long's end, then the int is the long's low 32 bits (so on Linux and
  // macOS "4294967297" is 1; on Windows, whose long is 32 bits, it is 2147483647). getFloatValue: (float)
  // getDoubleValue, as JUCE's.
  int getIntValue(const QString& text);
  float getFloatValue(const QString& text);
  QString toLowerCase(const QString& text);
  QString toUpperCase(const QString& text);
  // String::trim (0.19.0): space and the controls 9 to 13 (tab, new line ...) taken off both ends, as
  // JUCE's UTF-8 strings test them (QString::trimmed also takes off other Unicode spaces, such as the
  // no-break space U+00A0).
  QString trim(const QString& text);

  // StringArray::addLines (0.34.0): the text cut at each "\n", "\r\n" or lone "\r" (taken off), each piece
  // added, the last too (so a text ending in a line break adds an empty last line); no text adds nothing.
  // The text ends at its first 0 character, as JUCE's String does. Returns how many were added.
  int addLines(QStringList& dest, const QString& text);
  QString createStringFromData(const QByteArray& data);
  QString fromUTF8(const QByteArray& data);

} // namespace cowkit::juce
