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

#include <cowkit_juce/juce_graphics/colour/ColourFunctions_qt.h>
#include <cowkit_juce/juce_events/messages/Basics_qt.h>

#include <algorithm>
#include <cmath>

namespace cowkit::juce {

  QColor overlaidWith(const QColor& dest, const QColor& src) {
    QRgb d = dest.rgba();
    QRgb s = src.rgba();
    int dest_alpha = qAlpha(d);
    if (dest_alpha <= 0)
      return QColor::fromRgba(s);

    int inverse_src_alpha = 0xff - qAlpha(s);
    int result_alpha = 0xff - (((0xff - dest_alpha) * inverse_src_alpha) >> 8);
    if (result_alpha <= 0)
      return QColor::fromRgba(d);

    // how much of dest shows through, out of 256 (negative differences shift as JUCE's do)
    int dest_amount = (inverse_src_alpha * dest_alpha) / result_alpha;
    auto blend = [dest_amount](int dest_channel, int src_channel) {
      return (src_channel + (((dest_channel - src_channel) * dest_amount) >> 8)) & 0xff;
    };
    return QColor::fromRgba(qRgba(blend(qRed(d), qRed(s)), blend(qGreen(d), qGreen(s)),
                                  blend(qBlue(d), qBlue(s)), result_alpha));
  }

  namespace {
    // JUCE's PixelARGB::premultiply / unpremultiply on one channel.
    quint32 premultiplied(quint32 channel, quint32 alpha) {
      if (alpha >= 0xff)
        return channel;
      if (alpha == 0)
        return 0;
      return ((channel * alpha + 0x7f) >> 8) & 0xff;
    }

    quint32 unpremultiplied(quint32 channel, quint32 alpha) {
      if (alpha >= 0xff)
        return channel;
      if (alpha == 0)
        return 0;
      return std::min<quint32>(0xffu, (channel * 0xffu) / alpha);
    }

    // The two channels in each half of a packed pixel moved amount / 256 of the way, with the
    // unsigned arithmetic of JUCE's PixelARGB::tween (a negative step wraps and is masked off).
    quint32 tweenedPair(quint32 dest, quint32 src, quint32 amount) {
      dest += ((src - dest) * amount) >> 8;
      return dest & 0x00ff00ffu;
    }
  }

  QColor interpolatedWith(const QColor& colour, const QColor& other, float proportion_of_other) {
    if (proportion_of_other <= 0)
      return colour;
    if (proportion_of_other >= 1.0f)
      return other;

    QRgb c1 = colour.rgba();
    QRgb c2 = other.rgba();
    quint32 a1 = qAlpha(c1), a2 = qAlpha(c2);
    // premultiplied, packed as JUCE packs ARGB: the even bytes are blue and red, the odd ones
    // green and alpha
    quint32 even1 = premultiplied(qBlue(c1), a1) | (premultiplied(qRed(c1), a1) << 16);
    quint32 odd1 = premultiplied(qGreen(c1), a1) | (a1 << 16);
    quint32 even2 = premultiplied(qBlue(c2), a2) | (premultiplied(qRed(c2), a2) << 16);
    quint32 odd2 = premultiplied(qGreen(c2), a2) | (a2 << 16);

    quint32 amount = static_cast<quint32>(roundToInt(proportion_of_other * 255.0f));
    quint32 even = tweenedPair(even1, even2, amount);
    quint32 odd = tweenedPair(odd1, odd2, amount);

    quint32 alpha = (odd >> 16) & 0xff;
    return QColor::fromRgba(qRgba(static_cast<int>(unpremultiplied((even >> 16) & 0xff, alpha)),
                                  static_cast<int>(unpremultiplied(odd & 0xff, alpha)),
                                  static_cast<int>(unpremultiplied(even & 0xff, alpha)),
                                  static_cast<int>(alpha)));
  }

  QColor withMultipliedAlpha(const QColor& colour, float alpha_multiplier) {
    QRgb c = colour.rgba();
    int alpha = std::min(0xff, roundToInt(alpha_multiplier * qAlpha(c)));
    return QColor::fromRgba(qRgba(qRed(c), qGreen(c), qBlue(c), alpha));
  }

  QColor withAlpha(const QColor& colour, float new_alpha) {
    QRgb c = colour.rgba();
    // (JUCE's floatToUInt8)
    int alpha = new_alpha <= 0.0f ? 0 : (new_alpha >= 1.0f ? 255 : roundToInt(new_alpha * 255.0f));
    return QColor::fromRgba(qRgba(qRed(c), qGreen(c), qBlue(c), alpha));
  }

  QColor darker(const QColor& colour, float amount) {
    QRgb c = colour.rgba();
    amount = 1.0f / (1.0f + amount);
    auto scaled = [amount](int channel) { return static_cast<int>(amount * channel) & 0xff; };
    return QColor::fromRgba(qRgba(scaled(qRed(c)), scaled(qGreen(c)), scaled(qBlue(c)), qAlpha(c)));
  }

  QColor brighter(const QColor& colour, float amount) {
    QRgb c = colour.rgba();
    amount = 1.0f / (1.0f + amount);
    auto scaled = [amount](int channel) { return static_cast<int>(255 - (amount * (255 - channel))) & 0xff; };
    return QColor::fromRgba(qRgba(scaled(qRed(c)), scaled(qGreen(c)), scaled(qBlue(c)), qAlpha(c)));
  }

  // JUCE's HSB: from 8-bit RGB (hue and saturation only when the colour is not black or grey) and back
  namespace {
    struct Hsb {
      float hue = 0.0f, saturation = 0.0f, brightness = 0.0f;
    };

    Hsb toHsb(QRgb c) {
      Hsb hsb;
      int r = qRed(c), g = qGreen(c), b = qBlue(c);
      int hi = std::max(r, std::max(g, b));
      int lo = std::min(r, std::min(g, b));
      if (hi > 0) {
        hsb.saturation = static_cast<float>(hi - lo) / static_cast<float>(hi);
        if (hsb.saturation > 0.0f) {
          float inv_diff = 1.0f / static_cast<float>(hi - lo);
          float red = static_cast<float>(hi - r) * inv_diff;
          float green = static_cast<float>(hi - g) * inv_diff;
          float blue = static_cast<float>(hi - b) * inv_diff;
          float hue;
          if (r == hi)
            hue = blue - green;
          else if (g == hi)
            hue = 2.0f + red - blue;
          else
            hue = 4.0f + green - red;
          hue *= 1.0f / 6.0f;
          if (hue < 0.0f)
            hue += 1.0f;
          hsb.hue = hue;
        }
        hsb.brightness = static_cast<float>(hi) / 255.0f;
      }
      return hsb;
    }

    QRgb fromHsb(float h, float s, float v, int alpha) {
      v = std::clamp(v * 255.0f, 0.0f, 255.0f);
      int int_v = roundToInt(v) & 0xff;
      if (s <= 0)
        return qRgba(int_v, int_v, int_v, alpha);

      s = std::min(1.0f, s);
      h = ((h - std::floor(h)) * 360.0f) / 60.0f;
      float f = h - std::floor(h);
      int x = roundToInt(v * (1.0f - s)) & 0xff;
      auto rising = [&]() { return roundToInt(v * (1.0f - (s * (1.0f - f)))) & 0xff; };
      auto falling = [&]() { return roundToInt(v * (1.0f - s * f)) & 0xff; };

      if (h < 1.0f) return qRgba(int_v, rising(), x, alpha);
      if (h < 2.0f) return qRgba(falling(), int_v, x, alpha);
      if (h < 3.0f) return qRgba(x, int_v, rising(), alpha);
      if (h < 4.0f) return qRgba(x, falling(), int_v, alpha);
      if (h < 5.0f) return qRgba(rising(), x, int_v, alpha);
      return qRgba(int_v, x, falling(), alpha);
    }
  }

  float getBrightness(const QColor& colour) {
    return toHsb(colour.rgba()).brightness;
  }

  QColor withSaturation(const QColor& colour, float new_saturation) {
    QRgb c = colour.rgba();
    Hsb hsb = toHsb(c);
    return QColor::fromRgba(fromHsb(hsb.hue, new_saturation, hsb.brightness, qAlpha(c)));
  }

  QColor withMultipliedSaturation(const QColor& colour, float amount) {
    QRgb c = colour.rgba();
    Hsb hsb = toHsb(c);
    return QColor::fromRgba(fromHsb(hsb.hue, std::min(1.0f, hsb.saturation * amount), hsb.brightness, qAlpha(c)));
  }

  float getPerceivedBrightness(const QColor& colour) {
    QRgb c = colour.rgba();
    float r = static_cast<float>(qRed(c)) / 255.0f;
    float g = static_cast<float>(qGreen(c)) / 255.0f;
    float b = static_cast<float>(qBlue(c)) / 255.0f;
    return std::sqrt(0.241f * (r * r) + 0.691f * (g * g) + 0.068f * (b * b));   // (JUCE: the squares first)
  }

  QColor contrasting(const QColor& colour, float amount) {
    QColor target = getPerceivedBrightness(colour) >= 0.5f ? QColor::fromRgba(0xff000000) : QColor::fromRgba(0xffffffff);
    return overlaidWith(colour, withAlpha(target, amount));
  }

} // namespace cowkit::juce
