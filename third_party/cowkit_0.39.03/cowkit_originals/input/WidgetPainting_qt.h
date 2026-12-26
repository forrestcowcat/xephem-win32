/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_originals: Forrest Cowcat's own Qt interface parts. Written for his Qt port of Vital
 * (1.0.6.88); no Vital or JUCE code is used.
 * Needs Qt 6 Widgets (and Qt's private QWidgetPrivate, Qt6::WidgetsPrivate).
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

// (CowKit 0.37.4) Painting one widget of a large tree into an image, many times over, as JUCE's
// Component::paintEntireComponent does: the widget as it is, nothing else touched.
//
// QWidget::render lays the whole window out first, every time: it goes through every widget of the
// window and sends each the move and resize events still waiting for it (hidden widgets keep theirs).
// In an interface of ten thousand widgets that is most of the time a small picture takes, and when a
// resizeEvent paints a picture itself, one render starts the layout of the rest from inside it, those
// start others, and so on.

#include <QWidget>

QT_FORWARD_DECLARE_CLASS(QPainter)

namespace cowkit::originals {

  // Sends widget and everything inside it (not the windows among them) the move and resize events Qt
  // still keeps for them. JUCE has none waiting: it tells a hidden component at once too. Call it for
  // the whole tree when its layout is done, if hidden widgets must know their size.
  void sendPendingGeometry(QWidget* widget);

  // QWidget::render(&painter, QPoint(), QRegion(), flags | IgnoreMask), without the window's layout:
  // only widget itself and what is inside it get their waiting events first (sendPendingGeometry).
  // For an opaque painter (opacity 1); any other goes through QWidget::render.
  void paintWidget(QWidget* widget, QPainter& painter, QWidget::RenderFlags flags = QWidget::DrawChildren);

} // namespace cowkit::originals
