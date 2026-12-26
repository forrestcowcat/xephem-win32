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

#include "cowkit_juce/juce_audio_devices/audio_io/AudioDeviceManager_qt.h"

#include "cowkit_juce/juce_core/files/FileFunctions_qt.h"
#include "cowkit_juce/juce_core/text/StringFunctions_qt.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstring>
#include <thread>

namespace cowkit::juce {

  // ---- JUCE's CallbackHandler: what the devices, the MIDI inputs and the device types call ----

  class AudioDeviceManager::CallbackHandler : public AudioIODeviceCallback, public MidiInputCallback,
                                              public AudioIODeviceType::Listener {
    public:
      explicit CallbackHandler(AudioDeviceManager& owner) noexcept : owner_(owner) { }

      void audioDeviceIOCallback(const float** ins, int num_ins, float** outs, int num_outs, int num_samples) override {
        owner_.audioDeviceIOCallbackInt(ins, num_ins, outs, num_outs, num_samples);
      }
      void audioDeviceAboutToStart(AudioIODevice* device) override { owner_.audioDeviceAboutToStartInt(device); }
      void audioDeviceStopped() override { owner_.audioDeviceStoppedInt(); }
      void audioDeviceError(const QString& message) override { owner_.audioDeviceErrorInt(message); }
      void handleIncomingMidiMessage(MidiInput* source, const MidiMessage& message) override {
        owner_.handleIncomingMidiMessageInt(source, message);
      }
      void audioDeviceListChanged() override { owner_.audioDeviceListChanged(); }

    private:
      AudioDeviceManager& owner_;
  };

  namespace {
    // (JUCE's String::equalsIgnoreCase after trim: upper case of A-Z only, as JUCE in the C locale)
    bool sameName(const QString& a, const QString& b) {
      return toUpperCase(trim(a)) == toUpperCase(trim(b));
    }

    bool deviceListContains(AudioIODeviceType* type, bool is_input, const QString& name) {
      for (const QString& device_name : type->getDeviceNames(is_input)) {
        if (sameName(device_name, name))
          return true;
      }
      return false;
    }

    // (JUCE's StringArray operator[]: an empty string out of range)
    QString nameAt(const QStringList& names, int index) {
      return index >= 0 && index < names.size() ? names[index] : QString();
    }

    void updateSetupChannels(AudioDeviceManager::AudioDeviceSetup& setup, int default_num_ins, int default_num_outs) {
      auto update_channels = [](const QString& device_name, BigInteger& channels, int default_num_channels) {
        if (device_name.isEmpty())
          channels.clear();
        else if (default_num_channels != -1) {
          channels.clear();
          channels.setRange(0, default_num_channels, true);
        }
      };
      update_channels(setup.inputDeviceName, setup.inputChannels,
                      setup.useDefaultInputChannels ? default_num_ins : -1);
      update_channels(setup.outputDeviceName, setup.outputChannels,
                      setup.useDefaultOutputChannels ? default_num_outs : -1);
    }

    // (JUCE's BigInteger::parseString (\"11\", 2): the default channels of a saved setup with none written)
    BigInteger firstTwoChannels() {
      BigInteger channels;
      channels.setRange(0, 2, true);
      return channels;
    }
  } // namespace

  bool AudioDeviceManager::AudioDeviceSetup::operator==(const AudioDeviceSetup& other) const {
    return outputDeviceName == other.outputDeviceName && inputDeviceName == other.inputDeviceName &&
           sampleRate == other.sampleRate && bufferSize == other.bufferSize &&
           inputChannels == other.inputChannels && useDefaultInputChannels == other.useDefaultInputChannels &&
           outputChannels == other.outputChannels && useDefaultOutputChannels == other.useDefaultOutputChannels;
  }

  AudioDeviceManager::AudioDeviceManager() : callback_handler_(std::make_unique<CallbackHandler>(*this)) { }

  AudioDeviceManager::~AudioDeviceManager() {
    current_audio_device_.reset();
  }

  // ---- the device types ----

  void AudioDeviceManager::createDeviceTypesIfNeeded() {
    if (!available_device_types_.empty())
      return;

    std::vector<std::unique_ptr<AudioIODeviceType>> types;
    createAudioDeviceTypes(types);
    for (auto& type : types)
      addAudioDeviceType(std::move(type));

    if (!available_device_types_.empty())
      current_device_type_ = available_device_types_.front()->getTypeName();
  }

  const std::vector<std::unique_ptr<AudioIODeviceType>>& AudioDeviceManager::getAvailableDeviceTypes() {
    scanDevicesIfNeeded();
    return available_device_types_;
  }

  void AudioDeviceManager::createAudioDeviceTypes(std::vector<std::unique_ptr<AudioIODeviceType>>& list) {
    for (auto& type : AudioIODeviceType::createRtAudioDeviceTypes())
      list.push_back(std::move(type));
  }

  void AudioDeviceManager::addAudioDeviceType(std::unique_ptr<AudioIODeviceType> new_device_type) {
    if (new_device_type == nullptr)
      return;
    available_device_types_.push_back(std::move(new_device_type));
    last_device_type_configs_.push_back(std::make_unique<AudioDeviceSetup>());
    available_device_types_.back()->addListener(callback_handler_.get());
  }

  void AudioDeviceManager::removeAudioDeviceType(AudioIODeviceType* device_type_to_remove) {
    if (device_type_to_remove == nullptr)
      return;
    for (size_t i = 0; i < available_device_types_.size(); ++i) {
      if (available_device_types_[i].get() == device_type_to_remove) {
        std::unique_ptr<AudioIODeviceType> removed = std::move(available_device_types_[i]);
        available_device_types_.erase(available_device_types_.begin() + static_cast<std::ptrdiff_t>(i));
        removed->removeListener(callback_handler_.get());
        last_device_type_configs_.erase(last_device_type_configs_.begin() + static_cast<std::ptrdiff_t>(i));
        return;
      }
    }
  }

  void AudioDeviceManager::audioDeviceListChanged() {
    if (current_audio_device_ != nullptr) {
      QString current_type_name = current_audio_device_->getTypeName();
      QString current_device_name = current_audio_device_->getName();
      bool still_available = false;
      for (auto& device_type : available_device_types_) {
        if (current_type_name != device_type->getTypeName())
          continue;
        if (device_type->getDeviceNames(true).contains(current_device_name) ||
            device_type->getDeviceNames(false).contains(current_device_name))
          still_available = true;
      }

      if (!still_available) {
        closeAudioDevice();
        AudioDeviceSetup setup = current_setup_;
        if (last_explicit_settings_.has_value()) {
          ChosenSettings settings = *last_explicit_settings_;
          initialiseFromSettings(settings, true, preferred_device_name_, &setup);
        }
        else
          initialiseDefault(preferred_device_name_, &setup);
      }

      if (current_audio_device_ != nullptr) {
        current_setup_.sampleRate = current_audio_device_->getCurrentSampleRate();
        current_setup_.bufferSize = current_audio_device_->getCurrentBufferSizeSamples();
        current_setup_.inputChannels = current_audio_device_->getActiveInputChannels();
        current_setup_.outputChannels = current_audio_device_->getActiveOutputChannels();
      }
    }

    sendChangeMessage();
  }

  // ---- initialising ----

  QString AudioDeviceManager::initialise(int num_input_channels_needed, int num_output_channels_needed,
                                         const XmlElement* saved_state, bool select_default_device_on_failure,
                                         const QString& preferred_default_device_name,
                                         const AudioDeviceSetup* preferred_setup_options) {
    (void)saved_state;
    (void)select_default_device_on_failure;
    scanDevicesIfNeeded();

    num_input_chans_needed_ = num_input_channels_needed;
    num_output_chans_needed_ = num_output_channels_needed;
    preferred_device_name_ = preferred_default_device_name;

    // (JUCE reads a saved "DEVICESETUP" here: NOT PORTED YET, see XmlElement)
    return initialiseDefault(preferred_device_name_, preferred_setup_options);
  }

  QString AudioDeviceManager::initialiseDefault(const QString& preferred_default_device_name,
                                                const AudioDeviceSetup* preferred_setup) {
    AudioDeviceSetup setup;
    if (preferred_setup != nullptr)
      setup = *preferred_setup;
    else if (!preferred_default_device_name.isEmpty()) {
      for (auto& type : available_device_types_) {
        for (const QString& output : type->getDeviceNames(false)) {
          if (matchesWildcard(output, preferred_default_device_name, true)) {
            setup.outputDeviceName = output;
            break;
          }
        }
        for (const QString& input : type->getDeviceNames(true)) {
          if (matchesWildcard(input, preferred_default_device_name, true)) {
            setup.inputDeviceName = input;
            break;
          }
        }
      }
    }

    insertDefaultDeviceNames(setup);
    return setAudioDeviceSetup(setup, false);
  }

  QString AudioDeviceManager::initialiseFromSettings(const ChosenSettings& settings,
                                                     bool select_default_device_on_failure,
                                                     const QString& preferred_default_device_name,
                                                     const AudioDeviceSetup* preferred_setup) {
    last_explicit_settings_ = settings;

    AudioDeviceSetup setup;
    if (preferred_setup != nullptr)
      setup = *preferred_setup;
    setup.inputDeviceName = settings.input_device_name;
    setup.outputDeviceName = settings.output_device_name;

    current_device_type_ = settings.device_type;
    if (findType(current_device_type_) == nullptr) {
      if (AudioIODeviceType* type = findType(setup.inputDeviceName, setup.outputDeviceName))
        current_device_type_ = type->getTypeName();
      else if (!available_device_types_.empty())
        current_device_type_ = available_device_types_.front()->getTypeName();
    }

    if (settings.buffer_size.has_value())
      setup.bufferSize = *settings.buffer_size;
    if (settings.sample_rate.has_value())
      setup.sampleRate = *settings.sample_rate;
    setup.inputChannels = settings.input_channels.value_or(firstTwoChannels());
    setup.outputChannels = settings.output_channels.value_or(firstTwoChannels());
    setup.useDefaultInputChannels = !settings.input_channels.has_value();
    setup.useDefaultOutputChannels = !settings.output_channels.has_value();

    QString error = setAudioDeviceSetup(setup, true);
    if (!error.isEmpty() && select_default_device_on_failure)
      error = initialise(num_input_chans_needed_, num_output_chans_needed_, nullptr, false, preferred_default_device_name);

    midi_device_infos_from_settings_ = settings.midi_inputs;
    enabled_midi_inputs_.clear();

    QList<MidiDeviceInfo> inputs = MidiInput::getAvailableDevices();
    for (const MidiDeviceInfo& info : midi_device_infos_from_settings_) {
      bool available = false;
      for (const MidiDeviceInfo& device : inputs)
        available = available || device.identifier == info.identifier;
      if (available)
        setMidiInputDeviceEnabled(info.identifier, true);
      else {
        for (const MidiDeviceInfo& device : inputs) {
          if (device.name == info.name) {
            if (!device.identifier.isEmpty())
              setMidiInputDeviceEnabled(device.identifier, true);
            break;
          }
        }
      }
    }
    return error;
  }

  QString AudioDeviceManager::initialiseWithDefaultDevices(int num_input_channels_needed, int num_output_channels_needed) {
    last_explicit_settings_.reset();
    return initialise(num_input_channels_needed, num_output_channels_needed, nullptr, false, {}, nullptr);
  }

  void AudioDeviceManager::insertDefaultDeviceNames(AudioDeviceSetup& setup) const {
    if (AudioIODeviceType* type = getCurrentDeviceTypeObject()) {
      if (num_output_chans_needed_ > 0 && setup.outputDeviceName.isEmpty())
        setup.outputDeviceName = nameAt(type->getDeviceNames(false), type->getDefaultDeviceIndex(false));
      if (num_input_chans_needed_ > 0 && setup.inputDeviceName.isEmpty())
        setup.inputDeviceName = nameAt(type->getDeviceNames(true), type->getDefaultDeviceIndex(true));
    }
  }

  void AudioDeviceManager::scanDevicesIfNeeded() {
    if (!list_needs_scanning_)
      return;
    list_needs_scanning_ = false;
    createDeviceTypesIfNeeded();
    for (auto& type : available_device_types_)
      type->scanForDevices();
  }

  AudioIODeviceType* AudioDeviceManager::findType(const QString& type_name) {
    scanDevicesIfNeeded();
    for (auto& type : available_device_types_) {
      if (type->getTypeName() == type_name)
        return type.get();
    }
    return nullptr;
  }

  AudioIODeviceType* AudioDeviceManager::findType(const QString& input_name, const QString& output_name) {
    scanDevicesIfNeeded();
    for (auto& type : available_device_types_) {
      if ((!input_name.isEmpty() && deviceListContains(type.get(), true, input_name)) ||
          (!output_name.isEmpty() && deviceListContains(type.get(), false, output_name)))
        return type.get();
    }
    return nullptr;
  }

  AudioDeviceManager::AudioDeviceSetup AudioDeviceManager::getAudioDeviceSetup() const {
    return current_setup_;
  }

  void AudioDeviceManager::getAudioDeviceSetup(AudioDeviceSetup& result) const {
    result = current_setup_;
  }

  void AudioDeviceManager::deleteCurrentDevice() {
    current_audio_device_.reset();
    current_setup_.inputDeviceName.clear();
    current_setup_.outputDeviceName.clear();
  }

  void AudioDeviceManager::setCurrentAudioDeviceType(const QString& type, bool treat_as_chosen_device) {
    for (size_t i = 0; i < available_device_types_.size(); ++i) {
      if (available_device_types_[i]->getTypeName() != type || current_device_type_ == type)
        continue;

      if (current_audio_device_ != nullptr) {
        closeAudioDevice();
        // (JUCE: a moment for the system's devices to sort themselves out)
        std::this_thread::sleep_for(std::chrono::milliseconds(1500));
      }

      current_device_type_ = type;
      AudioDeviceSetup setup = *last_device_type_configs_[i];
      insertDefaultDeviceNames(setup);
      setAudioDeviceSetup(setup, treat_as_chosen_device);
      sendChangeMessage();
      break;
    }
  }

  AudioIODeviceType* AudioDeviceManager::getCurrentDeviceTypeObject() const {
    for (auto& type : available_device_types_) {
      if (type->getTypeName() == current_device_type_)
        return type.get();
    }
    return available_device_types_.empty() ? nullptr : available_device_types_.front().get();
  }

  QString AudioDeviceManager::setAudioDeviceSetup(const AudioDeviceSetup& new_setup, bool treat_as_chosen_device) {
    if (new_setup != current_setup_)
      sendChangeMessage();
    else if (current_audio_device_ != nullptr)
      return {};

    stopDevice();

    if (getCurrentDeviceTypeObject() == nullptr ||
        (new_setup.inputDeviceName.isEmpty() && new_setup.outputDeviceName.isEmpty())) {
      deleteCurrentDevice();
      if (treat_as_chosen_device)
        updateChosenSettings();
      return {};
    }

    QString error;
    if (current_setup_.inputDeviceName != new_setup.inputDeviceName ||
        current_setup_.outputDeviceName != new_setup.outputDeviceName || current_audio_device_ == nullptr) {
      deleteCurrentDevice();
      scanDevicesIfNeeded();

      AudioIODeviceType* type = getCurrentDeviceTypeObject();
      if (!new_setup.outputDeviceName.isEmpty() && !deviceListContains(type, false, new_setup.outputDeviceName))
        return "No such device: " + new_setup.outputDeviceName;
      if (!new_setup.inputDeviceName.isEmpty() && !deviceListContains(type, true, new_setup.inputDeviceName))
        return "No such device: " + new_setup.inputDeviceName;

      current_audio_device_.reset(type->createDevice(new_setup.outputDeviceName, new_setup.inputDeviceName));
      if (current_audio_device_ == nullptr) {
        error = "Can't open the audio device!\n\n"
                "This may be because another application is currently using the same device - "
                "if so, you should close any other applications and try again!";
      }
      else
        error = current_audio_device_->getLastError();

      if (!error.isEmpty()) {
        deleteCurrentDevice();
        return error;
      }
    }

    current_setup_ = new_setup;

    if (!current_setup_.useDefaultInputChannels)
      num_input_chans_needed_ = current_setup_.inputChannels.countNumberOfSetBits();
    if (!current_setup_.useDefaultOutputChannels)
      num_output_chans_needed_ = current_setup_.outputChannels.countNumberOfSetBits();

    updateSetupChannels(current_setup_, num_input_chans_needed_, num_output_chans_needed_);

    if (current_setup_.inputChannels.isZero() && current_setup_.outputChannels.isZero()) {
      if (treat_as_chosen_device)
        updateChosenSettings();
      return {};
    }

    current_setup_.sampleRate = chooseBestSampleRate(current_setup_.sampleRate);
    current_setup_.bufferSize = chooseBestBufferSize(current_setup_.bufferSize);

    error = current_audio_device_->open(current_setup_.inputChannels, current_setup_.outputChannels,
                                        current_setup_.sampleRate, current_setup_.bufferSize);

    if (error.isEmpty()) {
      current_device_type_ = current_audio_device_->getTypeName();
      current_audio_device_->start(callback_handler_.get());

      current_setup_.sampleRate = current_audio_device_->getCurrentSampleRate();
      current_setup_.bufferSize = current_audio_device_->getCurrentBufferSizeSamples();
      current_setup_.inputChannels = current_audio_device_->getActiveInputChannels();
      current_setup_.outputChannels = current_audio_device_->getActiveOutputChannels();

      for (size_t i = 0; i < available_device_types_.size(); ++i) {
        if (available_device_types_[i]->getTypeName() == current_device_type_)
          *last_device_type_configs_[i] = current_setup_;
      }

      if (treat_as_chosen_device)
        updateChosenSettings();
    }
    else
      deleteCurrentDevice();

    return error;
  }

  double AudioDeviceManager::chooseBestSampleRate(double rate) const {
    QList<double> rates = current_audio_device_->getAvailableSampleRates();
    if (rate > 0 && rates.contains(rate))
      return rate;

    rate = current_audio_device_->getCurrentSampleRate();
    if (rate > 0 && rates.contains(rate))
      return rate;

    double lowest_above_44 = 0.0;
    for (int i = static_cast<int>(rates.size()); --i >= 0;) {
      double sample_rate = rates[i];
      if (sample_rate >= 44100.0 && (lowest_above_44 < 1.0 || sample_rate < lowest_above_44))
        lowest_above_44 = sample_rate;
    }
    if (lowest_above_44 > 0.0)
      return lowest_above_44;

    // (JUCE's Array operator[]: 0 for an empty list)
    return rates.isEmpty() ? 0.0 : rates[0];
  }

  int AudioDeviceManager::chooseBestBufferSize(int buffer_size) const {
    if (buffer_size > 0 && current_audio_device_->getAvailableBufferSizes().contains(buffer_size))
      return buffer_size;
    return current_audio_device_->getDefaultBufferSize();
  }

  void AudioDeviceManager::stopDevice() {
    if (current_audio_device_ != nullptr)
      current_audio_device_->stop();
    test_sound_.reset();
  }

  void AudioDeviceManager::closeAudioDevice() {
    stopDevice();
    current_audio_device_.reset();
  }

  void AudioDeviceManager::restartLastAudioDevice() {
    if (current_audio_device_ != nullptr)
      return;
    // (JUCE: only reopens what closeAudioDevice closed; asserts if nothing was open)
    if (current_setup_.inputDeviceName.isEmpty() && current_setup_.outputDeviceName.isEmpty())
      return;
    AudioDeviceSetup setup = current_setup_;
    setAudioDeviceSetup(setup, false);
  }

  void AudioDeviceManager::updateChosenSettings() {
    ChosenSettings settings;
    settings.device_type = current_device_type_;
    settings.output_device_name = current_setup_.outputDeviceName;
    settings.input_device_name = current_setup_.inputDeviceName;

    if (current_audio_device_ != nullptr) {
      settings.sample_rate = current_audio_device_->getCurrentSampleRate();
      if (current_audio_device_->getDefaultBufferSize() != current_audio_device_->getCurrentBufferSizeSamples())
        settings.buffer_size = current_audio_device_->getCurrentBufferSizeSamples();
      if (!current_setup_.useDefaultInputChannels)
        settings.input_channels = current_setup_.inputChannels;
      if (!current_setup_.useDefaultOutputChannels)
        settings.output_channels = current_setup_.outputChannels;
    }

    for (auto& input : enabled_midi_inputs_)
      settings.midi_inputs.append(input->getDeviceInfo());

    if (!midi_device_infos_from_settings_.isEmpty()) {
      // (the inputs chosen before that are not plugged in now)
      QList<MidiDeviceInfo> available = MidiInput::getAvailableDevices();
      for (const MidiDeviceInfo& device : midi_device_infos_from_settings_) {
        if (!available.contains(device))
          settings.midi_inputs.append(device);
      }
    }

    last_explicit_settings_ = settings;
  }

  // ---- audio callbacks ----

  void AudioDeviceManager::addAudioCallback(AudioIODeviceCallback* new_callback) {
    {
      std::lock_guard<std::recursive_mutex> lock(audio_callback_lock_);
      if (std::find(callbacks_.begin(), callbacks_.end(), new_callback) != callbacks_.end())
        return;
    }

    if (current_audio_device_ != nullptr && new_callback != nullptr)
      new_callback->audioDeviceAboutToStart(current_audio_device_.get());

    std::lock_guard<std::recursive_mutex> lock(audio_callback_lock_);
    callbacks_.push_back(new_callback);
  }

  void AudioDeviceManager::removeAudioCallback(AudioIODeviceCallback* callback) {
    if (callback == nullptr)
      return;

    bool needs_deinitialising = current_audio_device_ != nullptr;
    {
      std::lock_guard<std::recursive_mutex> lock(audio_callback_lock_);
      auto found = std::find(callbacks_.begin(), callbacks_.end(), callback);
      needs_deinitialising = needs_deinitialising && found != callbacks_.end();
      if (found != callbacks_.end())
        callbacks_.erase(found);
    }

    if (needs_deinitialising)
      callback->audioDeviceStopped();
  }

  // (the device's thread: no Qt; the spare buffer allocates only when it must grow)
  void AudioDeviceManager::audioDeviceIOCallbackInt(const float** input_channel_data, int num_input_channels,
                                                    float** output_channel_data, int num_output_channels,
                                                    int num_samples) {
    std::lock_guard<std::recursive_mutex> lock(audio_callback_lock_);

    if (!callbacks_.empty()) {
      temp_buffer_.setSize(std::max(1, num_output_channels), std::max(1, num_samples), false, false, true);
      callbacks_[0]->audioDeviceIOCallback(input_channel_data, num_input_channels, output_channel_data,
                                           num_output_channels, num_samples);

      float** temp_channels = temp_buffer_.getArrayOfWritePointers();
      for (int i = static_cast<int>(callbacks_.size()); --i > 0;) {
        callbacks_[static_cast<size_t>(i)]->audioDeviceIOCallback(input_channel_data, num_input_channels,
                                                                  temp_channels, num_output_channels, num_samples);
        for (int channel = 0; channel < num_output_channels; ++channel) {
          float* source = temp_channels[channel];
          float* destination = output_channel_data[channel];
          if (source != nullptr && destination != nullptr) {
            for (int j = 0; j < num_samples; ++j)
              destination[j] += source[j];
          }
        }
      }
    }
    else {
      for (int i = 0; i < num_output_channels; ++i)
        std::memset(output_channel_data[i], 0, static_cast<size_t>(num_samples) * sizeof(float));
    }

    if (test_sound_ != nullptr) {
      int num_test_samples = std::min(num_samples, test_sound_->getNumSamples() - test_sound_position_);
      const float* source = test_sound_->getReadPointer(0, test_sound_position_);
      for (int i = 0; i < num_output_channels; ++i) {
        for (int j = 0; j < num_test_samples; ++j)
          output_channel_data[i][j] += source[j];
      }
      test_sound_position_ += num_test_samples;
      if (test_sound_position_ >= test_sound_->getNumSamples())
        test_sound_.reset();
    }
  }

  void AudioDeviceManager::audioDeviceAboutToStartInt(AudioIODevice* device) {
    {
      std::lock_guard<std::recursive_mutex> lock(audio_callback_lock_);
      for (int i = static_cast<int>(callbacks_.size()); --i >= 0;)
        callbacks_[static_cast<size_t>(i)]->audioDeviceAboutToStart(device);
    }
    sendChangeMessage();
  }

  void AudioDeviceManager::audioDeviceStoppedInt() {
    sendChangeMessage();
    std::lock_guard<std::recursive_mutex> lock(audio_callback_lock_);
    for (int i = static_cast<int>(callbacks_.size()); --i >= 0;)
      callbacks_[static_cast<size_t>(i)]->audioDeviceStopped();
  }

  void AudioDeviceManager::audioDeviceErrorInt(const QString& message) {
    std::lock_guard<std::recursive_mutex> lock(audio_callback_lock_);
    for (int i = static_cast<int>(callbacks_.size()); --i >= 0;)
      callbacks_[static_cast<size_t>(i)]->audioDeviceError(message);
  }

  // ---- MIDI ----

  void AudioDeviceManager::setMidiInputDeviceEnabled(const QString& device_identifier, bool enabled) {
    if (enabled == isMidiInputDeviceEnabled(device_identifier))
      return;

    if (enabled) {
      if (std::unique_ptr<MidiInput> input = MidiInput::openDevice(device_identifier, callback_handler_.get())) {
        enabled_midi_inputs_.push_back(std::move(input));
        enabled_midi_inputs_.back()->start();
      }
    }
    else {
      enabled_midi_inputs_.erase(std::remove_if(enabled_midi_inputs_.begin(), enabled_midi_inputs_.end(),
                                                [&device_identifier](const std::unique_ptr<MidiInput>& input) {
                                                  return input->getIdentifier() == device_identifier;
                                                }),
                                 enabled_midi_inputs_.end());
    }

    updateChosenSettings();
    sendChangeMessage();
  }

  bool AudioDeviceManager::isMidiInputDeviceEnabled(const QString& device_identifier) const {
    for (auto& input : enabled_midi_inputs_) {
      if (input->getIdentifier() == device_identifier)
        return true;
    }
    return false;
  }

  void AudioDeviceManager::addMidiInputDeviceCallback(const QString& device_identifier, MidiInputCallback* callback) {
    removeMidiInputDeviceCallback(device_identifier, callback);
    if (device_identifier.isEmpty() || isMidiInputDeviceEnabled(device_identifier)) {
      std::lock_guard<std::recursive_mutex> lock(midi_callback_lock_);
      midi_callbacks_.push_back({ device_identifier, callback });
    }
  }

  void AudioDeviceManager::removeMidiInputDeviceCallback(const QString& device_identifier,
                                                         MidiInputCallback* callback) {
    for (int i = static_cast<int>(midi_callbacks_.size()); --i >= 0;) {
      const MidiCallbackInfo& info = midi_callbacks_[static_cast<size_t>(i)];
      if (info.callback == callback && info.device_identifier == device_identifier) {
        std::lock_guard<std::recursive_mutex> lock(midi_callback_lock_);
        midi_callbacks_.erase(midi_callbacks_.begin() + i);
      }
    }
  }

  // (the MIDI device's thread: no Qt)
  void AudioDeviceManager::handleIncomingMidiMessageInt(MidiInput* source, const MidiMessage& message) {
    if (message.isActiveSense())
      return;
    std::lock_guard<std::recursive_mutex> lock(midi_callback_lock_);
    for (const MidiCallbackInfo& info : midi_callbacks_) {
      if (info.device_identifier.isEmpty() || info.device_identifier == source->getIdentifier())
        info.callback->handleIncomingMidiMessage(source, message);
    }
  }

  void AudioDeviceManager::setMidiInputEnabled(const QString& device_name, bool enabled) {
    for (const MidiDeviceInfo& device : MidiInput::getAvailableDevices()) {
      if (device.name == device_name) {
        setMidiInputDeviceEnabled(device.identifier, enabled);
        return;
      }
    }
  }

  bool AudioDeviceManager::isMidiInputEnabled(const QString& device_name) const {
    for (const MidiDeviceInfo& device : MidiInput::getAvailableDevices()) {
      if (device.name == device_name)
        return isMidiInputDeviceEnabled(device.identifier);
    }
    return false;
  }

  void AudioDeviceManager::addMidiInputCallback(const QString& device_name, MidiInputCallback* callback) {
    if (device_name.isEmpty()) {
      addMidiInputDeviceCallback({}, callback);
      return;
    }
    for (const MidiDeviceInfo& device : MidiInput::getAvailableDevices()) {
      if (device.name == device_name) {
        addMidiInputDeviceCallback(device.identifier, callback);
        return;
      }
    }
  }

  void AudioDeviceManager::removeMidiInputCallback(const QString& device_name, MidiInputCallback* callback) {
    for (const MidiDeviceInfo& device : MidiInput::getAvailableDevices()) {
      if (device.name == device_name) {
        removeMidiInputDeviceCallback(device.identifier, callback);
        return;
      }
    }
  }

  // ---- the test sound: a second of 440 Hz at half level, faded in over a tenth and out over a quarter ----

  void AudioDeviceManager::playTestSound() {
    {
      std::unique_ptr<AudioBuffer<float>> old_sound;
      {
        std::lock_guard<std::recursive_mutex> lock(audio_callback_lock_);
        std::swap(old_sound, test_sound_);
      }
    }

    test_sound_position_ = 0;
    if (current_audio_device_ == nullptr)
      return;

    double sample_rate = current_audio_device_->getCurrentSampleRate();
    int sound_length = static_cast<int>(sample_rate);
    double frequency = 440.0;
    float amplitude = 0.5f;
    double phase_per_sample = 6.283185307179586476925286766559 / (sample_rate / frequency);

    auto new_sound = std::make_unique<AudioBuffer<float>>(1, sound_length);
    float* data = new_sound->getWritePointer(0);
    for (int i = 0; i < sound_length; ++i)
      data[i] = amplitude * static_cast<float>(std::sin(i * phase_per_sample));
    new_sound->applyGainRamp(0, 0, sound_length / 10, 0.0f, 1.0f);
    new_sound->applyGainRamp(0, sound_length - sound_length / 4, sound_length / 4, 1.0f, 0.0f);

    std::lock_guard<std::recursive_mutex> lock(audio_callback_lock_);
    std::swap(test_sound_, new_sound);
  }

  int AudioDeviceManager::getXRunCount() const noexcept {
    int device_xruns = current_audio_device_ != nullptr ? current_audio_device_->getXRunCount() : -1;
    return std::max(0, device_xruns);
  }

} // namespace cowkit::juce
