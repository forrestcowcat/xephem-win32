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
// slots_consed_diff.cpp -- CowKit 0.16.4: Consed's own AdSlotWidget, MusicSlotWidget, adAndMusic_qt
// and AdFetcher.cpp (copied from the Consed tree given to CMake as COWKIT_CONSED_DIR; global
// namespace) and CowKit's cowkit_originals/slots (namespace cowkit::originals) in one program,
// given the same random inputs: everything they do must be the same, down to the pixels.
// Nothing is played aloud and nothing reaches the network (the network proxy is a closed local
// port); a message box the player may show is closed by a timer.
//   slots_consed_diff             : prints each kind of difference once; exit code = number
//   slots_consed_diff --negative  : CowKit given slightly different inputs; every part must
//                                   report differences (exit 0 if each does)

#include "AdSlotWidget.h"
#include "MusicSlotWidget.h"
#include "adAndMusic_qt.h"

#include <cowkit_originals/slots/AdSlotWidget_qt.h>
#include <cowkit_originals/slots/MusicSlotWidget_qt.h>
#include <cowkit_originals/slots/adAndMusic_qt.h>
#include <cowkit_originals/theme/UiTheme_qt.h>

#include <QApplication>
#include <QAudioOutput>
#include <QCryptographicHash>
#include <QDir>
#include <QDragEnterEvent>
#include <QFile>
#include <QLabel>
#include <QLineEdit>
#include <QMap>
#include <QMediaPlayer>
#include <QMimeData>
#include <QPainter>
#include <QSettings>
#include <QNetworkProxy>
#include <QPushButton>
#include <QRandomGenerator>
#include <QSlider>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>
#include <QWheelEvent>
#include <cstdio>

namespace ck = cowkit::originals;

namespace {

bool s_bNegative = false;
long s_nChecks = 0;
QMap<QByteArray, int> s_mapDiffs;   // per part and kind: how many
QTemporaryDir* s_pDir = nullptr;

void check( const char* szPart, const QByteArray& abWhat, const QByteArray& abConsed, const QByteArray& abCowKit )
{
   ++s_nChecks;
   if ( abConsed == abCowKit ) return;
   const QByteArray abKey = QByteArray( szPart ) + ": " + abWhat;
   if ( !s_mapDiffs.contains( abKey ) && !s_bNegative )
      std::printf( "DIFF %s\n  Consed: %s\n  CowKit: %s\n", abKey.constData(), abConsed.left( 300 ).constData(), abCowKit.left( 300 ).constData() );
   s_mapDiffs[ abKey ]++;
}

QRandomGenerator s_rng( 20261201 );
int rnd( int n ) { return (int) s_rng.bounded( (quint32) n ); }

QByteArray n2( qint64 n ) { return QByteArray::number( n ); }
QByteArray s8( const QString& so ) { return so.toUtf8(); }
// a picture as text: its size and the hash of its pixels
QByteArray picture( QWidget* p )
{
   const QImage image = p->grab().toImage().convertToFormat( QImage::Format_ARGB32 );
   return n2( image.width() ) + "x" + n2( image.height() ) + " " +
          QCryptographicHash::hash( QByteArray( (const char*) image.constBits(), image.sizeInBytes() ), QCryptographicHash::Md5 ).toHex();
}
QByteArray pixmapText( const QPixmap& pm )
{
   if ( pm.isNull() ) return "null";
   const QImage image = pm.toImage().convertToFormat( QImage::Format_ARGB32 );
   return n2( image.width() ) + "x" + n2( image.height() ) + " " +
          QCryptographicHash::hash( QByteArray( (const char*) image.constBits(), image.sizeInBytes() ), QCryptographicHash::Md5 ).toHex();
}
// both shown on the (offscreen) screen before they are drawn
void exposed( QWidget* pA, QWidget* pB )
{
   const bool bA = QTest::qWaitForWindowExposed( pA ), bB = QTest::qWaitForWindowExposed( pB );
   check( "shown", "exposed", n2( bA ) + n2( bB ), "11" );
}
QString randomText()
{
   static const QStringList words = { "Phrap", "Consed", "牛猫", "Ünïcødé", "", " ", "a  --  b", "<b>bold</b>", "x" };
   QString so;
   for ( int n = rnd( 4 ); n >= 0; --n ) so += words[ rnd( words.size() ) ] + ( rnd( 2 ) ? " " : "" );
   return so;
}

// ---------------------------------------------------------------- the ad slot
template<class Slot> QByteArray slotState( Slot& slot )
{
   const QList<QLabel*> labels = slot.template findChildren<QLabel*>();
   QByteArray ab = n2( slot.width() ) + "x" + n2( slot.height() ) + " min " + n2( slot.minimumWidth() ) + " max " +
                   n2( slot.maximumWidth() ) + " labels " + n2( labels.size() ) + " tip " + s8( slot.toolTip() ) +
                   " cursor " + n2( slot.cursor().shape() );
   for ( QLabel* p : labels ) ab += " [" + s8( p->text() ) + "|" + pixmapText( p->pixmap() ) + "|" + s8( p->styleSheet() ) + "]";
   return ab;
}

void adSlots()
{
   const char* P = "ad slot";
   for ( int nRound = 0; nRound < 40; ++nRound ) {
      ::AdSlotWidget a;
      ck::AdSlotWidget b;
      a.move( 0, 0 ); b.move( 300, 0 );
      a.show(); b.show();
      exposed( &a, &b );
      check( P, "start", slotState( a ), slotState( b ) );
      check( P, "start picture", picture( &a ), picture( &b ) );
      for ( int nOp = 0; nOp < 6; ++nOp ) {
         switch ( rnd( 3 ) ) {
         case 0: {
            const QString soTitle = randomText(), soSponsor = randomText();
            const QUrl url( rnd( 4 ) ? "https://example.org/" + QString::number( rnd( 1000 ) ) : QString() );
            a.setAdInfo( soTitle, soSponsor, url );
            b.setAdInfo( s_bNegative ? soTitle + "x" : soTitle, soSponsor, url );
            check( P, "after setAdInfo", slotState( a ), slotState( b ) );
            break;
         }
         case 1: {
            const QSize size( 1 + rnd( 800 ), 1 + rnd( 300 ) );
            QPixmap pm( size );
            pm.fill( QColor::fromRgb( s_rng.generate() ) );
            if ( rnd( 2 ) ) {   // a pattern, so that the scaling shows
               QPainter painter( &pm );
               for ( int n = 0; n < 10; ++n ) painter.fillRect( rnd( size.width() ), rnd( size.height() ), 1 + rnd( 50 ), 1 + rnd( 50 ), QColor::fromRgb( s_rng.generate() ) );
            }
            a.setBannerImage( pm );
            b.setBannerImage( s_bNegative ? pm.scaled( size + QSize( 7, 0 ) ) : pm );
            check( P, "after setBannerImage", slotState( a ), slotState( b ) );
            break;
         }
         case 2: {   // a click with no target opens nothing; with a target it would open the browser, so only without
            if ( !a.toolTip().isEmpty() || !b.toolTip().isEmpty() ) break;
            QTest::mouseClick( &a, Qt::LeftButton ); QTest::mouseClick( &b, Qt::LeftButton );
            check( P, "after a click", slotState( a ), slotState( b ) );
            break;
         }
         }
         QCoreApplication::processEvents();
         check( P, "picture", picture( &a ), picture( &b ) );
      }
   }
   // the Glass theme and back (UiTheme, as Consed's Options > Glass Theme)
   ::AdSlotWidget a;
   ck::AdSlotWidget b;
   a.setAdInfo( "Title", "Sponsor", QUrl( "https://example.org" ) );
   b.setAdInfo( "Title", "Sponsor", QUrl( "https://example.org" ) );
   a.show(); b.show();
   exposed( &a, &b );
   const QByteArray abLightA = picture( &a );
   check( P, "classic picture", abLightA, picture( &b ) );
   ck::UiTheme::setGlassEnabled( true );
   QTest::qWait( 50 );
   const QByteArray abDarkA = picture( &a );
   check( P, "glass picture", abDarkA, s_bNegative ? abLightA : picture( &b ) );
   check( P, "glass differs from classic", n2( abDarkA != abLightA ), "1" );
   ck::UiTheme::setGlassEnabled( false );
   QTest::qWait( 50 );
   check( P, "classic again picture", picture( &a ), picture( &b ) );
   { QEvent e( QEvent::StyleChange ); QCoreApplication::sendEvent( &a, &e ); }
   { QEvent e( QEvent::StyleChange ); QCoreApplication::sendEvent( &b, &e ); }
   check( P, "after a style change picture", picture( &a ), picture( &b ) );
}

// ---------------------------------------------------------------- the music slot
template<class Music> QByteArray musicState( Music& music )
{
   QByteArray ab;
   for ( QLabel* p : music.template findChildren<QLabel*>() ) ab += "label [" + s8( p->text() ) + "] ";
   for ( QPushButton* p : music.template findChildren<QPushButton*>() )
      ab += "button [" + s8( p->text() ) + "] " + n2( p->minimumWidth() ) + "-" + n2( p->maximumWidth() ) + " ";
   for ( QSlider* p : music.template findChildren<QSlider*>() )
      ab += "slider " + n2( p->minimum() ) + ".." + n2( p->maximum() ) + " = " + n2( p->value() ) + " ";
   for ( QAudioOutput* p : music.template findChildren<QAudioOutput*>() ) ab += "volume " + QByteArray::number( p->volume(), 'g', 9 ) + " ";
   for ( QMediaPlayer* p : music.template findChildren<QMediaPlayer*>() ) {
      QString soSource = p->source().toString();
      soSource.replace( QDir::tempPath(), "TEMP" );
      ab += "loops " + n2( p->loops() ) + " source [" + s8( soSource ) + "] output " + n2( p->audioOutput() != nullptr ) + " ";
   }
   return ab;
}
// what the player was given to play: its bytes
template<class Music> QByteArray played( Music& music )
{
   QMediaPlayer* p = music.template findChild<QMediaPlayer*>();
   if ( !p || p->source().isEmpty() ) return "none";
   QFile f( p->source().toLocalFile() );
   if ( !f.open( QIODevice::ReadOnly ) ) return "cannot open";
   const QByteArray ab = f.readAll();
   return n2( ab.size() ) + " " + QCryptographicHash::hash( ab, QCryptographicHash::Md5 ).toHex();
}

QByteArray silentFrames( int n )
{
   QByteArray ab;
   for ( int i = 0; i < n; ++i ) {
      QByteArray frame( 417, '\0' );
      frame[ 0 ] = char( 0xFF ); frame[ 1 ] = char( 0xFB ); frame[ 2 ] = char( 0x90 );
      ab += frame;
   }
   return ab;
}
// a random file: maybe an ID3v2 tag in front (its size maybe wrong), maybe a footer
QByteArray randomTrack()
{
   const QByteArray abAudio = silentFrames( rnd( 30 ) );
   if ( rnd( 5 ) == 0 ) return abAudio;
   if ( rnd( 10 ) == 0 ) return QByteArray( "ID3" ).left( rnd( 4 ) );
   const quint32 nSize = rnd( 3 ) ? (quint32) rnd( 5000 ) : (quint32) rnd( 600000 );
   const bool bFooter = rnd( 3 ) == 0;
   QByteArray ab( "ID3", 3 );
   ab += char( 3 + rnd( 2 ) ); ab += char( 0 );
   ab += char( ( bFooter ? 0x10 : 0x00 ) | ( rnd( 4 ) ? 0 : 0x80 ) );
   quint32 nInHeader = nSize;
   switch ( rnd( 6 ) ) {
   case 0: nInHeader = s_rng.generate() & 0x0FFFFFFF; break;   // anything
   case 1: nInHeader = nSize + 1 + rnd( 20 ); break;            // past the end, maybe
   default: break;
   }
   for ( int nShift = 21; nShift >= 0; nShift -= 7 ) {
      quint8 c = ( nInHeader >> nShift ) & 0x7F;
      if ( rnd( 20 ) == 0 ) c |= 0x80;   // not synchsafe: the top bit is ignored
      ab += char( c );
   }
   QByteArray abTag( int( nSize ), 'T' );
   for ( int n = 0; n < abTag.size(); n += 1 + rnd( 100 ) ) abTag[ n ] = char( rnd( 256 ) );
   ab += abTag;
   if ( bFooter ) ab += QByteArray( "3DI\x04\x00\x10\x00\x00\x00\x00", 10 );
   return ab + abAudio;
}

void writeFile( const QString& soPath, const QByteArray& ab )
{
   QFile f( soPath );
   if ( f.open( QIODevice::WriteOnly ) ) f.write( ab );
}

template<class Music> void wheel( Music& music, int nDelta )
{
   QSlider* p = music.template findChild<QSlider*>();
   const QPointF pos( 5, 5 );
   QWheelEvent e( pos, pos, QPoint(), QPoint( 0, nDelta ), Qt::NoButton, Qt::NoModifier, Qt::NoScrollPhase, false );
   QCoreApplication::sendEvent( p, &e );
}

void musicSlots()
{
   const char* P = "music slot";
   ::MusicSlotWidget a;
   ck::MusicSlotWidget b;
   check( P, "start", musicState( a ), musicState( b ) );
   a.show(); b.show();
   exposed( &a, &b );
   check( P, "start picture", picture( &a ), picture( &b ) );
   const QStringList names = { "track.mp3", "Track Two.MP3", "牛猫.mp3", "no extension", "a.b.c.mp3" };
   for ( int nOp = 0; nOp < 600; ++nOp ) {
      switch ( rnd( 3 ) ) {
      case 0: {
         const int n = rnd( 101 );
         a.findChild<QSlider*>()->setValue( n ); b.findChild<QSlider*>()->setValue( s_bNegative ? qMin( 100, n + 1 ) : n );
         check( P, "after the slider", musicState( a ), musicState( b ) );
         break;
      }
      case 1: {
         const int nDelta = ( rnd( 2 ) ? 1 : -1 ) * ( 1 + rnd( 240 ) );
         wheel( a, nDelta ); wheel( b, nDelta );
         check( P, "after the wheel", musicState( a ), musicState( b ) );
         break;
      }
      case 2: {
         const QString soName = names[ rnd( names.size() ) ];
         const QString soPath = s_pDir->filePath( soName );
         const QByteArray abFile = randomTrack();
         const bool bThere = rnd( 8 ) != 0;
         QFile::remove( soPath );
         QFile::remove( QDir::tempPath() + "/consed_stripped_" + soName );
         if ( bThere ) writeFile( soPath, abFile );
         a.setTrackPath( soPath );
         const QByteArray abStateA = musicState( a ), abPlayedA = played( a );
         QFile::remove( QDir::tempPath() + "/consed_stripped_" + soName );
         if ( bThere ) {
            QByteArray abB = abFile;
            if ( s_bNegative && !abB.isEmpty() ) abB[ abB.size() - 1 ] = char( abB.at( abB.size() - 1 ) ^ 1 );
            writeFile( soPath, abB );
         }
         b.setTrackPath( soPath );
         check( P, "after setTrackPath", abStateA, musicState( b ) );
         check( P, "the bytes played", abPlayedA, played( b ) );
         break;
      }
      }
   }
   a.setTrackPath( QString() ); b.setTrackPath( QString() );
   QCoreApplication::processEvents();
   check( P, "end picture", picture( &a ), picture( &b ) );
}

// ---------------------------------------------------------------- the main window's drops
template<class AM> QByteArray amState( QWidget& window, AM& am )
{
   QByteArray ab = "drops " + n2( window.acceptDrops() ) + " children " + n2( window.children().size() );
   ab += " slots hidden " + n2( am.pAdSlot1_->isHidden() ) + n2( am.pAdSlot2_->isHidden() ) + n2( am.pMusicPlayer_->isHidden() );
   ab += " parents " + n2( am.pAdSlot1_->parentWidget() == &window ) + n2( am.pAdSlot2_->parentWidget() == &window ) +
         n2( am.pMusicPlayer_->parentWidget() == &window ) + n2( am.parent() == &window );
   ab += " slot1 " + slotState( *am.pAdSlot1_ ) + " slot2 " + slotState( *am.pAdSlot2_ ) + " music " + musicState( *am.pMusicPlayer_ );
   return ab;
}

struct Window {
   QWidget window;
   QLineEdit* pEdit;
   QLabel* pLabel;
   Window() : pEdit( new QLineEdit( &window ) ), pLabel( new QLabel( "label", &window ) ) { pLabel->move( 0, 40 ); }
   QWidget* target( int n ) { return n == 0 ? &window : n == 1 ? (QWidget*) pEdit : (QWidget*) pLabel; }
};

// a drag as the window system sends it: enter, maybe moves, and a drop or a leave; the events'
// results as text
QByteArray dragged( QWidget* pTarget, const QList<QUrl>& urls, int nMoves, bool bDrop, bool bText )
{
   QMimeData mime;
   if ( bText ) mime.setText( "text" );
   else mime.setUrls( urls );
   const QPoint pos( 3, 3 );
   const Qt::DropActions actions = Qt::CopyAction | Qt::MoveAction;
   QByteArray ab;
   QDragEnterEvent enter( pos, actions, &mime, Qt::LeftButton, Qt::NoModifier );
   enter.setAccepted( false );
   bool bSent = QCoreApplication::sendEvent( pTarget, &enter );   // (before isAccepted(): the order of + is not fixed)
   ab += "enter " + n2( bSent ) + n2( enter.isAccepted() );
   if ( !enter.isAccepted() ) return ab;   // (the window system sends nothing more there)
   for ( int n = 0; n < nMoves; ++n ) {
      QDragMoveEvent move( pos + QPoint( n, 0 ), actions, &mime, Qt::LeftButton, Qt::NoModifier );
      move.setAccepted( false );
      bSent = QCoreApplication::sendEvent( pTarget, &move );
      ab += " move " + n2( bSent ) + n2( move.isAccepted() );
   }
   if ( bDrop ) {
      QDropEvent drop( QPointF( pos ), actions, &mime, Qt::LeftButton, Qt::NoModifier );
      drop.setAccepted( false );
      bSent = QCoreApplication::sendEvent( pTarget, &drop );
      ab += " drop " + n2( bSent ) + n2( drop.isAccepted() );
   }
   else {
      QDragLeaveEvent leave;
      ab += " leave " + n2( QCoreApplication::sendEvent( pTarget, &leave ) );
   }
   return ab;
}

void adAndMusic()
{
   const char* P = "ad and music";
   Window wa, wb, otherA, otherB;
   ::adAndMusic_qt a( &wa.window );
   ck::adAndMusic_qt b( &wb.window );
   check( P, "made", amState( wa.window, a ), amState( wb.window, b ) );
   wa.window.show(); wb.window.show(); otherA.window.show(); otherB.window.show();
   exposed( &wa.window, &wb.window );
   QTest::qWait( 200 );   // the ad fetch fails (no server)
   check( P, "after the fetch", amState( wa.window, a ), amState( wb.window, b ) );
   const QStringList names = { "a.mp3", "B.MP3", "c.Mp3", "d.txt", "e.mp3.txt", "f.wav", ".mp3", "g mp3" };
   for ( const QString& so : names ) writeFile( s_pDir->filePath( so ), silentFrames( 3 ) );
   for ( int nOp = 0; nOp < 400; ++nOp ) {
      QList<QUrl> urls;
      for ( int n = rnd( 4 ); n > 0; --n ) {
         const QString soName = names[ rnd( names.size() ) ];
         urls << ( rnd( 6 ) ? QUrl::fromLocalFile( s_pDir->filePath( soName ) ) : QUrl( "https://example.org/" + soName ) );
      }
      QList<QUrl> urlsB = urls;
      if ( s_bNegative )
         for ( QUrl& url : urlsB ) url = QUrl( url.toString().replace( ".mp3", ".mp4", Qt::CaseInsensitive ) );
      const int nTarget = rnd( 3 ), nMoves = rnd( 3 );
      const bool bDrop = rnd( 4 ) != 0, bText = urls.isEmpty() && rnd( 2 );
      const bool bOther = rnd( 6 ) == 0;   // on another window: never taken
      const QByteArray abA = dragged( bOther ? otherA.target( nTarget ) : wa.target( nTarget ), urls, nMoves, bDrop, bText );
      const QByteArray abB = dragged( bOther ? otherB.target( nTarget ) : wb.target( nTarget ), urlsB, nMoves, bDrop, bText );
      check( P, "the drag", abA, abB );
      check( P, "after the drag", amState( wa.window, a ), amState( wb.window, b ) );
      check( P, "text field", s8( wa.pEdit->text() ), s8( wb.pEdit->text() ) );
      check( P, "other text field", s8( otherA.pEdit->text() ), s8( otherB.pEdit->text() ) );
   }
   a.pMusicPlayer_->setTrackPath( QString() ); b.pMusicPlayer_->setTrackPath( QString() );
}

}   // namespace

int main( int argc, char** argv )
{
   if ( !qEnvironmentVariableIsSet( "QT_QPA_PLATFORM" ) ) qputenv( "QT_QPA_PLATFORM", "offscreen" );
   QTemporaryDir dirSettings;   // UiTheme's setting: never the user's
   qputenv( "XDG_CONFIG_HOME", dirSettings.path().toLocal8Bit() );
   QSettings::setDefaultFormat( QSettings::IniFormat );
   QSettings::setPath( QSettings::IniFormat, QSettings::UserScope, dirSettings.path() );
   QApplication app( argc, argv );
   app.setOrganizationName( QStringLiteral( "CowKitTest" ) );
   app.setApplicationName( QStringLiteral( "slots_consed_diff" ) );
   s_bNegative = argc > 1 && qstrcmp( argv[ 1 ], "--negative" ) == 0;
   QTemporaryDir dir;
   s_pDir = &dir;
   QNetworkProxy::setApplicationProxy( QNetworkProxy( QNetworkProxy::HttpProxy, QStringLiteral( "127.0.0.1" ), 1 ) );
   int nBoxes = 0;
   QTimer timerBoxes;
   QObject::connect( &timerBoxes, &QTimer::timeout, [&nBoxes]() {
      if ( QWidget* p = QApplication::activeModalWidget() ) { p->close(); ++nBoxes; }
   } );
   timerBoxes.start( 50 );
   ck::UiTheme::setUpApplicationTheme();
   adSlots();
   musicSlots();
   adAndMusic();
   int nDiffs = 0;
   for ( auto it = s_mapDiffs.cbegin(); it != s_mapDiffs.cend(); ++it ) nDiffs += it.value();
   std::printf( "%ld checks, %d differences (message boxes closed: %d)\n", s_nChecks, nDiffs, nBoxes );
   if ( !s_bNegative ) return nDiffs;
   int nMissing = 0;
   for ( const char* szPart : { "ad slot", "music slot", "ad and music" } ) {
      int n = 0;
      for ( auto it = s_mapDiffs.cbegin(); it != s_mapDiffs.cend(); ++it )
         if ( it.key().startsWith( szPart ) ) n += it.value();
      std::printf( "negative: %-14s %d differences\n", szPart, n );
      if ( n == 0 ) ++nMissing;
   }
   return nMissing;
}
