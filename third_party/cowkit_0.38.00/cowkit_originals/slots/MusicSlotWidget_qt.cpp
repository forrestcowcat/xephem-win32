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
// CowKit 0.16.4: moved from the Consed Qt port (29.2.5.64, MusicSlotWidget.cpp), where it was the
// port's own code (Consed's original code has nothing of it).  The comments still tell of
// Consed, where it was first used.
#include <cowkit_originals/slots/MusicSlotWidget_qt.h>

#include <QPushButton>
#include <QSlider>
#include <QLabel>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QMediaPlayer>
#if QT_VERSION >= QT_VERSION_CHECK( 6, 0, 0 )
// [patched] Qt port (29.2.0.00): Qt 6 Multimedia: QAudioOutput instead of
// QMediaPlaylist / QMediaContent
#include <QAudioOutput>
#else
#include <QMediaPlaylist>
#include <QMediaContent>
#endif
#include <QUrl>
#include <QFileInfo>
#include <QCoreApplication>
#include <QDesktopServices>
#include <QWheelEvent>
#include <QIcon>
#include <QSize>
#include <QMessageBox>
#include <QDir>
#include <QDataStream>

namespace cowkit::originals {

MusicSlotWidget :: MusicSlotWidget( QWidget* pParent )
   : QWidget( pParent )
   , pPlayer_( new QMediaPlayer( this ) )
#if QT_VERSION >= QT_VERSION_CHECK( 6, 0, 0 )
   , pAudioOutput_( new QAudioOutput( this ) )   // [patched] Qt port (29.2.0.00)
#else
   , pPlaylist_( new QMediaPlaylist( this ) )
#endif
{
   pTitle_ = new QLabel( "Forrest Cowcat", this );
   pPlayPause_ = new QPushButton( "Play", this );
   pPlayPause_->setFixedWidth( 64 );
   pVolume_ = new QSlider( Qt::Horizontal, this );
   pVolume_->setRange( 0, 100 );
   pVolume_->setValue( 40 );
   pVolume_->installEventFilter( this );

   // Instagram button -- commented out for this build (demo build
   // for Phil Green's team; kept the code, not deleted, in case it's
   // wanted again for a future public-facing build).
   // QPushButton* pInstagram = new QPushButton( this );
   // pInstagram->setIcon( QIcon( ":/icons/instagram_button.png" ) );
   // pInstagram->setIconSize( QSize( 60, 40 ) );
   // pInstagram->setFixedSize( 68, 48 );
   // pInstagram->setToolTip( "@forrestcowcat on Instagram" );
   // connect( pInstagram, &QPushButton::clicked, this, []() {
   //    QDesktopServices::openUrl( QUrl(
   //       "https://www.instagram.com/forrestcowcat" ) );
   // } );

   QHBoxLayout* pControls = new QHBoxLayout();
   pControls->setContentsMargins( 0, 0, 0, 0 );
   pControls->addWidget( pPlayPause_ );
   pControls->addWidget( pVolume_, 1 );
   // pControls->addWidget( pInstagram );

   QVBoxLayout* pRoot = new QVBoxLayout( this );
   pRoot->setContentsMargins( 4, 4, 4, 4 );
   pRoot->addWidget( pTitle_ );
   pRoot->addLayout( pControls );

#if QT_VERSION >= QT_VERSION_CHECK( 6, 0, 0 )
   // [patched] Qt port (29.2.0.00): Qt 6: the player plays into a QAudioOutput,
   // whose volume is 0.0 .. 1.0 (Qt 5: 0 .. 100); the playlist's Loop is
   // the player's own setLoops( Infinite )
   pPlayer_->setAudioOutput( pAudioOutput_ );
   pAudioOutput_->setVolume( 0.40f );
   pPlayer_->setLoops( QMediaPlayer::Infinite );
#else
   pPlayer_->setPlaylist( pPlaylist_ );
   pPlayer_->setVolume( 40 );
   pPlaylist_->setPlaybackMode( QMediaPlaylist::Loop );
#endif

   connect( pPlayPause_, &QPushButton::clicked,
            this, &MusicSlotWidget::togglePlay );
   connect( pVolume_, &QSlider::valueChanged,
            this, &MusicSlotWidget::setVolume );
#if QT_VERSION >= QT_VERSION_CHECK( 6, 0, 0 )
   // [patched] Qt port (29.2.0.00): Qt 6: stateChanged is playbackStateChanged
   connect( pPlayer_, &QMediaPlayer::playbackStateChanged,
            this, &MusicSlotWidget::onStateChanged );
#else
   connect( pPlayer_,
            static_cast<void (QMediaPlayer::*)( QMediaPlayer::State )>(
               &QMediaPlayer::stateChanged ),
            this, &MusicSlotWidget::onStateChanged );
#endif

   // Real diagnostic hooks -- added after a report that dragging a
   // real (non-cowcat.mp3) track in caused the whole app to close
   // with no error shown at all. These two signals cover Qt's own
   // GRACEFUL failure paths (unsupported codec, corrupted file,
   // missing backend plugin, etc.) -- if that's the cause, this will
   // now show a real message box instead of nothing. IMPORTANT
   // caveat: if the crash is actually a native crash inside Qt
   // Multimedia's own Windows backend DLL (a real, known category of
   // fragility in MinGW builds of Qt5 Multimedia -- as opposed to a
   // bug in this port's own code), no amount of signal handling here
   // can catch that, since the process would terminate before either
   // of these signals gets a chance to fire. This is a genuine
   // diagnostic step, not a guaranteed fix -- what these show (or
   // don't show) is what tells us which of those two it actually is.
#if QT_VERSION >= QT_VERSION_CHECK( 6, 0, 0 )
   // [patched] Qt port (29.2.0.00): Qt 6: the error signal is errorOccurred,
   // with the message
   connect( pPlayer_, &QMediaPlayer::errorOccurred,
            this, [this]( QMediaPlayer::Error error, const QString& soErrorString ) {
               if ( error == QMediaPlayer::NoError )
                  return;
               QMessageBox::warning( this, "Playback Error",
                  "Could not play this file:\n\n" + soErrorString );
            } );
#else
   connect( pPlayer_,
            static_cast<void (QMediaPlayer::*)( QMediaPlayer::Error )>(
               &QMediaPlayer::error ),
            this, [this]( QMediaPlayer::Error error ) {
               if ( error == QMediaPlayer::NoError )
                  return;
               QMessageBox::warning( this, "Playback Error",
                  "Could not play this file:\n\n" + pPlayer_->errorString() );
            } );
#endif
   connect( pPlayer_, &QMediaPlayer::mediaStatusChanged,
            this, [this]( QMediaPlayer::MediaStatus status ) {
               if ( status == QMediaPlayer::InvalidMedia ) {
                  QMessageBox::warning( this, "Playback Error",
                     "This file could not be loaded as playable media:\n\n" +
                     pPlayer_->errorString() );
               }
            } );

   // Auto-plays on startup for this build -- reverses an earlier,
   // deliberate decision recorded here (previously: "do NOT
   // autoplay, a finishing tool that starts blasting music on launch
   // is how people close the window and never come back"). Only
   // plays if cowcat.mp3 was actually found -- no attempt to play an
   // empty playlist.
   const QString soCowcatPath = QCoreApplication::applicationDirPath() + "/cowcat.mp3";
   setTrackPath( soCowcatPath );
   if ( QFileInfo::exists( soCowcatPath ) )
      pPlayer_->play();
}

void MusicSlotWidget :: setTrackPath( const QString& soPath )
{
#if QT_VERSION >= QT_VERSION_CHECK( 6, 0, 0 )
   // [patched] Qt port (29.2.0.00): Qt 6: one source on the player (looped by
   // setLoops) instead of a one-file playlist; an empty QUrl unloads it
   pPlayer_->setSource( QUrl() );
#else
   pPlaylist_->clear();
#endif
   if ( QFileInfo::exists( soPath ) ) {
      const QString soSafePath = soStripId3TagIfPresent( soPath );
#if QT_VERSION >= QT_VERSION_CHECK( 6, 0, 0 )
      pPlayer_->setSource( QUrl::fromLocalFile( soSafePath ) );
#else
      pPlaylist_->addMedia( QMediaContent( QUrl::fromLocalFile( soSafePath ) ) );
#endif
      pTitle_->setText( "Forrest Cowcat -- " + QFileInfo( soPath ).fileName() );
   }
   else {
      pTitle_->setText( "Forrest Cowcat -- drop cowcat.mp3 next to the .exe" );
   }
}

QString MusicSlotWidget :: soStripId3TagIfPresent( const QString& soOriginalPath )
{
   QFile file( soOriginalPath );
   if ( !file.open( QIODevice::ReadOnly ) )
      return soOriginalPath; // couldn't even open it -- let the player try as-is

   const QByteArray aHeader = file.read( 10 );
   // A real ID3v2 tag always starts with the 3 bytes "ID3" -- if this
   // file doesn't have one, there's nothing to strip and no reason to
   // touch a file that (as far as we know) plays fine already.
   if ( aHeader.size() != 10 || aHeader.left( 3 ) != "ID3" ) {
      file.close();
      return soOriginalPath;
   }

   // Real ID3v2 tag SIZE field: 4 bytes, but "synchsafe" -- only the
   // low 7 bits of each byte are used (the 8th bit is always 0), a
   // real quirk of the format meant to avoid accidentally producing
   // an MPEG sync pattern inside the size field itself.
   quint32 nTagSize = 0;
   for ( int i = 6; i < 10; ++i )
      nTagSize = ( nTagSize << 7 ) | ( (quint8) aHeader[ i ] & 0x7F );

   // Bit 4 (0x10) of the flags byte (offset 5) means this tag also
   // has a 10-byte footer after the tag data, in addition to the
   // header -- real ID3v2.4 feature, need to skip that too if present.
   const bool bHasFooter = ( (quint8) aHeader[ 5 ] & 0x10 ) != 0;
   const qint64 nSkipBytes = 10 + (qint64) nTagSize + ( bHasFooter ? 10 : 0 );

   if ( nSkipBytes < 10 || nSkipBytes >= file.size() ) {
      file.close();
      return soOriginalPath; // sanity check failed -- don't risk it
   }

   if ( !file.seek( nSkipBytes ) ) {
      file.close();
      return soOriginalPath;
   }
   const QByteArray aAudioOnly = file.readAll();
   file.close();

   const QString soTempPath = QDir::tempPath() + "/consed_stripped_" +
      QFileInfo( soOriginalPath ).fileName();
   QFile tempFile( soTempPath );
   if ( !tempFile.open( QIODevice::WriteOnly ) )
      return soOriginalPath; // couldn't write temp copy -- fall back

   tempFile.write( aAudioOnly );
   tempFile.close();
   return soTempPath;
}

void MusicSlotWidget :: loadAndPlay( const QString& soPath )
{
   // Unlike setTrackPath() alone (used at startup, deliberately NOT
   // auto-playing), this is for a real-time user action -- dragging
   // an .mp3 file onto the main window -- so immediately starting
   // playback here is the actually-requested behavior, not a
   // launch-time autoplay annoyance. Clearing the playlist and
   // loading the new file (via setTrackPath) naturally stops
   // whatever was playing before -- e.g. if cowcat.mp3 was already
   // playing, this switches straight to the newly dropped track. The
   // existing Play/Pause button and volume slider keep controlling
   // whatever is currently loaded without any change needed there.
   setTrackPath( soPath );
   pPlayer_->play();
}

// [patched] Qt port (29.2.0.00): Qt 6: state() is playbackState()
#if QT_VERSION >= QT_VERSION_CHECK( 6, 0, 0 )
#define MUSIC_SLOT_PLAYER_STATE_QT() pPlayer_->playbackState()
#else
#define MUSIC_SLOT_PLAYER_STATE_QT() pPlayer_->state()
#endif

void MusicSlotWidget :: togglePlay()
{
   if ( MUSIC_SLOT_PLAYER_STATE_QT() == QMediaPlayer::PlayingState )
      pPlayer_->pause();
   else
      pPlayer_->play();
}

void MusicSlotWidget :: setVolume( int nPercent )
{
#if QT_VERSION >= QT_VERSION_CHECK( 6, 0, 0 )
   pAudioOutput_->setVolume( nPercent / 100.0f );   // [patched] Qt port (29.2.0.00)
#else
   pPlayer_->setVolume( nPercent );
#endif
}

void MusicSlotWidget :: onStateChanged()
{
   pPlayPause_->setText(
      MUSIC_SLOT_PLAYER_STATE_QT() == QMediaPlayer::PlayingState ? "Pause" : "Play" );
}

bool MusicSlotWidget :: eventFilter( QObject* pObj, QEvent* pEvent )
{
   if ( pObj == pVolume_ && pEvent->type() == QEvent::Wheel ) {
      QWheelEvent* pWheel = static_cast<QWheelEvent*>( pEvent );
      const int nStep = ( pWheel->angleDelta().y() > 0 ) ? 5 : -5;
      pVolume_->setValue( pVolume_->value() + nStep );
      return true;
   }
   return QWidget::eventFilter( pObj, pEvent );
}

}   // namespace cowkit::originals
