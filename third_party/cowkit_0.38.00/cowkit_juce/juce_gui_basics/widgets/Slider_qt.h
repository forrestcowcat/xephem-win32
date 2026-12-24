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

// JUCE's Slider (CowKit 0.10.0): a QWidget with the value, range, skew and the mouse behaviour of
// juce::Slider (JUCE 6.0.5), with JUCE's names, so that a slider ported from JUCE keeps its code.
// What it does as JUCE does: the styles' drags (rotary dragged horizontally, vertically or both,
// rotary following the mouse round, linear and bar sliders, dragged or snapping to the mouse), the
// drag sensitivity, velocity mode, double-click (or a modifier-click) to a value, the mouse wheel,
// the value snapped to the range and interval, text from a value and back, notifications (the value
// changed, synchronously or later; the drag started and ended) to valueChanged, Listeners and the
// on... functions. The slider's layout (where its slider region is) is JUCE's LookAndFeel_V4
// layout, which Vital's look-and-feels do not change.
//
// Not here (nothing Vital uses): the text box (setTextBoxStyle keeps its settings for the layout,
// but no box is shown), the popup bubble while dragging, the right-click menu, the inc/dec buttons
// style, two- and three-value sliders, hiding the mouse in velocity mode (JUCE lets it move without
// bounds; here the drag works the same, the cursor stays visible), and drawing: a program's slider
// draws itself (JUCE asks the look-and-feel to).
//
// Mouse events (0.14.0, as cowkit::juce::Button): JUCE's mouseDown / mouseDrag / mouseUp /
// mouseDoubleClick / mouseWheelMove / mouseEnter / mouseExit / mouseMove are virtual functions with
// those names, taking Qt's event; Slider's Qt event handlers call them as JUCE's mouse source does: a
// second button pressed while one is down, or released while another is still down, is no press or
// release; a move with no button down is mouseMove; Qt's double-click event (sent instead of the
// second press) is the second mouseDown, and JUCE's mouseDoubleClick comes after the second mouseUp,
// as JUCE sends it. A derived slider overrides the JUCE-named ones and calls Slider's. (Until 0.13.0
// a derived slider overrode Qt's event functions, and the double-click came at the second press.)
//
// Drawing (0.14.0): paint(QPainter&) is JUCE's Slider::paint -- the look-and-feel's drawRotarySlider
// or drawLinearSlider with JUCE's positions, and for a LinearBar the 1-pixel outline in
// textBoxOutlineColourId -- when the look-and-feel is a Slider::LookAndFeelMethods (JUCE's
// structure: a look-and-feel derives from it too); paintEvent calls it.

#include <cowkit_juce/juce_events/messages/Basics_qt.h>
#include <cowkit_juce/juce_core/containers/ListenerList.h>

#include <QPointF>
#include <QPointer>
#include <QRect>
#include <QSize>
#include <QString>
#include <QWidget>

#include <functional>
#include <memory>
#include <vector>

QT_FORWARD_DECLARE_CLASS(QMouseEvent)
QT_FORWARD_DECLARE_CLASS(QWheelEvent)
QT_FORWARD_DECLARE_CLASS(QResizeEvent)
QT_FORWARD_DECLARE_CLASS(QEnterEvent)
QT_FORWARD_DECLARE_CLASS(QPaintEvent)
QT_FORWARD_DECLARE_CLASS(QPainter)

namespace cowkit::juce {

  // (NotificationType and roundToInt: Basics_qt.h, since 0.12.0)

  class Slider : public QWidget {
    public:
      enum SliderStyle {
        LinearHorizontal, LinearVertical, LinearBar, LinearBarVertical, Rotary, RotaryHorizontalDrag,
        RotaryVerticalDrag, RotaryHorizontalVerticalDrag, IncDecButtons, TwoValueHorizontal, TwoValueVertical,
        ThreeValueHorizontal, ThreeValueVertical
      };
      enum TextEntryBoxPosition { NoTextBox, TextBoxLeft, TextBoxRight, TextBoxAbove, TextBoxBelow };
      enum DragMode { notDragging, absoluteDrag, velocityDrag };

      // JUCE's Slider::ColourIds (0.14.0), the same numbers
      enum ColourIds {
        backgroundColourId = 0x1001200,
        thumbColourId = 0x1001300,
        trackColourId = 0x1001310,
        rotarySliderFillColourId = 0x1001311,
        rotarySliderOutlineColourId = 0x1001312,
        textBoxTextColourId = 0x1001400,
        textBoxBackgroundColourId = 0x1001500,
        textBoxHighlightColourId = 0x1001600,
        textBoxOutlineColourId = 0x1001700
      };

      // JUCE's Slider::LookAndFeelMethods (0.14.0): the two drawing calls paint uses. (JUCE's others --
      // the thumb, the background, the text box, the buttons, the popup -- are the look-and-feel's
      // own business here.)
      struct LookAndFeelMethods {
        virtual ~LookAndFeelMethods() = default;
        virtual void drawLinearSlider(QPainter& g, int x, int y, int width, int height, float slider_pos,
                                      float min_slider_pos, float max_slider_pos, SliderStyle style, Slider& slider) = 0;
        virtual void drawRotarySlider(QPainter& g, int x, int y, int width, int height, float slider_pos_proportional,
                                      float rotary_start_angle, float rotary_end_angle, Slider& slider) = 0;
      };

      struct RotaryParameters {
        float startAngleRadians;
        float endAngleRadians;
        bool stopAtEnd;
      };

      class Listener {
        public:
          virtual ~Listener() = default;
          virtual void sliderValueChanged(Slider* slider) = 0;
          virtual void sliderDragStarted(Slider*) { }
          virtual void sliderDragEnded(Slider*) { }
      };

      // As JUCE's: LinearHorizontal with a text box on the left; the name is the object name.
      explicit Slider(const QString& name = QString(), QWidget* parent = nullptr);
      Slider(SliderStyle style, TextEntryBoxPosition text_box_position, QWidget* parent = nullptr);
      ~Slider() override;

      void setSliderStyle(SliderStyle new_style);
      SliderStyle getSliderStyle() const { return style_; }
      void setRotaryParameters(RotaryParameters parameters);
      void setRotaryParameters(float start_angle_radians, float end_angle_radians, bool stop_at_end);
      RotaryParameters getRotaryParameters() const { return rotary_; }
      void setMouseDragSensitivity(int distance_for_full_scale_drag) { pixels_for_full_drag_extent_ = distance_for_full_scale_drag; }
      int getMouseDragSensitivity() const { return pixels_for_full_drag_extent_; }
      void setVelocityBasedMode(bool velocity_based) { is_velocity_based_ = velocity_based; }
      bool getVelocityBasedMode() const { return is_velocity_based_; }
      // (modifier_to_swap_modes: JUCE's ctrlAltCommandModifiers, any of which swaps the mode)
      void setVelocityModeParameters(double sensitivity = 1.0, int threshold = 1, double offset = 0.0,
                                     bool user_can_press_key_to_swap_mode = true,
                                     Qt::KeyboardModifiers modifier_to_swap_modes = defaultModifierToSwapModes());
      static Qt::KeyboardModifiers defaultModifierToSwapModes();
      double getVelocitySensitivity() const { return velocity_sensitivity_; }
      int getVelocityThreshold() const { return velocity_threshold_; }
      double getVelocityOffset() const { return velocity_offset_; }
      bool getVelocityModeIsSwappable() const { return user_key_overrides_velocity_; }

      void setSkewFactor(double factor, bool symmetric_skew = false);
      void setSkewFactorFromMidPoint(double slider_value_to_show_at_mid_point);
      double getSkewFactor() const { return skew_; }
      bool isSymmetricSkew() const { return symmetric_skew_; }

      void setRange(double new_minimum, double new_maximum, double new_interval = 0.0);
      double getMinimum() const { return start_; }
      double getMaximum() const { return end_; }
      double getInterval() const { return interval_; }

      void setValue(double new_value, NotificationType notification = sendNotificationAsync);
      double getValue() const { return current_value_; }

      void setDoubleClickReturnValue(bool should_double_click_be_enabled, double value_to_set_on_double_click,
                                     Qt::KeyboardModifiers single_click_modifiers = Qt::AltModifier);
      double getDoubleClickReturnValue() const { return double_click_return_value_; }
      bool isDoubleClickReturnEnabled() const { return double_click_to_value_; }

      void setSliderSnapsToMousePosition(bool should_snap_to_mouse) { snaps_to_mouse_position_ = should_snap_to_mouse; }
      bool getSliderSnapsToMousePosition() const { return snaps_to_mouse_position_; }
      void setScrollWheelEnabled(bool enabled) { scroll_wheel_enabled_ = enabled; }
      bool isScrollWheelEnabled() const { return scroll_wheel_enabled_; }
      void setChangeNotificationOnlyOnRelease(bool only_notify_on_release) { send_change_only_on_release_ = only_notify_on_release; }

      // (the box is not shown: its settings decide the layout, as JUCE's)
      void setTextBoxStyle(TextEntryBoxPosition new_position, bool is_read_only, int text_entry_box_width,
                           int text_entry_box_height);
      TextEntryBoxPosition getTextBoxPosition() const { return text_box_position_; }
      int getTextBoxWidth() const { return text_box_width_; }
      int getTextBoxHeight() const { return text_box_height_; }
      bool isTextBoxEditable() const { return editable_text_; }

      void setTextValueSuffix(const QString& suffix) { text_suffix_ = suffix; }
      QString getTextValueSuffix() const { return text_suffix_; }
      void setNumDecimalPlacesToDisplay(int decimal_places) { num_decimal_places_ = decimal_places; }
      int getNumDecimalPlacesToDisplay() const { return num_decimal_places_; }

      virtual QString getTextFromValue(double value);
      virtual double getValueFromText(const QString& text);
      virtual double proportionOfLengthToValue(double proportion);
      virtual double valueToProportionOfLength(double value);
      virtual double snapValue(double attempted_value, DragMode drag_mode);
      // The position of a value along a linear slider, in the widget's coordinates.
      float getPositionOfValue(double value) const;

      bool isHorizontal() const;
      bool isVertical() const;
      bool isRotary() const;
      bool isBar() const;
      bool isTwoValue() const;
      bool isThreeValue() const;
      int getThumbBeingDragged() const { return slider_being_dragged_; }

      void addListener(Listener* listener);
      void removeListener(Listener* listener);
      std::function<void()> onValueChange;
      std::function<void()> onDragStart;
      std::function<void()> onDragEnd;

      // The layout JUCE's LookAndFeel_V2 / V4 give: the slider region and the (not shown) text box.
      struct SliderLayout {
        QRect sliderBounds;
        QRect textBoxBounds;
      };
      virtual SliderLayout getSliderLayout() const;
      virtual int getSliderThumbRadius() const;

      // JUCE's paint (public, as JUCE's)
      virtual void paint(QPainter& g);

      // (what JUCE's resized() does here: the layout again, after a style or text box change)
      virtual void resized();

    protected:
      virtual void valueChanged();
      virtual void startedDragging();
      virtual void stoppedDragging();

      // JUCE's mouse callbacks (see the top of this file)
      virtual void mouseDown(QMouseEvent* event);
      virtual void mouseDrag(QMouseEvent* event);
      virtual void mouseUp(QMouseEvent* event);
      virtual void mouseDoubleClick(QMouseEvent* event);
      virtual void mouseWheelMove(QWheelEvent* event);
      virtual void mouseEnter(QEnterEvent* event);
      virtual void mouseExit(QEvent* event);
      virtual void mouseMove(QMouseEvent* event);

      void mousePressEvent(QMouseEvent* event) override;
      void mouseMoveEvent(QMouseEvent* event) override;
      void mouseReleaseEvent(QMouseEvent* event) override;
      void mouseDoubleClickEvent(QMouseEvent* event) override;
      void wheelEvent(QWheelEvent* event) override;
      void enterEvent(QEnterEvent* event) override;
      void leaveEvent(QEvent* event) override;
      void resizeEvent(QResizeEvent* event) override;
      void paintEvent(QPaintEvent* event) override;

      // (whether the mouse is held on the slider: JUCE's isMouseButtonDown, and with the mouse over it
      // isMouseOverOrDragging)
      bool isMouseButtonDown() const noexcept { return mouse_button_down_; }
      bool isMouseOverOrDragging() const;

    private:
      class DragInProgress;
      struct Drag;

      double constrainedValue(double value) const;
      void updateRange();
      void triggerChangeMessage(NotificationType notification);
      void handleAsyncUpdate();
      void sendDragStart();
      void sendDragEnd();
      bool canDoubleClickToValue() const;
      void doDoubleClick();
      bool isAbsoluteDragMode(Qt::KeyboardModifiers modifiers) const;
      void handleRotaryDrag(const Drag& drag);
      void handleAbsoluteDrag(const Drag& drag);
      void handleVelocityDrag(const Drag& drag);
      void pimplMouseDown(const Drag& drag);
      void pimplMouseDrag(const Drag& drag);
      void pimplMouseUp();
      double getMouseWheelDelta(double value, double wheel_amount);
      bool pimplMouseWheelMove(QWheelEvent* event);
      float getLinearSliderPos(double value) const;
      Drag dragFrom(QMouseEvent* event) const;

      SliderStyle style_;
      TextEntryBoxPosition text_box_position_;
      ListenerList<Listener> listeners_;
      double current_value_ = 0.0;
      double last_current_value_ = 0.0;
      double start_ = 0.0, end_ = 10.0, interval_ = 0.0, skew_ = 1.0;
      bool symmetric_skew_ = false;
      double double_click_return_value_ = 0.0;
      double value_when_last_dragged_ = 0.0, value_on_mouse_down_ = 0.0, last_angle_ = 0.0;
      double velocity_sensitivity_ = 1.0, velocity_offset_ = 0.0;
      int velocity_threshold_ = 1;
      RotaryParameters rotary_;
      QPointF mouse_drag_start_position_, mouse_position_when_last_dragged_;
      QPointF mouse_down_position_;
      qint64 mouse_down_time_ = 0;
      bool moved_significantly_ = false;
      bool mouse_button_down_ = false;
      bool double_click_pending_ = false;
      void ensureLayout() const;
      mutable int slider_region_start_ = 0, slider_region_size_ = 1;
      mutable QSize layout_size_ = QSize(-1, -1);
      int slider_being_dragged_ = -1;
      int pixels_for_full_drag_extent_ = 250;
      quint64 last_wheel_time_ = 0;
      bool have_last_wheel_time_ = false;
      mutable QRect slider_rect_;
      std::unique_ptr<DragInProgress> current_drag_;
      QString text_suffix_;
      int num_decimal_places_ = 7;
      int text_box_width_ = 80, text_box_height_ = 20;
      Qt::KeyboardModifiers modifier_to_swap_modes_;
      Qt::KeyboardModifiers single_click_modifiers_;
      bool editable_text_ = true;
      bool double_click_to_value_ = false;
      bool is_velocity_based_ = false;
      bool user_key_overrides_velocity_ = true;
      bool send_change_only_on_release_ = false;
      bool use_drag_events_ = false;
      bool scroll_wheel_enabled_ = true;
      bool snaps_to_mouse_position_ = true;
      bool async_update_pending_ = false;
  };

} // namespace cowkit::juce
