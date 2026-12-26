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

// JUCE's MemoryBlock::loadFromHexString (0.25.0), for code that turns hex text into bytes as JUCE does.
// Qt's QByteArray::fromHex differs: it reads from the end (an odd digit left over is the first byte's
// low half, JUCE drops the last one), and it takes 0-9 a-f A-F only.
//
//   loadFromHexString(hex)   JUCE goes through the text one character at a time; each byte takes two
//                            "digits": 0-9 are 0 to 9, and every letter a-z / A-Z counts as a digit
//                            from 10 (a) to 35 (z), so "g".."z" are taken too, their value running into
//                            the next half (the byte keeps the low 8 bits); everything else (spaces,
//                            punctuation, letters outside A-Z) is skipped. The text's end (or a NUL
//                            character in it) stops it: a byte with only its first digit is dropped.

#include <QByteArray>
#include <QStringView>

namespace cowkit::juce {

  QByteArray loadFromHexString(QStringView hex);

} // namespace cowkit::juce
