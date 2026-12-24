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

namespace cowkit::juce {

  // A complete RPN or NRPN parameter change.
  struct MidiRPNMessage {
    int channel = 0;          // 1..16
    int parameterNumber = 0;  // 0..16383
    int value = 0;            // 0..127, or 0..16383 when is14BitValue
    bool isNRPN = false;
    bool is14BitValue = false;
  };

  // Follows controller messages per channel and reports an RPN / NRPN change when its data
  // entry MSB (CC 6) arrives:
  // - CC 101 / 100 set the RPN parameter number MSB / LSB, CC 99 / 98 the NRPN ones. Each of
  //   these clears any data entry value seen so far.
  // - CC 38 (data entry LSB) is kept; if it came before CC 6, the reported value is 14 bits.
  class MidiRPNDetector {
    public:
      MidiRPNDetector() noexcept = default;
      void reset() noexcept;

      // midi_channel 1..16. Returns true and fills result when a parameter change is complete.
      bool parseControllerMessage(int midi_channel, int controller_number, int controller_value,
                                  MidiRPNMessage& result) noexcept;

    private:
      static constexpr int kUnset = 0xff;

      struct ChannelState {
        int parameter_msb = kUnset;
        int parameter_lsb = kUnset;
        int value_msb = kUnset;
        int value_lsb = kUnset;
        bool is_nrpn = false;
      };

      ChannelState states_[16];
  };

} // namespace cowkit::juce
