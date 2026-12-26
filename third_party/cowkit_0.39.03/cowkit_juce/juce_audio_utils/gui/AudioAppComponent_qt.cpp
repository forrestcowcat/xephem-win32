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

#include "cowkit_juce/juce_audio_utils/gui/AudioAppComponent_qt.h"

#include "cowkit_juce/juce_gui_basics/components/ComponentFunctions_qt.h"

namespace cowkit::juce {

  // (the member deviceManager is declared before default_device_manager_, as JUCE's: it only binds a reference)
  AudioAppComponent::AudioAppComponent() :
      deviceManager(default_device_manager_), using_custom_device_manager_(false) {
    startWithEmptyBounds(this);
  }

  AudioAppComponent::AudioAppComponent(AudioDeviceManager& device_manager) :
      deviceManager(device_manager), using_custom_device_manager_(true) {
    startWithEmptyBounds(this);
  }

  // (JUCE asserts that the subclass called shutdownAudio)
  AudioAppComponent::~AudioAppComponent() = default;

  void AudioAppComponent::setAudioChannels(int num_input_channels, int num_output_channels,
                                           const XmlElement* saved_state) {
    if (using_custom_device_manager_ && saved_state == nullptr) {
      AudioDeviceManager::AudioDeviceSetup setup = deviceManager.getAudioDeviceSetup();
      if (setup.inputChannels.countNumberOfSetBits() != num_input_channels ||
          setup.outputChannels.countNumberOfSetBits() != num_output_channels) {
        setup.inputChannels.clear();
        setup.outputChannels.clear();
        setup.inputChannels.setRange(0, num_input_channels, true);
        setup.outputChannels.setRange(0, num_output_channels, true);
        deviceManager.setAudioDeviceSetup(setup, false);
      }
    }
    else
      deviceManager.initialise(num_input_channels, num_output_channels, saved_state, true);

    deviceManager.addAudioCallback(&audio_source_player_);
    audio_source_player_.setSource(this);
  }

  void AudioAppComponent::shutdownAudio() {
    audio_source_player_.setSource(nullptr);
    deviceManager.removeAudioCallback(&audio_source_player_);
    // (other callbacks may still use the device)
    if (!using_custom_device_manager_)
      deviceManager.closeAudioDevice();
  }

} // namespace cowkit::juce
