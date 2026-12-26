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

#include "cowkit_juce/juce_audio_basics/buffers/AudioBuffer.h"
#include "cowkit_juce/juce_audio_devices/audio_io/AudioIODeviceType_qt.h"
#include "cowkit_juce/juce_audio_devices/midi_io/MidiDevices_qt.h"
#include "cowkit_juce/juce_events/broadcasters/ChangeBroadcaster_qt.h"

#include <QString>

#include <memory>
#include <mutex>
#include <optional>
#include <vector>

namespace cowkit::juce {

  class XmlElement;   // (JUCE's saved settings: NOT PORTED YET -- only nullptr may be passed where JUCE takes one)

  // 0.35.0 (the standalone): JUCE 6.0.5's AudioDeviceManager -- which sound card is open and how, which MIDI
  // inputs are on, and who hears them. Kept as JUCE's:
  // - the device types (createAudioDeviceTypes: RtAudio's, see AudioIODeviceType), scanned once when first asked;
  //   the current type is the first unless chosen;
  // - initialise / initialiseWithDefaultDevices / setAudioDeviceSetup / setCurrentAudioDeviceType /
  //   closeAudioDevice / restartLastAudioDevice step for step (default names, "No such device: ", the "Can't open
  //   the audio device!" text, default channels, the best rate (the asked one, else the device's, else the lowest
  //   at 44100 or above, else the first) and size, what each type last used, 1.5 s rest between types);
  // - the explicitly chosen settings (JUCE's XML: kept here as the same values in a struct of their own), used
  //   again when the open device leaves its type's list;
  // - the audio callbacks: the first writes into the device's output, each other into a spare buffer added on
  //   top; with none the output is silent; the test sound (playTestSound) added last;
  // - MIDI inputs by identifier (and JUCE's deprecated by-name functions), callbacks for one input or all ("");
  //   active sensing is not passed on;
  // - a change message (ChangeBroadcaster) where JUCE sends one.
  // Not done (Vital does not use them): the XML in and out (createStateXml), MIDI output, the CPU load and xrun
  // measurer (getCpuUsage), the input / output level meters.
  class AudioDeviceManager : public ChangeBroadcaster {
    public:
      struct AudioDeviceSetup {
        QString outputDeviceName;
        QString inputDeviceName;
        double sampleRate = 0;
        int bufferSize = 0;
        BigInteger inputChannels;
        bool useDefaultInputChannels = true;
        BigInteger outputChannels;
        bool useDefaultOutputChannels = true;

        bool operator==(const AudioDeviceSetup& other) const;
        bool operator!=(const AudioDeviceSetup& other) const { return !(*this == other); }
      };

      AudioDeviceManager();
      ~AudioDeviceManager() override;

      QString initialise(int num_input_channels_needed, int num_output_channels_needed, const XmlElement* saved_state,
                         bool select_default_device_on_failure, const QString& preferred_default_device_name = {},
                         const AudioDeviceSetup* preferred_setup_options = nullptr);
      QString initialiseWithDefaultDevices(int num_input_channels_needed, int num_output_channels_needed);

      AudioDeviceSetup getAudioDeviceSetup() const;
      void getAudioDeviceSetup(AudioDeviceSetup& result) const;
      QString setAudioDeviceSetup(const AudioDeviceSetup& new_setup, bool treat_as_chosen_device);

      AudioIODevice* getCurrentAudioDevice() const noexcept { return current_audio_device_.get(); }
      QString getCurrentAudioDeviceType() const { return current_device_type_; }
      AudioIODeviceType* getCurrentDeviceTypeObject() const;
      void setCurrentAudioDeviceType(const QString& type, bool treat_as_chosen_device);
      const std::vector<std::unique_ptr<AudioIODeviceType>>& getAvailableDeviceTypes();
      void addAudioDeviceType(std::unique_ptr<AudioIODeviceType> new_device_type);
      void removeAudioDeviceType(AudioIODeviceType* device_type_to_remove);

      void closeAudioDevice();
      void restartLastAudioDevice();

      void addAudioCallback(AudioIODeviceCallback* new_callback);
      void removeAudioCallback(AudioIODeviceCallback* callback);

      void setMidiInputDeviceEnabled(const QString& device_identifier, bool enabled);
      bool isMidiInputDeviceEnabled(const QString& device_identifier) const;
      void addMidiInputDeviceCallback(const QString& device_identifier, MidiInputCallback* callback);
      void removeMidiInputDeviceCallback(const QString& device_identifier, MidiInputCallback* callback);
      // (JUCE's deprecated by-name versions, which Vital uses)
      void setMidiInputEnabled(const QString& device_name, bool enabled);
      bool isMidiInputEnabled(const QString& device_name) const;
      void addMidiInputCallback(const QString& device_name, MidiInputCallback* callback);
      void removeMidiInputCallback(const QString& device_name, MidiInputCallback* callback);

      void playTestSound();
      int getXRunCount() const noexcept;

      AudioDeviceManager(const AudioDeviceManager&) = delete;
      AudioDeviceManager& operator=(const AudioDeviceManager&) = delete;

    protected:
      // (JUCE's: the types to offer; a subclass may give others)
      virtual void createAudioDeviceTypes(std::vector<std::unique_ptr<AudioIODeviceType>>& list);

    private:
      friend class AudioDeviceManagerTest;   // (CowKit's test: the MIDI routing without a MIDI system)
      class CallbackHandler;

      // the values of JUCE's "DEVICESETUP" XML
      struct ChosenSettings {
        QString device_type;
        QString output_device_name;
        QString input_device_name;
        std::optional<double> sample_rate;
        std::optional<int> buffer_size;
        std::optional<BigInteger> input_channels;
        std::optional<BigInteger> output_channels;
        QList<MidiDeviceInfo> midi_inputs;
      };

      QString initialiseDefault(const QString& preferred_default_device_name, const AudioDeviceSetup* preferred_setup);
      QString initialiseFromSettings(const ChosenSettings& settings, bool select_default_device_on_failure,
                                     const QString& preferred_default_device_name,
                                     const AudioDeviceSetup* preferred_setup);
      void insertDefaultDeviceNames(AudioDeviceSetup& setup) const;
      void scanDevicesIfNeeded();
      void createDeviceTypesIfNeeded();
      AudioIODeviceType* findType(const QString& type_name);
      AudioIODeviceType* findType(const QString& input_name, const QString& output_name);
      void deleteCurrentDevice();
      void stopDevice();
      double chooseBestSampleRate(double rate) const;
      int chooseBestBufferSize(int buffer_size) const;
      void updateChosenSettings();
      void audioDeviceListChanged();

      void audioDeviceIOCallbackInt(const float** input_channel_data, int num_input_channels,
                                    float** output_channel_data, int num_output_channels, int num_samples);
      void audioDeviceAboutToStartInt(AudioIODevice* device);
      void audioDeviceStoppedInt();
      void audioDeviceErrorInt(const QString& message);
      void handleIncomingMidiMessageInt(MidiInput* source, const MidiMessage& message);

      std::vector<std::unique_ptr<AudioIODeviceType>> available_device_types_;
      std::vector<std::unique_ptr<AudioDeviceSetup>> last_device_type_configs_;
      AudioDeviceSetup current_setup_;
      std::unique_ptr<AudioIODevice> current_audio_device_;
      std::vector<AudioIODeviceCallback*> callbacks_;
      int num_input_chans_needed_ = 0;
      int num_output_chans_needed_ = 2;
      QString preferred_device_name_;
      QString current_device_type_;
      std::optional<ChosenSettings> last_explicit_settings_;
      bool list_needs_scanning_ = true;
      AudioBuffer<float> temp_buffer_;

      struct MidiCallbackInfo {
        QString device_identifier;
        MidiInputCallback* callback;
      };
      QList<MidiDeviceInfo> midi_device_infos_from_settings_;
      std::vector<std::unique_ptr<MidiInput>> enabled_midi_inputs_;
      std::vector<MidiCallbackInfo> midi_callbacks_;

      std::unique_ptr<AudioBuffer<float>> test_sound_;
      int test_sound_position_ = 0;

      std::recursive_mutex audio_callback_lock_;
      std::recursive_mutex midi_callback_lock_;
      std::unique_ptr<CallbackHandler> callback_handler_;
  };

} // namespace cowkit::juce
