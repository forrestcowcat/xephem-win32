/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_juce: things JUCE has and Qt does not, written from scratch. Class and function names
 * follow JUCE (Raw Material Software) so that ported code keeps its call sites; no JUCE code is used.
 * This file (_qt) needs Qt's own types: Qt 6 (Core, Widgets).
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

#include "cowkit_juce/juce_audio_basics/sources/AudioSource.h"
#include "cowkit_juce/juce_audio_devices/audio_io/AudioDeviceManager_qt.h"
#include "cowkit_juce/juce_audio_devices/sources/AudioSourcePlayer_qt.h"

#include <QWidget>

namespace cowkit::juce {

  // 0.35.0 (the standalone's window content): JUCE's AudioAppComponent -- a component that is also an audio source
  // played on a device manager of its own (or one given). setAudioChannels: with its own manager, initialise
  // (inputs, outputs; nullptr settings; pick a default on failure); with a given one, only the channel counts
  // changed if they differ; then the source player added to the manager's callbacks and this set as its source.
  // shutdownAudio undoes that and, with its own manager, closes the device; a subclass calls it in its
  // destructor (as JUCE asks). The manager is the public member deviceManager, as JUCE's.
  class AudioAppComponent : public QWidget, public AudioSource {
    public:
      AudioAppComponent();
      explicit AudioAppComponent(AudioDeviceManager& device_manager);
      ~AudioAppComponent() override;

      void setAudioChannels(int num_input_channels, int num_output_channels, const XmlElement* saved_state = nullptr);
      void shutdownAudio();

      AudioDeviceManager& deviceManager;   // (JUCE's name: the ported code uses it as is)

      AudioAppComponent(const AudioAppComponent&) = delete;
      AudioAppComponent& operator=(const AudioAppComponent&) = delete;

    private:
      AudioDeviceManager default_device_manager_;
      AudioSourcePlayer audio_source_player_;
      bool using_custom_device_manager_;
  };

} // namespace cowkit::juce
