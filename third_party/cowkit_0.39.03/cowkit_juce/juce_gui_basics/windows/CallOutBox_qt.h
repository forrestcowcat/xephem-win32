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

// JUCE's CallOutBox (0.23.0): a bubble with an arrow pointing at an area (a button, usually), holding a
// content component, that goes away when the user clicks somewhere else or presses Escape. Qt has
// nothing of the kind. Written after JUCE 6.0.5's juce_CallOutBox.cpp, function by function:
//
//   - CallOutBox (content, areaToPointTo, parent): the content is put inside (JUCE's addAndMakeVisible;
//     the box does not own it). With a parent, the box is the parent's child and fits within it; the
//     area is in the parent's coordinates. Without one, the box is a window of its own (frameless, a
//     tool window, see-through outside the bubble; always on top if one of the program's windows is),
//     fitted within the user area of the display the area is on (Displays_qt), the area in screen
//     coordinates; 100 ms later it is brought to the front with the keyboard focus (JUCE's timer).
//   - updatePosition: JUCE's: the box is the content plus the border on each side; of the four sides
//     of the area (below, right, left, above) the arrow goes to the one where the box, kept within the
//     area to fit in, comes nearest (a side where it cannot fit counts 1000 more); the box is placed
//     there. The content follows its size and position (JUCE's childBoundsChanged).
//   - the outline: Path::addBubble (PathFunctions_qt) around the content, 4.5 out, the arrow's tip at
//     the target point, the look-and-feel's corner size, the arrow 0.7 of setArrowSize (16).
//   - getBorderSize: the look-and-feel's border, at least the arrow size.
//   - launchAsynchronously (content, area, parent): the box owns the content, is shown, made modal
//     (below) and deleted after it stops being modal; every 200 ms, when this process is not the
//     foreground one (Process_qt's isForegroundProcess), it is dismissed (JUCE's CallOutBoxCallback).
//   - modal (JUCE's enterModalState / exitModalState, for call-out boxes): while a box is modal, a press
//     on anything of the program outside it is first an input attempt (inputAttemptWhenModal) and goes
//     on to what was pressed only if the box stopped being modal; the other mouse events (moves, drags,
//     the wheel, entering, leaving) and the keys for anything outside it are held back, as JUCE's
//     components blocked by a modal one get none, except the release of a press made before the box was
//     modal (0.23.0). Files dragged in from outside (0.24.0, JUCE's ComponentPeer): entering, moving and
//     leaving go on; the drop is an input attempt like a press, and is used up if the box stays modal.
//     (An application event filter; Qt's popups grab the mouse instead and keep the click.)
//   - inputAttemptWhenModal: a press on the area the arrow points to (or any, with
//     setDismissalMouseClicksAreAlwaysConsumed) dismisses the box later, if it is more than 200 ms old,
//     and is kept from what was pressed; any other one ends the modal state and hides the box at once,
//     and the press goes on. Escape is an input attempt too (at the mouse's position).
//   - dismiss: later (JUCE posts a command message): the modal state ends and the box is hidden.
//   - a press inside the box's window but outside the bubble (JUCE's hitTest) is an input attempt there.
//
// The look-and-feel (cowkit::juce::getLookAndFeel) draws it when it also derives from
// CallOutBox::LookAndFeelMethods (as JUCE's LookAndFeel does); otherwise JUCE's LookAndFeel_V4 defaults
// are used: border 20, corner 9, the bubble filled with the dark scheme's widget background (0xff263238)
// at alpha 0.8 and outlined 2 wide in its outline colour (0xff8e989b) at alpha 0.8.

#include <QElapsedTimer>
#include <QImage>
#include <QPainterPath>
#include <QPointer>
#include <QRect>
#include <QWidget>

#include <functional>
#include <memory>

QT_FORWARD_DECLARE_CLASS(QPainter)

namespace cowkit::juce {

  class CallOutBox : public QWidget {
    public:
      struct LookAndFeelMethods {
        virtual ~LookAndFeelMethods() = default;
        virtual void drawCallOutBoxBackground(CallOutBox& box, QPainter& g, const QPainterPath& path,
                                              QImage& cached_image) = 0;
        virtual int getCallOutBoxBorderSize(const CallOutBox& box) = 0;
        virtual float getCallOutBoxCornerSize(const CallOutBox& box) = 0;
      };

      CallOutBox(QWidget& content, QRect area_to_point_to, QWidget* parent_component);
      ~CallOutBox() override;

      CallOutBox(const CallOutBox&) = delete;
      CallOutBox& operator=(const CallOutBox&) = delete;

      void setArrowSize(float new_size);
      void updatePosition(const QRect& new_area_to_point_to, const QRect& new_area_to_fit_in);
      static CallOutBox& launchAsynchronously(std::unique_ptr<QWidget> content, QRect area_to_point_to,
                                              QWidget* parent_component);
      void dismiss();
      void setDismissalMouseClicksAreAlwaysConsumed(bool b) noexcept { dismissal_clicks_always_consumed_ = b; }
      int getBorderSize() const noexcept;

      // JUCE's Component modal state, for call-out boxes (see the top of this file). on_finished: called
      // when the modal state ends (JUCE's ModalComponentManager::Callback).
      void enterModalState(bool should_take_keyboard_focus = true, std::function<void()> on_finished = {});
      void exitModalState(int return_value = 0);
      bool isCurrentlyModal() const;
      virtual void inputAttemptWhenModal();

      // (what the box keeps, for tests)
      QPointF getTargetPoint() const { return target_point_; }
      QRect getTargetArea() const { return target_area_; }
      const QPainterPath& getOutline() const { return outline_; }
      // (the foreground check launchAsynchronously uses: isForegroundProcess, replaceable for tests)
      static std::function<bool()>& foregroundProcessCheck();

    protected:
      bool event(QEvent* event) override;
      void paintEvent(QPaintEvent* event) override;
      void resizeEvent(QResizeEvent* event) override;
      void moveEvent(QMoveEvent* event) override;
      void keyPressEvent(QKeyEvent* event) override;
      void mousePressEvent(QMouseEvent* event) override;
      void timerEvent(QTimerEvent* event) override;
      bool eventFilter(QObject* watched, QEvent* event) override;

    private:
      friend class CallOutBoxModalFilter;

      void resized();
      void refreshPath();
      LookAndFeelMethods* lookAndFeelMethods() const;
      bool contains(QObject* object) const;
      // (the input attempt with the mouse at this screen position, JUCE's getMouseXYRelative)
      void inputAttemptAt(QPointF screen_position);

      QPointer<QWidget> content_;
      QRect target_area_;
      QRect available_area_;
      QPointF target_point_;
      QPainterPath outline_;
      QImage background_;
      float arrow_size_ = 16.0f;
      bool dismissal_clicks_always_consumed_ = false;
      bool on_desktop_ = false;
      int front_timer_ = 0;
      QElapsedTimer creation_time_;
      QPointF attempt_position_;
      bool attempt_position_set_ = false;
      std::function<void()> on_modal_finished_;
  };

} // namespace cowkit::juce
