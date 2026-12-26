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
// rhiCornerSwitch_qt.h -- Qt port only (29.2.5.22), RHI builds (CONSED_RHI_QT).
//
// The little things on a drawing area that draws with the GPU (the user's
// design, 2026-10-29):
//  - the HDR switch: two right triangles, as the corners that hold a photo
//    in an album, in the area's bottom left and top right corners (they
//    stay there when the area scrolls).  Green: HDR on; gray: off.  A
//    click turns HDR on / off for that area; without HDR (Windows' "Use
//    HDR" off, another graphics API, another system) a click shows why, in
//    a small glass panel at the mouse (HdrNoticeQt), not a dialog;
//  - the performance display's triangle (rhiPerfOverlay_qt.h), in its top
//    right corner: purple: shown; a click hides it (only the triangle
//    stays, yellow), again shows it; a double click floats it in a small
//    window of its own (PerfFloatWindowQt; its triangle green, the one in
//    the area gray), a double click on that docks it again; a right click
//    on any of these triangles (or on the display) opens a menu.
// RhiUiQt: what they share: the triangles' look (paintCorner), the shadows
// setting, the menu's look.
#ifndef COWKIT_ORIGINALS_RHI_CORNER_SWITCH_QT_H
#define COWKIT_ORIGINALS_RHI_CORNER_SWITCH_QT_H   // CowKit 0.3.0: was RHICORNERSWITCH_QT_H

#include <QColor>
#include <QImage>
#include <QPoint>
#include <QPointer>
#include <QString>
#include <QWidget>
#include <QElapsedTimer>
#include <functional>

QT_FORWARD_DECLARE_CLASS(QMenu)
QT_FORWARD_DECLARE_CLASS(QTimer)
QT_FORWARD_DECLARE_CLASS(QPainter)
QT_FORWARD_DECLARE_CLASS(QRectF)

namespace cowkit::originals {

class RhiUiQt {
public:
   // the triangles' look.  The image is the triangle with its shadow, the
   // right angle at the image's top right (bTopRight) or bottom left corner,
   // the shadow toward the image's middle (over the picture, as a photo
   // corner's).  nLeg: the triangle's legs; dHover 0..1 (lighter); dSweep:
   // the light passing over it (0..1; < 0: none).
   static QImage cornerImage( int nLeg, bool bTopRight, const QColor& color, double dHover,
                              double dSweep, bool bShadow );
   // the room the shadow takes beyond the legs
   static int nShadowPad( int nLeg );
   // the colors
   static QColor colorHdrOn() { return QColor( 50, 190, 90 ); }
   static QColor colorHdrOff();   // the window gray of the system's palette
   static QColor colorPerfShown() { return QColor( 160, 32, 240 ); }   // X11's purple
   static QColor colorPerfHidden() { return QColor( 255, 220, 0 ); }
   static QColor colorPerfFloating() { return QColor( 50, 190, 90 ); }
   // the performance display's triangle: see-through as its arrow (150 / 255)
   static double dPerfTriangleOpacity() { return 150.0 / 255.0; }
   static QColor mix( const QColor& color0, const QColor& color1, double d );
   // the shadows under the triangles (the menu's "Shadows"; kept, QSettings);
   // nGeneration changes with it (the areas make their triangles again)
   static bool bShadows();
   static void setShadows( bool bOn );
   static int nGeneration();
   // the menus' look (dark glass)
   static void styleMenu( QMenu* pMenu );
   // the graphics API kept for the next start (QSettings "rhiBackend":
   // "", "off", "d3d11", "d3d12", "vulkan", "opengl", "metal"); used when
   // CONSED_RHI is not set
   static QString soSavedBackend();
   static void setSavedBackend( const QString& so );
   // [patched] Qt port (29.2.5.24): anti-aliasing for every area (the menu;
   // QSettings rhiAntiAliasing "off", "fxaa", "msaa"; CONSED_RHI_AA wins):
   // off; FXAA (the finished picture smoothed); MSAA 4x (the traces drawn as
   // geometry, smoothed; text and straight lines stay exact).  Applied at
   // once (nGeneration changes).
   // CowKit 0.37.35.55.04 (requested by Forrest Cowcat), from Nestopia Qt 1.540.52: supersampling of a picture the
   // program draws itself: 2 x 2 (SSAA 4x), 3 x 3 (9x), 4 x 4 (16x) points a pixel (QSettings "ssaa4", "ssaa9",
   // "ssaa16"; <prefix>RHI_AA also takes 2 / 3 / 4, 4x / 9x / 16x, ssaa (16x), 1 (off))
   enum AntiAliasingQt { aaOff_qt, aaFxaa_qt, aaMsaa_qt, aaSsaa4_qt, aaSsaa9_qt, aaSsaa16_qt };
   // the supersampling grid of e: 2, 3, 4; 1 for the others
   static int nSsaaGrid( AntiAliasingQt e );
   // and back: the supersampling of a grid (2, 3, 4; anything else: off)
   static AntiAliasingQt eSsaa( int nGrid );
   static AntiAliasingQt eAntiAliasing();
   static void setAntiAliasing( AntiAliasingQt e );
   static bool bAntiAliasingFromEnv();
   // vertical sync (QSettings rhiVsync, on by default; CONSED_RHI_VSYNC=off /
   // on wins): Qt takes it from the windows' surface format, so it is set
   // once, before the QApplication (guiapp.cpp): from the next start
   static bool bVsync();          // what this start uses
   static bool bVsyncSaved();     // what the next start will use
   static void setVsyncSaved( bool bOn );
   static void applyVsyncBeforeStart();
   // smoothstep 0..1 of how far an animation of nNs is at nElapsedNs
   static double dEase( qint64 nElapsedNs, qint64 nNs );
   // is the point in the right triangle with its right angle at corner,
   // legs nLeg, toward the area (bTopRight: left and down; else right and up)?
   static bool bInCorner( const QPointF& point, const QPointF& corner, double dLeg, bool bTopRight );
   // CowKit 0.37.35.55.04 (requested by Forrest Cowcat), from Nestopia Qt 1.540.54: the glass panels' look, one
   // for all (the "HDR Unavailable" panel's: dark glass with rounded corners, a glow along the top, a border from
   // cyan to purple) and its text's color, for the program's own panels too
   static void paintGlass( QPainter& painter, const QRectF& rect );
   static QColor colorGlassText() { return QColor( 222, 230, 240 ); }
   // CowKit 0.37.35.55.04, from Nestopia Qt 1.540.54: the switches' triangles show only when the mouse comes near
   // them (the default), or always (the menu's "Always Show Switches"; QSettings "rhiSwitches": "hover" /
   // "always"); nGeneration changes with it. The program does the showing (CowKit only keeps the choice)
   static bool bSwitchesAlways();
   static void setSwitchesAlways( bool bAlways );
};


// the "HDR Unavailable" panel: glass, at the mouse, fades in, goes by itself
// after a few seconds or with a click
class HdrNoticeQt : public QWidget {
public:
   static void showAt( const QPoint& pointGlobal, const QString& soTitle, const QString& soText,
                       QWidget* pNear );
   // CowKit 0.37.35.55.04, from Nestopia Qt (the tests): the one showing, its words
   static HdrNoticeQt* current() { return s_pNotice.data(); }
   const QString& soTitle() const { return soTitle_; }
   const QString& soText() const { return soText_; }
protected:
   void paintEvent( QPaintEvent* pEvent ) override;
   void mousePressEvent( QMouseEvent* pEvent ) override;
private:
   HdrNoticeQt();
   void fadeOut();
   QString soTitle_;
   QString soText_;
   QTimer* pTimerHide_ = nullptr;
   QTimer* pTimerAnim_ = nullptr;
   QElapsedTimer timer_;
   bool bFadingOut_ = false;
   QPoint pointTarget_;
   static QPointer<HdrNoticeQt> s_pNotice;
};


// the performance display floating in a window of its own (over the area's
// window): glass, dragged anywhere, its green triangle docks it again
// (double click); a right click opens the area's menu.  As wide as the
// display is (two or three columns); the mouse at its left edge shows the
// arrow that narrows / widens it, the window narrowing / widening with it
// (its right edge stays).
class PerfFloatWindowQt : public QWidget {
public:
   PerfFloatWindowQt( QWidget* pTopLevel );
   // the display's picture (without its triangle), made again by the area
   std::function<QImage()> fnImage;
   std::function<void()> fnDock;
   std::function<void( const QPoint& )> fnMenu;
   // the narrowing arrow at its left edge, as in the area: is the point (in
   // the picture) its spot, the mouse there or not, a click there
   std::function<bool( const QPoint& )> fnArrowSpot;
   // CowKit 0.37.35.55.03 (from Nestopia Qt 1.540.83): fnImage's image is in the screen's own pixels (a display drawn
   // at the swap chain's size), so it is shown one image pixel to one screen pixel (fnArrowSpot then gets image
   // pixels too). false (as before): one image pixel to one device-independent pixel
   bool bImageInScreenPixels = false;
   std::function<void( bool )> fnArrowHover;
   std::function<void()> fnArrowClick;
   // the picture again; the window as wide as it (its right edge stays)
   void refresh();
   // CowKit 0.37.35.55.04, from Nestopia Qt (the tests click it): a point inside the triangle
   QPoint pointTriangle() const { return QPoint( width() - 2 - nLeg_ / 3, 2 + nLeg_ / 3 ); }
protected:
   void paintEvent( QPaintEvent* pEvent ) override;
   void mousePressEvent( QMouseEvent* pEvent ) override;
   void mouseMoveEvent( QMouseEvent* pEvent ) override;
   void mouseReleaseEvent( QMouseEvent* pEvent ) override;
   void mouseDoubleClickEvent( QMouseEvent* pEvent ) override;
   void leaveEvent( QEvent* pEvent ) override;
private:
   bool bOnTriangle( const QPoint& point ) const;
   QImage image_;
   QTimer* pTimer_ = nullptr;
   QElapsedTimer timerShown_;
   QPoint pointDrag_;
   bool bDragging_ = false;
   bool bHover_ = false;
   bool bArrowHover_ = false;
   bool bOnArrow( const QPoint& point ) const;
   void setArrowHover( bool bHover );
   int nLeg_ = 10;
   static const int nMargin_qt = 6;
};

}   // namespace cowkit::originals

#endif
