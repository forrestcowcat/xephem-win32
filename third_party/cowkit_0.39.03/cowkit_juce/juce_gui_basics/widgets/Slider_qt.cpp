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

#include <cowkit_juce/juce_gui_basics/widgets/Slider_qt.h>
#include <cowkit_juce/juce_core/text/StringFunctions_qt.h>
#include <cowkit_juce/juce_gui_basics/components/ComponentColours_qt.h>
#include <cowkit_juce/juce_graphics/contexts/GraphicsFunctions_qt.h>
#include <cowkit_juce/juce_gui_basics/lookandfeel/LookAndFeel_qt.h>

#include <QEnterEvent>
#include <QPainter>
#include <cowkit_juce/juce_gui_basics/components/ComponentFunctions_qt.h>

#include <QMetaObject>
#include <QMouseEvent>
#include <QResizeEvent>
#include <QWheelEvent>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <locale>
#include <sstream>
#include <string>
#include <system_error>
#include <charconv>

namespace cowkit::juce {

  namespace {
    constexpr double kPi = 3.141592653589793238;
    constexpr double kTwoPi = 2.0 * kPi;

    // JUCE's jlimit: lower if below, upper if above, else the value -- a NaN goes through (as JUCE)
    double jlimit(double lower, double upper, double value) {
      return value < lower ? lower : (upper < value ? upper : value);
    }

    double clampTo0To1(double value) {
      return jlimit(0.0, 1.0, value);
    }

    double smallestAngleBetween(double a1, double a2) {
      return std::min(std::abs(a1 - a2), std::min(std::abs(a1 + kTwoPi - a2), std::abs(a2 + kTwoPi - a1)));
    }

    // JUCE's String (double, decimal places): an ostream, std::fixed, in the classic locale
    QString formatDouble(double value, int decimal_places) {
      std::ostringstream stream;
      stream.imbue(std::locale::classic());
      stream.setf(std::ios_base::fixed);
      stream.precision(static_cast<std::streamsize>(decimal_places));
      stream << value;
      return QString::fromStdString(stream.str());
    }

    // JUCE's CharacterFunctions::readDoubleValue (0.14.0: CowKit's getDoubleValue, which does all of
    // it; this text only ever has the characters "0123456789.,-")
    double readDoubleValue(const QString& text) {
      return getDoubleValue(text);
    }

    constexpr Qt::KeyboardModifiers kModifierMask = Qt::ShiftModifier | Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier;
  } // namespace

  int roundToInt(double value) {
    // JUCE: the value plus 1.5 * 2^52, read back as the low 32 bits
    double shifted = value + 6755399441055744.0;
    std::uint64_t bits = 0;
    std::memcpy(&bits, &shifted, sizeof(bits));
    return static_cast<int>(static_cast<std::uint32_t>(bits & 0xffffffffu));
  }

  // JUCE's DragInProgress: the drag started on making, ended on going
  class Slider::DragInProgress {
    public:
      explicit DragInProgress(Slider& slider) : slider_(&slider) { slider.sendDragStart(); }
      ~DragInProgress() {
        if (slider_)
          slider_->sendDragEnd();
      }
    private:
      QPointer<Slider> slider_;
  };

  struct Slider::Drag {
    QPointF position;
    Qt::KeyboardModifiers modifiers;
    bool dragged_since_down = false;   // JUCE's mouseWasDraggedSinceMouseDown
  };

  Slider::Slider(const QString& name, QWidget* parent) : Slider(LinearHorizontal, TextBoxLeft, parent) {
    setObjectName(name);
  }

  Slider::Slider(SliderStyle style, TextEntryBoxPosition text_box_position, QWidget* parent) :
      QWidget(parent), style_(style), text_box_position_(text_box_position) {
    rotary_.startAngleRadians = static_cast<float>(kPi) * 1.2f;
    rotary_.endAngleRadians = static_cast<float>(kPi) * 2.8f;
    rotary_.stopAtEnd = true;
    modifier_to_swap_modes_ = defaultModifierToSwapModes();
    single_click_modifiers_ = Qt::NoModifier;
    setFocusPolicy(Qt::NoFocus);   // (JUCE: setWantsKeyboardFocus (false))
    // JUCE lays a new slider out at its size then, 0 x 0: the slider region is at 0 and 0 long, and
    // stays so for rotary styles (only linear ones change it). (A QWidget has a size of its own before
    // it is given one; the layout is made at the first use, see ensureLayout.)
    slider_region_start_ = 0;
    slider_region_size_ = 0;
    // (0.26.0: JUCE's empty bounds when made, see startWithEmptyBounds)
    startWithEmptyBounds(this);
  }

  Slider::~Slider() {
    current_drag_.reset();
  }

  Qt::KeyboardModifiers Slider::defaultModifierToSwapModes() {
    // JUCE's ctrlAltCommandModifiers: Ctrl, Alt and the command key (Ctrl on Windows and Linux, Cmd on
    // macOS, which Qt calls Control there while the Ctrl key is Meta)
#if defined(Q_OS_MACOS)
    return Qt::ControlModifier | Qt::AltModifier | Qt::MetaModifier;
#else
    return Qt::ControlModifier | Qt::AltModifier;
#endif
  }

  // ---- styles ----

  bool Slider::isHorizontal() const {
    return style_ == LinearHorizontal || style_ == LinearBar || style_ == TwoValueHorizontal ||
           style_ == ThreeValueHorizontal;
  }

  bool Slider::isVertical() const {
    return style_ == LinearVertical || style_ == LinearBarVertical || style_ == TwoValueVertical ||
           style_ == ThreeValueVertical;
  }

  bool Slider::isRotary() const {
    return style_ == Rotary || style_ == RotaryHorizontalDrag || style_ == RotaryVerticalDrag ||
           style_ == RotaryHorizontalVerticalDrag;
  }

  bool Slider::isBar() const { return style_ == LinearBar || style_ == LinearBarVertical; }
  bool Slider::isTwoValue() const { return style_ == TwoValueHorizontal || style_ == TwoValueVertical; }
  bool Slider::isThreeValue() const { return style_ == ThreeValueHorizontal || style_ == ThreeValueVertical; }

  void Slider::setSliderStyle(SliderStyle new_style) {
    if (style_ != new_style) {
      style_ = new_style;
      update();
      resized();   // (JUCE: lookAndFeelChanged, which lays the slider out again)
    }
  }

  void Slider::setRotaryParameters(RotaryParameters parameters) {
    rotary_ = parameters;
  }

  void Slider::setRotaryParameters(float start_angle_radians, float end_angle_radians, bool stop_at_end) {
    setRotaryParameters({ start_angle_radians, end_angle_radians, stop_at_end });
  }

  void Slider::setVelocityModeParameters(double sensitivity, int threshold, double offset,
                                         bool user_can_press_key_to_swap_mode, Qt::KeyboardModifiers modifier_to_swap_modes) {
    velocity_sensitivity_ = sensitivity;
    velocity_offset_ = offset;
    velocity_threshold_ = threshold;
    user_key_overrides_velocity_ = user_can_press_key_to_swap_mode;
    modifier_to_swap_modes_ = modifier_to_swap_modes;
  }

  void Slider::setTextBoxStyle(TextEntryBoxPosition new_position, bool is_read_only, int text_entry_box_width,
                               int text_entry_box_height) {
    if (text_box_position_ != new_position || editable_text_ != !is_read_only ||
        text_box_width_ != text_entry_box_width || text_box_height_ != text_entry_box_height) {
      text_box_position_ = new_position;
      editable_text_ = !is_read_only;
      text_box_width_ = text_entry_box_width;
      text_box_height_ = text_entry_box_height;
      update();
      resized();
    }
  }

  // ---- range and value ----

  void Slider::setSkewFactor(double factor, bool symmetric_skew) {
    skew_ = factor;
    symmetric_skew_ = symmetric_skew;
  }

  void Slider::setSkewFactorFromMidPoint(double slider_value_to_show_at_mid_point) {
    symmetric_skew_ = false;
    skew_ = std::log(0.5) / std::log((slider_value_to_show_at_mid_point - start_) / (end_ - start_));
  }

  void Slider::setRange(double new_minimum, double new_maximum, double new_interval) {
    start_ = new_minimum;
    end_ = new_maximum;
    interval_ = new_interval;
    updateRange();
  }

  void Slider::updateRange() {
    // the decimal places needed to show every value at this interval
    num_decimal_places_ = 7;
    if (interval_ != 0.0) {
      int v = std::abs(roundToInt(interval_ * 10000000));
      while ((v % 10) == 0 && num_decimal_places_ > 0) {
        --num_decimal_places_;
        v /= 10;
      }
    }
    // keep the value inside the new range
    setValue(getValue(), dontSendNotification);
  }

  double Slider::constrainedValue(double value) const {
    // NormalisableRange::snapToLegalValue
    if (interval_ > 0.0)
      value = start_ + interval_ * std::floor((value - start_) / interval_ + 0.5);
    return (value <= start_ || end_ <= start_) ? start_ : (value >= end_ ? end_ : value);
  }

  void Slider::setValue(double new_value, NotificationType notification) {
    new_value = constrainedValue(new_value);
    if (new_value != last_current_value_) {
      last_current_value_ = new_value;
      current_value_ = new_value;
      update();
      triggerChangeMessage(notification);
    }
  }

  double Slider::proportionOfLengthToValue(double proportion) {
    // NormalisableRange::convertFrom0to1
    proportion = clampTo0To1(proportion);
    if (!symmetric_skew_) {
      if (skew_ != 1.0 && proportion > 0.0)
        proportion = std::exp(std::log(proportion) / skew_);
      return start_ + (end_ - start_) * proportion;
    }
    double distance_from_middle = 2.0 * proportion - 1.0;
    if (skew_ != 1.0 && distance_from_middle != 0.0)
      distance_from_middle = std::exp(std::log(std::abs(distance_from_middle)) / skew_) * (distance_from_middle < 0.0 ? -1.0 : 1.0);
    return start_ + (end_ - start_) / 2.0 * (1.0 + distance_from_middle);
  }

  double Slider::valueToProportionOfLength(double value) {
    // NormalisableRange::convertTo0to1
    double proportion = clampTo0To1((value - start_) / (end_ - start_));
    if (skew_ == 1.0)
      return proportion;
    if (!symmetric_skew_)
      return std::pow(proportion, skew_);
    double distance_from_middle = 2.0 * proportion - 1.0;
    return (1.0 + std::pow(std::abs(distance_from_middle), skew_) * (distance_from_middle < 0.0 ? -1.0 : 1.0)) / 2.0;
  }

  double Slider::snapValue(double attempted_value, DragMode) {
    return attempted_value;
  }

  float Slider::getPositionOfValue(double value) const {
    ensureLayout();
    if (!isHorizontal() && !isVertical())
      return 0.0f;   // (JUCE asserts: not a linear slider)
    double position;
    if (end_ <= start_)
      position = 0.5;
    else if (value < start_)
      position = 0.0;
    else if (value > end_)
      position = 1.0;
    else
      position = const_cast<Slider*>(this)->valueToProportionOfLength(value);
    if (isVertical() || style_ == IncDecButtons)
      position = 1.0 - position;
    return static_cast<float>(slider_region_start_ + position * slider_region_size_);
  }

  QString Slider::getTextFromValue(double value) {
    QString text = num_decimal_places_ > 0 ? formatDouble(value, num_decimal_places_)
                                           : QString::number(roundToInt(value));
    return text + text_suffix_;
  }

  double Slider::getValueFromText(const QString& text) {
    int first = 0;
    while (first < text.size() && text[first].isSpace())
      ++first;
    QString t = text.mid(first);
    if (t.endsWith(text_suffix_))
      t.chop(text_suffix_.size());
    while (t.startsWith(QLatin1Char('+'))) {
      t = t.mid(1);
      int skip = 0;
      while (skip < t.size() && t[skip].isSpace())
        ++skip;
      t = t.mid(skip);
    }
    // initialSectionContainingOnly ("0123456789.,-")
    int length = 0;
    static const QString kPermitted = QStringLiteral("0123456789.,-");
    while (length < t.size() && kPermitted.contains(t[length]))
      ++length;
    return readDoubleValue(t.left(length));
  }

  // ---- notifications ----

  void Slider::addListener(Listener* listener) {
    listeners_.add(listener);
  }

  void Slider::removeListener(Listener* listener) {
    listeners_.remove(listener);
  }

  void Slider::valueChanged() { }
  void Slider::startedDragging() { }
  void Slider::stoppedDragging() { }

  void Slider::triggerChangeMessage(NotificationType notification) {
    if (notification == dontSendNotification)
      return;
    valueChanged();
    if (notification == sendNotificationSync) {
      handleAsyncUpdate();
    }
    else if (!async_update_pending_) {
      // (JUCE's triggerAsyncUpdate: once, later, on the GUI thread)
      async_update_pending_ = true;
      QPointer<Slider> self(this);
      QMetaObject::invokeMethod(this, [self] {
        if (self && self->async_update_pending_)
          self->handleAsyncUpdate();
      }, Qt::QueuedConnection);
    }
  }

  // The listeners (the last added first, as JUCE's ListenerList), then onValueChange; a listener
  // may remove listeners or delete the slider (JUCE's callChecked and BailOutChecker). Until 0.11.0
  // the listeners were called the first added first (CHANGES 0.12.0).
  void Slider::handleAsyncUpdate() {
    async_update_pending_ = false;
    BailOutChecker checker(this);
    listeners_.callChecked(checker, [this](Listener& l) { l.sliderValueChanged(this); });
    if (checker.shouldBailOut())
      return;
    if (onValueChange)
      onValueChange();
  }

  void Slider::sendDragStart() {
    startedDragging();
    BailOutChecker checker(this);
    listeners_.callChecked(checker, [this](Listener& l) { l.sliderDragStarted(this); });
    if (checker.shouldBailOut())
      return;
    if (onDragStart)
      onDragStart();
  }

  void Slider::sendDragEnd() {
    stoppedDragging();
    slider_being_dragged_ = -1;
    BailOutChecker checker(this);
    listeners_.callChecked(checker, [this](Listener& l) { l.sliderDragEnded(this); });
    if (checker.shouldBailOut())
      return;
    if (onDragEnd)
      onDragEnd();
  }

  // ---- layout ----

  int Slider::getSliderThumbRadius() const {
    // LookAndFeel_V4
    return std::min(12, isHorizontal() ? static_cast<int>(static_cast<float>(height()) * 0.5f)
                                       : static_cast<int>(static_cast<float>(width()) * 0.5f));
  }

  Slider::SliderLayout Slider::getSliderLayout() const {
    // LookAndFeel_V2::getSliderLayout
    int min_x_space = 0, min_y_space = 0;
    if (text_box_position_ == TextBoxLeft || text_box_position_ == TextBoxRight)
      min_x_space = 30;
    else
      min_y_space = 15;

    const QRect local(0, 0, width(), height());
    const int box_width = std::max(0, std::min(text_box_width_, local.width() - min_x_space));
    const int box_height = std::max(0, std::min(text_box_height_, local.height() - min_y_space));

    SliderLayout layout;
    if (text_box_position_ != NoTextBox) {
      if (isBar()) {
        layout.textBoxBounds = local;
      }
      else {
        int x = text_box_position_ == TextBoxLeft ? 0 :
                text_box_position_ == TextBoxRight ? local.width() - box_width : (local.width() - box_width) / 2;
        int y = text_box_position_ == TextBoxAbove ? 0 :
                text_box_position_ == TextBoxBelow ? local.height() - box_height : (local.height() - box_height) / 2;
        layout.textBoxBounds = QRect(x, y, box_width, box_height);
      }
    }

    // (JUCE's Rectangle arithmetic: removeFromLeft (n) takes jmin (n, width); reduce moves the corner
    // by the amount and keeps the size at 0 or more)
    int x = 0, y = 0, w = local.width(), h = local.height();
    if (isBar()) {
      x += 1; y += 1; w = std::max(0, w - 2); h = std::max(0, h - 2);   // the bar's border
    }
    else {
      if (text_box_position_ == TextBoxLeft) { int n = std::min(box_width, w); x += n; w -= n; }
      else if (text_box_position_ == TextBoxRight) { int n = std::min(box_width, w); w -= n; }
      else if (text_box_position_ == TextBoxAbove) { int n = std::min(box_height, h); y += n; h -= n; }
      else if (text_box_position_ == TextBoxBelow) { int n = std::min(box_height, h); h -= n; }

      const int thumb_indent = getSliderThumbRadius();
      if (isHorizontal()) {
        x += thumb_indent; w = std::max(0, w - 2 * thumb_indent);
      }
      else if (isVertical()) {
        y += thumb_indent; h = std::max(0, h - 2 * thumb_indent);
      }
    }
    layout.sliderBounds = QRect(x, y, w, h);
    return layout;
  }

  // Qt sends no resize event to a widget that is not shown, and JUCE lays a slider out as soon as its
  // size is set: the layout is made again whenever it is used and the size has changed.
  void Slider::ensureLayout() const {
    if (layout_size_ != size())
      const_cast<Slider*>(this)->resized();
  }

  void Slider::resized() {
    layout_size_ = size();
    SliderLayout layout = getSliderLayout();
    slider_rect_ = layout.sliderBounds;
    if (isHorizontal()) {
      slider_region_start_ = layout.sliderBounds.x();
      slider_region_size_ = layout.sliderBounds.width();
    }
    else if (isVertical()) {
      slider_region_start_ = layout.sliderBounds.y();
      slider_region_size_ = layout.sliderBounds.height();
    }
  }

  void Slider::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    resized();
  }

  // ---- the mouse ----

  bool Slider::isAbsoluteDragMode(Qt::KeyboardModifiers modifiers) const {
    return is_velocity_based_ == (user_key_overrides_velocity_ && (modifiers & modifier_to_swap_modes_) != 0);
  }

  void Slider::handleRotaryDrag(const Drag& drag) {
    // (JUCE's positions are floats: the same arithmetic)
    const float dx = static_cast<float>(drag.position.x()) - static_cast<float>(slider_rect_.x() + slider_rect_.width() / 2);
    const float dy = static_cast<float>(drag.position.y()) - static_cast<float>(slider_rect_.y() + slider_rect_.height() / 2);
    if (dx * dx + dy * dy > 25.0f) {
      double angle = std::atan2(static_cast<double>(dx), static_cast<double>(-dy));
      while (angle < 0.0)
        angle += kTwoPi;

      const double start = rotary_.startAngleRadians, end = rotary_.endAngleRadians;
      if (rotary_.stopAtEnd && drag.dragged_since_down) {
        if (std::abs(angle - last_angle_) > kPi) {
          if (angle >= last_angle_)
            angle -= kTwoPi;
          else
            angle += kTwoPi;
        }
        if (angle >= last_angle_)
          angle = std::min(angle, std::max(start, end));
        else
          angle = std::max(angle, std::min(start, end));
      }
      else {
        while (angle < start)
          angle += kTwoPi;
        if (angle > end) {
          if (smallestAngleBetween(angle, start) <= smallestAngleBetween(angle, end))
            angle = start;
          else
            angle = end;
        }
      }
      // (JUCE: the angles are floats; their difference is a float)
      const double proportion = (angle - start) / static_cast<double>(rotary_.endAngleRadians - rotary_.startAngleRadians);
      value_when_last_dragged_ = proportionOfLengthToValue(jlimit(0.0, 1.0, proportion));
      last_angle_ = angle;
    }
  }

  void Slider::handleAbsoluteDrag(const Drag& drag) {
    const float x = static_cast<float>(drag.position.x()), y = static_cast<float>(drag.position.y());
    const float start_x = static_cast<float>(mouse_drag_start_position_.x());
    const float start_y = static_cast<float>(mouse_drag_start_position_.y());
    const float mouse_position = (isHorizontal() || style_ == RotaryHorizontalDrag) ? x : y;
    double new_position = 0.0;

    if (style_ == RotaryHorizontalDrag || style_ == RotaryVerticalDrag || style_ == IncDecButtons ||
        ((style_ == LinearHorizontal || style_ == LinearVertical || style_ == LinearBar || style_ == LinearBarVertical) &&
         !snaps_to_mouse_position_)) {
      // (IncDecButtons: JUCE's direction depends on the buttons, which are not here; vertical)
      const float mouse_difference = (style_ == RotaryHorizontalDrag || style_ == LinearHorizontal || style_ == LinearBar)
                                       ? x - start_x : start_y - y;
      new_position = valueToProportionOfLength(value_when_last_dragged_) + mouse_difference * (1.0 / pixels_for_full_drag_extent_);
    }
    else if (style_ == RotaryHorizontalVerticalDrag) {
      const float mouse_difference = (x - start_x) + (start_y - y);
      new_position = valueToProportionOfLength(value_when_last_dragged_) + mouse_difference * (1.0 / pixels_for_full_drag_extent_);
    }
    else {
      new_position = (mouse_position - static_cast<float>(slider_region_start_)) / static_cast<double>(slider_region_size_);
      if (isVertical())
        new_position = 1.0 - new_position;
    }

    mouse_drag_start_position_ = drag.position;
    new_position = (isRotary() && !rotary_.stopAtEnd) ? new_position - std::floor(new_position)
                                                      : jlimit(0.0, 1.0, new_position);
    value_when_last_dragged_ = proportionOfLengthToValue(new_position);
  }

  void Slider::handleVelocityDrag(const Drag& drag) {
    const bool horizontal_style = isHorizontal() || style_ == RotaryHorizontalDrag;
    const float x = static_cast<float>(drag.position.x()), y = static_cast<float>(drag.position.y());
    const float last_x = static_cast<float>(mouse_position_when_last_dragged_.x());
    const float last_y = static_cast<float>(mouse_position_when_last_dragged_.y());
    const float mouse_difference = style_ == RotaryHorizontalVerticalDrag ? (x - last_x) + (last_y - y)
                                                                          : (horizontal_style ? x - last_x : y - last_y);

    const double max_speed = std::max(200.0, static_cast<double>(slider_region_size_));
    double speed = jlimit(0.0, max_speed, static_cast<double>(std::abs(mouse_difference)));
    if (speed != 0.0) {
      speed = 0.2 * velocity_sensitivity_ *
              (1.0 + std::sin(kPi * (1.5 + std::min(0.5, velocity_offset_ + std::max(0.0, speed - velocity_threshold_) / max_speed))));
      if (mouse_difference < 0)
        speed = -speed;
      if (isVertical() || style_ == RotaryVerticalDrag || style_ == IncDecButtons)
        speed = -speed;
      double new_position = valueToProportionOfLength(value_when_last_dragged_) + speed;
      new_position = (isRotary() && !rotary_.stopAtEnd) ? new_position - std::floor(new_position)
                                                        : jlimit(0.0, 1.0, new_position);
      value_when_last_dragged_ = proportionOfLengthToValue(new_position);
      // (JUCE also lets the mouse move without bounds here; not done)
    }
  }

  void Slider::setDoubleClickReturnValue(bool should_double_click_be_enabled, double value_to_set_on_double_click,
                                         Qt::KeyboardModifiers single_click_modifiers) {
    double_click_to_value_ = should_double_click_be_enabled;
    double_click_return_value_ = value_to_set_on_double_click;
    single_click_modifiers_ = single_click_modifiers & kModifierMask;
  }

  bool Slider::canDoubleClickToValue() const {
    return double_click_to_value_ && style_ != IncDecButtons && start_ <= double_click_return_value_ &&
           end_ >= double_click_return_value_;
  }

  void Slider::doDoubleClick() {
    if (canDoubleClickToValue()) {
      DragInProgress drag(*this);
      setValue(double_click_return_value_, sendNotificationSync);
    }
  }

  void Slider::pimplMouseDown(const Drag& drag) {
    ensureLayout();
    use_drag_events_ = false;
    mouse_drag_start_position_ = mouse_position_when_last_dragged_ = drag.position;
    current_drag_.reset();

    if (isEnabled()) {
      // (the right-click menu: not here)
      if (canDoubleClickToValue() && single_click_modifiers_ != Qt::NoModifier &&
          (drag.modifiers & kModifierMask) == single_click_modifiers_) {
        doDoubleClick();
      }
      else if (end_ > start_) {
        use_drag_events_ = true;
        slider_being_dragged_ = 0;
        last_angle_ = rotary_.startAngleRadians +
                      (rotary_.endAngleRadians - rotary_.startAngleRadians) * valueToProportionOfLength(current_value_);
        value_when_last_dragged_ = current_value_;
        value_on_mouse_down_ = value_when_last_dragged_;
        current_drag_ = std::make_unique<DragInProgress>(*this);
        pimplMouseDrag(drag);
      }
    }
  }

  void Slider::pimplMouseDrag(const Drag& drag) {
    if (!isEnabled())
      return;
    ensureLayout();
    // (JUCE: a bar slider with an editable text box takes a click -- not yet a drag -- as a click for
    // its box, not as a drag; the box is not here, the rule is kept so that the value goes the same)
    const bool click_for_text_box = isBar() && !drag.dragged_since_down && text_box_position_ != NoTextBox && editable_text_;
    if (use_drag_events_ && end_ > start_ && !click_for_text_box) {
      DragMode drag_mode = notDragging;
      if (style_ == Rotary) {
        handleRotaryDrag(drag);
      }
      else {
        if (isAbsoluteDragMode(drag.modifiers) || (end_ - start_) / slider_region_size_ < interval_) {
          drag_mode = absoluteDrag;
          handleAbsoluteDrag(drag);
        }
        else {
          drag_mode = velocityDrag;
          handleVelocityDrag(drag);
        }
      }

      value_when_last_dragged_ = jlimit(start_, end_, value_when_last_dragged_);
      if (slider_being_dragged_ == 0) {
        QPointer<Slider> self(this);
        setValue(snapValue(value_when_last_dragged_, drag_mode),
                 send_change_only_on_release_ ? dontSendNotification : sendNotificationSync);
        if (!self)
          return;
      }
      mouse_position_when_last_dragged_ = drag.position;
    }
  }

  void Slider::pimplMouseUp() {
    if (isEnabled() && use_drag_events_ && end_ > start_ && style_ != IncDecButtons) {
      if (send_change_only_on_release_ && value_on_mouse_down_ != current_value_)
        triggerChangeMessage(sendNotificationAsync);
    }
    current_drag_.reset();
  }

  Slider::Drag Slider::dragFrom(QMouseEvent* event) const {
    Drag drag;
    drag.position = event->position();
    drag.modifiers = event->modifiers();
    // JUCE: moved 4 pixels or more since the press, or held for longer than 300 ms
    drag.dragged_since_down = moved_significantly_ ||
                              static_cast<qint64>(event->timestamp()) > mouse_down_time_ + 300;
    return drag;
  }

  // ---- Qt's events, passed on as JUCE's mouse source does ----

  void Slider::mousePressEvent(QMouseEvent* event) {
    event->accept();
    // (JUCE: a second button pressed while one is down is not a press)
    if ((event->buttons() & ~event->button()) != Qt::NoButton)
      return;
    mouse_button_down_ = true;
    mouse_down_position_ = event->position();
    mouse_down_time_ = static_cast<qint64>(event->timestamp());
    moved_significantly_ = false;
    mouseDown(event);
  }

  void Slider::mouseMoveEvent(QMouseEvent* event) {
    if (!mouse_button_down_) {
      mouseMove(event);
      QWidget::mouseMoveEvent(event);
      return;
    }
    event->accept();
    const QPointF delta = event->position() - mouse_down_position_;
    if (std::hypot(delta.x(), delta.y()) >= 4.0)
      moved_significantly_ = true;
    mouseDrag(event);
  }

  void Slider::mouseReleaseEvent(QMouseEvent* event) {
    event->accept();
    // (JUCE: released while another button is still down is not a release)
    if (event->buttons() != Qt::NoButton || !mouse_button_down_)
      return;
    mouse_button_down_ = false;
    mouseUp(event);
    // JUCE's mouseDoubleClick: after the second click's mouseUp
    if (double_click_pending_) {
      double_click_pending_ = false;
      mouseDoubleClick(event);
    }
  }

  void Slider::mouseDoubleClickEvent(QMouseEvent* event) {
    // (Qt sends this instead of the second press: the second mouseDown, the double-click after the
    // release)
    bool was_down = mouse_button_down_;
    mousePressEvent(event);
    if (!was_down && mouse_button_down_)
      double_click_pending_ = true;
  }

  void Slider::wheelEvent(QWheelEvent* event) {
    // (JUCE: Component::mouseWheelMove passes it on to the parent; Slider's takes it when it uses it)
    event->ignore();
    mouseWheelMove(event);
  }

  void Slider::enterEvent(QEnterEvent* event) {
    mouseEnter(event);
  }

  void Slider::leaveEvent(QEvent* event) {
    mouseExit(event);
  }

  bool Slider::isMouseOverOrDragging() const {
    return mouse_button_down_ || underMouse();
  }

  // ---- JUCE's mouse callbacks ----

  void Slider::mouseDown(QMouseEvent* event) {
    pimplMouseDown(dragFrom(event));
  }

  void Slider::mouseDrag(QMouseEvent* event) {
    pimplMouseDrag(dragFrom(event));
  }

  void Slider::mouseUp(QMouseEvent*) {
    pimplMouseUp();
  }

  void Slider::mouseDoubleClick(QMouseEvent*) {
    if (isEnabled())
      doDoubleClick();
  }

  void Slider::mouseWheelMove(QWheelEvent* event) {
    if (isEnabled() && pimplMouseWheelMove(event))
      event->accept();
  }

  // (JUCE's Slider uses these for its popup bubble, which is not here)
  void Slider::mouseEnter(QEnterEvent*) { }
  void Slider::mouseExit(QEvent*) { }
  void Slider::mouseMove(QMouseEvent*) { }

  // ---- JUCE's paint ----

  float Slider::getLinearSliderPos(double value) const {
    double pos;
    if (end_ <= start_)
      pos = 0.5;
    else if (value < start_)
      pos = 0.0;
    else if (value > end_)
      pos = 1.0;
    else
      pos = const_cast<Slider*>(this)->valueToProportionOfLength(value);

    if (isVertical() || style_ == IncDecButtons)
      pos = 1.0 - pos;

    return static_cast<float>(slider_region_start_ + pos * slider_region_size_);
  }

  void Slider::paint(QPainter& g) {
    if (style_ == IncDecButtons)
      return;
    auto* methods = dynamic_cast<LookAndFeelMethods*>(&getLookAndFeel(this));
    if (methods == nullptr)
      return;

    ensureLayout();
    if (isRotary()) {
      float slider_pos = static_cast<float>(valueToProportionOfLength(last_current_value_));
      methods->drawRotarySlider(g, slider_rect_.x(), slider_rect_.y(), slider_rect_.width(), slider_rect_.height(),
                                slider_pos, rotary_.startAngleRadians, rotary_.endAngleRadians, *this);
    }
    else {
      // (a slider with one value: JUCE's lastValueMin and lastValueMax stay 0)
      methods->drawLinearSlider(g, slider_rect_.x(), slider_rect_.y(), slider_rect_.width(), slider_rect_.height(),
                                getLinearSliderPos(last_current_value_), getLinearSliderPos(0.0),
                                getLinearSliderPos(0.0), style_, *this);
    }

    // (no text box is ever shown here, so JUCE's valueBox is always null)
    if (style_ == LinearBar || style_ == LinearBarVertical)
      drawRect(g, QRectF(0, 0, width(), height()), 1.0f, findColour(this, textBoxOutlineColourId));
  }

  void Slider::paintEvent(QPaintEvent*) {
    QPainter g(this);
    g.setRenderHints(QPainter::Antialiasing | QPainter::TextAntialiasing | QPainter::SmoothPixmapTransform);
    paint(g);
  }

  double Slider::getMouseWheelDelta(double value, double wheel_amount) {
    if (style_ == IncDecButtons)
      return interval_ * wheel_amount;
    const double proportion_delta = wheel_amount * 0.15;
    double new_position = valueToProportionOfLength(value) + proportion_delta;
    new_position = (isRotary() && !rotary_.stopAtEnd) ? new_position - std::floor(new_position)
                                                      : jlimit(0.0, 1.0, new_position);
    return proportionOfLengthToValue(new_position) - value;
  }

  bool Slider::pimplMouseWheelMove(QWheelEvent* event) {
    if (!scroll_wheel_enabled_ || isTwoValue())
      return false;

    // (duplicate wheel events: once per time)
    if (!have_last_wheel_time_ || event->timestamp() != last_wheel_time_) {
      have_last_wheel_time_ = true;
      last_wheel_time_ = event->timestamp();

      if (end_ > start_ && event->buttons() == Qt::NoButton) {
        // JUCE's MouseWheelDetails as its Windows code makes them: half the wheel delta (120 a notch),
        // limited to 1000, over 256
        auto amount = [](int delta) { return std::min(1000.0f, std::max(-1000.0f, 0.5f * static_cast<float>(delta))) / 256.0f; };
        const float delta_x = amount(event->angleDelta().x());
        const float delta_y = amount(event->angleDelta().y());
        const double value = current_value_;
        const double delta = getMouseWheelDelta(value, (std::abs(delta_x) > std::abs(delta_y) ? -delta_x : delta_y) *
                                                       (event->inverted() ? -1.0f : 1.0f));
        if (delta != 0.0) {
          const double new_value = value + std::max(interval_, std::abs(delta)) * (delta < 0 ? -1.0 : 1.0);
          DragInProgress drag(*this);
          setValue(snapValue(new_value, notDragging), sendNotificationSync);
        }
      }
    }
    return true;
  }

} // namespace cowkit::juce
