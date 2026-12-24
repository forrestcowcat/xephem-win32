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

// JUCE's Result (CowKit 0.30.0, requested by Forrest Cowcat: ZipFile::uncompressTo and File::createDirectory
// give one): ok, or failed with an error message. As JUCE: two Results are equal when their messages are
// (an ok one has none); a failure with an empty message is made "Unknown Error".

#include <QString>

namespace cowkit::juce {
  class Result {
    public:
      static Result ok() noexcept { return Result(); }
      static Result fail(const QString& error_message) noexcept {
        return Result(error_message.isEmpty() ? QStringLiteral("Unknown Error") : error_message);
      }

      bool wasOk() const noexcept { return error_message_.isEmpty(); }
      bool failed() const noexcept { return !error_message_.isEmpty(); }
      explicit operator bool() const noexcept { return wasOk(); }
      bool operator!() const noexcept { return failed(); }
      const QString& getErrorMessage() const noexcept { return error_message_; }

      bool operator==(const Result& other) const noexcept { return error_message_ == other.error_message_; }
      bool operator!=(const Result& other) const noexcept { return error_message_ != other.error_message_; }

    private:
      Result() = default;
      explicit Result(const QString& message) : error_message_(message) { }

      QString error_message_;
  };
}
