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
// CowKit 0.16.4: moved from the Consed Qt port (29.2.5.64, adAndMusic_qt.cpp), where it was the
// port's own code (Consed's original code has nothing of it).  The comments still tell of
// Consed, where it was first used.
// adAndMusic_qt.cpp -- Qt port only (v502), from 26 v483.  See
// adAndMusic_qt.h.

#include    <cowkit_originals/slots/adAndMusic_qt.h>
#include    <cowkit_originals/slots/AdSlotWidget_qt.h>
#include    <cowkit_originals/slots/MusicSlotWidget_qt.h>
#include    <QWidget>
#include    <QApplication>
#include    <QEvent>
#include    <QDragEnterEvent>
#include    <QDragMoveEvent>
#include    <QDropEvent>
#include    <QMimeData>
#include    <QUrl>
#include    <QNetworkAccessManager>

namespace cowkit::originals {


adAndMusic_qt :: adAndMusic_qt( QWidget* widWindow ) :
   QObject( widWindow ),
   pAdSlot1_( nullptr ),
   pAdSlot2_( nullptr ),
   pMusicPlayer_( nullptr ),
   pNetworkManager_( nullptr ),
   widWindow_( widWindow ) {

   // as v483: the ad slots are made (fetchAds() fills them when the ad
   // server answers) but not put in the window; hide() is needed, since a
   // child widget outside every layout is still drawn at (0,0), over the
   // menu bar
   pAdSlot1_ = new AdSlotWidget( widWindow );
   pAdSlot2_ = new AdSlotWidget( widWindow );
   pAdSlot1_->hide();
   pAdSlot2_->hide();

   // as v483: the music player is made (it looks for cowcat.mp3 next to
   // the program, and does not play it by itself) but not shown; a dropped
   // .mp3 plays in it
   pMusicPlayer_ = new MusicSlotWidget( widWindow );
   pMusicPlayer_->hide();

   // an .mp3 can be dropped anywhere on the main window: the window takes
   // drops, and the application-wide filter below sees a drop on any of
   // its child widgets too (a text field, for example, would otherwise take
   // the file name as text)
   widWindow->setAcceptDrops( true );
   qApp->installEventFilter( this );

   // as v483 (startFetchingAds)
   pNetworkManager_ = new QNetworkAccessManager( this );
   fetchAds();
}


// the first local .mp3 file among the dropped files ("" if none)
static QString soDroppedMp3( const QMimeData* pMimeData ) {
   if ( !pMimeData || !pMimeData->hasUrls() ) return QString();
   for ( const QUrl& url : pMimeData->urls() ) {
      if ( !url.isLocalFile() ) continue;
      const QString soPath = url.toLocalFile();
      if ( soPath.endsWith( ".mp3", Qt::CaseInsensitive ) )
         return soPath;
   }
   return QString();
}


bool adAndMusic_qt :: eventFilter( QObject* pObject, QEvent* pEvent ) {

   const QEvent::Type type = pEvent->type();
   if ( type != QEvent::DragEnter && type != QEvent::DragMove && type != QEvent::Drop )
      return false;

   // only on the main window
   QWidget* pWidget = qobject_cast<QWidget*>( pObject );
   if ( !pWidget || pWidget->window() != widWindow_ )
      return false;

   QDropEvent* pDropEvent = static_cast<QDropEvent*>( pEvent );   // (QDragEnterEvent and QDragMoveEvent are QDropEvents)
   const QString soPath = soDroppedMp3( pDropEvent->mimeData() );
   if ( soPath.isEmpty() )
      return false;   // not an .mp3: as before

   pDropEvent->acceptProposedAction();
   if ( type == QEvent::Drop )
      pMusicPlayer_->loadAndPlay( soPath );   // as v483's dropEvent()
   return true;
}


void createAdAndMusicWidgets_qt( QWidget* widWindow ) {
   static adAndMusic_qt* pAdAndMusic = nullptr;
   if ( !pAdAndMusic )
      pAdAndMusic = new adAndMusic_qt( widWindow );
}

}   // namespace cowkit::originals
