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

#include "cowkit_juce/juce_audio_basics/mpe/MPEZoneLayout.h"

#include <algorithm>

namespace cowkit::juce {

  namespace {
    constexpr int kZoneLayoutRpn = 6;

    int limit(int low, int high, int value) noexcept {
      return std::min(high, std::max(low, value));
    }
  } // namespace

  void MPEZoneLayout::setZone(bool lower, int num_member_channels, int per_note_pitchbend_range,
                              int master_pitchbend_range) noexcept {
    num_member_channels = limit(0, 15, num_member_channels);
    per_note_pitchbend_range = limit(0, 96, per_note_pitchbend_range);
    master_pitchbend_range = limit(0, 96, master_pitchbend_range);

    Zone zone(lower, num_member_channels, per_note_pitchbend_range, master_pitchbend_range);
    Zone& other = lower ? upper_zone_ : lower_zone_;
    (lower ? lower_zone_ : upper_zone_) = zone;

    if (num_member_channels > 0 && lower_zone_.numMemberChannels + upper_zone_.numMemberChannels >= 15)
      other.numMemberChannels = 14 - num_member_channels;
  }

  void MPEZoneLayout::setLowerZone(int num_member_channels, int per_note_pitchbend_range,
                                   int master_pitchbend_range) noexcept {
    setZone(true, num_member_channels, per_note_pitchbend_range, master_pitchbend_range);
  }

  void MPEZoneLayout::setUpperZone(int num_member_channels, int per_note_pitchbend_range,
                                   int master_pitchbend_range) noexcept {
    setZone(false, num_member_channels, per_note_pitchbend_range, master_pitchbend_range);
  }

  void MPEZoneLayout::clearAllZones() noexcept {
    lower_zone_ = Zone(true, 0);
    upper_zone_ = Zone(false, 0);
  }

  void MPEZoneLayout::processNextMidiEvent(const MidiMessage& message) {
    if (!message.isController())
      return;

    MidiRPNMessage rpn;
    if (!rpn_detector_.parseControllerMessage(message.getChannel(), message.getControllerNumber(),
                                              message.getControllerValue(), rpn))
      return;

    if (rpn.parameterNumber != kZoneLayoutRpn || rpn.value >= 16)
      return;

    if (rpn.channel == 1)
      setLowerZone(rpn.value);
    else if (rpn.channel == 16)
      setUpperZone(rpn.value);
  }

} // namespace cowkit::juce
