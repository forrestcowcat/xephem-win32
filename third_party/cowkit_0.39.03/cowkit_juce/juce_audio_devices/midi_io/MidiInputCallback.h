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

namespace cowkit::juce {

  class MidiInput;   // (MidiDevices_qt.h: the devices, which need Qt's strings for their names)

  // 0.35.0: JUCE's MidiInputCallback. handleIncomingMidiMessage comes on the device's own thread, with the
  // message's time stamp set (seconds of Time::getMillisecondCounterHiRes). Kept apart from MidiInput so that
  // code with no Qt (Vital's MidiManager, on the audio side) can take messages.
  class MidiInputCallback {
    public:
      virtual ~MidiInputCallback() = default;

      virtual void handleIncomingMidiMessage(MidiInput* source, const MidiMessage& message) = 0;
      // (JUCE's handlePartialSysexMessage: no system exclusive messages in CowKit's MidiMessage, so never called)
  };

} // namespace cowkit::juce
