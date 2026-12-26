/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_juce: things JUCE has and Qt does not, written from scratch. Class and function names
 * follow JUCE (Raw Material Software) so that ported code keeps its call sites; no JUCE code is used.
 * This file (_qt) needs Qt's own types (QPainterPath, QWidget): Qt 6 (Gui, Widgets).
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

// JUCE's AudioDeviceSelectorComponent (CowKit 0.36.0): the sound card settings for an AudioDeviceManager, laid
// out and kept up to date as JUCE 6.0.5's.
//   - "Audio device type:" -- a ComboBox of the manager's device types (only when there is more than one);
//   - a panel for the current type (JUCE's AudioDeviceSettingsPanel): "Output:" (or "Device:" for a type
//     without separate inputs and outputs) with a "Test" button (a test tone), "Input:" (when inputs are
//     asked for), "Active output channels:" / "Active input channels:" lists (when the device has more channels
//     than the least asked for; ticks in the rows, at most / at least the numbers asked for, in pairs when
//     asked), "Sample rate:", "Audio buffer size:" ("N samples (x.x ms)"), "Show / Hide advanced settings..."
//     (when asked), "Control Panel" and "Reset Device" (for a device that has its own panel);
//   - "Active MIDI inputs:" -- a list of the MIDI inputs with a tick for each enabled one (when asked).
// A choice goes to the manager at once (setAudioDeviceSetup as the chosen device); an error is shown in a
// message box (JUCE's AlertWindow, here Qt's QMessageBox with the warning icon, not modal). The controls follow
// the manager's change messages and, as JUCE's (its own TODO: MIDI devices send none), a QTimer every second.
// The component's height follows its contents (JUCE: setSize in resized).
//
// Widgets: CowKit's ComboBox, Label (attached on the left), TextButton; the lists are Qt's QListWidget with
// JUCE's row drawing (the look-and-feel's drawTickBox, the text at 0.6 of the row height, the "no items" text in
// grey), JUCE's ListBox clicks (a click selects the row and, left of the text, flips the tick -- on the press
// for a row not selected, on the release for the one selected; a double click and the return key flip it)
// and JUCE's best heights; up / down / home / end move the selection.
// Colours: JUCE's IDs (ListBox, ComboBox, Label, TextEditor::highlightColourId for the MIDI row selected).
//
// Port-only (requested by Forrest Cowcat, the ports' four font sizes): setListTextHeightLimit -- the text the
// two lists draw themselves (rows and the "no items" text) is at most that high (0, the default: JUCE's
// sizes). The labels, boxes and buttons take their fonts from the look-and-feel.
// NOT PORTED YET: the input level meter (JUCE's SimpleDeviceManagerInputLevelMeter: CowKit's manager has no
// level getter), the MIDI output selector (CowKit has no MIDI output), the Bluetooth MIDI button (iOS /
// Android only in JUCE), drag-to-scroll in the lists.

#include <cowkit_juce/juce_events/broadcasters/ChangeBroadcaster_qt.h>

#include <QString>
#include <QTimer>
#include <QWidget>

#include <memory>

QT_FORWARD_DECLARE_CLASS(QListWidget)

namespace cowkit::juce {

  class AudioDeviceManager;
  class ComboBox;
  class Label;

  class AudioDeviceSelectorComponent : public QWidget, public ChangeListener {
    public:
      AudioDeviceSelectorComponent(AudioDeviceManager& device_manager,
                                   int min_audio_input_channels, int max_audio_input_channels,
                                   int min_audio_output_channels, int max_audio_output_channels,
                                   bool show_midi_input_options, bool show_midi_output_selector,
                                   bool show_channels_as_stereo_pairs, bool hide_advanced_options_with_button);
      ~AudioDeviceSelectorComponent() override;

      AudioDeviceManager& deviceManager;

      void setItemHeight(int item_height);
      int getItemHeight() const noexcept { return item_height_; }

      QListWidget* getMidiInputSelectorListBox() const noexcept;

      // (port-only, see above)
      void setListTextHeightLimit(float max_height);
      float getListTextHeightLimit() const noexcept { return list_text_height_limit_; }

      // JUCE's virtual resized (a program's subclass redraws there: Vital's About page)
      virtual void resized();

      AudioDeviceSelectorComponent(const AudioDeviceSelectorComponent&) = delete;
      AudioDeviceSelectorComponent& operator=(const AudioDeviceSelectorComponent&) = delete;

    protected:
      void resizeEvent(QResizeEvent* event) override;

    private:
      class MidiInputSelectorComponentListBox;
      friend class AudioDeviceSettingsPanel;

      void timerCallback();
      void handleBluetoothButton();
      void updateDeviceType();
      void updateMidiOutput();
      void changeListenerCallback(ChangeBroadcaster* source) override;
      void updateAllControls();

      std::unique_ptr<ComboBox> device_type_drop_down_;
      std::unique_ptr<Label> device_type_drop_down_label_;
      std::unique_ptr<QWidget> audio_device_settings_comp_;
      QString audio_device_settings_comp_type_;
      int item_height_ = 24;
      const int min_output_channels_, max_output_channels_, min_input_channels_, max_input_channels_;
      const bool show_channels_as_stereo_pairs_;
      const bool hide_advanced_options_with_button_;
      float list_text_height_limit_ = 0.0f;

      std::unique_ptr<MidiInputSelectorComponentListBox> midi_inputs_list_;
      std::unique_ptr<Label> midi_inputs_label_;
      QTimer timer_;
  };

} // namespace cowkit::juce
