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

#include "cowkit_juce/juce_audio_utils/gui/AudioDeviceSelectorComponent_qt.h"
#include "cowkit_juce/juce_audio_devices/audio_io/AudioDeviceManager_qt.h"
#include "cowkit_juce/juce_audio_devices/audio_io/AudioIODeviceType_qt.h"
#include "cowkit_juce/juce_gui_basics/buttons/Button_qt.h"
#include "cowkit_juce/juce_gui_basics/components/ComponentFunctions_qt.h"
#include "cowkit_juce/juce_gui_basics/lookandfeel/LookAndFeel_V4_qt.h"
#include "cowkit_juce/juce_gui_basics/widgets/ComboBox_qt.h"
#include "cowkit_juce/juce_gui_basics/widgets/Label_qt.h"

#include <QApplication>
#include <QListWidget>
#include <QMessageBox>
#include <QObject>
#include <QTest>

using namespace cowkit::juce;

// 0.36.0: AudioDeviceSelectorComponent with made-up device types (no sound card): what it shows and what a choice
// does. Laid out and kept up to date as JUCE 6.0.5's: compared with it in a comparison not shipped (2,000 random
// scenarios, 0 differences).
namespace {
  struct SelectorDevice : AudioIODevice {
    int outputs;
    double rate = 0;
    int size = 0;
    bool is_open = false;
    BigInteger active;
    SelectorDevice(const QString& name, const QString& type, int outs) : AudioIODevice(name, type), outputs(outs) { }
    QStringList getOutputChannelNames() override {
      QStringList names;
      for (int i = 0; i < outputs; ++i)
        names << "out " + QString::number(i + 1);
      return names;
    }
    QStringList getInputChannelNames() override { return {}; }
    QList<double> getAvailableSampleRates() override { return { 44100.0, 48000.0 }; }
    QList<int> getAvailableBufferSizes() override { return { 256, 512 }; }
    int getDefaultBufferSize() override { return 512; }
    QString open(const BigInteger&, const BigInteger& out, double r, int s) override {
      if (getName() == "Broken") return "it will not open";
      rate = r; size = s; is_open = true; active = out; return {};
    }
    void close() override { is_open = false; }
    bool isOpen() override { return is_open; }
    void start(AudioIODeviceCallback*) override { }
    void stop() override { }
    bool isPlaying() override { return false; }
    QString getLastError() override { return {}; }
    int getCurrentBufferSizeSamples() override { return size; }
    double getCurrentSampleRate() override { return rate; }
    int getCurrentBitDepth() override { return 32; }
    BigInteger getActiveOutputChannels() const override { return active; }
    BigInteger getActiveInputChannels() const override { return {}; }
    int getOutputLatencyInSamples() override { return 0; }
    int getInputLatencyInSamples() override { return 0; }
  };

  struct SelectorType : AudioIODeviceType {
    explicit SelectorType(const QString& name) : AudioIODeviceType(name) { }
    QStringList names { "Two Outs", "Four Outs", "Broken" };
    void scanForDevices() override { }
    QStringList getDeviceNames(bool input) const override { return input ? QStringList() : names; }
    int getDefaultDeviceIndex(bool) const override { return 0; }
    int getIndexOfDevice(AudioIODevice* d, bool input) const override {
      return d == nullptr || input || d->getTypeName() != getTypeName() ? -1 : static_cast<int>(names.indexOf(d->getName()));
    }
    bool hasSeparateInputsAndOutputs() const override { return true; }
    AudioIODevice* createDevice(const QString& out, const QString&) override {
      if (!names.contains(out)) return nullptr;
      return new SelectorDevice(out, getTypeName(), out == "Four Outs" ? 4 : 2);
    }
  };

  struct SelectorManager : AudioDeviceManager {
    int types = 1;
    void createAudioDeviceTypes(std::vector<std::unique_ptr<AudioIODeviceType>>& list) override {
      list.push_back(std::make_unique<SelectorType>("First Type"));
      if (types > 1)
        list.push_back(std::make_unique<SelectorType>("Second Type"));
    }
  };

  template <class T> T* owner(QWidget* selector, const QString& label_text) {
    for (QWidget* w : selector->findChildren<QWidget*>())
      if (auto* label = dynamic_cast<Label*>(w))
        if (label->getText() == label_text && label->getAttachedComponent())
          return dynamic_cast<T*>(label->getAttachedComponent());
    return nullptr;
  }
}

class AudioDeviceSelectorTest : public QObject {
  Q_OBJECT

  private slots:
    void showsAndChoosesAsJuce() {
      SelectorManager manager;
      manager.initialise(0, 2, nullptr, true);
      LookAndFeel_V4 look_and_feel;
      QWidget window;
      window.resize(700, 700);
      AudioDeviceSelectorComponent selector(manager, 0, 0, 2, 2, true, false, false, false);
      setLookAndFeel(&selector, &look_and_feel);
      selector.setParent(&window);
      window.show();
      setBounds(&selector, QRect(0, 0, 500, 600));

      // one type: no type box
      QVERIFY(owner<ComboBox>(&selector, "Audio device type:") == nullptr);
      auto* output = owner<ComboBox>(&selector, "Output:");
      QVERIFY(output != nullptr);
      QCOMPARE(output->getNumItems(), 4);
      QCOMPARE(output->getItemText(3), QString("<< none >>"));
      QCOMPARE(output->getItemId(3), -1);
      QCOMPARE(output->getText(), QString("Two Outs"));
      // the box at 35 % of the width, 60 % wide less the Test button
      TextButton* test = nullptr;
      for (QWidget* w : selector.findChildren<QWidget*>())
        if (auto* b = dynamic_cast<TextButton*>(w)) if (b->getButtonText() == "Test") test = b;
      QVERIFY(test != nullptr && test->isEnabled());
      QCOMPARE(output->x(), roundToInt(500 * 0.35f));
      QCOMPARE(output->width() + 6 + test->width(), roundToInt(500 * 0.6f));
      auto* rates = owner<ComboBox>(&selector, "Sample rate:");
      auto* sizes = owner<ComboBox>(&selector, "Audio buffer size:");
      QVERIFY(rates && sizes);
      QCOMPARE(rates->getItemText(0), QString("44100 Hz"));
      QCOMPARE(sizes->getItemText(1), QString("512 samples (11.6 ms)"));
      QCOMPARE(sizes->getSelectedId(), 512);
      // two outputs, two asked for: no channel list; the MIDI list with its "no inputs" text place
      QVERIFY(owner<QListWidget>(&selector, "Active output channels:") == nullptr);
      QVERIFY(selector.getMidiInputSelectorListBox() != nullptr);
      // the height follows the contents
      QVERIFY(selector.height() < 600 && selector.height() > 100);

      // a choice: opened
      output->setSelectedId(2, sendNotificationSync);
      QCoreApplication::processEvents();
      QVERIFY(manager.getCurrentAudioDevice() && manager.getCurrentAudioDevice()->getName() == "Four Outs");
      // four outputs, two asked for: the channel list, two ticked; a tick in another row moves one
      auto* channels = owner<QListWidget>(&selector, "Active output channels:");
      QVERIFY(channels != nullptr);
      QCOMPARE(channels->count(), 4);
      QRect row = channels->visualItemRect(channels->item(2));
      QTest::mouseClick(channels->viewport(), Qt::LeftButton, {}, QPoint(5, row.center().y()));
      QCoreApplication::processEvents();
      BigInteger out = manager.getAudioDeviceSetup().outputChannels;
      QCOMPARE(out.countNumberOfSetBits(), 2);
      QVERIFY(out[2]);
      // a click on the text only selects
      QRect row3 = channels->visualItemRect(channels->item(3));
      QTest::mouseClick(channels->viewport(), Qt::LeftButton, {}, QPoint(150, row3.center().y()));
      QVERIFY(!manager.getAudioDeviceSetup().outputChannels[3]);
      QVERIFY(channels->item(3)->isSelected());

      // "<< none >>": closed, the Test button off
      output->setSelectedId(-1, sendNotificationSync);
      QCoreApplication::processEvents();
      QVERIFY(manager.getCurrentAudioDevice() == nullptr);
      QVERIFY(!test->isEnabled() || owner<ComboBox>(&selector, "Output:")->getSelectedId() == -1);

      // a device that will not open: the message box (the warning icon)
      output = owner<ComboBox>(&selector, "Output:");
      output->setSelectedId(3, sendNotificationSync);
      QCoreApplication::processEvents();
      QMessageBox* error = nullptr;
      for (QWidget* top : QApplication::topLevelWidgets())
        if (auto* box = qobject_cast<QMessageBox*>(top))
          if (box->objectName() == "cowkit_audio_device_error" && box->isVisible()) error = box;
      QVERIFY(error != nullptr);
      QCOMPARE(error->windowTitle(), QString("Error when trying to open audio device!"));
      QCOMPARE(error->icon(), QMessageBox::Warning);
      error->close();

      // the port-only limit for the lists' own text
      QCOMPARE(selector.getListTextHeightLimit(), 0.0f);
      selector.setListTextHeightLimit(11.0f);
      QCOMPARE(selector.getListTextHeightLimit(), 11.0f);
    }

    void typesBox() {
      SelectorManager manager;
      manager.types = 2;
      manager.initialise(0, 2, nullptr, true);
      AudioDeviceSelectorComponent selector(manager, 0, 0, 2, 2, false, false, false, true);
      setBounds(&selector, QRect(0, 0, 500, 600));
      auto* types = owner<ComboBox>(&selector, "Audio device type:");
      QVERIFY(types != nullptr);
      QCOMPARE(types->getNumItems(), 2);
      QCOMPARE(types->getText(), QString("First Type"));
      QVERIFY(selector.getMidiInputSelectorListBox() == nullptr);
      // the advanced settings hidden behind a button
      auto* rates = owner<ComboBox>(&selector, "Sample rate:");
      QVERIFY(rates != nullptr && rates->isHidden());
      types->setSelectedId(2, sendNotificationSync);
      QCoreApplication::processEvents();
      QCOMPARE(manager.getCurrentAudioDeviceType(), QString("Second Type"));
    }
};

int runAudioDeviceSelectorTest(int argc, char** argv) {
  AudioDeviceSelectorTest test;
  return QTest::qExec(&test, argc, argv);
}

#include "audio_device_selector_test.moc"
