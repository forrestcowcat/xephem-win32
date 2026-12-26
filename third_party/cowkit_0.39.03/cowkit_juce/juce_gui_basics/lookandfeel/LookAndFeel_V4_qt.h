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

// JUCE's LookAndFeel_V4 (CowKit 0.36.0), the part CowKit's widgets draw with: TextButton, ToggleButton (and its
// tick box), ComboBox, Label -- JUCE's drawing, sizes and fonts, and the colours of its dark scheme (the one
// JUCE's default look-and-feel uses) under the IDs of those widgets, of ListBox, PopupMenu, TextEditor,
// BubbleComponent and the window background. A program's own look-and-feel derives from it as it did from
// JUCE's (Vital's DefaultLookAndFeel), and gives a window the JUCE default would have drawn one of these.
//
// Not the default here: CowKit's getDefaultLookAndFeel stays the plain LookAndFeel (colours only), as it
// always was -- making this the default would change every program's colours. Label and ComboBox, which every
// JUCE look-and-feel draws, fall back on forDrawing() (a LookAndFeel_V4 CowKit keeps) when the look-and-feel
// that applies does not draw them; TextButton and ToggleButton keep drawing nothing then (0.12.0, 0.33.0).
//
// Fonts: JUCE's Font(height) -- the default sans-serif face at that JUCE height (withHeight).
// Different from JUCE: the tick (JUCE draws its own path data, getTickShape; here a tick of CowKit's own, two
// strokes made into one filled shape, scaled into the same box); buttons are never "connected" on a side
// (CowKit's Button has no setConnectedEdges), so the background is always the whole rounded rectangle.
// NOT PORTED YET: everything else V4 draws (sliders, scroll bars, menus, windows, alerts, ...).

#include <cowkit_juce/juce_gui_basics/lookandfeel/LookAndFeel_qt.h>
#include <cowkit_juce/juce_gui_basics/buttons/Button_qt.h>
#include <cowkit_juce/juce_gui_basics/widgets/ComboBox_qt.h>
#include <cowkit_juce/juce_gui_basics/widgets/Label_qt.h>

#include <QPainterPath>

namespace cowkit::juce {

  class LookAndFeel_V4 : public LookAndFeel,
                         public ToggleButton::LookAndFeelMethods,
                         public TextButton::LookAndFeelMethods,
                         public ComboBox::LookAndFeelMethods,
                         public Label::LookAndFeelMethods {
    public:
      LookAndFeel_V4();
      ~LookAndFeel_V4() override;

      // ToggleButton
      void drawToggleButton(QPainter& g, ToggleButton& button, bool should_draw_button_as_highlighted,
                            bool should_draw_button_as_down) override;
      void drawTickBox(QPainter& g, QWidget& component, float x, float y, float w, float h, bool ticked,
                       bool is_enabled, bool should_draw_button_as_highlighted,
                       bool should_draw_button_as_down) override;
      void changeToggleButtonWidthToFitText(ToggleButton& button) override;

      // TextButton
      void drawButtonBackground(QPainter& g, Button& button, const QColor& background_colour,
                                bool should_draw_button_as_highlighted, bool should_draw_button_as_down) override;
      void drawButtonText(QPainter& g, TextButton& button, bool should_draw_button_as_highlighted,
                          bool should_draw_button_as_down) override;
      QFont getTextButtonFont(TextButton& button, int button_height) override;
      int getTextButtonWidthToFitText(TextButton& button, int button_height) override;

      // ComboBox
      void drawComboBox(QPainter& g, int width, int height, bool is_button_down, int button_x, int button_y,
                        int button_w, int button_h, ComboBox& box) override;
      QFont getComboBoxFont(ComboBox& box) override;
      void positionComboBoxText(ComboBox& box, Label& label) override;

      // Label
      void drawLabel(QPainter& g, Label& label) override;
      QFont getLabelFont(Label& label) override;
      QMargins getLabelBorderSize(Label& label) override;

      // (JUCE's LookAndFeel_V2::getTickShape: here CowKit's own tick, the given height high)
      QPainterPath getTickShape(float height);

      // (CowKit) the LookAndFeel_V4 Label and ComboBox draw with when their own look-and-feel does not
      static LookAndFeel_V4& forDrawing();
  };

} // namespace cowkit::juce
