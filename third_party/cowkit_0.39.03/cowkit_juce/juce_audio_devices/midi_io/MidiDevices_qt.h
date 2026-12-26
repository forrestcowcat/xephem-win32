/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_juce: things JUCE has and Qt does not, written from scratch. Class and function names
 * follow JUCE (Raw Material Software) so that ported code keeps its call sites; no JUCE code is used.
 * This file (_qt) needs Qt's own types: Qt 6 Core. Its MIDI callback uses no Qt (it runs on the device's
 * thread). MIDI ports through RtMidi (Gary P. Scavone, MIT-style licence; third_party/rtmidi-6.0.0).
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

#include "cowkit_juce/juce_audio_devices/midi_io/MidiInputCallback.h"

#include <QList>
#include <QString>
#include <QStringList>

#include <atomic>
#include <memory>
#include <vector>

class RtMidiIn;

namespace cowkit::juce {

  // 0.35.0: JUCE's MidiDeviceInfo.
  struct MidiDeviceInfo {
    MidiDeviceInfo() = default;
    MidiDeviceInfo(QString device_name, QString device_identifier) :
        name(std::move(device_name)), identifier(std::move(device_identifier)) { }

    QString name;
    QString identifier;

    bool operator==(const MidiDeviceInfo& other) const noexcept {
      return name == other.name && identifier == other.identifier;
    }
    bool operator!=(const MidiDeviceInfo& other) const noexcept { return !(*this == other); }
  };

  // 0.35.0 (the standalone's MIDI keyboards): JUCE's MidiInput, through RtMidi -- ALSA's sequencer on Linux (as
  // JUCE's), Windows' multimedia MIDI (as JUCE's), CoreMIDI on macOS. A port's name and identifier are both
  // RtMidi's port name (JUCE's identifiers are the system's own ids; RtMidi has none apart from the name, which
  // on ALSA carries the client and port numbers). openDevice gives a device that delivers nothing until start;
  // each message comes on RtMidi's thread, time-stamped then (seconds of Time::getMillisecondCounterHiRes, as
  // JUCE's ALSA input); system exclusive messages are left out (CowKit's MidiMessage has no room for them).
  // Messages are read with the application's name as the MIDI client's name (JUCE: JUCE_ALSA_MIDI_INPUT_NAME).
  // CowKit's own, for tests: the environment variable COWKIT_RTMIDI_API=jack reads JACK's MIDI ports instead.
  class MidiInput {
    public:
      static QList<MidiDeviceInfo> getAvailableDevices();
      static MidiDeviceInfo getDefaultDevice();
      static std::unique_ptr<MidiInput> openDevice(const QString& device_identifier, MidiInputCallback* callback);
      // (JUCE's deprecated name list, which Vital's standalone uses)
      static QStringList getDevices();

      ~MidiInput();

      void start();
      void stop();

      MidiDeviceInfo getDeviceInfo() const noexcept { return info_; }
      QString getName() const noexcept { return info_.name; }
      QString getIdentifier() const noexcept { return info_.identifier; }

      MidiInput(const MidiInput&) = delete;
      MidiInput& operator=(const MidiInput&) = delete;

    private:
      MidiInput(MidiDeviceInfo info, MidiInputCallback* callback);
      static void rtCallback(double delta_time, std::vector<unsigned char>* message, void* user_data);

      MidiDeviceInfo info_;
      MidiInputCallback* callback_;
      std::unique_ptr<RtMidiIn> rt_;
      std::atomic<bool> started_ { false };
  };

} // namespace cowkit::juce
