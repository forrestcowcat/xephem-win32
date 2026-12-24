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

#include "cowkit_juce/juce_audio_devices/midi_io/MidiDevices_qt.h"

#include "cowkit_juce/juce_core/time/Time.h"

#include "RtMidi.h"

#include <QCoreApplication>

namespace cowkit::juce {

  namespace {
    RtMidi::Api midiApi() {
      if (qgetenv("COWKIT_RTMIDI_API") == "jack")
        return RtMidi::UNIX_JACK;
#if defined(_WIN32)
      return RtMidi::WINDOWS_MM;
#elif defined(__APPLE__)
      return RtMidi::MACOSX_CORE;
#else
      return RtMidi::LINUX_ALSA;
#endif
    }

    QString clientName() {
      QString name = QCoreApplication::applicationName();
      return name.isEmpty() ? QStringLiteral("CowKit") : name;
    }

    // An input to ask the port list with; none when the system has no MIDI (RtMidi throws then).
    std::unique_ptr<RtMidiIn> makeInput() {
      try {
        auto input = std::make_unique<RtMidiIn>(midiApi(), clientName().toStdString());
        input->setErrorCallback([](RtMidiError::Type, const std::string&, void*) { }, nullptr);
        return input;
      }
      catch (const RtMidiError&) {
        return nullptr;
      }
    }
  } // namespace

  QList<MidiDeviceInfo> MidiInput::getAvailableDevices() {
    QList<MidiDeviceInfo> devices;
    std::unique_ptr<RtMidiIn> probe = makeInput();
    if (probe == nullptr)
      return devices;
    unsigned int count = probe->getPortCount();
    for (unsigned int i = 0; i < count; ++i) {
      QString name = QString::fromStdString(probe->getPortName(i));
      if (!name.isEmpty())
        devices.append(MidiDeviceInfo(name, name));
    }
    return devices;
  }

  // (JUCE: the first, or an empty one)
  MidiDeviceInfo MidiInput::getDefaultDevice() {
    QList<MidiDeviceInfo> devices = getAvailableDevices();
    return devices.isEmpty() ? MidiDeviceInfo() : devices.first();
  }

  QStringList MidiInput::getDevices() {
    QStringList names;
    for (const MidiDeviceInfo& device : getAvailableDevices())
      names.append(device.name);
    return names;
  }

  std::unique_ptr<MidiInput> MidiInput::openDevice(const QString& device_identifier, MidiInputCallback* callback) {
    if (device_identifier.isEmpty() || callback == nullptr)
      return nullptr;

    std::unique_ptr<RtMidiIn> input = makeInput();
    if (input == nullptr)
      return nullptr;

    unsigned int count = input->getPortCount();
    for (unsigned int i = 0; i < count; ++i) {
      QString name = QString::fromStdString(input->getPortName(i));
      if (name != device_identifier)
        continue;

      std::unique_ptr<MidiInput> device(new MidiInput(MidiDeviceInfo(name, name), callback));
      input->openPort(i, clientName().toStdString());
      if (!input->isPortOpen())
        return nullptr;
      // (sysex left out; timing clock and active sensing kept, as JUCE's -- the device manager drops active
      // sensing itself)
      input->ignoreTypes(true, false, false);
      input->setCallback(&MidiInput::rtCallback, device.get());
      device->rt_ = std::move(input);
      return device;
    }
    return nullptr;
  }

  MidiInput::MidiInput(MidiDeviceInfo info, MidiInputCallback* callback) :
      info_(std::move(info)), callback_(callback) { }

  MidiInput::~MidiInput() {
    stop();
    if (rt_ != nullptr) {
      rt_->cancelCallback();
      rt_->closePort();
    }
  }

  void MidiInput::start() { started_ = true; }
  void MidiInput::stop() { started_ = false; }

  // (RtMidi's thread: no Qt)
  void MidiInput::rtCallback(double delta_time, std::vector<unsigned char>* message, void* user_data) {
    (void)delta_time;
    MidiInput* input = static_cast<MidiInput*>(user_data);
    if (!input->started_ || message == nullptr || message->empty() || message->size() > 3)
      return;

    MidiMessage midi(message->data(), static_cast<int>(message->size()));
    midi.setTimeStamp(Time::getMillisecondCounterHiRes() * 0.001);
    input->callback_->handleIncomingMidiMessage(input, midi);
  }

} // namespace cowkit::juce
