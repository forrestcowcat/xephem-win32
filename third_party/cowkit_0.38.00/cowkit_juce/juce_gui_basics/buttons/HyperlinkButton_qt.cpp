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

#include <cowkit_juce/juce_gui_basics/buttons/HyperlinkButton_qt.h>
#include <cowkit_juce/juce_graphics/colour/ColourFunctions_qt.h>
#include <cowkit_juce/juce_graphics/fonts/GlyphArrangement_qt.h>
#include <cowkit_juce/juce_gui_basics/components/ComponentColours_qt.h>

#include <QDesktopServices>
#include <QPainter>
#include <QUrl>

namespace cowkit::juce {
  namespace {
    // JUCE's Font (14.0f, Font::underlined): ascent + descent 14, underlined
    QFont defaultHyperlinkFont() {
      QFont font = withHeight(QFont(), 14.0f);
      font.setUnderline(true);
      return font;
    }
  }

  HyperlinkButton::HyperlinkButton(const QString& link_text, const QString& link_url, QWidget* parent) :
      Button(link_text, parent), url_(link_url), font_(defaultHyperlinkFont()) {
    setCursor(Qt::PointingHandCursor);
    setToolTip(getURLWithoutParameters());
  }

  HyperlinkButton::HyperlinkButton() : Button(QString()), font_(defaultHyperlinkFont()) {
    setCursor(Qt::PointingHandCursor);
  }

  HyperlinkButton::~HyperlinkButton() = default;

  void HyperlinkButton::setFont(const QFont& new_font, bool resize_to_match_component_height,
                                Qt::Alignment justification_type) {
    font_ = new_font;
    resize_font_ = resize_to_match_component_height;
    justification_ = justification_type;
    update();
  }

  void HyperlinkButton::setURL(const QString& new_url) {
    url_ = new_url;
    setToolTip(getURLWithoutParameters());
  }

  bool HyperlinkButton::isURLWellFormed() const {
    return !getURLWithoutParameters().isEmpty();
  }

  QString HyperlinkButton::getURLWithoutParameters() const {
    qsizetype question = url_.indexOf(QLatin1Char('?'));
    return question >= 0 ? url_.left(question) : url_;
  }

  QFont HyperlinkButton::getFontToUse() const {
    if (resize_font_)
      return withHeight(font_, static_cast<float>(height()) * 0.7f);
    return font_;
  }

  void HyperlinkButton::changeWidthToFitText() {
    resize(getStringWidth(getFontToUse(), getButtonText()) + 6, height());
  }

  void HyperlinkButton::setJustificationType(Qt::Alignment justification) {
    if (justification_ != justification) {
      justification_ = justification;
      update();
    }
  }

  void HyperlinkButton::clicked() {
    if (!isURLWellFormed())
      return;
    // (URL::launchInDefaultBrowser)
    QString url = url_;
    if (url.contains(QLatin1Char('@')) && !url.contains(QLatin1Char(':')))
      url = QStringLiteral("mailto:") + url;
    QDesktopServices::openUrl(QUrl(url));
  }

  void HyperlinkButton::paintButton(QPainter& g, bool should_draw_button_as_highlighted, bool should_draw_button_as_down) {
    QColor text_colour = findColour(this, textColourId);
    QColor colour;
    if (isEnabled())
      colour = should_draw_button_as_highlighted ? darker(text_colour, should_draw_button_as_down ? 1.3f : 0.4f) : text_colour;
    else
      colour = withMultipliedAlpha(text_colour, 0.4f);

    // (getLocalBounds().reduced (1, 0); the justification's horizontal flags, centred vertically)
    g.setPen(colour);
    QRectF area(1.0, 0.0, std::max(0, width() - 2), height());
    drawText(g, getFontToUse(), getButtonText(), area,
             (justification_ & Qt::AlignHorizontal_Mask) | Qt::AlignVCenter, true);
  }
} // namespace cowkit::juce
