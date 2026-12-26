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

// JUCE's ComboBox (CowKit 0.36.0) on Qt's QComboBox: Qt's list pops up and takes the choice (JUCE's PopupMenu,
// which CowKit does not have); the box is drawn as JUCE's -- the look-and-feel's drawComboBox, and the text
// in a Label child placed by its positionComboBoxText with its getComboBoxFont (LookAndFeel_V4's: the box less
// 30 at the right, at most 16 high) -- and keeps JUCE's items and text:
//   addItem(text, id)   an item with a non-zero id and a non-empty text (others are not added, as JUCE);
//   addSeparator        a line in the list;
//   setSelectedId       the item's text in the box (none: an empty text); setText(text) selects the first
//                       item with the text, else shows the text with no item selected (id 0);
//   getSelectedId       the id of the item whose text is shown, else 0; getText the text shown;
//   clear               no items and an empty text;
//   onChange            when the selection or the text changes and a notification is asked for, called later
//                       (JUCE's async update; several changes before it: one call), or at once with
//                       sendNotificationSync. A choice in the list: setSelectedId with a notification;
//                       choosing the item already shown changes nothing. The arrow keys move the selection
//                       as JUCE's nudge (with a notification).
// The wheel is not taken (JUCE's ComboBox: setScrollWheelEnabled false by default -- Qt's QComboBox changes
// its item on the wheel); it goes on to the box's parent.
// Colours: JUCE's IDs and numbers; the text is the label's, which takes ComboBox::textColourId whenever the
// box's colours or look-and-feel change (JUCE's lookAndFeelChanged / colourChanged). Qt's list takes the
// PopupMenu colours of the box's look-and-feel (JUCE's PopupMenu is drawn by it).
// A look-and-feel that draws boxes derives from ComboBox::LookAndFeelMethods; when the one that applies does
// not, the box draws as LookAndFeel_V4 (JUCE's default).
// NOT PORTED YET: an editable text, setTextWhenNothingSelected / setTextWhenNoChoicesAvailable (and the
// look-and-feel's drawComboBoxTextWhenNothingSelected), sub-menus, disabled and ticked items, the Listener
// class, the selection as a Value, JUCE's own menu drawing (Qt's list instead).

#include <cowkit_juce/juce_events/messages/Basics_qt.h>
#include <cowkit_juce/juce_gui_basics/widgets/Label_qt.h>

#include <QComboBox>
#include <QFont>
#include <QString>

#include <functional>
#include <memory>

QT_FORWARD_DECLARE_CLASS(QPainter)

namespace cowkit::juce {

  class ComboBox : public QComboBox {
    public:
      enum ColourIds {
        backgroundColourId = 0x1000b00,
        textColourId = 0x1000a00,
        outlineColourId = 0x1000c00,
        buttonColourId = 0x1000d00,
        arrowColourId = 0x1000e00,
        focusedOutlineColourId = 0x1000f00
      };

      struct LookAndFeelMethods {
        virtual ~LookAndFeelMethods() = default;
        virtual void drawComboBox(QPainter& g, int width, int height, bool is_button_down, int button_x,
                                  int button_y, int button_w, int button_h, ComboBox& box) = 0;
        virtual QFont getComboBoxFont(ComboBox& box) = 0;
        virtual void positionComboBoxText(ComboBox& box, Label& label) = 0;
      };

      explicit ComboBox(const QString& component_name = QString());
      ~ComboBox() override;

      void addItem(const QString& new_item_text, int new_item_id);
      void addSeparator();
      void clear(NotificationType notification = sendNotificationAsync);

      int getNumItems() const;
      QString getItemText(int index) const;
      int getItemId(int index) const;
      int indexOfItemId(int item_id) const;

      int getSelectedId() const;
      void setSelectedId(int new_item_id, NotificationType notification = sendNotificationAsync);
      QString getText() const;
      void setText(const QString& new_text, NotificationType notification = sendNotificationAsync);

      std::function<void()> onChange;

      // JUCE's virtual resized: the look-and-feel places the text (positionComboBoxText) when the box has a size
      virtual void resized();
      // the look-and-feel's methods for this box (LookAndFeel_V4's when the one that applies has none)
      LookAndFeelMethods& getComboBoxLookAndFeel();

      void showPopup() override;
      void hidePopup() override;

    protected:
      void paintEvent(QPaintEvent* event) override;
      void resizeEvent(QResizeEvent* event) override;
      void wheelEvent(QWheelEvent* event) override;
      void keyPressEvent(QKeyEvent* event) override;
      bool event(QEvent* event) override;

    private:
      void lookAndFeelChanged();
      void sendChange(NotificationType notification);
      void handleAsyncUpdate();
      void showItemOfId(int item_id);
      void itemActivated(int index);

      std::unique_ptr<Label> label_;
      int current_id_ = 0;
      int last_current_id_ = 0;
      bool is_button_down_ = false;
      bool update_pending_ = false;
      bool setting_index_ = false;
  };

} // namespace cowkit::juce
