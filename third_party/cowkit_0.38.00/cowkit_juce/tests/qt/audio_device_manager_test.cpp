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

#include "cowkit_juce/juce_audio_devices/audio_io/AudioDeviceManager_qt.h"
#include "cowkit_juce/juce_audio_devices/sources/AudioSourcePlayer_qt.h"
#include "cowkit_juce/juce_audio_utils/gui/AudioAppComponent_qt.h"

#include <QCoreApplication>
#include <QObject>
#include <QTest>

#include <atomic>
#include <thread>

namespace cowkit::juce {

  namespace {
    // A fake sound card: records what is asked; "bad" in the name fails to open.
    struct FakeDevice : AudioIODevice {
      FakeDevice(const QString& name, int outputs, QList<double> rates) :
          AudioIODevice(name, "Fake"), outputs_(outputs), rates_(std::move(rates)) { }
      ~FakeDevice() override { close(); }
      QStringList getOutputChannelNames() override { QStringList l; for (int i = 0; i < outputs_; ++i) l << QString::number(i); return l; }
      QStringList getInputChannelNames() override { return {}; }
      QList<double> getAvailableSampleRates() override { return rates_; }
      QList<int> getAvailableBufferSizes() override { return { 128, 256, 512 }; }
      int getDefaultBufferSize() override { return 256; }
      QString open(const BigInteger& in, const BigInteger& out, double rate, int size) override {
        (void)in;
        if (getName().contains("bad"))
          return "will not open";
        rate_ = rate;
        size_ = size;
        active_.clear();
        for (int c = 0; c < outputs_; ++c)
          if (out[c]) active_.setBit(c);
        open_ = true;
        return {};
      }
      void close() override { stop(); open_ = false; }
      bool isOpen() override { return open_; }
      void start(AudioIODeviceCallback* callback) override {
        if (!open_) callback = nullptr;
        if (callback) callback->audioDeviceAboutToStart(this);
        callback_ = callback;
      }
      void stop() override {
        AudioIODeviceCallback* old = callback_;
        callback_ = nullptr;
        if (old) old->audioDeviceStopped();
      }
      bool isPlaying() override { return callback_ != nullptr; }
      QString getLastError() override { return {}; }
      int getCurrentBufferSizeSamples() override { return size_; }
      double getCurrentSampleRate() override { return rate_; }
      int getCurrentBitDepth() override { return 32; }
      BigInteger getActiveOutputChannels() const override { return active_; }
      BigInteger getActiveInputChannels() const override { return {}; }
      int getOutputLatencyInSamples() override { return 0; }
      int getInputLatencyInSamples() override { return 0; }

      // one block of the device's thread
      void run(std::vector<std::vector<float>>& out) {
        std::vector<float*> pointers;
        for (auto& channel : out) pointers.push_back(channel.data());
        if (callback_)
          callback_->audioDeviceIOCallback(nullptr, 0, pointers.data(), static_cast<int>(pointers.size()),
                                           static_cast<int>(out.empty() ? 0 : out[0].size()));
      }

      int outputs_;
      QList<double> rates_;
      bool open_ = false;
      double rate_ = 0;
      int size_ = 0;
      BigInteger active_;
      AudioIODeviceCallback* callback_ = nullptr;
    };

    struct FakeType : AudioIODeviceType {
      FakeType(const QString& name, QStringList outputs, int default_index) :
          AudioIODeviceType(name), outputs_(std::move(outputs)), default_(default_index) { }
      void scanForDevices() override { ++scans; }
      QStringList getDeviceNames(bool inputs) const override { return inputs ? QStringList() : outputs_; }
      int getDefaultDeviceIndex(bool) const override { return default_; }
      int getIndexOfDevice(AudioIODevice* d, bool) const override { return static_cast<int>(outputs_.indexOf(d->getName())); }
      bool hasSeparateInputsAndOutputs() const override { return true; }
      AudioIODevice* createDevice(const QString& out, const QString&) override {
        if (!outputs_.contains(out)) return nullptr;
        last = new FakeDevice(out, 2, { 22050.0, 48000.0, 96000.0 });
        return last;
      }
      void removeFirst() { outputs_.removeFirst(); callDeviceChangeListeners(); }
      QStringList outputs_;
      int default_;
      int scans = 0;
      FakeDevice* last = nullptr;
    };

    struct Recorder : AudioIODeviceCallback {
      explicit Recorder(float v) : value(v) { }
      void audioDeviceIOCallback(const float**, int, float** out, int num_out, int n) override {
        ++blocks;
        for (int c = 0; c < num_out; ++c) for (int i = 0; i < n; ++i) out[c][i] = value;
      }
      void audioDeviceAboutToStart(AudioIODevice* d) override { ++starts; rate = d->getCurrentSampleRate(); }
      void audioDeviceStopped() override { ++stops; }
      float value;
      int blocks = 0, starts = 0, stops = 0;
      double rate = 0;
    };

    struct Changes : ChangeListener {
      void changeListenerCallback(ChangeBroadcaster*) override { ++count; }
      int count = 0;
    };

    struct MidiRecorder : MidiInputCallback {
      void handleIncomingMidiMessage(MidiInput*, const MidiMessage& m) override { notes.push_back(m.getNoteNumber()); }
      std::vector<int> notes;
    };

    struct Tone : AudioAppComponent {
      explicit Tone(AudioDeviceManager& manager) : AudioAppComponent(manager) { }
      ~Tone() override { shutdownAudio(); }
      void prepareToPlay(int block, double rate) override { prepared_block = block; prepared_rate = rate; }
      void releaseResources() override { ++released; }
      void getNextAudioBlock(const AudioSourceChannelInfo& info) override {
        for (int c = 0; c < info.buffer->getNumChannels(); ++c)
          for (int i = 0; i < info.numSamples; ++i) info.buffer->getWritePointer(c)[i] = 0.5f;
      }
      int prepared_block = 0;
      double prepared_rate = 0;
      int released = 0;
    };
  } // namespace

  // 0.35.0: AudioDeviceManager, AudioSourcePlayer, AudioAppComponent, ChangeBroadcaster (also compared with
  // JUCE 6.0.5's under the same fake devices, not shipped), and the RtAudio types this system has.
  class AudioDeviceManagerTest : public QObject {
    Q_OBJECT

    private slots:
      void initialiseOpensTheDefault() {
        AudioDeviceManager manager;
        auto* type = new FakeType("Fake", { "One", "Two" }, 1);
        manager.addAudioDeviceType(std::unique_ptr<AudioIODeviceType>(type));
        QVERIFY(manager.initialise(0, 2, nullptr, true).isEmpty());
        QCOMPARE(type->scans, 1);
        QVERIFY(manager.getCurrentAudioDevice() != nullptr);
        QCOMPARE(manager.getCurrentAudioDevice()->getName(), QString("Two"));
        AudioDeviceManager::AudioDeviceSetup setup = manager.getAudioDeviceSetup();
        QCOMPARE(setup.outputDeviceName, QString("Two"));
        QCOMPARE(setup.sampleRate, 48000.0);   // (none asked for: the lowest at 44100 or above)
        QCOMPARE(setup.bufferSize, 256);       // (the device's default)
        QCOMPARE(setup.outputChannels.countNumberOfSetBits(), 2);
        QCOMPARE(manager.getCurrentAudioDeviceType(), QString("Fake"));
      }

      void setupErrorsAndRates() {
        AudioDeviceManager manager;
        auto* type = new FakeType("Fake", { "One", "bad" }, 0);
        manager.addAudioDeviceType(std::unique_ptr<AudioIODeviceType>(type));
        manager.initialise(0, 2, nullptr, true);
        AudioDeviceManager::AudioDeviceSetup setup = manager.getAudioDeviceSetup();
        setup.outputDeviceName = "Nowhere";
        QCOMPARE(manager.setAudioDeviceSetup(setup, true), QString("No such device: Nowhere"));
        setup.outputDeviceName = " one ";   // (in the list: names compared trimmed, A-Z in any case; the type is then
                                           // asked for " one ", which this one does not make)
        QVERIFY(manager.setAudioDeviceSetup(setup, true).startsWith("Can't open the audio device!"));
        setup.outputDeviceName = "One";
        setup.sampleRate = 96000.0;
        setup.bufferSize = 512;
        QVERIFY(manager.setAudioDeviceSetup(setup, true).isEmpty());
        QCOMPARE(manager.getAudioDeviceSetup().sampleRate, 96000.0);
        QCOMPARE(manager.getAudioDeviceSetup().bufferSize, 512);
        setup.outputDeviceName = "bad";
        QCOMPARE(manager.setAudioDeviceSetup(setup, true), QString("will not open"));
        QVERIFY(manager.getCurrentAudioDevice() == nullptr);
        QVERIFY(manager.getAudioDeviceSetup().outputDeviceName.isEmpty());
      }

      void callbacksMixAndTestSound() {
        AudioDeviceManager manager;
        auto* type = new FakeType("Fake", { "One" }, 0);
        manager.addAudioDeviceType(std::unique_ptr<AudioIODeviceType>(type));
        manager.initialise(0, 2, nullptr, true);
        FakeDevice* device = type->last;
        Recorder first(0.25f), second(0.5f);
        manager.addAudioCallback(&first);
        manager.addAudioCallback(&second);
        manager.addAudioCallback(&first);   // (once only)
        QCOMPARE(first.starts, 1);
        QCOMPARE(first.rate, 48000.0);
        std::vector<std::vector<float>> out(2, std::vector<float>(64, 9.0f));
        device->run(out);
        QCOMPARE(out[0][10], 0.75f);   // the first writes, the others are added
        QCOMPARE(out[1][63], 0.75f);
        manager.removeAudioCallback(&second);
        QCOMPARE(second.stops, 1);
        manager.removeAudioCallback(&first);
        device->run(out);
        QCOMPARE(out[0][0], 0.0f);     // none: silence

        manager.playTestSound();
        std::vector<std::vector<float>> tone(2, std::vector<float>(4800, 0.0f));
        device->run(tone);
        QCOMPARE(tone[0][0], 0.0f);    // (faded in from 0)
        float loudest = 0.0f;
        for (float v : tone[0]) loudest = std::max(loudest, std::abs(v));
        QVERIFY(loudest > 0.2f && loudest <= 0.5f);
      }

      void changeMessagesAndListChange() {
        AudioDeviceManager manager;
        auto* type = new FakeType("Fake", { "One", "Two" }, 0);
        manager.addAudioDeviceType(std::unique_ptr<AudioIODeviceType>(type));
        Changes changes;
        manager.addChangeListener(&changes);
        manager.initialise(0, 2, nullptr, true);
        QCOMPARE(changes.count, 0);       // (later, on the application's thread)
        QCoreApplication::processEvents();
        QCOMPARE(changes.count, 1);       // (many sends, one round)
        manager.dispatchPendingMessages();
        QCOMPARE(changes.count, 1);

        // the open device leaves the list: closed, and (as JUCE's) tried again with the setup that names it, which
        // fails -- no device; a change message
        type->removeFirst();
        QCoreApplication::processEvents();
        QVERIFY(manager.getCurrentAudioDevice() == nullptr);
        QVERIFY(manager.getAudioDeviceSetup().outputDeviceName.isEmpty());
        QCOMPARE(changes.count, 2);
        manager.removeChangeListener(&changes);
        manager.sendChangeMessage();
        QCoreApplication::processEvents();
        QCOMPARE(changes.count, 2);
      }

      void midiRoutingAsJuce() {
        AudioDeviceManager manager;
        MidiRecorder all, none;
        manager.addMidiInputDeviceCallback({}, &all);
        manager.addMidiInputDeviceCallback("Not on", &none);   // (an input that is not on: not added)
        QCOMPARE(static_cast<int>(manager.midi_callbacks_.size()), 1);
        // (no MIDI system needed: what an input hands the manager)
        manager.handleIncomingMidiMessageInt(nullptr, MidiMessage::noteOn(1, 64, 1.0f));
        std::uint8_t sense = 0xfe;
        manager.handleIncomingMidiMessageInt(nullptr, MidiMessage(&sense, 1));   // active sensing: dropped
        QCOMPARE(all.notes.size(), size_t(1));
        QCOMPARE(all.notes[0], 64);
        manager.removeMidiInputDeviceCallback({}, &all);
        QVERIFY(manager.midi_callbacks_.empty());
        QVERIFY(!manager.isMidiInputDeviceEnabled("Not on"));
      }

      void sourcePlayerAndAppComponent() {
        AudioDeviceManager manager;
        auto* type = new FakeType("Fake", { "One" }, 0);
        manager.addAudioDeviceType(std::unique_ptr<AudioIODeviceType>(type));
        manager.initialise(0, 2, nullptr, true);
        {
          Tone tone(manager);
          QCOMPARE(tone.width(), 0);   // (JUCE: a new component's bounds are empty)
          tone.setAudioChannels(0, 2);   // (a given manager: the channel counts only, here the same)
          QCOMPARE(tone.prepared_rate, 48000.0);
          QCOMPARE(tone.prepared_block, 256);
          std::vector<std::vector<float>> out(2, std::vector<float>(32, 9.0f));
          type->last->run(out);
          QCOMPARE(out[1][31], 0.5f);
        }
        // AudioSourcePlayer: the gain ramps from the last block's
        AudioSourcePlayer player;
        Tone source(manager);
        player.setSource(&source);
        player.prepareToPlay(44100.0, 4);
        player.setGain(0.0f);
        float data[4] = { 0, 0, 0, 0 };
        float* channels[1] = { data };
        player.audioDeviceIOCallback(nullptr, 0, channels, 1, 4);
        QCOMPARE(data[0], 0.5f);       // 1 -> 0 over the block: 1, 0.75, 0.5, 0.25
        QCOMPARE(data[3], 0.125f);
        player.audioDeviceIOCallback(nullptr, 0, channels, 1, 4);
        QCOMPARE(data[0], 0.0f);
        player.setSource(nullptr);
        QCOMPARE(source.released, 1);
        source.shutdownAudio();
      }

      // the RtAudio types this system has, in JUCE's names; a real device opened if there is one
      void rtAudioTypes() {
        auto types = AudioIODeviceType::createRtAudioDeviceTypes();
        QStringList names;
        for (auto& type : types) names << type->getTypeName();
#if defined(_WIN32)
        QCOMPARE(names, QStringList({ "Windows Audio", "DirectSound" }));
#elif defined(__APPLE__)
        QCOMPARE(names, QStringList({ "CoreAudio" }));
#else
        QVERIFY(names.size() >= 1 && names[0] == "ALSA");
#endif
        AudioDeviceManager manager;
        QString error = manager.initialise(0, 2, nullptr, true);
        // (the first type with a device, as Vital's standalone looks for one)
        for (auto& type : manager.getAvailableDeviceTypes()) {
          if (manager.getCurrentAudioDevice() == nullptr)
            manager.setCurrentAudioDeviceType(type->getTypeName(), true);
        }
        AudioIODevice* device = manager.getCurrentAudioDevice();
        if (device == nullptr)
          QSKIP(qPrintable("no sound card here (" + error + ")"));
        Recorder recorder(0.0f);
        manager.addAudioCallback(&recorder);
        for (int i = 0; i < 100 && recorder.blocks < 3; ++i)
          std::this_thread::sleep_for(std::chrono::milliseconds(20));
        manager.removeAudioCallback(&recorder);
        QVERIFY2(recorder.blocks >= 3, qPrintable(device->getTypeName() + " / " + device->getName()));
        QCOMPARE(recorder.starts, 1);
        QCOMPARE(recorder.stops, 1);
        QVERIFY(device->getCurrentSampleRate() > 0);
      }

  };

} // namespace cowkit::juce

int runAudioDeviceManagerTest(int argc, char** argv) {
  cowkit::juce::AudioDeviceManagerTest test;
  return QTest::qExec(&test, argc, argv);
}

#include "audio_device_manager_test.moc"
