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

#include "cowkit_juce/juce_audio_basics/midi/MidiRPNDetector.h"

namespace cowkit::juce {

  void MidiRPNDetector::reset() noexcept {
    for (ChannelState& state : states_)
      state = ChannelState();
  }

  bool MidiRPNDetector::parseControllerMessage(int midi_channel, int controller_number,
                                               int controller_value, MidiRPNMessage& result) noexcept {
    if (midi_channel < 1 || midi_channel > 16)
      return false;

    ChannelState& state = states_[midi_channel - 1];
    int value = controller_value & 0xff;

    auto setParameterByte = [&state](int& byte, int new_value, bool nrpn) {
      byte = new_value;
      state.value_msb = kUnset;
      state.value_lsb = kUnset;
      state.is_nrpn = nrpn;
    };

    switch (controller_number) {
      case 99: setParameterByte(state.parameter_msb, value, true); return false;
      case 98: setParameterByte(state.parameter_lsb, value, true); return false;
      case 101: setParameterByte(state.parameter_msb, value, false); return false;
      case 100: setParameterByte(state.parameter_lsb, value, false); return false;
      case 38: state.value_lsb = value; return false;
      case 6: break;
      default: return false;
    }

    state.value_msb = value;
    if (state.parameter_msb >= 0x80 || state.parameter_lsb >= 0x80 || state.value_msb >= 0x80)
      return false;

    result.channel = midi_channel;
    result.parameterNumber = (state.parameter_msb << 7) + state.parameter_lsb;
    result.isNRPN = state.is_nrpn;
    result.is14BitValue = state.value_lsb < 0x80;
    result.value = result.is14BitValue ? (state.value_msb << 7) + state.value_lsb : state.value_msb;
    return true;
  }

} // namespace cowkit::juce
