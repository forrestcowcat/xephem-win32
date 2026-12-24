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

// JUCE's Label (CowKit 0.36.0): a widget that shows one text, drawn by the look-and-feel (drawLabel, with the
// font getLabelFont gives and the border getLabelBorderSize gives -- JUCE's LookAndFeel_V2: the label's own
// font, 15 high, and border 1, 5, 1, 5), in its colours (backgroundColourId, textColourId, outlineColourId;
// JUCE's numbers). A look-and-feel that draws labels derives from Label::LookAndFeelMethods; when the one that
// applies does not, the label draws as LookAndFeel_V4 (JUCE's default: every JUCE look-and-feel has them).
//
// attachToComponent(owner, on_left): JUCE's -- the label puts itself into the owner's parent (and again when
// the owner goes to another parent), follows the owner's own visibility (setVisible: Qt's ShowToParent /
// HideToParent, not the parents' showing), and sits to the owner's left (as wide as the text and the border,
// at most the owner's x; as high as the owner) or above it (border + 6 + the font's height), and moves when
// the owner moves or changes size, or when the text changes. (Qt sends a hidden widget's move and resize
// events only when it is shown; CowKit's setBounds sends them at once -- JUCE's setBounds.) When the owner is
// deleted the label is no longer attached.
//
// setText(text, notification): when the text changes, the label moves to the owner it is attached to, and
// onTextChange is called at once when a notification is asked for (JUCE's callChangeListeners).
// NOT PORTED YET: editing (setEditable, the text editor JUCE shows in a label), Label::Listener, the text as a
// Value, setTooltip.

#include <cowkit_juce/juce_events/messages/Basics_qt.h>

#include <QFont>
#include <QMargins>
#include <QPointer>
#include <QString>
#include <QWidget>

#include <functional>

QT_FORWARD_DECLARE_CLASS(QPainter)

namespace cowkit::juce {

  class Label : public QWidget {
    public:
      enum ColourIds {
        backgroundColourId = 0x1000280,
        textColourId = 0x1000281,
        outlineColourId = 0x1000282,
        backgroundWhenEditingColourId = 0x1000283,
        textWhenEditingColourId = 0x1000284,
        outlineWhenEditingColourId = 0x1000285
      };

      struct LookAndFeelMethods {
        virtual ~LookAndFeelMethods() = default;
        virtual void drawLabel(QPainter& g, Label& label) = 0;
        virtual QFont getLabelFont(Label& label) = 0;
        // (JUCE's BorderSize<int>: QMargins with left, top, right, bottom)
        virtual QMargins getLabelBorderSize(Label& label) = 0;
      };

      explicit Label(const QString& component_name = QString(), const QString& label_text = QString());
      ~Label() override;

      void setText(const QString& new_text, NotificationType notification);
      QString getText() const { return text_; }

      void setFont(const QFont& new_font);
      QFont getFont() const { return font_; }

      void setJustificationType(Qt::Alignment justification);
      Qt::Alignment getJustificationType() const noexcept { return justification_; }

      void setBorderSize(const QMargins& new_border);
      QMargins getBorderSize() const noexcept { return border_; }

      void setMinimumHorizontalScale(float new_scale);
      float getMinimumHorizontalScale() const noexcept { return minimum_horizontal_scale_; }

      void attachToComponent(QWidget* owner, bool on_left);
      QWidget* getAttachedComponent() const { return owner_.data(); }
      bool isAttachedOnLeft() const noexcept { return left_of_owner_; }

      bool isBeingEdited() const noexcept { return false; }

      std::function<void()> onTextChange;

      // the look-and-feel's methods for this label (LookAndFeel_V4's when the one that applies has none)
      LookAndFeelMethods& getLabelLookAndFeel();

    protected:
      void paintEvent(QPaintEvent* event) override;
      bool eventFilter(QObject* watched, QEvent* event) override;
      bool event(QEvent* event) override;

    private:
      void componentMovedOrResized(QWidget& component);
      void componentParentHierarchyChanged(QWidget& component);
      void setVisibleAsOwner(bool visible);

      QString text_;
      QFont font_;
      Qt::Alignment justification_ = Qt::AlignVCenter | Qt::AlignLeft;
      QMargins border_ { 5, 1, 5, 1 };
      float minimum_horizontal_scale_ = 0.0f;
      QPointer<QWidget> owner_;
      bool left_of_owner_ = false;
  };

} // namespace cowkit::juce
