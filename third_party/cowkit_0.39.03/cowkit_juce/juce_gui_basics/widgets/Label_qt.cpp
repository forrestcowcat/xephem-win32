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

#include <cowkit_juce/juce_gui_basics/widgets/Label_qt.h>
#include <cowkit_juce/juce_gui_basics/lookandfeel/LookAndFeel_V4_qt.h>
#include <cowkit_juce/juce_gui_basics/lookandfeel/LookAndFeel_qt.h>
#include <cowkit_juce/juce_gui_basics/components/ComponentFunctions_qt.h>
#include <cowkit_juce/juce_graphics/fonts/GlyphArrangement_qt.h>

#include <QEvent>
#include <QPainter>

#include <algorithm>

namespace cowkit::juce {

  Label::Label(const QString& component_name, const QString& label_text) : text_(label_text) {
    setObjectName(component_name);
    // (JUCE: Font (15.0f), the default sans-serif typeface)
    font_ = withHeight(QFont(), 15.0f);
    startWithEmptyBounds(this);
  }

  Label::~Label() {
    if (owner_)
      owner_->removeEventFilter(this);
  }

  Label::LookAndFeelMethods& Label::getLabelLookAndFeel() {
    if (auto* methods = dynamic_cast<LookAndFeelMethods*>(&getLookAndFeel(this)))
      return *methods;
    return LookAndFeel_V4::forDrawing();
  }

  void Label::setText(const QString& new_text, NotificationType notification) {
    if (text_ == new_text)
      return;
    text_ = new_text;
    update();
    if (owner_)
      componentMovedOrResized(*owner_);
    if (notification != dontSendNotification && onTextChange)
      onTextChange();
  }

  void Label::setFont(const QFont& new_font) {
    if (font_ == new_font)
      return;
    font_ = new_font;
    update();
  }

  void Label::setJustificationType(Qt::Alignment justification) {
    if (justification_ == justification)
      return;
    justification_ = justification;
    update();
  }

  void Label::setBorderSize(const QMargins& new_border) {
    if (border_ == new_border)
      return;
    border_ = new_border;
    update();
  }

  void Label::setMinimumHorizontalScale(float new_scale) {
    if (minimum_horizontal_scale_ == new_scale)
      return;
    minimum_horizontal_scale_ = new_scale;
    update();
  }

  void Label::attachToComponent(QWidget* owner, bool on_left) {
    if (owner_)
      owner_->removeEventFilter(this);

    owner_ = owner;
    left_of_owner_ = on_left;

    if (owner_) {
      // (0.37.4: into the owner's parent first, then shown. JUCE shows it first, which there is only a flag;
      // a Qt widget shown while it has no parent opens a window of its own on the screen.)
      owner_->installEventFilter(this);
      componentParentHierarchyChanged(*owner_);
      setVisibleAsOwner(!owner_->isHidden());
      componentMovedOrResized(*owner_);
    }
  }

  void Label::componentMovedOrResized(QWidget& component) {
    LookAndFeelMethods& look_and_feel = getLabelLookAndFeel();
    QFont font = look_and_feel.getLabelFont(*this);
    QMargins border = look_and_feel.getLabelBorderSize(*this);
    QRect owner_bounds = component.geometry();

    if (left_of_owner_) {
      int width = std::min(roundToInt(getStringWidthFloat(font, text_) + 0.5f) + border.left() + border.right(),
                           owner_bounds.x());
      setBounds(this, QRect(owner_bounds.x() - width, owner_bounds.y(), width, owner_bounds.height()));
    }
    else {
      int height = border.top() + border.bottom() + 6 + roundToInt(getHeight(font) + 0.5f);
      setBounds(this, QRect(owner_bounds.x(), owner_bounds.y() - height, owner_bounds.width(), height));
    }
  }

  void Label::componentParentHierarchyChanged(QWidget& component) {
    if (QWidget* parent = component.parentWidget()) {
      if (parentWidget() != parent)
        addChildComponent(parent, this);
    }
  }

  // (0.37.4) Never shown while it has no parent; shown when the owner gets one (ParentChange).
  void Label::setVisibleAsOwner(bool visible) {
    if (!visible || parentWidget() != nullptr)
      setVisible(visible);
  }

  bool Label::eventFilter(QObject* watched, QEvent* event) {
    if (watched == owner_.data()) {
      switch (event->type()) {
        case QEvent::Move:
        case QEvent::Resize:
          componentMovedOrResized(*owner_);
          break;
        case QEvent::ShowToParent:
          setVisibleAsOwner(true);
          break;
        case QEvent::HideToParent:
          setVisible(false);
          break;
        case QEvent::ParentChange:
          componentParentHierarchyChanged(*owner_);
          componentMovedOrResized(*owner_);
          setVisibleAsOwner(!owner_->isHidden());
          break;
        default:
          break;
      }
    }
    return QWidget::eventFilter(watched, event);
  }

  bool Label::event(QEvent* event) {
    if (event->type() == lookAndFeelChangedEvent())
      update();
    // (JUCE: a label takes the clicks on it -- the editing it starts is not here -- and does not pass them on)
    if (event->type() == QEvent::MouseButtonPress || event->type() == QEvent::MouseButtonRelease ||
        event->type() == QEvent::MouseButtonDblClick) {
      QWidget::event(event);
      event->accept();
      return true;
    }
    return QWidget::event(event);
  }

  void Label::paintEvent(QPaintEvent* event) {
    (void)event;
    QPainter g(this);
    getLabelLookAndFeel().drawLabel(g, *this);
  }

} // namespace cowkit::juce
