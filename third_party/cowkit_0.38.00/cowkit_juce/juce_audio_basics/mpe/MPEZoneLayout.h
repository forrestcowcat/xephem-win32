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

#include "cowkit_juce/juce_audio_basics/midi/MidiMessage.h"
#include "cowkit_juce/juce_audio_basics/midi/MidiRPNDetector.h"

namespace cowkit::juce {

  // The two MPE zones: the lower zone has master channel 1 and member channels from 2 upwards,
  // the upper zone has master channel 16 and member channels from 15 downwards.
  // Pitch bend ranges are stored but not changed by incoming messages in this version.
  class MPEZoneLayout {
    public:
      struct Zone {
        Zone(bool lower_zone, int num_member_channels = 0, int per_note_pitchbend_range = 48,
             int master_pitchbend_range = 2) noexcept :
            numMemberChannels(num_member_channels), perNotePitchbendRange(per_note_pitchbend_range),
            masterPitchbendRange(master_pitchbend_range), lowerZone(lower_zone) { }

        bool isLowerZone() const noexcept { return lowerZone; }
        bool isUpperZone() const noexcept { return !lowerZone; }
        bool isActive() const noexcept { return numMemberChannels > 0; }
        int getMasterChannel() const noexcept { return lowerZone ? 1 : 16; }
        // The member channel next to the master channel.
        int getFirstMemberChannel() const noexcept { return lowerZone ? 2 : 15; }
        // The member channel furthest from the master channel.
        int getLastMemberChannel() const noexcept {
          return lowerZone ? 1 + numMemberChannels : 16 - numMemberChannels;
        }

        int numMemberChannels;
        int perNotePitchbendRange;
        int masterPitchbendRange;
        bool lowerZone;
      };

      MPEZoneLayout() noexcept = default;

      // num_member_channels is limited to 0..15, the ranges to 0..96. If the two zones then
      // need 15 or more member channels together, the other zone gets 14 - num_member_channels
      // (which is -1, an inactive zone, when this one takes all 15).
      void setLowerZone(int num_member_channels = 0, int per_note_pitchbend_range = 48,
                        int master_pitchbend_range = 2) noexcept;
      void setUpperZone(int num_member_channels = 0, int per_note_pitchbend_range = 48,
                        int master_pitchbend_range = 2) noexcept;
      void clearAllZones() noexcept;

      Zone getLowerZone() const noexcept { return lower_zone_; }
      Zone getUpperZone() const noexcept { return upper_zone_; }

      // Reads MPE configuration messages: RPN (or NRPN) 6 on channel 1 sets the lower zone,
      // on channel 16 the upper zone, to the given number of member channels (if below 16).
      // Other messages are ignored.
      void processNextMidiEvent(const MidiMessage& message);

    private:
      void setZone(bool lower, int num_member_channels, int per_note_pitchbend_range,
                   int master_pitchbend_range) noexcept;

      Zone lower_zone_ { true, 0 };
      Zone upper_zone_ { false, 0 };
      MidiRPNDetector rpn_detector_;
  };

} // namespace cowkit::juce
