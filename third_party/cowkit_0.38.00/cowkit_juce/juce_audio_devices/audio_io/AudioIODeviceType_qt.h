/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_juce: things JUCE has and Qt does not, written from scratch. Class and function names
 * follow JUCE (Raw Material Software) so that ported code keeps its call sites; no JUCE code is used.
 * This file (_qt) needs Qt's own types: Qt 6 Core. Its audio and MIDI callbacks use no Qt (they run on the
 * device threads).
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

#include "cowkit_juce/juce_audio_devices/audio_io/AudioIODevice_qt.h"
#include "cowkit_juce/juce_core/containers/ListenerList.h"

#include <QString>
#include <QStringList>

#include <memory>
#include <vector>

namespace cowkit::juce {

  // 0.35.0: JUCE's AudioIODeviceType, one kind of sound card driver ("ALSA", "Windows Audio", ...).
  // scanForDevices first; then the names (outputs, or inputs), the default's index, and createDevice for an output
  // and / or an input of them. Listeners hear of a changed device list (callListeners).
  class AudioIODeviceType {
    public:
      class Listener {
        public:
          virtual ~Listener() = default;
          virtual void audioDeviceListChanged() = 0;
      };

      explicit AudioIODeviceType(QString type_name) : type_name_(std::move(type_name)) { }
      virtual ~AudioIODeviceType() = default;

      const QString& getTypeName() const noexcept { return type_name_; }

      virtual void scanForDevices() = 0;
      virtual QStringList getDeviceNames(bool want_input_names = false) const = 0;
      virtual int getDefaultDeviceIndex(bool for_input) const = 0;
      virtual int getIndexOfDevice(AudioIODevice* device, bool as_input) const = 0;
      virtual bool hasSeparateInputsAndOutputs() const = 0;
      virtual AudioIODevice* createDevice(const QString& output_device_name, const QString& input_device_name) = 0;

      void addListener(Listener* listener);
      void removeListener(Listener* listener);

      // 0.35.0: the kinds RtAudio was built with on this system, in JUCE's order (Windows Audio, DirectSound,
      // CoreAudio, ALSA, JACK), each named as JUCE names it. JUCE's three WASAPI modes are one here (RtAudio's
      // shared WASAPI); ASIO is not built (the original's standalone did not have it either).
      static std::vector<std::unique_ptr<AudioIODeviceType>> createRtAudioDeviceTypes();

      AudioIODeviceType(const AudioIODeviceType&) = delete;
      AudioIODeviceType& operator=(const AudioIODeviceType&) = delete;

    protected:
      void callDeviceChangeListeners();

    private:
      QString type_name_;
      ListenerList<Listener> listeners_;
  };

} // namespace cowkit::juce
