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
#include "CallOutBox_qt.h"

#include <cowkit_juce/juce_core/threads/Process_qt.h>
#include <cowkit_juce/juce_events/messages/Basics_qt.h>
#include <cowkit_juce/juce_graphics/colour/ColourFunctions_qt.h>
#include <cowkit_juce/juce_graphics/contexts/GraphicsFunctions_qt.h>
#include <cowkit_juce/juce_graphics/geometry/PathFunctions_qt.h>
#include <cowkit_juce/juce_gui_basics/components/ComponentFunctions_qt.h>
#include <cowkit_juce/juce_gui_basics/desktop/Displays_qt.h>
#include <cowkit_juce/juce_gui_basics/lookandfeel/LookAndFeel_qt.h>

#include <QApplication>
#include <QCursor>
#include <QDropEvent>
#include <QKeyEvent>
#include <QMetaObject>
#include <QMouseEvent>
#include <QPainter>
#include <QTimerEvent>
#include <QTouchEvent>
#include <QWindow>

#include <algorithm>
#include <cmath>
#include <vector>

namespace cowkit::juce {

  // ---- JUCE's Point<float>, Line<float>, Rectangle<float> arithmetic, in floats ----
  namespace {
    struct P {
      float x, y;
      P operator+(P o) const { return { x + o.x, y + o.y }; }
      P operator-(P o) const { return { x - o.x, y - o.y }; }
      P operator*(float m) const { return { x * m, y * m }; }
      bool operator==(P o) const { return x == o.x && y == o.y; }
      bool isOrigin() const { return x == 0.0f && y == 0.0f; }
      P translated(float dx, float dy) const { return { x + dx, y + dy }; }
    };

    struct R {
      float x, y, w, h;
      bool contains(P p) const { return p.x >= x && p.y >= y && p.x < x + w && p.y < y + h; }
      // (getConstrainedPoint: jlimit to x .. x + w, both ends in)
      P constrained(P p) const {
        auto limit = [](float lower, float upper, float v) { return v < lower ? lower : (upper < v ? upper : v); };
        return { limit(x, x + w, p.x), limit(y, y + h, p.y) };
      }
    };

    bool isZeroToOne(float v) { return v >= 0 && v <= 1.0f; }

    // Line<float>::findIntersection's answer (whether they meet)
    bool linesIntersect(P p1, P p2, P p3, P p4) {
      if (p2 == p3)
        return true;

      P d1 = p2 - p1;
      P d2 = p4 - p3;
      float divisor = d1.x * d2.y - d2.x * d1.y;

      if (divisor == 0) {
        if (!(d1.isOrigin() || d2.isOrigin())) {
          if (d1.y == 0 && d2.y != 0)
            return isZeroToOne((p1.y - p3.y) / d2.y);
          if (d2.y == 0 && d1.y != 0)
            return isZeroToOne((p3.y - p1.y) / d1.y);
          if (d1.x == 0 && d2.x != 0)
            return isZeroToOne((p1.x - p3.x) / d2.x);
          if (d2.x == 0 && d1.x != 0)
            return isZeroToOne((p3.x - p1.x) / d1.x);
        }
        return false;
      }

      float along1 = ((p1.y - p3.y) * d2.x - (p1.x - p3.x) * d2.y) / divisor;
      if (!isZeroToOne(along1))
        return false;

      float along2 = ((p1.y - p3.y) * d1.x - (p1.x - p3.x) * d1.y) / divisor;
      return isZeroToOne(along2);
    }

    // Rectangle<float>::intersects (Line)
    bool rectangleIntersectsLine(R r, P start, P end) {
      P top_left = { r.x, r.y };
      P top_right = { r.x + r.w, r.y };
      P bottom_right = { r.x + r.w, r.y + r.h };
      P bottom_left = { r.x, r.y + r.h };
      return r.contains(start) || r.contains(end) ||
             linesIntersect(start, end, top_left, top_right) || linesIntersect(start, end, top_right, bottom_right) ||
             linesIntersect(start, end, bottom_right, bottom_left) || linesIntersect(start, end, bottom_left, top_left);
    }

    // Line<float>::findNearestPointTo
    P nearestPointTo(P start, P end, P point) {
      P delta = end - start;
      float length = delta.x * delta.x + delta.y * delta.y;
      float proportion = 0.0f;
      if (length > 0) {
        float v = ((point.x - start.x) * delta.x + (point.y - start.y) * delta.y) / length;
        proportion = v < 0.0f ? 0.0f : (1.0f < v ? 1.0f : v);
      }
      return start + (end - start) * proportion;
    }

    // JUCE's juce_areThereAnyAlwaysOnTopWindows: one of the program's windows is always on top
    bool anyAlwaysOnTopWindows() {
      for (QWidget* window : QApplication::topLevelWidgets()) {
        if (window->isVisible() && (window->windowFlags() & Qt::WindowStaysOnTopHint))
          return true;
      }
      return false;
    }

    std::vector<QPointer<CallOutBox>>& modalStack() {
      static std::vector<QPointer<CallOutBox>> stack;
      return stack;
    }

    CallOutBox* topModalBox() {
      auto& stack = modalStack();
      while (!stack.empty() && stack.back().isNull())
        stack.pop_back();
      return stack.empty() ? nullptr : stack.back().data();
    }
  } // namespace

  // ---- the modal state: an application event filter while a box is modal ----
  class CallOutBoxModalFilter : public QObject {
    public:
      static CallOutBoxModalFilter& instance() {
        static CallOutBoxModalFilter filter;
        return filter;
      }

      void update() {
        bool wanted = topModalBox() != nullptr && QCoreApplication::instance() != nullptr;
        if (wanted && !installed_) {
          QCoreApplication::instance()->installEventFilter(this);
          installed_ = true;
          // (the buttons already down: their presses were not blocked, so their releases are let through)
          pressed_before_modal_ = QGuiApplication::mouseButtons();
        }
        else if (!wanted && installed_) {
          if (QCoreApplication::instance())
            QCoreApplication::instance()->removeEventFilter(this);
          installed_ = false;
        }
      }

    protected:
      bool eventFilter(QObject* watched, QEvent* event) override {
        CallOutBox* box = topModalBox();
        if (box == nullptr || !(watched->isWidgetType() || watched->isWindowType()) || box->contains(watched))
          return false;

        switch (event->type()) {
          case QEvent::MouseButtonPress:
          case QEvent::MouseButtonDblClick: {
            // (a press while modal: its release is blocked, as JUCE's mouseDownWasBlocked)
            pressed_before_modal_ &= ~static_cast<QMouseEvent*>(event)->button();
            // (JUCE's internalModalInputAttempt; the press goes on if the box stopped being modal)
            QPointer<CallOutBox> safe_box(box);
            box->inputAttemptAt(static_cast<QMouseEvent*>(event)->globalPosition());
            return safe_box && safe_box->isCurrentlyModal();
          }
          case QEvent::TouchBegin: {
            QTouchEvent* touch = static_cast<QTouchEvent*>(event);
            if (touch->points().isEmpty())
              return true;
            QPointer<CallOutBox> safe_box(box);
            box->inputAttemptAt(touch->points().first().globalPosition());
            return safe_box && safe_box->isCurrentlyModal();
          }
          case QEvent::Drop: {
            // 0.24.0 (requested by Forrest Cowcat): JUCE's ComponentPeer::handleDragDrop: a drop on something
            // behind the box is an input attempt; if the box is still modal the drop is used up (taken, not
            // delivered), otherwise it goes on. Entering, moving and leaving are not blocked (JUCE's
            // handleDragMove does not look at modal components).
            QDropEvent* drop = static_cast<QDropEvent*>(event);
            QPointF global = drop->position();
            if (watched->isWidgetType())
              global = static_cast<QWidget*>(watched)->mapToGlobal(drop->position());
            else
              global = static_cast<QWindow*>(watched)->mapToGlobal(drop->position());
            QPointer<CallOutBox> safe_box(box);
            box->inputAttemptAt(global);
            if (safe_box && safe_box->isCurrentlyModal()) {
              drop->setDropAction(Qt::CopyAction);
              drop->accept();
              return true;
            }
            return false;
          }
          case QEvent::MouseButtonRelease:
            // 0.23.0 (requested by Forrest Cowcat): JUCE's internalMouseUp blocks a mouseUp only when its
            // mouseDown was blocked, so the release of a press made before the box was modal (the one on a
            // button that launched the box) reaches what was pressed: a Qt button does not stay down, the
            // widget tree of a window that hands the mouse on (Vital's RhiWindow) sees the release. It is
            // let through for every widget or window it is sent to (a window, then what it hands it to);
            // the button is forgotten when it is pressed again.
            return !(pressed_before_modal_ & static_cast<QMouseEvent*>(event)->button());
          case QEvent::MouseMove:
          case QEvent::Wheel:
          case QEvent::Enter:
          case QEvent::Leave:
          case QEvent::HoverEnter:
          case QEvent::HoverLeave:
          case QEvent::HoverMove:
          case QEvent::KeyPress:
          case QEvent::KeyRelease:
          case QEvent::ShortcutOverride:
          case QEvent::ContextMenu:
          case QEvent::TouchUpdate:
          case QEvent::TouchEnd:
            return true;
          default:
            return false;
        }
      }

    private:
      bool installed_ = false;
      Qt::MouseButtons pressed_before_modal_;
  };

  // ---- CallOutBox ----

  CallOutBox::CallOutBox(QWidget& content, QRect area_to_point_to, QWidget* parent_component) : content_(&content) {
    on_desktop_ = parent_component == nullptr;
    if (on_desktop_) {
      // (JUCE's addToDesktop (windowIsTemporary): no frame, no task bar button; see-through, as JUCE makes a
      // component that is not opaque)
      Qt::WindowFlags flags = Qt::Tool | Qt::FramelessWindowHint | Qt::NoDropShadowWindowHint;
      if (anyAlwaysOnTopWindows())
        flags |= Qt::WindowStaysOnTopHint;
      setWindowFlags(flags);
      setAttribute(Qt::WA_TranslucentBackground);
    }

    addAndMakeVisible(this, &content);

    if (!on_desktop_) {
      addChildComponent(parent_component, this);
      updatePosition(area_to_point_to, parent_component->rect());
      setVisible(true);
    }
    else {
      updatePosition(area_to_point_to, getDisplayUserAreaForRect(area_to_point_to));
      front_timer_ = startTimer(100);
    }

    // (JUCE's childBoundsChanged)
    content.installEventFilter(this);
    creation_time_.start();
  }

  CallOutBox::~CallOutBox() {
    auto& stack = modalStack();
    stack.erase(std::remove(stack.begin(), stack.end(), QPointer<CallOutBox>(this)), stack.end());
    CallOutBoxModalFilter::instance().update();

    // (a JUCE component does not delete its children: the content goes on, out of the box)
    if (content_) {
      content_->removeEventFilter(this);
      content_->hide();
      content_->setParent(nullptr);
    }
  }

  std::function<bool()>& CallOutBox::foregroundProcessCheck() {
    static std::function<bool()> check = isForegroundProcess;
    return check;
  }

  // (JUCE's CallOutBoxCallback: owns the content and the box; deleted when the box stops being modal)
  namespace {
    class CallOutBoxCallback : public QObject {
      public:
        CallOutBoxCallback(std::unique_ptr<QWidget> c, QRect area, QWidget* parent) : content(std::move(c)) {
          callout = new CallOutBox(*content, area, parent);
          callout->setVisible(true);
          callout->enterModalState(true, [this] { deleteLater(); });
          timer_ = startTimer(200);
        }

        ~CallOutBoxCallback() override {
          // (with a parent the box may have gone with it; it gives the content back when it goes)
          delete callout.data();
        }

        void timerEvent(QTimerEvent* event) override {
          if (event->timerId() != timer_)
            return;
          if (callout && !CallOutBox::foregroundProcessCheck()())
            callout->dismiss();
        }

        std::unique_ptr<QWidget> content;
        QPointer<CallOutBox> callout;

      private:
        int timer_ = 0;
    };
  } // namespace

  CallOutBox& CallOutBox::launchAsynchronously(std::unique_ptr<QWidget> content, QRect area_to_point_to,
                                               QWidget* parent_component) {
    auto* callback = new CallOutBoxCallback(std::move(content), area_to_point_to, parent_component);
    return *callback->callout;
  }

  void CallOutBox::setArrowSize(float new_size) {
    arrow_size_ = new_size;
    refreshPath();
  }

  CallOutBox::LookAndFeelMethods* CallOutBox::lookAndFeelMethods() const {
    return dynamic_cast<LookAndFeelMethods*>(&getLookAndFeel(this));
  }

  int CallOutBox::getBorderSize() const noexcept {
    LookAndFeelMethods* methods = lookAndFeelMethods();
    // (JUCE's LookAndFeel_V2::getCallOutBoxBorderSize: 20)
    int border = methods ? methods->getCallOutBoxBorderSize(*this) : 20;
    return std::max(border, static_cast<int>(arrow_size_));
  }

  bool CallOutBox::event(QEvent* event) {
    // (JUCE's lookAndFeelChanged)
    if (event->type() == lookAndFeelChangedEvent()) {
      resized();
      update();
    }
    return QWidget::event(event);
  }

  void CallOutBox::paintEvent(QPaintEvent*) {
    QPainter g(this);
    g.setRenderHint(QPainter::Antialiasing);
    if (LookAndFeelMethods* methods = lookAndFeelMethods()) {
      methods->drawCallOutBoxBackground(*this, g, outline_, background_);
      return;
    }

    // (JUCE's LookAndFeel_V4::drawCallOutBoxBackground with its dark colour scheme: an empty cached image)
    if (background_.isNull()) {
      background_ = QImage(size(), QImage::Format_ARGB32_Premultiplied);
      background_.fill(Qt::transparent);
    }
    g.drawImage(0, 0, background_);
    fillPath(g, outline_, withAlpha(QColor::fromRgba(0xff263238), 0.8f));
    strokePath(g, outline_, 2.0f, withAlpha(QColor::fromRgba(0xff8e989b), 0.8f));
  }

  void CallOutBox::resizeEvent(QResizeEvent* event) {
    QWidget::resizeEvent(event);
    resized();
  }

  void CallOutBox::moveEvent(QMoveEvent* event) {
    QWidget::moveEvent(event);
    // (JUCE's moved)
    refreshPath();
  }

  void CallOutBox::resized() {
    int border_space = getBorderSize();
    if (content_)
      content_->move(border_space, border_space);
    refreshPath();
  }

  bool CallOutBox::eventFilter(QObject* watched, QEvent* event) {
    if (watched == content_ && (event->type() == QEvent::Resize || event->type() == QEvent::Move))
      updatePosition(target_area_, available_area_);
    return QWidget::eventFilter(watched, event);
  }

  void CallOutBox::updatePosition(const QRect& new_area_to_point_to, const QRect& new_area_to_fit_in) {
    target_area_ = new_area_to_point_to;
    available_area_ = new_area_to_fit_in;

    int border_space = getBorderSize();
    // (JUCE: the content's rectangle of its size plus the border, in the box's coordinates: only the size
    // is kept, the position is set below)
    QRect new_bounds = content_ ? QRect(content_->pos(), QSize(content_->width() + border_space * 2,
                                                              content_->height() + border_space * 2))
                                : QRect(0, 0, border_space * 2, border_space * 2);

    int hw = new_bounds.width() / 2;
    int hh = new_bounds.height() / 2;
    float hw_reduced = static_cast<float>(hw - border_space * 2);
    float hh_reduced = static_cast<float>(hh - border_space * 2);
    float arrow_indent = static_cast<float>(border_space) - arrow_size_;

    const QRect& area = target_area_;
    // (JUCE's Rectangle<int>: getCentreX = x + w / 2, getRight = x + w, getBottom = y + h)
    float centre_x = static_cast<float>(area.x() + area.width() / 2);
    float centre_y = static_cast<float>(area.y() + area.height() / 2);
    P targets[4] = { { centre_x, static_cast<float>(area.y() + area.height()) },
                     { static_cast<float>(area.x() + area.width()), centre_y },
                     { static_cast<float>(area.x()), centre_y },
                     { centre_x, static_cast<float>(area.y()) } };

    P lines[4][2] = {
      { targets[0].translated(-hw_reduced, hh - arrow_indent), targets[0].translated(hw_reduced, hh - arrow_indent) },
      { targets[1].translated(hw - arrow_indent, -hh_reduced), targets[1].translated(hw - arrow_indent, hh_reduced) },
      { targets[2].translated(-(hw - arrow_indent), -hh_reduced), targets[2].translated(-(hw - arrow_indent), hh_reduced) },
      { targets[3].translated(-hw_reduced, -(hh - arrow_indent)), targets[3].translated(hw_reduced, -(hh - arrow_indent)) }
    };

    // (JUCE's Rectangle<int>::reduced (hw, hh), as floats)
    const QRect& fit = available_area_;
    R centre_point_area = { static_cast<float>(fit.x() + hw), static_cast<float>(fit.y() + hh),
                            static_cast<float>(std::max(0, fit.width() - 2 * hw)),
                            static_cast<float>(std::max(0, fit.height() - 2 * hh)) };
    P target_centre = { centre_x, centre_y };

    float nearest = 1.0e9f;

    for (int i = 0; i < 4; ++i) {
      P start = centre_point_area.constrained(lines[i][0]);
      P end = centre_point_area.constrained(lines[i][1]);

      P centre = nearestPointTo(start, end, target_centre);
      float distance_from_centre = std::hypot(centre.x - targets[i].x, centre.y - targets[i].y);

      if (!rectangleIntersectsLine(centre_point_area, lines[i][0], lines[i][1]))
        distance_from_centre += 1000.0f;

      if (distance_from_centre < nearest) {
        nearest = distance_from_centre;
        target_point_ = QPointF(targets[i].x, targets[i].y);
        new_bounds.moveTo(static_cast<int>(centre.x - static_cast<float>(hw)),
                          static_cast<int>(centre.y - static_cast<float>(hh)));
      }
    }

    // (JUCE's setBounds: resized when the size changes, moved when the position does; done here at once,
    // as JUCE does, and again by Qt's own events when they come)
    QRect old_bounds = geometry();
    setGeometry(new_bounds);
    if (old_bounds.size() != new_bounds.size())
      resized();
    else if (old_bounds.topLeft() != new_bounds.topLeft())
      refreshPath();
  }

  void CallOutBox::refreshPath() {
    update();
    background_ = QImage();
    outline_ = QPainterPath();
    outline_.setFillRule(Qt::WindingFill);

    const float gap = 4.5f;
    LookAndFeelMethods* methods = lookAndFeelMethods();
    // (JUCE's LookAndFeel_V2::getCallOutBoxCornerSize: 9)
    float corner_size = methods ? methods->getCallOutBoxCornerSize(*this) : 9.0f;

    // (the content's bounds in the box's coordinates, JUCE's Rectangle<float>::expanded (gap, gap))
    QRectF body;
    if (content_) {
      float x = static_cast<float>(content_->x()), y = static_cast<float>(content_->y());
      float w = static_cast<float>(content_->width()), h = static_cast<float>(content_->height());
      body = QRectF(x - gap, y - gap, std::max(0.0f, w + gap * 2.0f), std::max(0.0f, h + gap * 2.0f));
    }
    QPointF position = geometry().topLeft();
    QPointF tip(static_cast<float>(target_point_.x()) - static_cast<float>(position.x()),
                static_cast<float>(target_point_.y()) - static_cast<float>(position.y()));
    addBubble(outline_, body, QRectF(0, 0, width(), height()), tip, corner_size, arrow_size_ * 0.7f);
  }

  bool CallOutBox::contains(QObject* object) const {
    if (object->isWidgetType()) {
      QWidget* widget = static_cast<QWidget*>(object);
      return widget == this || isAncestorOf(widget);
    }
    // (the window the box is in: its events go on to the widgets, where it is decided)
    return window()->windowHandle() == object;
  }

  void CallOutBox::enterModalState(bool should_take_keyboard_focus, std::function<void()> on_finished) {
    if (isCurrentlyModal())
      return;
    on_modal_finished_ = std::move(on_finished);
    modalStack().push_back(this);
    CallOutBoxModalFilter::instance().update();
    setVisible(true);

    if (should_take_keyboard_focus) {
      if (on_desktop_)
        activateWindow();
      // (JUCE's grabKeyboardFocus: the box does not want it, so the first thing in it that does)
      QWidget* focus = this;
      for (QWidget* w = nextInFocusChain(); w && w != this; w = w->nextInFocusChain()) {
        if (isAncestorOf(w) && (w->focusPolicy() & Qt::TabFocus) && w->isEnabled() && w->isVisibleTo(this)) {
          focus = w;
          break;
        }
      }
      focus->setFocus(Qt::OtherFocusReason);
    }
  }

  void CallOutBox::exitModalState(int return_value) {
    (void)return_value;
    if (!isCurrentlyModal())
      return;
    auto& stack = modalStack();
    stack.erase(std::remove(stack.begin(), stack.end(), QPointer<CallOutBox>(this)), stack.end());
    CallOutBoxModalFilter::instance().update();
    std::function<void()> finished = std::move(on_modal_finished_);
    on_modal_finished_ = nullptr;
    if (finished)
      finished();
  }

  bool CallOutBox::isCurrentlyModal() const {
    for (const QPointer<CallOutBox>& box : modalStack()) {
      if (box.data() == this)
        return true;
    }
    return false;
  }

  void CallOutBox::inputAttemptAt(QPointF screen_position) {
    attempt_position_ = screen_position;
    attempt_position_set_ = true;
    inputAttemptWhenModal();
    attempt_position_set_ = false;
  }

  void CallOutBox::inputAttemptWhenModal() {
    // (JUCE's getMouseXYRelative() + getBounds().getPosition(): the mouse, as whole pixels, in the parent's
    // coordinates, or the screen's for a box of its own)
    QPointF screen = attempt_position_set_ ? attempt_position_ : QPointF(QCursor::pos());
    QPoint mouse(roundToInt(screen.x()), roundToInt(screen.y()));
    if (!on_desktop_ && parentWidget())
      mouse = parentWidget()->mapFromGlobal(mouse);

    if (dismissal_clicks_always_consumed_ || target_area_.contains(mouse)) {
      // if you click on the area that originally popped-up the callout, you expect it to get rid of the
      // box, but deleting the box here would let the click through: it is dismissed later (JUCE)
      if (creation_time_.elapsed() > 200)
        dismiss();
    }
    else {
      exitModalState(0);
      setVisible(false);
    }
  }

  void CallOutBox::dismiss() {
    // (JUCE's postCommandMessage: later, on the message thread)
    QPointer<CallOutBox> safe(this);
    QMetaObject::invokeMethod(QCoreApplication::instance(), [safe] {
      if (safe) {
        safe->exitModalState(0);
        if (safe)
          safe->setVisible(false);
      }
    }, Qt::QueuedConnection);
  }

  void CallOutBox::keyPressEvent(QKeyEvent* event) {
    if (event->key() == Qt::Key_Escape) {
      event->accept();
      inputAttemptWhenModal();
      return;
    }
    QWidget::keyPressEvent(event);
  }

  void CallOutBox::mousePressEvent(QMouseEvent* event) {
    // (JUCE's hitTest: outside the bubble the box is not there; the press is an input attempt there)
    if (!outline_.contains(event->position())) {
      event->accept();
      inputAttemptAt(event->globalPosition());
      return;
    }
    QWidget::mousePressEvent(event);
  }

  void CallOutBox::timerEvent(QTimerEvent* event) {
    if (event->timerId() != front_timer_) {
      QWidget::timerEvent(event);
      return;
    }
    // (JUCE's timerCallback: toFront (true))
    killTimer(front_timer_);
    front_timer_ = 0;
    raise();
    activateWindow();
  }

} // namespace cowkit::juce
