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

#include <cowkit_juce/juce_gui_basics/lookandfeel/LookAndFeel_V4_qt.h>
#include <cowkit_juce/juce_gui_basics/components/ComponentColours_qt.h>
#include <cowkit_juce/juce_gui_basics/components/ComponentFunctions_qt.h>
#include <cowkit_juce/juce_gui_basics/misc/BubbleComponent_qt.h>
#include <cowkit_juce/juce_gui_basics/misc/ColourIds_qt.h>
#include <cowkit_juce/juce_graphics/colour/ColourFunctions_qt.h>
#include <cowkit_juce/juce_graphics/contexts/GraphicsFunctions_qt.h>
#include <cowkit_juce/juce_graphics/fonts/GlyphArrangement_qt.h>
#include <cowkit_juce/juce_graphics/geometry/PathFunctions_qt.h>

#include <QApplication>
#include <QPainter>
#include <QPainterPathStroker>
#include <QWidget>

#include <algorithm>

namespace cowkit::juce {

  namespace {
    // JUCE's LookAndFeel_V4::getDarkColourScheme, in its order
    constexpr QRgb kWindowBackground = 0xff323e44;
    constexpr QRgb kWidgetBackground = 0xff263238;
    constexpr QRgb kMenuBackground = 0xff323e44;
    constexpr QRgb kOutline = 0xff8e989b;
    constexpr QRgb kDefaultText = 0xffffffff;
    constexpr QRgb kDefaultFill = 0xff42a2c8;
    constexpr QRgb kHighlightedText = 0xffffffff;
    constexpr QRgb kHighlightedFill = 0xff181f22;
    constexpr QRgb kMenuText = 0xffffffff;

    constexpr int kResizableWindowBackgroundColourId = 0x1005700;   // (JUCE's ResizableWindow::backgroundColourId)
    constexpr int kDocumentWindowTextColourId = 0x1005701;

    QFont defaultFont(float height) {
      return withHeight(QFont(), height);
    }

    bool hasKeyboardFocusOrChild(const QWidget& widget) {
      QWidget* focus = QApplication::focusWidget();
      return focus != nullptr && (focus == &widget || widget.isAncestorOf(focus));
    }
  }

  LookAndFeel_V4::LookAndFeel_V4() {
    const QColor transparent(0, 0, 0, 0);
    setColour(TextButton::buttonColourId, QColor::fromRgba(kWidgetBackground));
    setColour(TextButton::buttonOnColourId, QColor::fromRgba(kHighlightedFill));
    setColour(TextButton::textColourOnId, QColor::fromRgba(kHighlightedText));
    setColour(TextButton::textColourOffId, QColor::fromRgba(kDefaultText));

    setColour(ToggleButton::textColourId, QColor::fromRgba(kDefaultText));
    setColour(ToggleButton::tickColourId, QColor::fromRgba(kDefaultText));
    setColour(ToggleButton::tickDisabledColourId, withAlpha(QColor::fromRgba(kDefaultText), 0.5f));

    setColour(TextEditor::backgroundColourId, QColor::fromRgba(kWidgetBackground));
    setColour(TextEditor::textColourId, QColor::fromRgba(kDefaultText));
    setColour(TextEditor::highlightColourId, withAlpha(QColor::fromRgba(kDefaultFill), 0.4f));
    setColour(TextEditor::highlightedTextColourId, QColor::fromRgba(kHighlightedText));
    setColour(TextEditor::outlineColourId, QColor::fromRgba(kOutline));
    setColour(TextEditor::focusedOutlineColourId, QColor::fromRgba(kOutline));
    setColour(TextEditor::shadowColourId, transparent);

    setColour(Label::backgroundColourId, transparent);
    setColour(Label::textColourId, QColor::fromRgba(kDefaultText));
    setColour(Label::outlineColourId, transparent);
    setColour(Label::textWhenEditingColourId, QColor::fromRgba(kDefaultText));

    setColour(PopupMenu::backgroundColourId, QColor::fromRgba(kMenuBackground));
    setColour(PopupMenu::textColourId, QColor::fromRgba(kMenuText));
    setColour(PopupMenu::headerTextColourId, QColor::fromRgba(kMenuText));
    setColour(PopupMenu::highlightedTextColourId, QColor::fromRgba(kHighlightedText));
    setColour(PopupMenu::highlightedBackgroundColourId, QColor::fromRgba(kHighlightedFill));

    setColour(ComboBox::buttonColourId, QColor::fromRgba(kOutline));
    setColour(ComboBox::outlineColourId, QColor::fromRgba(kOutline));
    setColour(ComboBox::textColourId, QColor::fromRgba(kDefaultText));
    setColour(ComboBox::backgroundColourId, QColor::fromRgba(kWidgetBackground));
    setColour(ComboBox::arrowColourId, QColor::fromRgba(kDefaultText));
    setColour(ComboBox::focusedOutlineColourId, QColor::fromRgba(kOutline));

    setColour(ListBox::backgroundColourId, QColor::fromRgba(kWidgetBackground));
    setColour(ListBox::outlineColourId, QColor::fromRgba(kOutline));
    setColour(ListBox::textColourId, QColor::fromRgba(kDefaultText));

    setColour(kResizableWindowBackgroundColourId, QColor::fromRgba(kWindowBackground));
    setColour(kDocumentWindowTextColourId, QColor::fromRgba(kDefaultText));

    setColour(BubbleComponent::backgroundColourId, QColor::fromRgba(kWidgetBackground));
    setColour(BubbleComponent::outlineColourId, QColor::fromRgba(kOutline));
  }

  LookAndFeel_V4::~LookAndFeel_V4() = default;

  LookAndFeel_V4& LookAndFeel_V4::forDrawing() {
    static LookAndFeel_V4 instance;
    return instance;
  }

  // ---- ToggleButton ----

  void LookAndFeel_V4::drawToggleButton(QPainter& g, ToggleButton& button, bool should_draw_button_as_highlighted,
                                        bool should_draw_button_as_down) {
    float font_size = std::min(15.0f, static_cast<float>(button.height()) * 0.75f);
    float tick_width = font_size * 1.1f;

    drawTickBox(g, button, 4.0f, (static_cast<float>(button.height()) - tick_width) * 0.5f, tick_width, tick_width,
                button.getToggleState(), button.isEnabled(), should_draw_button_as_highlighted,
                should_draw_button_as_down);

    g.save();
    g.setPen(cowkit::juce::findColour(&button, ToggleButton::textColourId));
    if (!button.isEnabled())
      g.setOpacity(0.5);
    QRect text_area(roundToInt(tick_width) + 10, 0, button.width() - roundToInt(tick_width) - 10 - 2, button.height());
    drawFittedText(g, defaultFont(font_size), button.getButtonText(), text_area, Qt::AlignLeft | Qt::AlignVCenter, 10);
    g.restore();
  }

  void LookAndFeel_V4::drawTickBox(QPainter& g, QWidget& component, float x, float y, float w, float h, bool ticked,
                                   bool is_enabled, bool should_draw_button_as_highlighted,
                                   bool should_draw_button_as_down) {
    (void)is_enabled;
    (void)should_draw_button_as_highlighted;
    (void)should_draw_button_as_down;
    QRectF tick_bounds(x, y, w, h);
    drawRoundedRectangle(g, tick_bounds, 4.0f, 1.0f, cowkit::juce::findColour(&component, ToggleButton::tickDisabledColourId));

    if (ticked) {
      QPainterPath tick = getTickShape(0.75f);
      // (JUCE: tickBounds.reduced (4, 5), the shape stretched into it)
      QRectF tick_area(x + 4.0f, y + 5.0f, std::max(0.0f, w - 8.0f), std::max(0.0f, h - 10.0f));
      QTransform transform = getTransformToScaleToFit(tick, tick_area, false);
      fillPath(g, transform.map(tick), cowkit::juce::findColour(&component, ToggleButton::tickColourId));
    }
  }

  void LookAndFeel_V4::changeToggleButtonWidthToFitText(ToggleButton& button) {
    float font_size = std::min(15.0f, static_cast<float>(button.height()) * 0.75f);
    float tick_width = font_size * 1.1f;
    QFont font = defaultFont(font_size);
    button.resize(getStringWidth(font, button.getButtonText()) + roundToInt(tick_width) + 14, button.height());
  }

  QPainterPath LookAndFeel_V4::getTickShape(float height) {
    // CowKit's own tick (not JUCE's path data): a short stroke down to the right and a long one up, as a
    // filled outline, height high
    QPainterPath line;
    line.moveTo(0.08, 0.55);
    line.lineTo(0.38, 0.88);
    line.lineTo(0.95, 0.12);
    QPainterPathStroker stroker;
    stroker.setWidth(0.16);
    stroker.setJoinStyle(Qt::MiterJoin);
    stroker.setCapStyle(Qt::FlatCap);
    QPainterPath tick = stroker.createStroke(line).simplified();
    // (the outline put into a square height high, its proportions kept)
    QRectF bounds = tick.boundingRect();
    float side = static_cast<float>(std::max(bounds.width(), bounds.height()));
    QTransform fit;
    fit.scale(height / side, height / side);
    fit.translate(-bounds.x(), -bounds.y());
    return fit.map(tick);
  }

  // ---- TextButton ----

  void LookAndFeel_V4::drawButtonBackground(QPainter& g, Button& button, const QColor& background_colour,
                                            bool should_draw_button_as_highlighted, bool should_draw_button_as_down) {
    const float corner_size = 6.0f;
    QRectF bounds = reduced(QRectF(0, 0, button.width(), button.height()), 0.5f);

    QColor base_colour = withMultipliedAlpha(
        withMultipliedSaturation(background_colour, hasKeyboardFocusOrChild(button) ? 1.3f : 0.9f),
        button.isEnabled() ? 1.0f : 0.5f);

    if (should_draw_button_as_down || should_draw_button_as_highlighted)
      base_colour = contrasting(base_colour, should_draw_button_as_down ? 0.2f : 0.05f);

    fillRoundedRectangle(g, bounds, corner_size, base_colour);
    drawRoundedRectangle(g, bounds, corner_size, 1.0f, cowkit::juce::findColour(&button, ComboBox::outlineColourId));
  }

  void LookAndFeel_V4::drawButtonText(QPainter& g, TextButton& button, bool should_draw_button_as_highlighted,
                                      bool should_draw_button_as_down) {
    (void)should_draw_button_as_highlighted;
    (void)should_draw_button_as_down;
    QFont font = getTextButtonFont(button, button.height());
    QColor colour = cowkit::juce::findColour(&button, button.getToggleState() ? TextButton::textColourOnId : TextButton::textColourOffId);
    colour = withMultipliedAlpha(colour, button.isEnabled() ? 1.0f : 0.5f);

    // (JUCE's LookAndFeel_V2::drawButtonText; a button here is never connected on a side)
    const int y_indent = std::min(4, roundToInt(static_cast<float>(button.height()) * 0.3f));
    const int corner_size = std::min(button.height(), button.width()) / 2;
    const int font_height = roundToInt(getHeight(font) * 0.6f);
    const int left_indent = std::min(font_height, 2 + corner_size / 2);
    const int right_indent = std::min(font_height, 2 + corner_size / 2);
    const int text_width = button.width() - left_indent - right_indent;

    if (text_width > 0) {
      g.save();
      g.setPen(colour);
      drawFittedText(g, font, button.getButtonText(),
                     QRect(left_indent, y_indent, text_width, button.height() - y_indent * 2), Qt::AlignCenter, 2);
      g.restore();
    }
  }

  QFont LookAndFeel_V4::getTextButtonFont(TextButton& button, int button_height) {
    (void)button;
    return defaultFont(std::min(16.0f, static_cast<float>(button_height) * 0.6f));
  }

  int LookAndFeel_V4::getTextButtonWidthToFitText(TextButton& button, int button_height) {
    return getStringWidth(getTextButtonFont(button, button_height), button.getButtonText()) + button_height;
  }

  // ---- ComboBox ----

  void LookAndFeel_V4::drawComboBox(QPainter& g, int width, int height, bool is_button_down, int button_x,
                                    int button_y, int button_w, int button_h, ComboBox& box) {
    (void)is_button_down;
    (void)button_x;
    (void)button_y;
    (void)button_w;
    (void)button_h;
    // (JUCE: no rounding inside a ChoicePropertyComponent, which CowKit does not have)
    const float corner_size = 3.0f;
    QRectF box_bounds(0, 0, width, height);

    fillRoundedRectangle(g, box_bounds, corner_size, cowkit::juce::findColour(&box, ComboBox::backgroundColourId));
    drawRoundedRectangle(g, reduced(box_bounds, 0.5f), corner_size, 1.0f, cowkit::juce::findColour(&box, ComboBox::outlineColourId));

    QRect arrow_zone(width - 30, 0, 20, height);
    QPainterPath path;
    float centre_y = static_cast<float>(arrow_zone.y() + arrow_zone.height() / 2);
    float centre_x = static_cast<float>(arrow_zone.x() + arrow_zone.width() / 2);
    path.moveTo(static_cast<float>(arrow_zone.x()) + 3.0f, centre_y - 2.0f);
    path.lineTo(centre_x, centre_y + 3.0f);
    path.lineTo(static_cast<float>(arrow_zone.x() + arrow_zone.width()) - 3.0f, centre_y - 2.0f);

    QColor arrow = withAlpha(cowkit::juce::findColour(&box, ComboBox::arrowColourId), box.isEnabled() ? 0.9f : 0.2f);
    strokePath(g, path, 2.0f, arrow);
  }

  QFont LookAndFeel_V4::getComboBoxFont(ComboBox& box) {
    return defaultFont(std::min(16.0f, static_cast<float>(box.height()) * 0.85f));
  }

  void LookAndFeel_V4::positionComboBoxText(ComboBox& box, Label& label) {
    setBounds(&label, QRect(1, 1, box.width() - 30, box.height() - 2));
    label.setFont(getComboBoxFont(box));
  }

  // ---- Label (JUCE's LookAndFeel_V2, which V4 keeps) ----

  QFont LookAndFeel_V4::getLabelFont(Label& label) {
    return label.getFont();
  }

  void LookAndFeel_V4::drawLabel(QPainter& g, Label& label) {
    fillAll(g, cowkit::juce::findColour(&label, Label::backgroundColourId));

    float alpha = label.isEnabled() ? 1.0f : 0.5f;
    if (!label.isBeingEdited()) {
      QFont font = getLabelFont(label);
      QMargins border = getLabelBorderSize(label);
      QRect text_area = QRect(0, 0, label.width(), label.height()).marginsRemoved(border);
      g.save();
      g.setPen(withMultipliedAlpha(cowkit::juce::findColour(&label, Label::textColourId), alpha));
      int lines = std::max(1, static_cast<int>(static_cast<float>(text_area.height()) / getHeight(font)));
      drawFittedText(g, font, label.getText(), text_area, label.getJustificationType(), lines,
                     label.getMinimumHorizontalScale());
      g.restore();
    }
    drawRect(g, QRectF(0, 0, label.width(), label.height()), 1.0f,
             withMultipliedAlpha(cowkit::juce::findColour(&label, Label::outlineColourId), alpha));
  }

  QMargins LookAndFeel_V4::getLabelBorderSize(Label& label) {
    return label.getBorderSize();
  }

} // namespace cowkit::juce
