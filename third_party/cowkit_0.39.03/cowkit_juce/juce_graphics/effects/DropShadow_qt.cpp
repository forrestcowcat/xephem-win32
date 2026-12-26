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

#include <cowkit_juce/juce_graphics/effects/DropShadow_qt.h>
#include <cowkit_juce/juce_graphics/contexts/GraphicsFunctions_qt.h>

#include <QImage>
#include <QPainter>
#include <QPainterPath>

#include <cmath>

namespace cowkit::juce {

  namespace {
    // one line (num values, delta apart): each the rounded average of itself and its neighbours
    void blurDataTriplets(uchar* d, int num, int delta) {
      quint32 last = d[0];
      d[0] = static_cast<uchar>((d[0] + d[delta] + 1) / 3);
      d += delta;
      num -= 2;
      do {
        quint32 new_last = d[0];
        d[0] = static_cast<uchar>((last + d[0] + d[delta] + 1) / 3);
        d += delta;
        last = new_last;
      } while (--num > 0);
      d[0] = static_cast<uchar>((last + d[0] + 1) / 3);
    }
  }

  void blurSingleChannelImage(QImage& image, int repetitions) {
    const int width = image.width(), height = image.height();
    if (width <= 2 || height <= 2)
      return;
    const qsizetype line_stride = image.bytesPerLine();
    uchar* data = image.bits();
    for (int y = 0; y < height; ++y)
      for (int i = repetitions; --i >= 0;)
        blurDataTriplets(data + line_stride * y, width, 1);
    for (int x = 0; x < width; ++x)
      for (int i = repetitions; --i >= 0;)
        blurDataTriplets(data + x, height, static_cast<int>(line_stride));
  }

  void DropShadow::drawForPath(QPainter& g, const QPainterPath& path) const {
    // JUCE's getSmallestIntegerContainer of the path's bounds, moved by the offset, widened by
    // radius + 1, cut to the clip (also widened)
    QRectF bounds = path.controlPointRect();
    int left = static_cast<int>(std::floor(bounds.left())), top = static_cast<int>(std::floor(bounds.top()));
    int right = static_cast<int>(std::ceil(bounds.right())), bottom = static_cast<int>(std::ceil(bounds.bottom()));
    QRect area(QPoint(left, top) + offset, QPoint(right, bottom) + offset - QPoint(1, 1));
    area.adjust(-(radius + 1), -(radius + 1), radius + 1, radius + 1);

    QRect clip;
    if (g.hasClipping())
      clip = g.clipBoundingRect().toAlignedRect();
    else if (g.device())
      clip = g.worldTransform().inverted().mapRect(QRect(0, 0, g.device()->width(), g.device()->height()));
    if (!clip.isNull())
      area &= clip.adjusted(-(radius + 1), -(radius + 1), radius + 1, radius + 1);

    if (area.width() <= 2 || area.height() <= 2)
      return;

    QImage mask(area.size(), QImage::Format_Alpha8);
    mask.fill(0);
    {
      QPainter m(&mask);
      m.translate(offset.x() - area.x(), offset.y() - area.y());
      fillPath(m, path, QColor(Qt::white));
    }
    blurSingleChannelImage(mask, 2 * radius);

    // the colour through the mask (JUCE's drawImageAt with the alpha channel filled with the colour)
    QImage tinted(area.size(), QImage::Format_ARGB32_Premultiplied);
    tinted.fill(colour);
    {
      QPainter t(&tinted);
      t.setCompositionMode(QPainter::CompositionMode_DestinationIn);
      t.drawImage(0, 0, mask);
    }
    g.drawImage(area.topLeft(), tinted);
  }

} // namespace cowkit::juce
