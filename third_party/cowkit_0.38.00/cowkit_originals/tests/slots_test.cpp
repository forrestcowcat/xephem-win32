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
// slots_test.cpp -- CowKit 0.16.4: the slots (AdSlotWidget, MusicSlotWidget, adAndMusic_qt).
// Nothing is played aloud and nothing reaches the network: the program's network proxy is a
// closed local port, so adAndMusic_qt's fetch fails at once (as with no server, the slots keep
// their placeholder).  The .mp3 files are made here: silent MPEG-1 Layer III frames, with or
// without an ID3v2 tag in front.  A message box that the player may show (no audio device
// here, for example) is closed by a timer and counted, never left open.

#include <cowkit_originals/slots/AdSlotWidget_qt.h>
#include <cowkit_originals/slots/MusicSlotWidget_qt.h>
#include <cowkit_originals/slots/adAndMusic_qt.h>
#include <cowkit_originals/theme/UiTheme_qt.h>

#include <QApplication>
#include <QAudioOutput>
#include <QDir>
#include <QDragEnterEvent>
#include <QFile>
#include <QLabel>
#include <QLineEdit>
#include <QMediaPlayer>
#include <QMimeData>
#include <QNetworkProxy>
#include <QPushButton>
#include <QSlider>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>
#include <QWheelEvent>

using cowkit::originals::AdSlotWidget;
using cowkit::originals::MusicSlotWidget;
using cowkit::originals::adAndMusic_qt;
using cowkit::originals::UiTheme;

namespace {

// n silent frames: MPEG-1 Layer III, 128 kbit/s, 44.1 kHz, 417 bytes each
QByteArray silentFrames( int n )
{
   QByteArray ab;
   for ( int i = 0; i < n; ++i ) {
      QByteArray frame( 417, '\0' );
      frame[ 0 ] = char( 0xFF ); frame[ 1 ] = char( 0xFB ); frame[ 2 ] = char( 0x90 ); frame[ 3 ] = char( 0x00 );
      ab += frame;
   }
   return ab;
}

// an ID3v2.4 tag: the 10-byte header (size synchsafe), nSize bytes of tag, and a footer
// if bFooter
QByteArray id3Tag( quint32 nSize, bool bFooter, quint32 nSizeInHeader )
{
   QByteArray ab( "ID3\x04\x00", 5 );
   ab += char( bFooter ? 0x10 : 0x00 );
   for ( int nShift = 21; nShift >= 0; nShift -= 7 ) ab += char( ( nSizeInHeader >> nShift ) & 0x7F );
   ab += QByteArray( int( nSize ), 'T' );
   if ( bFooter ) ab += QByteArray( "3DI\x04\x00\x10\x00\x00\x00\x00", 10 );
   return ab;
}

QString writeFile( const QString& soPath, const QByteArray& ab )
{
   QFile f( soPath );
   if ( !f.open( QIODevice::WriteOnly ) ) return QString();
   f.write( ab );
   return soPath;
}

QImage grabbed( QWidget* p )
{
   return p->grab().toImage().convertToFormat( QImage::Format_ARGB32 );
}

}   // namespace

class SlotsTest : public QObject {
   Q_OBJECT
   QTemporaryDir dir_;
   QTimer timerCloseBoxes_;
   int nBoxesClosed_ = 0;
private slots:
   void initTestCase()
   {
      QVERIFY( dir_.isValid() );
      QNetworkProxy::setApplicationProxy( QNetworkProxy( QNetworkProxy::HttpProxy, QStringLiteral( "127.0.0.1" ), 1 ) );
      timerCloseBoxes_.setInterval( 50 );
      connect( &timerCloseBoxes_, &QTimer::timeout, this, [this]() {
         if ( QWidget* p = QApplication::activeModalWidget() ) { p->close(); ++nBoxesClosed_; }
      } );
      timerCloseBoxes_.start();
   }
   void cleanupTestCase()
   {
      if ( nBoxesClosed_ ) qInfo( "message boxes closed: %d", nBoxesClosed_ );
      QNetworkProxy::setApplicationProxy( QNetworkProxy() );
   }

   // ---- AdSlotWidget
   void adSlotPlaceholder()
   {
      AdSlotWidget slot;
      QCOMPARE( slot.size(), QSize( 220, 90 ) );
      QCOMPARE( slot.minimumSize(), QSize( 220, 90 ) );
      QCOMPARE( slot.maximumSize(), QSize( 220, 90 ) );
      const QList<QLabel*> labels = slot.findChildren<QLabel*>();
      QCOMPARE( labels.size(), 2 );
      QCOMPARE( labels[ 0 ]->text(), QStringLiteral( "(Ad space)" ) );
      QCOMPARE( labels[ 1 ]->text(), QString() );
      QVERIFY( slot.toolTip().isEmpty() );
      QCOMPARE( slot.cursor().shape(), Qt::ArrowCursor );
   }
   void adSlotInfo()
   {
      AdSlotWidget slot;
      slot.setAdInfo( QStringLiteral( "Title" ), QStringLiteral( "Sponsor" ), QUrl( QStringLiteral( "https://example.org/x" ) ) );
      QCOMPARE( slot.findChildren<QLabel*>()[ 1 ]->text(), QStringLiteral( "Title  --  Sponsor" ) );
      QCOMPARE( slot.toolTip(), QStringLiteral( "https://example.org/x" ) );
      QCOMPARE( slot.cursor().shape(), Qt::PointingHandCursor );
   }
   // the banner is scaled into the image label, keeping its shape
   void adSlotBanner()
   {
      AdSlotWidget slot;
      slot.show();
      QVERIFY( QTest::qWaitForWindowExposed( &slot ) );
      QLabel* pImage = slot.findChildren<QLabel*>()[ 0 ];
      QPixmap banner( 400, 100 );
      banner.fill( Qt::red );
      slot.setBannerImage( banner );
      const QPixmap shown = pImage->pixmap();
      QVERIFY( !shown.isNull() );
      QVERIFY( shown.width() <= pImage->width() && shown.height() <= pImage->height() );
      QVERIFY( shown.width() == pImage->width() || shown.height() == pImage->height() );
      QVERIFY( qAbs( shown.width() - 4 * shown.height() ) <= 4 );
   }
   // the style sheet reaches the widget (its type selector names the class with its namespace):
   // #f5f5f5 (a plain QWidget subclass draws a style sheet's background, not its border); with the
   // Glass theme (UiTheme: a dark palette and a style change) #10141c, and back
   void adSlotTheme()
   {
      AdSlotWidget slot;
      slot.show();
      QVERIFY( QTest::qWaitForWindowExposed( &slot ) );
      QCOMPARE( QColor( grabbed( &slot ).pixel( 3, 45 ) ), QColor( 0xf5, 0xf5, 0xf5 ) );
      QCOMPARE( QColor( grabbed( &slot ).pixel( 0, 0 ) ), QColor( 0xf5, 0xf5, 0xf5 ) );
      UiTheme::setGlassEnabled( true );
      QCoreApplication::processEvents();
      QVERIFY( QApplication::palette().color( QPalette::Window ).lightness() < 128 );
      QCOMPARE( QColor( grabbed( &slot ).pixel( 3, 45 ) ), QColor( 0x10, 0x14, 0x1c ) );
      UiTheme::setGlassEnabled( false );
      QCoreApplication::processEvents();
      QVERIFY( QApplication::palette().color( QPalette::Window ).lightness() >= 128 );
      // back to Classic the slot stays dark: UiTheme changes the style before the palette, and a
      // widget with its own style sheet is not told of the palette (Consed 29.2.5.64 the same,
      // slots_consed_diff); the next style change puts it right
      QEXPECT_FAIL( "", "as in Consed 29.2.5.64: light again only at the next style change", Continue );
      QCOMPARE( QColor( grabbed( &slot ).pixel( 3, 45 ) ), QColor( 0xf5, 0xf5, 0xf5 ) );
      QEvent styleChange( QEvent::StyleChange );
      QCoreApplication::sendEvent( &slot, &styleChange );
      QCOMPARE( QColor( grabbed( &slot ).pixel( 3, 45 ) ), QColor( 0xf5, 0xf5, 0xf5 ) );
      // a QWidget that is not an AdSlotWidget is not styled by it
      QWidget plain;
      plain.setStyleSheet( QStringLiteral( "cowkit--originals--AdSlotWidget { background-color: #f5f5f5; }" ) );
      plain.resize( 20, 20 );
      plain.setAutoFillBackground( true );
      QPalette pal = plain.palette(); pal.setColor( QPalette::Window, QColor( 1, 2, 3 ) ); plain.setPalette( pal );
      plain.show();
      QVERIFY( QTest::qWaitForWindowExposed( &plain ) );
      QVERIFY( QColor( grabbed( &plain ).pixel( 3, 3 ) ) != QColor( 0xf5, 0xf5, 0xf5 ) );
   }

   // ---- MusicSlotWidget
   void musicSlotStart()
   {
      MusicSlotWidget music;
      const QList<QLabel*> labels = music.findChildren<QLabel*>();
      QCOMPARE( labels.size(), 1 );
      // (no cowcat.mp3 next to the test program)
      QCOMPARE( labels[ 0 ]->text(), QStringLiteral( "Forrest Cowcat -- drop cowcat.mp3 next to the .exe" ) );
      QPushButton* pButton = music.findChild<QPushButton*>();
      QVERIFY( pButton );
      QCOMPARE( pButton->text(), QStringLiteral( "Play" ) );
      QCOMPARE( pButton->minimumWidth(), 64 );
      QCOMPARE( pButton->maximumWidth(), 64 );
      QSlider* pVolume = music.findChild<QSlider*>();
      QVERIFY( pVolume );
      QCOMPARE( pVolume->minimum(), 0 );
      QCOMPARE( pVolume->maximum(), 100 );
      QCOMPARE( pVolume->value(), 40 );
      QAudioOutput* pOutput = music.findChild<QAudioOutput*>();
      QVERIFY( pOutput );
      QCOMPARE( pOutput->volume(), 0.40f );
      QMediaPlayer* pPlayer = music.findChild<QMediaPlayer*>();
      QVERIFY( pPlayer );
      QCOMPARE( pPlayer->loops(), int( QMediaPlayer::Infinite ) );
      QCOMPARE( pPlayer->source(), QUrl() );
      QCOMPARE( pPlayer->audioOutput(), pOutput );
   }
   // the slider sets the output's volume; the wheel on it moves it by 5
   void musicSlotVolume()
   {
      MusicSlotWidget music;
      QSlider* pVolume = music.findChild<QSlider*>();
      QAudioOutput* pOutput = music.findChild<QAudioOutput*>();
      for ( int n : { 0, 1, 33, 75, 100 } ) {
         pVolume->setValue( n );
         QCOMPARE( pOutput->volume(), n / 100.0f );
      }
      pVolume->setValue( 50 );
      const QPointF pos( 5, 5 );
      QWheelEvent up( pos, pos, QPoint(), QPoint( 0, 120 ), Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase, false );
      QCoreApplication::sendEvent( pVolume, &up );
      QCOMPARE( pVolume->value(), 55 );
      QCOMPARE( pOutput->volume(), 0.55f );
      QWheelEvent down( pos, pos, QPoint(), QPoint( 0, -120 ), Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase, false );
      QCoreApplication::sendEvent( pVolume, &down );
      QCoreApplication::sendEvent( pVolume, &down );
      QCOMPARE( pVolume->value(), 45 );
      pVolume->setValue( 98 );
      QCoreApplication::sendEvent( pVolume, &up );
      QCOMPARE( pVolume->value(), 100 );   // (the slider's own range)
   }
   // setTrackPath: a file with an ID3v2 tag in front is given to the player without it (a copy in
   // the temporary folder); a file without one, or with a tag whose size cannot be right, as it is
   void musicSlotTrack_data()
   {
      QTest::addColumn<QByteArray>( "abFile" );
      QTest::addColumn<bool>( "bStripped" );
      QTest::addColumn<QByteArray>( "abPlayed" );
      const QByteArray abAudio = silentFrames( 20 );
      QTest::newRow( "no tag" ) << abAudio << false << abAudio;
      QTest::newRow( "tag" ) << id3Tag( 300, false, 300 ) + abAudio << true << abAudio;
      QTest::newRow( "tag, footer" ) << id3Tag( 1000, true, 1000 ) + abAudio << true << abAudio;
      QTest::newRow( "big tag" ) << id3Tag( 456 * 1024, false, 456 * 1024 ) + abAudio << true << abAudio;
      QTest::newRow( "tag size too big" ) << id3Tag( 50, false, 0x0FFFFFFF ) + abAudio << false << QByteArray();
      QTest::newRow( "nothing after the tag" ) << id3Tag( 50, false, 50 ) << false << QByteArray();
      QTest::newRow( "short file" ) << QByteArray( "ID3" ) << false << QByteArray();
   }
   void musicSlotTrack()
   {
      QFETCH( QByteArray, abFile );
      QFETCH( bool, bStripped );
      QFETCH( QByteArray, abPlayed );
      const QString soPath = writeFile( dir_.filePath( QStringLiteral( "track one.mp3" ) ), abFile );
      QVERIFY( !soPath.isEmpty() );
      const QString soStripped = QDir::tempPath() + QStringLiteral( "/consed_stripped_track one.mp3" );
      QFile::remove( soStripped );
      MusicSlotWidget music;
      music.setTrackPath( soPath );
      QMediaPlayer* pPlayer = music.findChild<QMediaPlayer*>();
      QCOMPARE( music.findChild<QLabel*>()->text(), QStringLiteral( "Forrest Cowcat -- track one.mp3" ) );
      if ( bStripped ) {
         QCOMPARE( pPlayer->source(), QUrl::fromLocalFile( soStripped ) );
         QFile f( soStripped );
         QVERIFY( f.open( QIODevice::ReadOnly ) );
         QCOMPARE( f.readAll(), abPlayed );
      }
      else {
         QCOMPARE( pPlayer->source(), QUrl::fromLocalFile( soPath ) );
         QVERIFY( !QFile::exists( soStripped ) );
      }
      // a file that is not there: no source, and the hint
      music.setTrackPath( dir_.filePath( QStringLiteral( "not there.mp3" ) ) );
      QCOMPARE( pPlayer->source(), QUrl() );
      QCOMPARE( music.findChild<QLabel*>()->text(), QStringLiteral( "Forrest Cowcat -- drop cowcat.mp3 next to the .exe" ) );
      QFile::remove( soStripped );
   }

   // ---- adAndMusic_qt
   void adAndMusicMade()
   {
      QWidget window;
      adAndMusic_qt am( &window );
      QVERIFY( am.pAdSlot1_ && am.pAdSlot2_ && am.pMusicPlayer_ && am.pNetworkManager_ );
      QCOMPARE( am.pAdSlot1_->parentWidget(), &window );
      QCOMPARE( am.pMusicPlayer_->parentWidget(), &window );
      QVERIFY( am.pAdSlot1_->isHidden() && am.pAdSlot2_->isHidden() && am.pMusicPlayer_->isHidden() );
      QVERIFY( window.acceptDrops() );
      window.show();
      QVERIFY( QTest::qWaitForWindowExposed( &window ) );
      QVERIFY( !am.pAdSlot1_->isVisible() && !am.pMusicPlayer_->isVisible() );
      // the fetch fails (no server): the slots keep their placeholder
      QTest::qWait( 300 );
      QCOMPARE( am.pAdSlot1_->findChildren<QLabel*>()[ 0 ]->text(), QStringLiteral( "(Ad space)" ) );
      QCOMPARE( am.pAdSlot2_->findChildren<QLabel*>()[ 1 ]->text(), QString() );
   }
   // a dragged local .mp3 is taken anywhere on the window (also over a text field); anything
   // else is left to the widget under it
   void adAndMusicDrops_data()
   {
      QTest::addColumn<QList<QUrl>>( "urls" );
      QTest::addColumn<int>( "nTaken" );   // the index of the file played, -1: not taken
      const QString soDir = dir_.path();
      QTest::newRow( "mp3" ) << QList<QUrl>{ QUrl::fromLocalFile( soDir + "/a.mp3" ) } << 0;
      QTest::newRow( "MP3" ) << QList<QUrl>{ QUrl::fromLocalFile( soDir + "/B.MP3" ) } << 0;
      QTest::newRow( "txt" ) << QList<QUrl>{ QUrl::fromLocalFile( soDir + "/a.txt" ) } << -1;
      QTest::newRow( "remote mp3" ) << QList<QUrl>{ QUrl( "https://example.org/a.mp3" ) } << -1;
      QTest::newRow( "txt, then mp3" ) << QList<QUrl>{ QUrl::fromLocalFile( soDir + "/a.txt" ),
                                                       QUrl::fromLocalFile( soDir + "/c.mp3" ) } << 1;
      QTest::newRow( "none" ) << QList<QUrl>{} << -1;
   }
   void adAndMusicDrops()
   {
      QFETCH( QList<QUrl>, urls );
      QFETCH( int, nTaken );
      for ( const QUrl& url : urls )
         if ( url.isLocalFile() ) writeFile( url.toLocalFile(), silentFrames( 10 ) );
      QWidget window;
      QLineEdit* pEdit = new QLineEdit( &window );
      adAndMusic_qt am( &window );
      am.pAdSlot1_->hide();
      window.show();
      QVERIFY( QTest::qWaitForWindowExposed( &window ) );
      QMimeData mime;
      mime.setUrls( urls );
      const QString soTitleBefore = am.pMusicPlayer_->findChild<QLabel*>()->text();
      QDragEnterEvent enter( QPoint( 5, 5 ), Qt::CopyAction, &mime, Qt::LeftButton, Qt::NoModifier );
      enter.setAccepted( false );
      QCoreApplication::sendEvent( pEdit, &enter );
      if ( nTaken >= 0 ) {
         QVERIFY( enter.isAccepted() );
         QDropEvent drop( QPointF( 5, 5 ), Qt::CopyAction, &mime, Qt::LeftButton, Qt::NoModifier );
         QCoreApplication::sendEvent( pEdit, &drop );
         QVERIFY( drop.isAccepted() );
         QCOMPARE( am.pMusicPlayer_->findChild<QLabel*>()->text(),
                   "Forrest Cowcat -- " + QFileInfo( urls[ nTaken ].toLocalFile() ).fileName() );
         QCOMPARE( am.pMusicPlayer_->findChild<QMediaPlayer*>()->source(), urls[ nTaken ] );
         QVERIFY( pEdit->text().isEmpty() );
      }
      else {
         QCOMPARE( am.pMusicPlayer_->findChild<QLabel*>()->text(), soTitleBefore );
      }
      // on another window: never taken
      QWidget other;
      QLineEdit* pOtherEdit = new QLineEdit( &other );
      other.show();
      QDragEnterEvent enterOther( QPoint( 5, 5 ), Qt::CopyAction, &mime, Qt::LeftButton, Qt::NoModifier );
      enterOther.setAccepted( false );
      QDropEvent dropOther( QPointF( 5, 5 ), Qt::CopyAction, &mime, Qt::LeftButton, Qt::NoModifier );
      const QString soTitle = am.pMusicPlayer_->findChild<QLabel*>()->text();
      QCoreApplication::sendEvent( pOtherEdit, &dropOther );
      QCOMPARE( am.pMusicPlayer_->findChild<QLabel*>()->text(), soTitle );
      am.pMusicPlayer_->setTrackPath( QString() );   // stop
   }
};

int runSlotsTest( int argc, char** argv )
{
   SlotsTest test;
   return QTest::qExec( &test, argc, argv );
}

#include "slots_test.moc"
