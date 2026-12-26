/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_originals: Forrest Cowcat's own Qt interface parts (Cowcat Blue, the Glass theme, the
 * performance display, the HDR switch), first written for his Qt port of Consed, where they
 * were the port's own code (Consed has nothing of them); no Consed code is used.
 * cowkit_originals needs Qt 6 (Widgets; the HDR window: Qt 6.7 or later).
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
// CowKit 0.3.0: moved from the Consed Qt port (29.2.5.60), where it was the
// port's own code.  The comments still tell of Consed, where it was first
// used: its "CONSED_..." variables, "Consed / QtPort" settings and
// "consed:" log lines are UiSettings' (UiSettings_qt.h) with Consed's
// configuration; with another program's they carry its names.
// rhiPerfOverlay_qt.h -- Qt port only (29.2.5.06), RHI builds (CONSED_RHI_QT).
//
// The performance display in the top right corner of a drawing area that
// draws with the GPU (Assembly View, the trace window's traces), as games
// show it: the graphics API, the frames per second, the "1% low" (the
// frame rate of the slowest 1% of the frames of the last 10 seconds) and
// the GPU's load.  The window is then drawn every frame (as a game), so
// the numbers are those of the GPU drawing it.
//
// PerfOverlayQt: one per drawing area; frame() at each frame; the text as
// an image (QPainter, small, made again twice a second), which the GPU
// draws over the area (rhiDrawingArea_qt.cpp).  Two looks:
//  - the corner (Assembly View, the traces): four lines on a dark
//    see-through plate in the top right corner (two, or one, when the area
//    is too low for four: a trace);
//  - placed (Aligned Reads, the user's choice: the empty place right of
//    CONSENSUS, above the names): two lines in a given font and color (the
//    bases' font, white), right aligned, the last one on a given baseline
//    (CONSENSUS's), nothing behind them.
// GpuLoadQt: the GPU's load, measured by a background thread once a second:
//  - Windows: the "GPU Engine" performance counters (as Task Manager's GPU
//    graphs): the 3D engines' utilization of all processes, of the busiest
//    GPU;
//  - Linux: /sys/class/drm/card*/device/gpu_busy_percent (AMD's driver);
//  - otherwise "n/a".
// CONSED_RHI_OVERLAY=off: no display (and no drawing every frame).
// [patched] Qt port (29.2.5.22): its triangle (the user's design): a right
// triangle in the display's top right corner, its legs a base's width
// (rhiCornerSwitch_qt.h has its look).  Shown (purple): a click hides the
// display -- it shrinks into a circle that closes toward the mouse, a ring
// of light at its edge -- leaving the triangle (yellow); a click shows it
// again (the circle opens from the mouse).  A double click floats it
// (PerfFloatWindowQt; the triangle left in the area gray).  The narrowing
// arrow only while it is shown.
#ifndef COWKIT_ORIGINALS_RHI_PERF_OVERLAY_QT_H
#define COWKIT_ORIGINALS_RHI_PERF_OVERLAY_QT_H   // CowKit 0.3.0: was RHIPERFOVERLAY_QT_H

#include <QElapsedTimer>
#include <QColor>
#include <QFont>
#include <QImage>
#include <QRect>
#include <QSize>
#include <QString>
#include <deque>

namespace cowkit::originals {

class GpuLoadQt {
public:
   // the load in percent, or -1 (not known); starts the thread on first use
   static int nPercent();
};


class PerfOverlayQt {
public:
   PerfOverlayQt();
   static bool bEnabled();   // not CONSED_RHI_OVERLAY=off
   // [patched] Qt port (29.2.5.40): the height an area needs for the corner
   // display's lines (nLines: 1, 2 or 4) in font (as setAreaSize decides)
   static int nCornerAreaHeight( const QFont& font, int nLines );

   void setApiName( const QString& soApi ) { soApi_ = soApi; }
   // [patched] Qt port (29.2.5.11): HDR on / off (rhiHdr_qt.h), after the API
   void setHdr( bool bHdr );
   // CowKit 0.37.35.55.04 (requested by Forrest Cowcat), from Nestopia Qt 1.540.101 (Qt 6 + Direct3D 9: "HDR 直接不编"):
   // a program built without HDR: nothing after the API, and setHdr does nothing
   void setNoHdr();
   // (29.2.5.07) the corner's font: the window's (the bases' font; the user's
   // choice); CowKit 0.37.35.55.04, from Nestopia Qt: a new font makes the display again at once
   void setCornerFont( const QFont& font );
   // [patched] Qt port (29.2.5.13): the corner's colors (the window's own):
   // the API / HDR line, FPS and 1% low, the GPU load
   void setCornerColors( const QColor& colorApi, const QColor& colorFps, const QColor& colorGpu );
   // the area's size: a low area (a trace) gets two lines or one
   void setAreaSize( const QSize& size );
   // placed: where (in the area), the last line's baseline and its leftmost
   // x (the lines above may use all of rect), font, color
   // [patched] Qt port (29.2.5.10): colorLastLine: the last line's (FPS, 1% low)
   // own color (Aligned Reads: green like CONSENSUS when scrolled down);
   // invalid: color
   void setPlacement( const QRect& rect, int nBaselineY, int nLastLineLeft,
                      const QFont& font, const QColor& color,
                      const QColor& colorLastLine = QColor() );
   bool bPlaced() const { return bPlaced_; }
   const QRect& rectPlacement() const { return rectPlacement_; }
   // [patched] Qt port (29.2.5.15): the placed display (Aligned Reads) can be
   // narrowed from three columns to two (the user's design): with the mouse
   // at its left edge a see-through arrow (the read names' arrow, in their
   // yellow, half transparent) shows; a click narrows it (the arrow points
   // right) or widens it again (it points left).  Narrow: the API column
   // goes; with HDR on, "HDR on" stays in its place; with HDR off, the API
   // takes the place of "HDR off".  The right two columns (four items) do not
   // move.  Each change is animated (a slide, a fade, a glow and a light
   // passing over the text).
   // the place where the arrow shows (in the area; the mouse there: hover)
   bool bArrowSpotContains( const QPoint& pointInArea ) const;
   // [patched] Qt port (29.2.5.17): the corner display (the trace window: two
   // lines, three columns) narrows and widens the same way; where its image
   // is in the area (RhiDrawingAreaQt, each frame), for the mouse
   void setCornerImageOrigin( const QPoint& point ) { pointCornerImage_ = point; }
   // the mouse is (not) at that place; true if that changed
   bool bSetHover( bool bHover );
   // the arrow was clicked: narrow / widen
   void toggleNarrow();
   // a frame is being drawn now
   void frame();
   // CowKit 0.37.35.55.04 (requested by Forrest Cowcat), from Nestopia Qt 1.540.67: the FPS shown, from the frame
   // times (ns) of the last second before nNow: the intervals between them over the time they span, rounded (a
   // count of the frames themselves showed 61 at 60.1 frames a second: 61 frames make 60 intervals)
   static int nFramesPerSecond( const std::deque<qint64>& aFrameTimes, qint64 nNow );
   // CowKit 0.37.35.55.04, from Nestopia Qt (the tests): what the display says now (the lines, \n between them)
   const QString& soText() const { return soText_; }
   // the display: made again twice a second (bChanged: since the last call)
   const QImage& image( bool& bChanged );

   // [patched] Qt port (29.2.5.22): shown, hidden (the triangle only),
   // floating (in its own window: the area shows the triangle only)
   enum ModeQt { modeShown_qt, modeHidden_qt, modeFloating_qt };
   ModeQt mode() const { return eMode_; }
   // pointInArea: where the click was (the circle opens / closes there;
   // x = INT_MIN: at the triangle)
   void setMode( ModeQt eMode, const QPoint& pointInArea );
   // CowKit 0.37.35.55.04, from Nestopia Qt: at once, no animation (the saved mode, at the start)
   void setModeNow( ModeQt eMode );
   bool bAnimatingMode() const { return nModeAnimationStart_ >= 0; }
   // the triangle and the display (when shown), in the area
   bool bTriangleContains( const QPoint& pointInArea ) const;
   bool bDisplayContains( const QPoint& pointInArea ) const;
   // the mouse is (not) on the triangle; true if that changed
   bool bSetTriangleHover( bool bHover );
   // CowKit 0.37.35.55.04 (requested by Forrest Cowcat), from Nestopia Qt 1.540.54: how much the triangle shows,
   // 0..1 (the program shows it when the mouse comes near: RhiUiQt::bSwitchesAlways); true if that changed.
   // pointTriangleCorner: its right angle in the area (the image's top right); pointTriangle: a point inside it
   // (the tests click it)
   bool bSetTriangleReveal( double dReveal );
   QPoint pointTriangleCorner() const;
   QPoint pointTriangle() const;
   // CowKit 0.37.35.55.04, from Nestopia Qt: narrowed or not (toggleNarrow)
   bool bNarrow() const { return bNarrow_; }
   // the display without its triangle and as if shown (the floating window's)
   const QImage& imageContent() const { return imageContent_; }
   // [patched] Qt port (29.2.5.22): the floating window (PerfFloatWindowQt):
   // the display as wide as it is now (two or three columns), with the
   // arrow's room on its left; the arrow's spot in that picture (its left
   // edge): there the mouse shows the arrow (bSetHover), a click narrows /
   // widens it (toggleNarrow), as in the area
   QImage imageFloat() const;
   bool bFloatArrowSpotContains( const QPoint& pointInFloatImage ) const;
   bool bAnimatingNarrow() const { return nAnimationStart_ >= 0; }
   // made again (the shadows setting changed)
   void remake() { makeImage(); }

private:
   void makeImage();   // [patched] Qt port (29.2.5.22): makeContentImage, then the triangle
   void makeContentImage();
   void addTriangle();
   QPoint pointImageInArea() const;
   int nTriangleLeg() const;
   void makePlacedImage( int nFps, const QString& soLow, int nGpu );
   double dNarrowness() const;   // [patched] Qt port (29.2.5.15): 0 wide .. 1 narrow, animated
   // [patched] Qt port (29.2.5.17): the corner's two lines as a grid
   // (29.2.5.20) bFourLines: Assembly View's four lines: two columns (the
   // API alone in the left one)
   void makeCornerGridImage( bool bFourLines, const QFont& font, const QString& soFps, const QString& soLowItem,
                             const QString& soGpu );

   QString soApi_;
   QString soHdr_ = QStringLiteral( "HDR off" );   // [patched] Qt port (29.2.5.11)
   QElapsedTimer timer_;
   std::deque<qint64> aFrameTimes_;   // ns, the last 10 seconds
   qint64 nLastImageTime_ = -1;
   QImage image_;
   bool bImageChanged_ = false;
   QSize sizeArea_;
   QFont fontCorner_;
   // [patched] Qt port (29.2.5.13) (as before: a yellow, a green, an orange)
   QColor colorCornerApi_ = QColor( 255, 220, 0 );
   QColor colorCornerFps_ = QColor( 0, 255, 120 );
   QColor colorCornerGpu_ = QColor( 255, 140, 60 );
   bool bCornerFontSet_ = false;
   bool bPlaced_ = false;
   QRect rectPlacement_;
   int nBaselineY_ = 0;
   int nLastLineLeft_ = 0;
   QFont fontPlaced_;
   QColor colorPlaced_;
   // [patched] Qt port (29.2.5.15): narrow / wide, its animation, the arrow
   bool bNarrow_ = false;
   bool bHover_ = false;
   qint64 nAnimationStart_ = -1;   // ns (timer_); -1: not animating
   QRect rectArrowSpot_;           // in the image (29.2.5.17; was in the area); empty: no arrow
   QPoint pointCornerImage_;       // (29.2.5.17) the corner image's top left in the area
   QColor colorPlacedLastLine_;   // [patched] Qt port (29.2.5.10)
   // [patched] Qt port (29.2.5.22): the triangle
   ModeQt eMode_ = modeShown_qt;
   ModeQt eModeFrom_ = modeShown_qt;
   qint64 nModeAnimationStart_ = -1;   // ns (timer_); -1: not animating
   QPoint pointModeCenter_;            // in the image
   bool bTriangleHover_ = false;
   double dTriangleReveal_ = 1.0;   // CowKit 0.37.35.55.04: 0..1
   bool bNoHdr_ = false;            // CowKit 0.37.35.55.04
   QString soText_;                 // CowKit 0.37.35.55.04
   QImage imageContent_;
   QRect rectFloatCrop_;        // in the image
   QRect rectFloatArrowSpot_;   // in imageFloat()
};

}   // namespace cowkit::originals

#endif
