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

#include "cowkit_juce/juce_audio_basics/midi/MidiMessage.h"

#include <algorithm>
#include <cmath>

namespace cowkit::juce {

  namespace {
    // 0.4.0: a channel outside 1..16 is clamped, as JUCE does (0.1.0 to 0.3.0 wrapped it:
    // channel 0 became 16, 17 became 1).
    std::uint8_t statusByte(int type, int channel) noexcept {
      return static_cast<std::uint8_t>(type | std::min(15, std::max(0, channel - 1)));
    }

    std::uint8_t clampTo7Bits(int value) noexcept {
      return static_cast<std::uint8_t>(std::min(127, std::max(0, value)));
    }
  } // namespace

  MidiMessage::MidiMessage(int byte1, int byte2, int byte3) noexcept : data_(), size_(3) {
    data_[0] = static_cast<std::uint8_t>(byte1);
    data_[1] = static_cast<std::uint8_t>(byte2);
    data_[2] = static_cast<std::uint8_t>(byte3);
  }

  MidiMessage::MidiMessage(int byte1, int byte2) noexcept : data_(), size_(2) {
    data_[0] = static_cast<std::uint8_t>(byte1);
    data_[1] = static_cast<std::uint8_t>(byte2);
  }

  MidiMessage::MidiMessage(const void* data, int num_bytes) noexcept : data_(), size_(0) {
    const std::uint8_t* bytes = static_cast<const std::uint8_t*>(data);
    // (0.15.2: a null pointer is an empty message, whatever num_bytes says)
    int count = bytes == nullptr ? 0 : std::min(3, std::max(0, num_bytes));
    for (int i = 0; i < count; ++i)
      data_[i] = bytes[i];
    size_ = static_cast<std::uint8_t>(count);
  }

  std::uint8_t MidiMessage::floatValueToMidiByte(float value) noexcept {
    // std::lrint rounds to nearest with halfway cases to even (the default rounding mode).
    // 0.15.2: the value is limited to 0..1 first, so lrint never gets a number too big for a long
    // (32 bits on Windows): the same bytes as before for every value up to about 16 million; past
    // that, 0 or 127 rather than whatever the overflow gave. NaN stays the caller's business, as in
    // JUCE (an assertion there).
    float limited = std::min(1.0f, std::max(0.0f, value));
    return clampTo7Bits(static_cast<int>(std::lrint(static_cast<double>(limited * 127.0f))));
  }

  MidiMessage MidiMessage::noteOn(int channel, int note_number, std::uint8_t velocity) noexcept {
    return MidiMessage(statusByte(0x90, channel), note_number & 127, clampTo7Bits(velocity));
  }

  MidiMessage MidiMessage::noteOn(int channel, int note_number, float velocity) noexcept {
    return noteOn(channel, note_number, floatValueToMidiByte(velocity));
  }

  MidiMessage MidiMessage::noteOff(int channel, int note_number, std::uint8_t velocity) noexcept {
    return MidiMessage(statusByte(0x80, channel), note_number & 127, clampTo7Bits(velocity));
  }

  MidiMessage MidiMessage::noteOff(int channel, int note_number, float velocity) noexcept {
    return noteOff(channel, note_number, floatValueToMidiByte(velocity));
  }

  MidiMessage MidiMessage::noteOff(int channel, int note_number) noexcept {
    return MidiMessage(statusByte(0x80, channel), note_number & 127, 0);
  }

  MidiMessage MidiMessage::controllerEvent(int channel, int controller_type, int value) noexcept {
    return MidiMessage(statusByte(0xb0, channel), controller_type & 127, value & 127);
  }

  MidiMessage MidiMessage::pitchWheel(int channel, int position) noexcept {
    return MidiMessage(statusByte(0xe0, channel), position & 127, (position >> 7) & 127);
  }

  MidiMessage MidiMessage::channelPressureChange(int channel, int pressure) noexcept {
    return MidiMessage(statusByte(0xd0, channel), pressure & 0x7f);
  }

  MidiMessage MidiMessage::aftertouchChange(int channel, int note_number, int aftertouch_value) noexcept {
    return MidiMessage(statusByte(0xa0, channel), note_number & 0x7f, aftertouch_value & 0x7f);
  }

  int MidiMessage::getChannel() const noexcept {
    if ((data_[0] & 0xf0) == 0xf0)
      return 0;
    return (data_[0] & 0x0f) + 1;
  }

  bool MidiMessage::isNoteOn(bool return_true_for_velocity_0) const noexcept {
    return (data_[0] & 0xf0) == 0x90 && (return_true_for_velocity_0 || data_[2] != 0);
  }

  bool MidiMessage::isNoteOff(bool return_true_for_note_on_velocity_0) const noexcept {
    if ((data_[0] & 0xf0) == 0x80)
      return true;
    return return_true_for_note_on_velocity_0 && (data_[0] & 0xf0) == 0x90 && data_[2] == 0;
  }

  bool MidiMessage::isNoteOnOrOff() const noexcept {
    int type = data_[0] & 0xf0;
    return type == 0x90 || type == 0x80;
  }

  bool MidiMessage::isController() const noexcept {
    return (data_[0] & 0xf0) == 0xb0;
  }

  bool MidiMessage::isControllerOfType(int controller_type) const noexcept {
    return isController() && data_[1] == controller_type;
  }

  bool MidiMessage::isAllNotesOff() const noexcept {
    return isControllerOfType(123);
  }

  bool MidiMessage::isSustainPedalOn() const noexcept {
    return isControllerOfType(0x40) && data_[2] >= 64;
  }

  bool MidiMessage::isSostenutoPedalOn() const noexcept {
    return isControllerOfType(0x42) && data_[2] >= 64;
  }

  std::uint8_t MidiMessage::getVelocity() const noexcept {
    return isNoteOnOrOff() ? data_[2] : 0;
  }

  float MidiMessage::getFloatVelocity() const noexcept {
    return getVelocity() * (1.0f / 127.0f);
  }

  int MidiMessage::getMessageLengthFromFirstByte(std::uint8_t first_byte) noexcept {
    if (first_byte < 0xf0) {
      int type = first_byte & 0xf0;
      return (type == 0xc0 || type == 0xd0) ? 2 : 3;
    }
    switch (first_byte) {
      case 0xf1: case 0xf3: return 2;  // MTC quarter frame, song select
      case 0xf2: return 3;             // song position
      default: return 1;
    }
  }

} // namespace cowkit::juce
