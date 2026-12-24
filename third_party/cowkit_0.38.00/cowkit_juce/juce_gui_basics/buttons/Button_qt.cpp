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

#include <cowkit_juce/juce_gui_basics/buttons/Button_qt.h>
#include <cowkit_juce/juce_gui_basics/components/ComponentColours_qt.h>
#include <cowkit_juce/juce_gui_basics/components/ComponentFunctions_qt.h>
#include <cowkit_juce/juce_gui_basics/lookandfeel/LookAndFeel_qt.h>

#include <QApplication>
#include <QEnterEvent>
#include <QKeyEvent>
#include <QMetaObject>
#include <QMouseEvent>
#include <QPainter>
#include <QPointer>

#include <algorithm>
#include <chrono>

namespace cowkit::juce {

  namespace {
    // JUCE's Time::getApproximateMillisecondCounter / getMillisecondCounter: milliseconds from a
    // fixed start, as 32 bits.
    quint32 millisecondCounter() {
      using namespace std::chrono;
      static const steady_clock::time_point start = steady_clock::now();
      return static_cast<quint32>(duration_cast<milliseconds>(steady_clock::now() - start).count());
    }

    constexpr int kClickMessageId = 0x2f3f4f99;
  }

  Button::Button(const QString& button_name, QWidget* parent) : QWidget(parent), text_(button_name) {
    setObjectName(button_name);
    // (JUCE's setWantsKeyboardFocus(true): focus from a click and from the tab key)
    setFocusPolicy(Qt::StrongFocus);
    // (0.26.0: JUCE's empty bounds when made, see startWithEmptyBounds)
    startWithEmptyBounds(this);
    connect(&callback_timer_, &QTimer::timeout, this, [this] { repeatTimerCallback(); });
  }

  Button::~Button() = default;

  void Button::setButtonText(const QString& new_text) {
    if (text_ != new_text) {
      text_ = new_text;
      update();
    }
  }

  void Button::setToggleState(bool should_be_on, NotificationType notification) {
    setToggleState(should_be_on, notification, notification);
  }

  void Button::setToggleState(bool should_be_on, NotificationType click_notification,
                              NotificationType state_notification) {
    if (should_be_on == last_toggle_state_)
      return;

    QPointer<Button> deletion_watcher(this);
    if (should_be_on) {
      turnOffOtherButtonsInGroup(click_notification, state_notification);
      if (deletion_watcher == nullptr)
        return;
    }

    // (JUCE keeps the state in a Value; setting it sends nothing here that changes anything)
    if (getToggleState() != should_be_on)
      is_on_ = should_be_on;

    last_toggle_state_ = should_be_on;
    update();

    if (click_notification != dontSendNotification) {
      // (JUCE: async callbacks aren't possible here; sent at once)
      sendClickMessage(ModifierKeys::getCurrentModifiers());
      if (deletion_watcher == nullptr)
        return;
    }

    if (state_notification != dontSendNotification)
      sendStateMessage();
    else
      buttonStateChanged();
  }

  void Button::setClickingTogglesState(bool should_auto_toggle_on_click) noexcept {
    click_toggles_state_ = should_auto_toggle_on_click;
  }

  bool Button::getClickingTogglesState() const noexcept {
    return click_toggles_state_;
  }

  void Button::setRadioGroupId(int new_group_id, NotificationType notification) {
    if (radio_group_id_ != new_group_id) {
      radio_group_id_ = new_group_id;
      if (last_toggle_state_)
        turnOffOtherButtonsInGroup(notification, notification);
    }
  }

  // The other buttons with the same group number directly in the same parent, in the parent's
  // order of children (JUCE: getChildren).
  void Button::turnOffOtherButtonsInGroup(NotificationType click_notification, NotificationType state_notification) {
    QWidget* parent = parentWidget();
    if (parent == nullptr || radio_group_id_ == 0)
      return;

    QPointer<Button> deletion_watcher(this);
    QList<QPointer<QObject>> children;
    for (QObject* child : parent->children())
      children.append(child);

    for (const QPointer<QObject>& child : children) {
      if (child == nullptr || child == this)
        continue;
      if (Button* button = dynamic_cast<Button*>(child.data())) {
        if (button->getRadioGroupId() == radio_group_id_) {
          button->setToggleState(false, click_notification, state_notification);
          if (deletion_watcher == nullptr)
            return;
        }
      }
    }
  }

  void Button::enablementChanged() {
    updateState();
    update();
  }

  Button::ButtonState Button::updateState() {
    return updateState(isMouseOverButton(), mouse_button_down_);
  }

  Button::ButtonState Button::updateState(bool over, bool down) {
    ButtonState new_state = buttonNormal;

    // (JUCE's isVisible is the button's own flag)
    if (isEnabled() && !isHidden() && !isCurrentlyBlockedByAnotherModalComponent()) {
      if ((down && (over || (trigger_on_mouse_down_ && button_state_ == buttonDown))) || is_key_down_)
        new_state = buttonDown;
      else if (over)
        new_state = buttonOver;
    }

    setState(new_state);
    return new_state;
  }

  void Button::setState(ButtonState new_state) {
    if (button_state_ != new_state) {
      button_state_ = new_state;
      update();

      if (button_state_ == buttonDown) {
        button_press_time_ = millisecondCounter();
        last_repeat_time_ = 0;
      }

      sendStateMessage();
    }
  }

  bool Button::isDown() const noexcept { return button_state_ == buttonDown; }
  bool Button::isOver() const noexcept { return button_state_ != buttonNormal; }

  void Button::buttonStateChanged() { }

  quint32 Button::getMillisecondsSinceButtonDown() const noexcept {
    quint32 now = millisecondCounter();
    return now > button_press_time_ ? now - button_press_time_ : 0;
  }

  void Button::setTriggeredOnMouseDown(bool is_triggered_on_mouse_down) noexcept {
    trigger_on_mouse_down_ = is_triggered_on_mouse_down;
  }

  bool Button::getTriggeredOnMouseDown() const noexcept {
    return trigger_on_mouse_down_;
  }

  void Button::clicked() { }

  void Button::clicked(const ModifierKeys&) {
    clicked();
  }

  void Button::triggerClick() {
    // (JUCE's postCommandMessage)
    QPointer<Button> self(this);
    QMetaObject::invokeMethod(this, [self] {
      if (self)
        self->handleCommandMessage(kClickMessageId);
    }, Qt::QueuedConnection);
  }

  void Button::internalClickCallback(const ModifierKeys& modifiers) {
    if (click_toggles_state_) {
      const bool should_be_on = (radio_group_id_ != 0 || !last_toggle_state_);
      if (should_be_on != getToggleState()) {
        setToggleState(should_be_on, sendNotification);
        return;
      }
    }

    sendClickMessage(modifiers);
  }

  void Button::flashButtonState() {
    if (isEnabled()) {
      needs_to_release_ = true;
      setState(buttonDown);
      callback_timer_.start(100);
    }
  }

  void Button::handleCommandMessage(int command_id) {
    if (command_id == kClickMessageId && isEnabled()) {
      flashButtonState();
      internalClickCallback(ModifierKeys::getCurrentModifiers());
    }
  }

  void Button::addListener(Listener* new_listener) { button_listeners_.add(new_listener); }
  void Button::removeListener(Listener* listener) { button_listeners_.remove(listener); }

  void Button::sendClickMessage(const ModifierKeys& modifiers) {
    BailOutChecker checker(this);

    clicked(modifiers);
    if (checker.shouldBailOut())
      return;

    button_listeners_.callChecked(checker, [this](Listener& l) { l.buttonClicked(this); });
    if (checker.shouldBailOut())
      return;

    if (onClick)
      onClick();
  }

  void Button::sendStateMessage() {
    BailOutChecker checker(this);

    buttonStateChanged();
    if (checker.shouldBailOut())
      return;

    button_listeners_.callChecked(checker, [this](Listener& l) { l.buttonStateChanged(this); });
    if (checker.shouldBailOut())
      return;

    if (onStateChange)
      onStateChange();
  }

  // JUCE's paint: a press flashed by flashButtonState is let go by the timer once it has been
  // painted.
  void Button::paintEvent(QPaintEvent*) {
    if (needs_to_release_ && isEnabled()) {
      needs_to_release_ = false;
      needs_repainting_ = true;
    }

    QPainter g(this);
    paintButton(g, isOver(), isDown());
    last_state_painted_ = button_state_;
  }

  // ---- mouse: Qt's events, passed on as JUCE's mouse source does ----

  void Button::enterEvent(QEnterEvent* event) {
    mouse_position_ = event->position();
    mouseEnter(event);
  }

  void Button::leaveEvent(QEvent* event) {
    mouseExit(event);
  }

  void Button::mousePressEvent(QMouseEvent* event) {
    event->accept();
    mouse_position_ = event->position();
    // (JUCE: a second button pressed while one is down is not a press)
    if ((event->buttons() & ~event->button()) != Qt::NoButton)
      return;
    mouse_button_down_ = true;
    mouseDown(event);
  }

  void Button::mouseReleaseEvent(QMouseEvent* event) {
    event->accept();
    mouse_position_ = event->position();
    // (JUCE: released while another button is still down is not a release)
    if (event->buttons() != Qt::NoButton || !mouse_button_down_)
      return;
    mouse_button_down_ = false;
    mouseUp(event);
  }

  void Button::mouseMoveEvent(QMouseEvent* event) {
    mouse_position_ = event->position();
    // (a move with no button down: JUCE's mouseMove, which a button does not use)
    if (!mouse_button_down_) {
      QWidget::mouseMoveEvent(event);
      return;
    }
    event->accept();
    mouseDrag(event);
  }

  // ---- JUCE's mouseEnter, mouseExit, mouseDown, mouseUp, mouseDrag ----

  void Button::mouseEnter(QEnterEvent*) {
    updateState(true, false);
  }

  void Button::mouseExit(QEvent*) {
    updateState(false, false);
  }

  void Button::mouseDown(QMouseEvent* event) {
    updateState(true, true);

    if (isDown()) {
      if (auto_repeat_delay_ >= 0)
        callback_timer_.start(auto_repeat_delay_);

      if (trigger_on_mouse_down_)
        internalClickCallback(ModifierKeys::fromMouseEvent(event));
    }
  }

  void Button::mouseUp(QMouseEvent* event) {
    const bool was_down = isDown();
    const bool was_over = isOver();
    updateState(isMouseSourceOver(event->position()), false);

    if (was_down && was_over && !trigger_on_mouse_down_) {
      if (last_state_painted_ != buttonDown)
        flashButtonState();

      internalClickCallback(ModifierKeys::fromMouseEvent(event));
    }
  }

  void Button::mouseDrag(QMouseEvent* event) {
    ButtonState old_state = button_state_;
    updateState(isMouseSourceOver(event->position()), true);

    if (auto_repeat_delay_ >= 0 && button_state_ != old_state && isDown())
      callback_timer_.start(auto_repeat_speed_);
  }

  bool Button::isMouseSourceOver(const QPointF& position) const {
    return QRectF(rect()).contains(position);
  }

  // JUCE's isMouseOver(true): the mouse on the button or a widget in it, and (while dragging) inside
  // the button.
  bool Button::isMouseOverButton() const {
    if (!underMouse())
      return false;
    return !mouse_button_down_ || isMouseSourceOver(mouse_position_);
  }

  bool Button::isCurrentlyBlockedByAnotherModalComponent() const {
    QWidget* modal = QApplication::activeModalWidget();
    return !(modal == nullptr || modal == this || modal->isAncestorOf(this));
  }

  // ---- keys and focus ----

  void Button::keyPressEvent(QKeyEvent* event) {
    if (isEnabled() && (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter)) {
      event->accept();
      triggerClick();
      return;
    }
    QWidget::keyPressEvent(event);
  }

  void Button::focusInEvent(QFocusEvent* event) {
    QWidget::focusInEvent(event);
    updateState();
    update();
  }

  void Button::focusOutEvent(QFocusEvent* event) {
    QWidget::focusOutEvent(event);
    updateState();
    update();
  }

  void Button::visibilityChanged() {
    needs_to_release_ = false;
    updateState();
  }

  void Button::changeEvent(QEvent* event) {
    QWidget::changeEvent(event);
    if (event->type() == QEvent::EnabledChange)
      enablementChanged();
  }

  bool Button::event(QEvent* event) {
    bool result = QWidget::event(event);
    if (event->type() == QEvent::ShowToParent || event->type() == QEvent::HideToParent)
      visibilityChanged();
    return result;
  }

  // ---- auto-repeat and the flash ----

  void Button::setRepeatSpeed(int initial_delay_ms, int repeat_ms, int minimum_delay_ms) noexcept {
    auto_repeat_delay_ = initial_delay_ms;
    auto_repeat_speed_ = repeat_ms;
    auto_repeat_minimum_delay_ = std::min(auto_repeat_speed_, minimum_delay_ms);
  }

  void Button::repeatTimerCallback() {
    if (needs_repainting_) {
      callback_timer_.stop();
      updateState();
      needs_repainting_ = false;
    }
    else if (auto_repeat_speed_ > 0 && (is_key_down_ || (updateState() == buttonDown))) {
      int repeat_speed = auto_repeat_speed_;

      if (auto_repeat_minimum_delay_ >= 0) {
        double time_held_down = std::min(1.0, getMillisecondsSinceButtonDown() / 4000.0);
        time_held_down *= time_held_down;
        repeat_speed = repeat_speed + static_cast<int>(time_held_down * (auto_repeat_minimum_delay_ - repeat_speed));
      }

      repeat_speed = std::max(1, repeat_speed);
      quint32 now = millisecondCounter();

      // if the repeats have been held up, the timer goes faster to make up (as JUCE)
      if (last_repeat_time_ != 0 && static_cast<int>(now - last_repeat_time_) > repeat_speed * 2)
        repeat_speed = std::max(1, repeat_speed / 2);

      last_repeat_time_ = now;
      callback_timer_.start(repeat_speed);

      internalClickCallback(ModifierKeys::getCurrentModifiers());
    }
    else if (!needs_to_release_) {
      callback_timer_.stop();
    }
  }

  // ---- ToggleButton ----

  ToggleButton::ToggleButton(const QString& button_text, QWidget* parent) : Button(button_text, parent) {
    setClickingTogglesState(true);
  }

  ToggleButton::~ToggleButton() = default;

  void ToggleButton::paintButton(QPainter& g, bool should_draw_button_as_highlighted, bool should_draw_button_as_down) {
    if (auto* methods = dynamic_cast<LookAndFeelMethods*>(&getLookAndFeel(this)))
      methods->drawToggleButton(g, *this, should_draw_button_as_highlighted, should_draw_button_as_down);
  }

  void ToggleButton::changeWidthToFitText() {
    if (auto* methods = dynamic_cast<LookAndFeelMethods*>(&getLookAndFeel(this)))
      methods->changeToggleButtonWidthToFitText(*this);
  }

  // ---- TextButton (0.33.0), as JUCE 6.0.5's juce_TextButton.cpp

  TextButton::TextButton() : Button(QString()) { }

  TextButton::TextButton(const QString& button_name, QWidget* parent) : Button(button_name, parent) { }

  TextButton::TextButton(const QString& button_name, const QString& tool_tip, QWidget* parent) :
      Button(button_name, parent) {
    setToolTip(tool_tip);
  }

  TextButton::~TextButton() = default;

  void TextButton::paintButton(QPainter& g, bool should_draw_button_as_highlighted, bool should_draw_button_as_down) {
    auto* methods = dynamic_cast<LookAndFeelMethods*>(&getLookAndFeel(this));
    if (methods == nullptr)
      return;

    methods->drawButtonBackground(g, *this, findColour(this, getToggleState() ? buttonOnColourId : buttonColourId),
                                  should_draw_button_as_highlighted, should_draw_button_as_down);

    methods->drawButtonText(g, *this, should_draw_button_as_highlighted, should_draw_button_as_down);
  }

  void TextButton::changeWidthToFitText() {
    changeWidthToFitText(height());
  }

  void TextButton::changeWidthToFitText(int new_height) {
    resize(getBestWidthForHeight(new_height), new_height);
  }

  int TextButton::getBestWidthForHeight(int button_height) {
    if (auto* methods = dynamic_cast<LookAndFeelMethods*>(&getLookAndFeel(this)))
      return methods->getTextButtonWidthToFitText(*this, button_height);
    return width();
  }

} // namespace cowkit::juce
