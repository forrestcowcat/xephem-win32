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
// CowKit 0.37.41.00, requested by Forrest Cowcat (2026-12-23 14:13: the Android line's own parts join CowKit):
// from Consed's Qt 6 GUI (gui/qt6/androidWallpaper_qt.cpp, the Android line 29.3.0.28), where it was the port's own code.  What
// named Consed there (the product's name, its folder, its settings, its file names) comes from
// UiSettings and AndroidConfig (androidConfig_qt.h) here; with Consed's values the names are the same.
// The notes below are the Consed port's, kept as its history ("Consed" in them: the program this was
// written for).
//
// androidWallpaper_qt.cpp -- Qt port only (29.3.0.20), requested by Forrest
// Cowcat: the desktop's wallpaper (see androidWallpaper_qt.h).

#include "androidWallpaper_qt.h"
#include "androidDesktop_qt.h"

#include <QMdiArea>
#include <QPainter>
#include <QPaintEvent>
#include <QPixmap>
#include <QImage>
#include <QScreen>
#include <QGuiApplication>
#include <QEvent>
#include "androidConfig_qt.h"
#include "../settings/UiSettings_qt.h"

namespace cowkit::originals {

namespace {

const QColor colorDesktop_qt( 0x20, 0x24, 0x2a );   // the area's background (androidDesktop_qt.cpp)

class WallpaperQt : public QObject {
public:
   QImage image_;
   QPixmap pixmapScaled_;   // image_ at the size last drawn
   int nScaledHeight_ = 0;

   bool eventFilter( QObject* pObject, QEvent* pEvent ) override
   {
      QMdiArea* pArea = pAndroidDesktopArea_qt();
      if ( !pArea || pObject != pArea->viewport() || pEvent->type() != QEvent::Paint ) return false;
      QWidget* pView = pArea->viewport();
      QPainter painter( pView );
      const QRect rectPaint = static_cast<QPaintEvent*>( pEvent )->rect();
      painter.fillRect( rectPaint, colorDesktop_qt );
      if ( image_.isNull() ) return true;
      // the picture's height: the screen's short side (logical pixels at
      // this zoom: the zoom makes the area larger, the picture with it)
      const QScreen* pScreen = pView->screen();
      int nHeight = pScreen ? qMin( pScreen->geometry().width(), pScreen->geometry().height() ) : pView->height();
      const int nAreaAtZoom1 = pScreen ? pScreen->geometry().height() : nHeight;
      if ( pView->height() > nAreaAtZoom1 )   // zoomed in: the area is larger than the screen
         nHeight = nHeight * pView->height() / qMax( 1, nAreaAtZoom1 );
      nHeight = qMax( 1, nHeight );
      if ( nHeight != nScaledHeight_ ) {
         const qreal dRatio = pView->devicePixelRatioF();
         QImage scaled = image_.scaledToHeight( qMax( 1, qRound( nHeight * dRatio ) ), Qt::SmoothTransformation );
         pixmapScaled_ = QPixmap::fromImage( scaled );
         pixmapScaled_.setDevicePixelRatio( dRatio );
         nScaledHeight_ = nHeight;
      }
      const QSizeF sizePicture = pixmapScaled_.deviceIndependentSize();
      const QPointF pos( ( pView->width() - sizePicture.width() ) / 2.0,
                         ( pView->height() - sizePicture.height() ) / 2.0 );
      painter.setRenderHint( QPainter::SmoothPixmapTransform );
      painter.drawPixmap( pos, pixmapScaled_ );
      return true;   // (QMdiArea would fill it with its background)
   }
};

WallpaperQt* s_pWallpaper_qt = nullptr;

}   // namespace


void androidWallpaperStart_qt()
{
   QMdiArea* pArea = pAndroidDesktopArea_qt();
   if ( s_pWallpaper_qt || !pArea ) return;
   s_pWallpaper_qt = new WallpaperQt();
   // CowKit 0.37.41.00: the picture is the program's to choose (AndroidConfig::soWallpaper); none: the plain colour
   const QString soPicture = androidConfig_qt().soWallpaper;
   if ( !soPicture.isEmpty() ) s_pWallpaper_qt->image_ = QImage( soPicture );
   if ( !soPicture.isEmpty() && s_pWallpaper_qt->image_.isNull() )
      fprintf( stderr, "%s: no wallpaper (%s missing)\n", soAndroidFilePrefix_qt().toUtf8().constData(), soPicture.toUtf8().constData() );
   pArea->viewport()->installEventFilter( s_pWallpaper_qt );
   pArea->viewport()->update();
}

}   // namespace cowkit::originals
