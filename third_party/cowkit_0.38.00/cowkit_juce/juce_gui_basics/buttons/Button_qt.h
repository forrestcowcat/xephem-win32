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

// JUCE's Button and ToggleButton (CowKit 0.12.0): a QWidget with the state and the click rules of
// juce::Button (JUCE 6.0.5), with JUCE's names, so that a button ported from JUCE keeps its code.
// Qt's QAbstractButton has other rules (it clicks on release only, has no "over" state, no
// triggered-on-mouse-down, its toggling and its signals come in another order), so Vital's buttons,
// which depend on JUCE's, are built on this one.
//
// What it does as JUCE does: the three states (normal, over, down) and when they change; a click on
// release over the button, or on the press with setTriggeredOnMouseDown; the click toggling the
// state with setClickingTogglesState (ToggleButton has it on); radio groups; setToggleState with
// its two notifications; the click and state messages in JUCE's order -- clicked(modifiers),
// Listener::buttonClicked (the last listener added first), onClick; buttonStateChanged,
// Listener::buttonStateChanged, onStateChange -- each stopping when the button has been deleted;
// triggerClick (later, with the press shown for a moment); the return key; the auto-repeat
// (setRepeatSpeed); paint (JUCE's paint: paintButton with isOver and isDown).
//
// Not here (nothing Vital uses): ApplicationCommandManager commands (setCommandToTrigger),
// keyboard shortcuts (addShortcut), the toggle state as a Value (getToggleStateValue), the
// connected-edges flags, the automatic tooltip; ToggleButton's default drawing (LookAndFeel_V4's tick
// box and text: here a look-and-feel that is a ToggleButton::LookAndFeelMethods draws, else nothing).
//
// Mouse and keys: JUCE's mouseEnter / mouseExit / mouseDown / mouseUp / mouseDrag are virtual
// functions with those names, taking Qt's event; Button's Qt event handlers (enterEvent, leaveEvent,
// mousePressEvent, mouseReleaseEvent, mouseMoveEvent) call them as JUCE's mouse source does: a second
// mouse button pressed while one is down, or released while another is still down, is not a press or
// release; a move with no button down is not a drag. A derived button overrides the JUCE-named ones
// and calls Button's, as in JUCE. In mouseUp, ModifierKeys::fromMouseEvent gives the buttons as they
// were before the release, as JUCE's e.mods. JUCE's keyPressed is keyPressEvent. JUCE's
// enablementChanged and visibilityChanged are called from Qt's EnabledChange and ShowToParent /
// HideToParent events.

#include <cowkit_juce/juce_core/containers/ListenerList.h>
#include <cowkit_juce/juce_events/messages/Basics_qt.h>
#include <cowkit_juce/juce_gui_basics/keyboard/ModifierKeys_qt.h>

#include <QColor>
#include <QFont>
#include <QPointF>
#include <QString>
#include <QTimer>
#include <QWidget>

#include <functional>

QT_FORWARD_DECLARE_CLASS(QPainter)
QT_FORWARD_DECLARE_CLASS(QEnterEvent)
QT_FORWARD_DECLARE_CLASS(QMouseEvent)
QT_FORWARD_DECLARE_CLASS(QKeyEvent)
QT_FORWARD_DECLARE_CLASS(QFocusEvent)
QT_FORWARD_DECLARE_CLASS(QPaintEvent)

namespace cowkit::juce {

  class Button : public QWidget {
    public:
      enum ButtonState {
        buttonNormal,
        buttonOver,
        buttonDown
      };

      class Listener {
        public:
          virtual ~Listener() = default;
          virtual void buttonClicked(Button*) = 0;
          virtual void buttonStateChanged(Button*) { }
      };

      // The name is the object name and the first button text, as JUCE's.
      explicit Button(const QString& button_name = QString(), QWidget* parent = nullptr);
      ~Button() override;

      void setButtonText(const QString& new_text);
      const QString& getButtonText() const noexcept { return text_; }

      bool isDown() const noexcept;
      bool isOver() const noexcept;

      void setToggleState(bool should_be_on, NotificationType notification);
      bool getToggleState() const noexcept { return is_on_; }

      void setClickingTogglesState(bool should_auto_toggle_on_click) noexcept;
      bool getClickingTogglesState() const noexcept;

      void setRadioGroupId(int new_group_id, NotificationType notification = sendNotification);
      int getRadioGroupId() const noexcept { return radio_group_id_; }

      void addListener(Listener* new_listener);
      void removeListener(Listener* listener);

      std::function<void()> onClick;
      std::function<void()> onStateChange;

      // As a click, a little later on the GUI thread (JUCE posts a command message), with the press
      // shown for 100 ms.
      void triggerClick();

      void setRepeatSpeed(int initial_delay_ms, int repeat_ms, int minimum_delay_ms = -1) noexcept;
      void setTriggeredOnMouseDown(bool is_triggered_on_mouse_down) noexcept;
      bool getTriggeredOnMouseDown() const noexcept;
      quint32 getMillisecondsSinceButtonDown() const noexcept;

      ButtonState getState() const noexcept { return button_state_; }
      void setState(ButtonState new_state);

    protected:
      virtual void clicked();
      virtual void clicked(const ModifierKeys& modifiers);
      virtual void paintButton(QPainter& g, bool should_draw_button_as_highlighted,
                               bool should_draw_button_as_down) = 0;
      virtual void buttonStateChanged();
      virtual void enablementChanged();
      virtual void visibilityChanged();
      // (JUCE's Component::handleCommandMessage; the click message of triggerClick)
      virtual void handleCommandMessage(int command_id);

      // JUCE's internalClickCallback (protected so that ported code may click as the mouse does)
      void internalClickCallback(const ModifierKeys& modifiers);

      // JUCE's mouse callbacks (see the top of this file)
      virtual void mouseEnter(QEnterEvent* event);
      virtual void mouseExit(QEvent* event);
      virtual void mouseDown(QMouseEvent* event);
      virtual void mouseUp(QMouseEvent* event);
      virtual void mouseDrag(QMouseEvent* event);

      void enterEvent(QEnterEvent* event) override;
      void leaveEvent(QEvent* event) override;
      void mousePressEvent(QMouseEvent* event) override;
      void mouseReleaseEvent(QMouseEvent* event) override;
      void mouseMoveEvent(QMouseEvent* event) override;
      void keyPressEvent(QKeyEvent* event) override;
      void focusInEvent(QFocusEvent* event) override;
      void focusOutEvent(QFocusEvent* event) override;
      void paintEvent(QPaintEvent* event) override;
      void changeEvent(QEvent* event) override;
      bool event(QEvent* event) override;

    private:
      // (private in JUCE as well: the radio group and the click callback use it)
      void setToggleState(bool should_be_on, NotificationType click_notification,
                          NotificationType state_notification);
      ButtonState updateState();
      ButtonState updateState(bool over, bool down);
      bool isMouseOverButton() const;
      bool isMouseSourceOver(const QPointF& position) const;
      bool isCurrentlyBlockedByAnotherModalComponent() const;
      void turnOffOtherButtonsInGroup(NotificationType click_notification, NotificationType state_notification);
      void sendClickMessage(const ModifierKeys& modifiers);
      void sendStateMessage();
      void flashButtonState();
      void repeatTimerCallback();

      QString text_;
      ListenerList<Listener> button_listeners_;
      QTimer callback_timer_;
      quint32 button_press_time_ = 0, last_repeat_time_ = 0;
      int auto_repeat_delay_ = -1, auto_repeat_speed_ = 0, auto_repeat_minimum_delay_ = -1;
      int radio_group_id_ = 0;
      ButtonState button_state_ = buttonNormal, last_state_painted_ = buttonNormal;
      bool is_on_ = false;
      bool last_toggle_state_ = false;
      bool click_toggles_state_ = false;
      bool needs_to_release_ = false;
      bool needs_repainting_ = false;
      bool is_key_down_ = false;
      bool trigger_on_mouse_down_ = false;
      // (what JUCE asks its mouse source: a button held on this button, and where the mouse is)
      bool mouse_button_down_ = false;
      QPointF mouse_position_;
  };

  class ToggleButton : public Button {
    public:
      // (0.36.0) JUCE's colour IDs, JUCE's numbers
      enum ColourIds {
        textColourId = 0x1006501,
        tickColourId = 0x1006502,
        tickDisabledColourId = 0x1006503
      };

      // JUCE's ToggleButton::LookAndFeelMethods: a look-and-feel that draws toggle buttons derives
      // from this as well as from cowkit::juce::LookAndFeel.
      struct LookAndFeelMethods {
        virtual ~LookAndFeelMethods() = default;
        virtual void drawToggleButton(QPainter& g, ToggleButton& button, bool should_draw_button_as_highlighted,
                                      bool should_draw_button_as_down) = 0;
        virtual void drawTickBox(QPainter& g, QWidget& component, float x, float y, float w, float h,
                                 bool ticked, bool is_enabled, bool should_draw_button_as_highlighted,
                                 bool should_draw_button_as_down) = 0;
        virtual void changeToggleButtonWidthToFitText(ToggleButton& button) = 0;
      };

      explicit ToggleButton(const QString& button_text = QString(), QWidget* parent = nullptr);
      ~ToggleButton() override;

      void changeWidthToFitText();

    protected:
      void paintButton(QPainter& g, bool should_draw_button_as_highlighted, bool should_draw_button_as_down) override;
  };

  // JUCE's TextButton (0.33.0): a Button whose look-and-feel draws a background and the button's text. JUCE's
  // TextButton(name) gives the button that text (Button(name)); the (name, tooltip) one also sets the tooltip.
  // paintButton: the look-and-feel's drawButtonBackground with the colour buttonOnColourId when toggled on,
  // buttonColourId when off, then drawButtonText; changeWidthToFitText asks the look-and-feel's
  // getTextButtonWidthToFitText. JUCE keeps those in Button::LookAndFeelMethods; here (as ToggleButton's) a
  // look-and-feel that draws text buttons derives from TextButton::LookAndFeelMethods as well as from
  // cowkit::juce::LookAndFeel; with one that does not, nothing is drawn and the width is left as it is.
  // JUCE's colourChanged (a repaint): setColour on a CowKit component repaints it already.
  class TextButton : public Button {
    public:
      enum ColourIds {
        buttonColourId = 0x1000100,
        buttonOnColourId = 0x1000101,
        textColourOffId = 0x1000102,
        textColourOnId = 0x1000103
      };

      struct LookAndFeelMethods {
        virtual ~LookAndFeelMethods() = default;
        virtual void drawButtonBackground(QPainter& g, Button& button, const QColor& background_colour,
                                          bool should_draw_button_as_highlighted,
                                          bool should_draw_button_as_down) = 0;
        virtual void drawButtonText(QPainter& g, TextButton& button, bool should_draw_button_as_highlighted,
                                    bool should_draw_button_as_down) = 0;
        virtual QFont getTextButtonFont(TextButton& button, int button_height) = 0;
        virtual int getTextButtonWidthToFitText(TextButton& button, int button_height) = 0;
      };

      TextButton();
      explicit TextButton(const QString& button_name, QWidget* parent = nullptr);
      TextButton(const QString& button_name, const QString& tool_tip, QWidget* parent = nullptr);
      ~TextButton() override;

      void changeWidthToFitText();
      void changeWidthToFitText(int new_height);
      int getBestWidthForHeight(int button_height);

    protected:
      void paintButton(QPainter& g, bool should_draw_button_as_highlighted, bool should_draw_button_as_down) override;
  };

} // namespace cowkit::juce
