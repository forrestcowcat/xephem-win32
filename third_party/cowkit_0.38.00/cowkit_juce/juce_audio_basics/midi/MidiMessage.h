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

#include <cstdint>

namespace cowkit::juce {

  // A short MIDI message (1 to 3 bytes: channel voice messages and system real-time / common
  // messages). System exclusive and meta events are not supported in this version.
  class MidiMessage {
    public:
      // A 3-byte message (note off/on, poly aftertouch, controller, pitch wheel) or a 2-byte one
      // (program change, channel pressure). The caller picks the constructor that fits.
      MidiMessage(int byte1, int byte2, int byte3) noexcept;
      MidiMessage(int byte1, int byte2) noexcept;
      // Copies up to 3 bytes. (0.15.2: a null data pointer makes an empty message.)
      MidiMessage(const void* data, int num_bytes) noexcept;

      // channel is 1..16. The float velocity (0..1) becomes 0..127, rounded to nearest
      // (halfway cases to even) and clamped.
      static MidiMessage noteOn(int channel, int note_number, float velocity) noexcept;
      static MidiMessage noteOn(int channel, int note_number, std::uint8_t velocity) noexcept;
      static MidiMessage noteOff(int channel, int note_number, float velocity) noexcept;
      static MidiMessage noteOff(int channel, int note_number, std::uint8_t velocity) noexcept;
      static MidiMessage noteOff(int channel, int note_number) noexcept;
      // 0.4.0 (the VST3 shell: host MIDI controllers and poly pressure). channel is 1..16
      // (outside it, clamped to 1 or 16, as every channel message here); the data values are
      // masked to their bits as in JUCE (value & 127; pitch wheel position 0..16383).
      static MidiMessage controllerEvent(int channel, int controller_type, int value) noexcept;
      static MidiMessage pitchWheel(int channel, int position) noexcept;
      static MidiMessage channelPressureChange(int channel, int pressure) noexcept;
      static MidiMessage aftertouchChange(int channel, int note_number, int aftertouch_value) noexcept;
      static std::uint8_t floatValueToMidiByte(float value) noexcept;

      const std::uint8_t* getRawData() const noexcept { return data_; }
      int getRawDataSize() const noexcept { return size_; }

      // 1..16 for channel messages, 0 for system messages.
      int getChannel() const noexcept;

      bool isNoteOn(bool return_true_for_velocity_0 = false) const noexcept;
      bool isNoteOff(bool return_true_for_note_on_velocity_0 = true) const noexcept;
      bool isNoteOnOrOff() const noexcept;
      bool isController() const noexcept;
      bool isControllerOfType(int controller_type) const noexcept;
      bool isAllNotesOff() const noexcept;
      bool isSustainPedalOn() const noexcept;
      bool isSostenutoPedalOn() const noexcept;

      int getNoteNumber() const noexcept { return data_[1]; }
      // 0 when the message is not a note on or note off.
      std::uint8_t getVelocity() const noexcept;
      float getFloatVelocity() const noexcept;
      int getAfterTouchValue() const noexcept { return data_[2]; }
      int getChannelPressureValue() const noexcept { return data_[1]; }
      int getControllerNumber() const noexcept { return data_[1]; }
      int getControllerValue() const noexcept { return data_[2]; }
      // 0..16383, centre 8192.
      int getPitchWheelValue() const noexcept { return data_[1] | (data_[2] << 7); }

      static int getMessageLengthFromFirstByte(std::uint8_t first_byte) noexcept;

      // 0.35.0 (the standalone's MIDI devices): JUCE's time stamp, in whatever unit the message's maker
      // chose (a MidiInput's are seconds of the millisecond counter, Time::getMillisecondCounterHiRes x
      // 0.001). 0 for a new message, as JUCE's; copied with the message.
      double getTimeStamp() const noexcept { return time_stamp_; }
      void setTimeStamp(double new_time_stamp) noexcept { time_stamp_ = new_time_stamp; }
      // 0.35.0: JUCE's isActiveSense, the first byte is 0xfe.
      bool isActiveSense() const noexcept { return size_ > 0 && data_[0] == 0xfe; }

    private:
      std::uint8_t data_[3];
      std::uint8_t size_;
      double time_stamp_ = 0.0;
  };

} // namespace cowkit::juce
