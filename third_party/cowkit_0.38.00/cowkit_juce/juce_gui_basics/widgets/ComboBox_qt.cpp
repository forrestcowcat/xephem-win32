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

#include <cowkit_juce/juce_gui_basics/widgets/ComboBox_qt.h>
#include <cowkit_juce/juce_gui_basics/lookandfeel/LookAndFeel_V4_qt.h>
#include <cowkit_juce/juce_gui_basics/lookandfeel/LookAndFeel_qt.h>
#include <cowkit_juce/juce_gui_basics/components/ComponentColours_qt.h>
#include <cowkit_juce/juce_gui_basics/components/ComponentFunctions_qt.h>
#include <cowkit_juce/juce_gui_basics/misc/ColourIds_qt.h>

#include <QAbstractItemView>
#include <QKeyEvent>
#include <QPainter>
#include <QPointer>
#include <QTimer>
#include <QWheelEvent>

namespace cowkit::juce {

  namespace {
    constexpr int kIdRole = Qt::UserRole + 1;
  }

  ComboBox::ComboBox(const QString& component_name) {
    setObjectName(component_name);
    startWithEmptyBounds(this);
    setFocusPolicy(Qt::StrongFocus);
    connect(this, qOverload<int>(&QComboBox::activated), this, [this](int index) { itemActivated(index); });
    lookAndFeelChanged();
  }

  ComboBox::~ComboBox() = default;

  ComboBox::LookAndFeelMethods& ComboBox::getComboBoxLookAndFeel() {
    if (auto* methods = dynamic_cast<LookAndFeelMethods*>(&getLookAndFeel(this)))
      return *methods;
    return LookAndFeel_V4::forDrawing();
  }

  void ComboBox::addItem(const QString& new_item_text, int new_item_id) {
    if (new_item_text.isEmpty() || new_item_id == 0)
      return;
    setting_index_ = true;
    QComboBox::addItem(new_item_text, new_item_id);
    setItemData(count() - 1, new_item_id, kIdRole);
    showItemOfId(last_current_id_);
    setting_index_ = false;
  }

  void ComboBox::addSeparator() {
    setting_index_ = true;
    insertSeparator(count());
    setting_index_ = false;
  }

  void ComboBox::clear(NotificationType notification) {
    setting_index_ = true;
    QComboBox::clear();
    setting_index_ = false;
    // (JUCE: setSelectedItemIndex (-1) -- the id of no item, 0)
    setSelectedId(0, notification);
  }

  int ComboBox::getNumItems() const {
    int number = 0;
    for (int i = 0; i < count(); ++i) {
      if (itemData(i, kIdRole).isValid())
        ++number;
    }
    return number;
  }

  QString ComboBox::getItemText(int index) const {
    int number = 0;
    for (int i = 0; i < count(); ++i) {
      if (itemData(i, kIdRole).isValid() && number++ == index)
        return itemText(i);
    }
    return QString();
  }

  int ComboBox::getItemId(int index) const {
    int number = 0;
    for (int i = 0; i < count(); ++i) {
      if (itemData(i, kIdRole).isValid() && number++ == index)
        return itemData(i, kIdRole).toInt();
    }
    return 0;
  }

  int ComboBox::indexOfItemId(int item_id) const {
    int number = 0;
    for (int i = 0; i < count(); ++i) {
      if (!itemData(i, kIdRole).isValid())
        continue;
      if (itemData(i, kIdRole).toInt() == item_id)
        return number;
      ++number;
    }
    return -1;
  }

  int ComboBox::getSelectedId() const {
    int index = findData(current_id_, kIdRole);
    if (current_id_ != 0 && index >= 0 && itemText(index) == getText())
      return current_id_;
    return 0;
  }

  QString ComboBox::getText() const {
    return label_->getText();
  }

  void ComboBox::setSelectedId(int new_item_id, NotificationType notification) {
    int index = new_item_id != 0 ? findData(new_item_id, kIdRole) : -1;
    QString new_item_text = index >= 0 ? itemText(index) : QString();

    if (last_current_id_ != new_item_id || label_->getText() != new_item_text) {
      label_->setText(new_item_text, dontSendNotification);
      last_current_id_ = new_item_id;
      current_id_ = new_item_id;
      showItemOfId(new_item_id);
      update();
      sendChange(notification);
    }
  }

  void ComboBox::setText(const QString& new_text, NotificationType notification) {
    for (int i = 0; i < count(); ++i) {
      QVariant id = itemData(i, kIdRole);
      if (id.isValid() && id.toInt() != 0 && itemText(i) == new_text) {
        setSelectedId(id.toInt(), notification);
        return;
      }
    }

    last_current_id_ = 0;
    current_id_ = 0;
    showItemOfId(0);
    update();

    if (label_->getText() != new_text) {
      label_->setText(new_text, dontSendNotification);
      sendChange(notification);
    }
  }

  void ComboBox::showItemOfId(int item_id) {
    // (Qt's current index: only for its list to start at the item shown)
    setting_index_ = true;
    setCurrentIndex(item_id != 0 ? findData(item_id, kIdRole) : -1);
    setting_index_ = false;
  }

  void ComboBox::itemActivated(int index) {
    QVariant id = itemData(index, kIdRole);
    if (id.isValid() && id.toInt() != 0)
      setSelectedId(id.toInt(), sendNotificationAsync);
    else
      showItemOfId(last_current_id_);
  }

  void ComboBox::sendChange(NotificationType notification) {
    if (notification == dontSendNotification)
      return;
    if (notification == sendNotificationSync) {
      update_pending_ = false;
      handleAsyncUpdate();
      return;
    }
    if (update_pending_)
      return;
    update_pending_ = true;
    QPointer<ComboBox> self(this);
    QTimer::singleShot(0, this, [self]() {
      if (self && self->update_pending_) {
        self->update_pending_ = false;
        self->handleAsyncUpdate();
      }
    });
  }

  void ComboBox::handleAsyncUpdate() {
    if (onChange)
      onChange();
  }

  void ComboBox::lookAndFeelChanged() {
    update();
    if (label_ == nullptr) {
      label_ = std::make_unique<Label>();
      // (JUCE: the box listens to its label's mouse; here the clicks go through the label to Qt's box)
      label_->setAttribute(Qt::WA_TransparentForMouseEvents);
      addAndMakeVisible(this, label_.get());
    }
    setColour(label_.get(), Label::backgroundColourId, QColor(0, 0, 0, 0));
    setColour(label_.get(), Label::textColourId, findColour(this, ComboBox::textColourId));
    setColour(label_.get(), TextEditor::textColourId, findColour(this, ComboBox::textColourId));
    setColour(label_.get(), TextEditor::backgroundColourId, QColor(0, 0, 0, 0));
    setColour(label_.get(), TextEditor::highlightColourId, findColour(this, TextEditor::highlightColourId));
    setColour(label_.get(), TextEditor::outlineColourId, QColor(0, 0, 0, 0));
    resized();
  }

  void ComboBox::resized() {
    if (height() > 0 && width() > 0)
      getComboBoxLookAndFeel().positionComboBoxText(*this, *label_);
  }

  void ComboBox::resizeEvent(QResizeEvent* event) {
    QComboBox::resizeEvent(event);
    resized();
  }

  bool ComboBox::event(QEvent* event) {
    if (isColourChangeEvent(event) || event->type() == lookAndFeelChangedEvent()) {
      bool result = QComboBox::event(event);
      lookAndFeelChanged();
      return result;
    }
    return QComboBox::event(event);
  }

  void ComboBox::paintEvent(QPaintEvent* event) {
    (void)event;
    QPainter g(this);
    int label_right = label_->geometry().x() + label_->geometry().width();
    getComboBoxLookAndFeel().drawComboBox(g, width(), height(), is_button_down_, label_right, 0,
                                          width() - label_right, height(), *this);
  }

  void ComboBox::wheelEvent(QWheelEvent* event) {
    event->ignore();
  }

  void ComboBox::keyPressEvent(QKeyEvent* event) {
    // (JUCE's keyPressed: up / left one item back, down / right one on, among the items with ids; return
    // and space show the list)
    int key = event->key();
    if (key == Qt::Key_Up || key == Qt::Key_Left || key == Qt::Key_Down || key == Qt::Key_Right) {
      int delta = (key == Qt::Key_Up || key == Qt::Key_Left) ? -1 : 1;
      int index = current_id_ != 0 ? indexOfItemId(current_id_) : -1;   // (JUCE's getSelectedItemIndex)
      int new_index = index + delta;
      if (index < 0 && delta < 0)
        new_index = -1;
      if (new_index >= 0 && new_index < getNumItems())
        setSelectedId(getItemId(new_index), sendNotificationAsync);
      event->accept();
      return;
    }
    if (key == Qt::Key_Return || key == Qt::Key_Enter || key == Qt::Key_Space) {
      showPopup();
      event->accept();
      return;
    }
    event->ignore();
  }

  void ComboBox::showPopup() {
    // (JUCE's PopupMenu is drawn by the box's look-and-feel, in its colours)
    LookAndFeel& look_and_feel = getLookAndFeel(this);
    QPalette menu_palette = view()->palette();
    QColor background = look_and_feel.findColour(PopupMenu::backgroundColourId);
    QColor text = look_and_feel.findColour(PopupMenu::textColourId);
    menu_palette.setColor(QPalette::Base, background);
    menu_palette.setColor(QPalette::Window, background);
    menu_palette.setColor(QPalette::Text, text);
    menu_palette.setColor(QPalette::WindowText, text);
    menu_palette.setColor(QPalette::Highlight, look_and_feel.findColour(PopupMenu::highlightedBackgroundColourId));
    menu_palette.setColor(QPalette::HighlightedText, look_and_feel.findColour(PopupMenu::highlightedTextColourId));
    view()->setPalette(menu_palette);
    showItemOfId(last_current_id_);
    is_button_down_ = true;
    update();
    QComboBox::showPopup();
  }

  void ComboBox::hidePopup() {
    QComboBox::hidePopup();
    is_button_down_ = false;
    update();
  }

} // namespace cowkit::juce
