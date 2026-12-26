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

#include <cowkit_juce/juce_gui_basics/buttons/Button_qt.h>

#include <QFont>
#include <QString>

namespace cowkit::juce {
  // JUCE's HyperlinkButton (0.18.0): a Button that shows its text in the textColourId colour (darker
  // 0.4 under the mouse, 1.3 while down; 40% alpha when disabled) and opens its URL when clicked. The
  // font is JUCE's Font (14, underlined) until setFont; with resizeToMatchComponentHeight its height is
  // 70% of the button's. A pointing-hand cursor; the tooltip is the URL without its parameters.
  // JUCE's URL is a string here: well formed when the part before '?' is not empty (JUCE's
  // isWellFormed); opened as JUCE's launchInDefaultBrowser does ("mailto:" in front of an address with
  // an @ and no ':'). NOT PORTED YET: JUCE re-encodes the parameters after '?' when it opens the URL
  // (opened here as given); drawing the underline (CowKit's drawText draws no underline -- Vital gives
  // its only HyperlinkButton a font without one).
  class HyperlinkButton : public Button {
    public:
      enum ColourIds {
        textColourId = 0x1001f00
      };

      HyperlinkButton(const QString& link_text, const QString& link_url, QWidget* parent = nullptr);
      HyperlinkButton();
      ~HyperlinkButton() override;

      void setFont(const QFont& new_font, bool resize_to_match_component_height,
                   Qt::Alignment justification_type = Qt::AlignHCenter);
      void setURL(const QString& new_url);
      const QString& getURL() const noexcept { return url_; }
      void changeWidthToFitText();
      void setJustificationType(Qt::Alignment justification);
      Qt::Alignment getJustificationType() const noexcept { return justification_; }

      // JUCE's URL::isWellFormed and toString(false), for the URL here
      bool isURLWellFormed() const;
      QString getURLWithoutParameters() const;
      QFont getFontToUse() const;

    protected:
      void clicked() override;
      void paintButton(QPainter& g, bool should_draw_button_as_highlighted, bool should_draw_button_as_down) override;

    private:
      QString url_;
      QFont font_;
      bool resize_font_ = true;
      Qt::Alignment justification_ = Qt::AlignHCenter | Qt::AlignVCenter;
  };
} // namespace cowkit::juce
