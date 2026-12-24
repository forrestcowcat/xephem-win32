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
// rhiPerfOverlay_qt.cpp -- Qt port only (29.2.5.06).  See rhiPerfOverlay_qt.h.
// Windows first, as the port's other Windows files (the tree's assert.h,
// pulled in by Qt's headers, brings "using namespace std", after which
// windows.h's byte clashes with std::byte)
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <pdh.h>
#include <pdhmsg.h>
#ifdef _MSC_VER
#pragma comment( lib, "pdh.lib" )
#endif
#endif
#include <cowkit_originals/rhi/rhiPerfOverlay_qt.h>
#include <cowkit_originals/settings/UiSettings_qt.h>   // CowKit 0.3.0
#include <cowkit_originals/rhi/rhiCornerSwitch_qt.h>   // [patched] Qt port (29.2.5.22)
#include <QByteArray>
#include <QColor>
#include <QDir>
#include <QFile>
#include <QFont>
#include <QFontDatabase>
#include <QFontMetrics>
#include <QPainter>
#include <QLinearGradient>
#include <QPolygon>
#include <QPainterPath>
#include <cmath>
#include <QStringList>
#include <algorithm>
#include <limits>
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <functional>
#include <map>
#include <mutex>
#include <thread>
#include <vector>

namespace cowkit::originals {


// ---------------------------------------------------------------------------
// the GPU's load
// ---------------------------------------------------------------------------

namespace {

#ifdef _WIN32
// the "GPU Engine" counters: one instance per process and engine, named
// pid_N_luid_0xA_0xB_phys_0_eng_N_engtype_3D; Task Manager's GPU graph is
// the sum over the processes of one GPU (luid)
class PdhGpuLoadQt {
public:
   PdhGpuLoadQt()
   {
      if ( PdhOpenQueryW( nullptr, 0, &query_ ) != ERROR_SUCCESS ) { query_ = nullptr; return; }
      if ( PdhAddEnglishCounterW( query_, L"\\GPU Engine(*engtype_3D)\\Utilization Percentage",
                                  0, &counter_ ) != ERROR_SUCCESS ) {
         PdhCloseQuery( query_ );
         query_ = nullptr;
         return;
      }
      PdhCollectQueryData( query_ );   // (a rate: the first sample has no value)
   }
   ~PdhGpuLoadQt() { if ( query_ ) PdhCloseQuery( query_ ); }

   int nSample()
   {
      if ( !query_ ) return -1;
      if ( PdhCollectQueryData( query_ ) != ERROR_SUCCESS ) return -1;
      DWORD dwBytes = 0, dwCount = 0;
      PDH_STATUS status = PdhGetFormattedCounterArrayW( counter_, PDH_FMT_DOUBLE | PDH_FMT_NOCAP100,
                                                        &dwBytes, &dwCount, nullptr );
      if ( status != (PDH_STATUS) PDH_MORE_DATA || dwBytes == 0 ) return -1;
      std::vector<unsigned char> aBuffer( dwBytes );
      PDH_FMT_COUNTERVALUE_ITEM_W* pItems = (PDH_FMT_COUNTERVALUE_ITEM_W*) aBuffer.data();
      status = PdhGetFormattedCounterArrayW( counter_, PDH_FMT_DOUBLE | PDH_FMT_NOCAP100,
                                             &dwBytes, &dwCount, pItems );
      if ( status != ERROR_SUCCESS ) return -1;
      std::map<std::wstring, double> mapPerGpu;
      for( DWORD n = 0; n < dwCount; ++n ) {
         if ( pItems[ n ].FmtValue.CStatus != PDH_CSTATUS_VALID_DATA &&
              pItems[ n ].FmtValue.CStatus != PDH_CSTATUS_NEW_DATA ) continue;
         const std::wstring soName( pItems[ n ].szName ? pItems[ n ].szName : L"" );
         // the GPU: "luid_0x..._0x..."
         std::wstring soGpu;
         const size_t nLuid = soName.find( L"luid_" );
         if ( nLuid != std::wstring::npos ) {
            const size_t nPhys = soName.find( L"_phys", nLuid );
            soGpu = soName.substr( nLuid, nPhys == std::wstring::npos ? std::wstring::npos : nPhys - nLuid );
         }
         mapPerGpu[ soGpu ] += pItems[ n ].FmtValue.doubleValue;
      }
      double dMax = 0.0;
      for( const auto& pair : mapPerGpu ) dMax = std::max( dMax, pair.second );
      return std::min( 100, int( dMax + 0.5 ) );
   }

private:
   PDH_HQUERY query_ = nullptr;
   PDH_HCOUNTER counter_ = nullptr;
};
#else
// AMD's Linux driver: gpu_busy_percent of each card (the busiest)
int nLinuxGpuBusy_qt()
{
   int nMax = -1;
   const QStringList aCards = QDir( "/sys/class/drm" ).entryList( { "card*" }, QDir::Dirs );
   for( const QString& soCard : aCards ) {
      QFile file( "/sys/class/drm/" + soCard + "/device/gpu_busy_percent" );
      if ( !file.open( QIODevice::ReadOnly ) ) continue;
      bool bOk = false;
      const int n = QByteArray( file.readAll() ).trimmed().toInt( &bOk );
      if ( bOk ) nMax = std::max( nMax, n );
   }
   return nMax;
}
#endif


// the thread that samples once a second
class GpuLoadThreadQt {
public:
   GpuLoadThreadQt() : thread_( [this]() { run(); } ) {}
   ~GpuLoadThreadQt()
   {
      {
         std::lock_guard<std::mutex> lock( mutex_ );
         bStop_ = true;
      }
      condition_.notify_all();
      thread_.join();
   }
   int nPercent() const { return nPercent_.load(); }

private:
   void run()
   {
#ifdef _WIN32
      PdhGpuLoadQt pdh;
#endif
      std::unique_lock<std::mutex> lock( mutex_ );
      while( !bStop_ ) {
         lock.unlock();
#ifdef _WIN32
         nPercent_.store( pdh.nSample() );
#else
         nPercent_.store( nLinuxGpuBusy_qt() );
#endif
         lock.lock();
         condition_.wait_for( lock, std::chrono::seconds( 1 ), [this]() { return bStop_; } );
      }
   }

   std::atomic<int> nPercent_{ -1 };
   std::mutex mutex_;
   std::condition_variable condition_;
   bool bStop_ = false;
   std::thread thread_;
};

}   // namespace


int GpuLoadQt :: nPercent()
{
#ifdef _WIN32
   // [patched] Qt port (29.2.5.16): on Windows the thread is never stopped:
   // it ends with the process (was a static GpuLoadThreadQt, stopped and
   // joined by its destructor at exit).  Made after GuiApp::mainLoop had
   // registered terminateProcessAtExit_msvc (guiapp.cpp), its destructor
   // ran before that one, and the join at exit hung: consed's window closed
   // but the process stayed and the terminal got no prompt (the user, with
   // 29.2.5.14; since 29.2.5.06).  Now nothing of it runs at exit, and
   // TerminateProcess ends the thread with the rest.
   static GpuLoadThreadQt* pThread = new GpuLoadThreadQt;
   return pThread->nPercent();
#else
   static GpuLoadThreadQt thread;   // (stopped at exit)
   return thread.nPercent();
#endif
}


// ---------------------------------------------------------------------------
// the display
// ---------------------------------------------------------------------------

// [patched] Qt port (29.2.5.15): how long narrowing / widening takes
static const qint64 nAnimationNs_qt = 320LL * 1000 * 1000;


PerfOverlayQt :: PerfOverlayQt()
{
   timer_.start();
}


bool PerfOverlayQt :: bEnabled()
{
   static const bool bOn =
      qgetenv( UiSettings::envName( "RHI_OVERLAY" ).constData() ).trimmed().toLower() != "off";
   return bOn;
}


// [patched] Qt port (29.2.5.40): the height an area needs for nLines of the
// corner display: makeImage's own rule (the lines and their padding fit in
// the area's height less 8)
int PerfOverlayQt :: nCornerAreaHeight( const QFont& font, int nLines )
{
   const QFontMetrics fm( font );
   const int nPad = 4;
   return nLines * fm.height() + 2 * nPad + 8;
}


void PerfOverlayQt :: frame()
{
   const qint64 nNow = timer_.nsecsElapsed();
   aFrameTimes_.push_back( nNow );
   const qint64 nTenSeconds = 10LL * 1000 * 1000 * 1000;
   while( !aFrameTimes_.empty() && aFrameTimes_.front() < nNow - nTenSeconds )
      aFrameTimes_.pop_front();
   // [patched] Qt port (29.2.5.15): while narrowing / widening, every frame
   // [patched] Qt port (29.2.5.22): and while the display hides / shows
   if ( nAnimationStart_ >= 0 || nModeAnimationStart_ >= 0 || nLastImageTime_ < 0 ||
        nNow - nLastImageTime_ >= 500LL * 1000 * 1000 ) {
      nLastImageTime_ = nNow;
      makeImage();
   }
}


const QImage& PerfOverlayQt :: image( bool& bChanged )
{
   if ( image_.isNull() ) makeImage();
   bChanged = bImageChanged_;
   bImageChanged_ = false;
   return image_;
}


// [patched] Qt port (29.2.5.22): the display, then its triangle
void PerfOverlayQt :: makeImage()
{
   rectFloatCrop_ = QRect();
   rectFloatArrowSpot_ = QRect();
   makeContentImage();
   if ( rectFloatCrop_.isNull() ) rectFloatCrop_ = image_.rect();   // (no columns: all of it)
   addTriangle();
}


// CowKit 0.37.35.55.04 (requested by Forrest Cowcat), from Nestopia Qt 1.540.67: was the number of frames in the
// last second; but a steady 60.1 frames a second puts 61 of them there (60 intervals of 16.64 ms make 0.998 s), so
// the display said 61. Now the intervals between the frames of the last second over the time from the first to
// the last of them. No frame, or one, in the last second: 0.
int PerfOverlayQt :: nFramesPerSecond( const std::deque<qint64>& aFrameTimes, qint64 nNow )
{
   const qint64 nOneSecond = 1000LL * 1000 * 1000;
   int nFrames = 0;
   qint64 nFirst = 0;
   qint64 nLast = 0;
   for( auto it = aFrameTimes.rbegin(); it != aFrameTimes.rend() && *it >= nNow - nOneSecond; ++it ) {
      if ( nFrames++ == 0 ) nLast = *it;
      nFirst = *it;
   }
   if ( nFrames < 2 || nLast <= nFirst ) return 0;
   return int( double( nFrames - 1 ) * double( nOneSecond ) / double( nLast - nFirst ) + 0.5 );
}


void PerfOverlayQt :: setCornerFont( const QFont& font )
{
   // CowKit 0.37.35.55.04, from Nestopia Qt: the display made again with it (was: from the next half second)
   if ( bCornerFontSet_ && font == fontCorner_ ) return;
   fontCorner_ = font;
   bCornerFontSet_ = true;
   if ( !image_.isNull() ) makeImage();
}


void PerfOverlayQt :: makeContentImage()
{
   const qint64 nNow = timer_.nsecsElapsed();

   // FPS: the frames of the last second (CowKit 0.37.35.55.04: their intervals, nFramesPerSecond)
   const int nFramesLastSecond = nFramesPerSecond( aFrameTimes_, nNow );

   // 1% low: the slowest 1% of the frame times of the last 10 seconds
   std::vector<qint64> aIntervals;
   for( size_t n = 1; n < aFrameTimes_.size(); ++n )
      aIntervals.push_back( aFrameTimes_[ n ] - aFrameTimes_[ n - 1 ] );
   QString soLow = "-";
   if ( !aIntervals.empty() ) {
      std::sort( aIntervals.begin(), aIntervals.end(), std::greater<qint64>() );
      const size_t nWorst = std::max<size_t>( 1, aIntervals.size() / 100 );
      double dSum = 0.0;
      for( size_t n = 0; n < nWorst; ++n ) dSum += double( aIntervals[ n ] );
      const double dMean = dSum / double( nWorst );
      if ( dMean > 0.0 ) soLow = QString::number( int( 1e9 / dMean + 0.5 ) );
   }
   const int nGpu = GpuLoadQt::nPercent();
   if ( bPlaced_ ) {
      makePlacedImage( nFramesLastSecond, soLow, nGpu );
      return;
   }

   const QString soFps = QString( "%1 FPS" ).arg( nFramesLastSecond );
   const QString soLowLine = QString( "1% low %1" ).arg( soLow );
   const QString soGpu = nGpu >= 0 ? QString( "GPU %1%" ).arg( nGpu ) : QString( "GPU n/a" );
   soText_ = soApi_ + "  " + soHdr_ + '\n' + soFps + '\n' + soLowLine + '\n' + soGpu;   // CowKit 0.37.35.55.04
   QFont font = QFontDatabase::systemFont( QFontDatabase::FixedFont );
   font.setPointSize( 9 );
   font.setBold( true );
   if ( bCornerFontSet_ ) font = fontCorner_;   // (29.2.5.07) the window's font
   const QFontMetrics fm( font );
   // four lines, or as many as the area's height takes
   const int nPad = 4;
   // [patched] Qt port (29.2.5.11): HDR on / off after the API (was soApi_ alone)
   const QString soApiHdr = soApi_ + "  " + soHdr_;
   QStringList aLines = { soApiHdr, soFps, soLowLine, soGpu };
   QList<int> aColorIndexes = { 0, 1, 2, 3 };
   const int nRoom = sizeArea_.isEmpty() ? 1 << 20 : sizeArea_.height() - 8;
   rectArrowSpot_ = QRect();   // [patched] Qt port (29.2.5.17): only the grids have the arrow
   if ( 4 * fm.height() + 2 * nPad <= nRoom ) {
      // [patched] Qt port (29.2.5.20): four lines (Assembly View): the API
      // alone in the left column: as a grid that narrows and widens (was
      // the four lines, right aligned)
      makeCornerGridImage( true, font, soFps, soLowLine, soGpu );
      return;
   }
   if ( 4 * fm.height() + 2 * nPad > nRoom ) {
      aLines = { soApiHdr + "  " + soGpu, soFps + "  " + soLowLine };
      aColorIndexes = { 0, 1 };
      if ( 2 * fm.height() + 2 * nPad <= nRoom ) {
         // [patched] Qt port (29.2.5.17): two lines are three columns (the
         // trace window): as a grid that narrows and widens, as Aligned
         // Reads' (was the two lines, right aligned)
         makeCornerGridImage( false, font, soFps, soLowLine, soGpu );
         return;
      }
      if ( 2 * fm.height() + 2 * nPad > nRoom ) {
         aLines = { soApiHdr + "  " + soFps + "  " + soLowLine + "  " + soGpu };
         aColorIndexes = { 1 };
      }
   }
   int nWidth = 0;
   for( const QString& so : aLines ) nWidth = std::max( nWidth, fm.horizontalAdvance( so ) );
   const QSize size( nWidth + 2 * nPad, int( aLines.size() ) * fm.height() + 2 * nPad );

   QImage image( size, QImage::Format_ARGB32_Premultiplied );
   image.fill( QColor( 0, 0, 0, 150 ) );   // a dark, see-through plate
   {
      QPainter painter( &image );
      painter.setFont( font );
      // [patched] Qt port (29.2.5.13): the window's colors (setCornerColors;
      // was QColor( 255, 220, 0 ), QColor( 0, 255, 120 ) twice,
      // QColor( 255, 140, 60 ))
      const QColor aColors[] = { colorCornerApi_, colorCornerFps_,
                                 colorCornerFps_, colorCornerGpu_ };
      if ( aLines.size() == 1 ) {
         // [patched] Qt port (29.2.5.14): one line (a low trace area): each
         // part in its own color, as on more lines (was all of it in the
         // FPS color)
         const QString aParts[] = { soApiHdr + "  ", soFps + "  " + soLowLine + "  ", soGpu };
         const QColor aPartColors[] = { colorCornerApi_, colorCornerFps_, colorCornerGpu_ };
         int nX = size.width() - nPad - fm.horizontalAdvance( aLines[ 0 ] );   // right aligned
         for( int n = 0; n < 3; ++n ) {
            painter.setPen( aPartColors[ n ] );
            painter.drawText( nX, nPad + fm.ascent(), aParts[ n ] );
            nX += fm.horizontalAdvance( aParts[ n ] );
         }
      }
      else
      for( int n = 0; n < aLines.size(); ++n ) {
         painter.setPen( aColors[ aColorIndexes[ n ] ] );
         const int nX = size.width() - nPad - fm.horizontalAdvance( aLines[ n ] );   // right aligned
         painter.drawText( nX, nPad + n * fm.height() + fm.ascent(), aLines[ n ] );
      }
   }
   image_ = image;
   bImageChanged_ = true;
}


// [patched] Qt port (29.2.5.17): the corner display's two lines (the trace
// window) as a grid of three columns that narrows to two and widens again,
// as the placed display does (makePlacedImage; the user: the same for every
// display with three columns).  Column 1 the API, column 2 HDR on / off
// over FPS, column 3 the GPU load over 1% low; each column as wide as its
// widest possible item, the items left aligned in it.  The dark plate
// behind the text is as wide as the columns shown, and narrows / widens
// smoothly with them; the image keeps one size (the wide plate and room
// for the arrow on its left), so the corner it sits in does not move.  The
// arrow: left of the plate, its point at the plate's vertical middle, in
// line 1's color, half transparent.
// [patched] Qt port (29.2.5.20): bFourLines: the corner's four lines
// (Assembly View; the user: wherever the left column is the API alone):
// column 1 the API, column 2 HDR / FPS / 1% low / GPU one under the other;
// narrowing and widening the same way, the right column never moves.
void PerfOverlayQt :: makeCornerGridImage( bool bFourLines, const QFont& font, const QString& soFps,
                                           const QString& soLowItem, const QString& soGpu )
{
   const QFontMetrics fm( font );
   const int nPad = 4;
   const int nH = fm.height();
   const int nGap = std::max( 2, nH / 3 );
   const int nArrowRoom = nH + nGap + 1;   // left of the plate
   const int nSep = fm.horizontalAdvance( QStringLiteral( "  " ) );
   const int nCol1 = fm.horizontalAdvance( soApi_ );
   const int nCol3 = std::max( { fm.horizontalAdvance( QStringLiteral( "GPU 100%" ) ),
                                 fm.horizontalAdvance( QStringLiteral( "1% low 999" ) ),
                                 fm.horizontalAdvance( soGpu ), fm.horizontalAdvance( soLowItem ) } );
   int nCol2 = std::max( { fm.horizontalAdvance( QStringLiteral( "HDR off" ) ),
                           fm.horizontalAdvance( QStringLiteral( "HDR on" ) ),
                           fm.horizontalAdvance( QStringLiteral( "999 FPS" ) ),
                           fm.horizontalAdvance( soFps ), fm.horizontalAdvance( soApi_ ) } );
   if ( bFourLines ) nCol2 = std::max( nCol2, nCol3 );   // (1% low and GPU are in it too)
   const int nWidth = nArrowRoom + nPad + nCol1 + nSep + nCol2 + ( bFourLines ? 0 : nSep + nCol3 ) + nPad;
   const int nHeight = ( bFourLines ? 4 : 2 ) * nH + 2 * nPad;
   const int nX3 = nWidth - nPad - nCol3;   // (two lines only)
   const int nX2 = bFourLines ? nWidth - nPad - nCol2 : nX3 - nSep - nCol2;
   const int nX1 = nX2 - nSep - nCol1;
   const int nBaseline1 = nPad + fm.ascent();
   const int nBaseline2 = nPad + nH + fm.ascent();
   const int nBaseline3 = nPad + 2 * nH + fm.ascent();
   const int nBaseline4 = nPad + 3 * nH + fm.ascent();

   const bool bHdrOn = soHdr_ == QLatin1String( "HDR on" );
   const double dNarrow = dNarrowness();
   const double dPhase = bNarrow_ ? dNarrow : 1.0 - dNarrow;
   const double dGlow = ( nAnimationStart_ >= 0 ) ? std::sin( 3.14159265358979 * dPhase ) : 0.0;
   // the plate's left edge: column 1's or column 2's, smoothly between
   const double dPlateLeft = ( nX1 - nPad ) + ( nX2 - nX1 ) * dNarrow;

   QImage image( QSize( nWidth, nHeight ), QImage::Format_ARGB32_Premultiplied );
   image.fill( Qt::transparent );
   {
      QPainter painter( &image );
      painter.setFont( font );
      painter.fillRect( QRectF( dPlateLeft, 0, nWidth - dPlateLeft, nHeight ),
                        QColor( 0, 0, 0, 150 ) );   // a dark, see-through plate
      // the text on a layer of its own (29.2.5.19), so that the light
      // passing over it lights the text only, not the plate
      QImage imageText( image.size(), QImage::Format_ARGB32_Premultiplied );
      imageText.fill( Qt::transparent );
      QPainter painterText( &imageText );
      painterText.setFont( font );
      auto drawItem = [&]( const QString& so, double dX, int nBaseline, const QColor& colorItem,
                           double dAlpha, bool bAnimated ) {
         if ( dAlpha <= 0.0 ) return;
         if ( bAnimated && dGlow > 0.0 ) {
            QColor colorGlow = colorItem.lighter( 150 );
            colorGlow.setAlphaF( float( 0.22 * dGlow * dAlpha ) );
            painterText.setPen( colorGlow );
            static const int aaOffsets[][ 2 ] = { { -2, 0 }, { 2, 0 }, { 0, -2 }, { 0, 2 },
                                                  { -1, -1 }, { 1, -1 }, { -1, 1 }, { 1, 1 } };
            for( const auto& offset : aaOffsets )
               painterText.drawText( QPointF( dX + offset[ 0 ], nBaseline + offset[ 1 ] ), so );
         }
         QColor color = colorItem;
         color.setAlphaF( float( dAlpha ) );
         painterText.setPen( color );
         painterText.drawText( QPointF( dX, nBaseline ), so );
      };
      if ( bFourLines ) {
         // (29.2.5.20) the right column: each line in its color, as before
         drawItem( soFps, nX2, nBaseline2, colorCornerFps_, 1.0, false );
         drawItem( soLowItem, nX2, nBaseline3, colorCornerFps_, 1.0, false );
         drawItem( soGpu, nX2, nBaseline4, colorCornerGpu_, 1.0, false );
      }
      else {
      // line 1 in the API's color (the GPU load too, as on two lines
      // before), line 2 in the FPS color; the right two columns never move
      drawItem( soGpu, nX3, nBaseline1, colorCornerApi_, 1.0, false );
      drawItem( soLowItem, nX3, nBaseline2, colorCornerFps_, 1.0, false );
      drawItem( soFps, nX2, nBaseline2, colorCornerFps_, 1.0, false );
      }
      if ( bHdrOn ) {
         drawItem( soHdr_, nX2, nBaseline1, colorCornerApi_, 1.0, false );
         drawItem( soApi_, nX1 + ( nSep * 0.75 ) * dNarrow, nBaseline1, colorCornerApi_, 1.0 - dNarrow, true );
      }
      else {
         drawItem( soHdr_, nX2, nBaseline1, colorCornerApi_, 1.0 - dNarrow, true );
         drawItem( soApi_, nX1 + ( nX2 - nX1 ) * dNarrow, nBaseline1, colorCornerApi_, 1.0, true );
      }
      // the light passing over the text
      if ( dGlow > 0.0 ) {
         const double dFrom = bNarrow_ ? nX1 : nWidth;
         const double dTo = bNarrow_ ? nWidth : nX1;
         const double dCenter = dFrom + ( dTo - dFrom ) * dPhase;
         const double dHalf = nH * 1.5;
         QLinearGradient gradient( dCenter - dHalf, 0, dCenter + dHalf, 0 );
         gradient.setColorAt( 0.0, QColor( 255, 255, 255, 0 ) );
         gradient.setColorAt( 0.5, QColor( 255, 255, 255, int( 110 * dGlow ) ) );
         gradient.setColorAt( 1.0, QColor( 255, 255, 255, 0 ) );
         painterText.setCompositionMode( QPainter::CompositionMode_SourceAtop );
         painterText.fillRect( QRectF( dCenter - dHalf, 0, 2 * dHalf, nHeight ), gradient );
         painterText.setCompositionMode( QPainter::CompositionMode_SourceOver );
      }
      painterText.end();
      // the text on the plate; what leaves the plate (column 1 fading over
      // its edge) goes under it
      painter.save();
      painter.setClipRect( QRectF( dPlateLeft, 0, nWidth - dPlateLeft, nHeight ) );
      painter.drawImage( 0, 0, imageText );
      painter.restore();
      // the arrow, left of the plate
      const int nPlateLeft = int( dPlateLeft + 0.5 );
      const int nArrowLeft = nPlateLeft - nGap - nH;
      const int nTargetPlateLeft = bNarrow_ ? nX2 - nPad : nX1 - nPad;
      rectArrowSpot_ = QRect( QPoint( std::max( 0, nTargetPlateLeft - nGap - nH ), 0 ),
                              QPoint( nTargetPlateLeft + nH, nHeight - 1 ) );
      // [patched] Qt port (29.2.5.22): the floating window's part: the plate
      // as wide as it is now (two or three columns, and between them while
      // it moves) and the arrow's room left of it; the arrow's spot there:
      // the window's left edge, to the plate
      {
         const int nCropLeft = std::max( 0, nArrowLeft );
         rectFloatCrop_ = QRect( QPoint( nCropLeft, 0 ), QPoint( nWidth - 1, nHeight - 1 ) );
         rectFloatArrowSpot_ = QRect( 0, 0, nPlateLeft - nCropLeft + nH / 2, nHeight );
      }
      if ( bHover_ && nArrowLeft >= 0 ) {
         QColor colorArrow = colorCornerApi_;
         // [patched] Qt port (29.2.5.18): as opaque as the plate (150 / 255,
         // the user's request; was 0.5)
         colorArrow.setAlphaF( float( std::min( 1.0, 150.0 / 255.0 + 0.35 * dGlow ) ) );
         const int nMiddle = nHeight / 2;
         const int nQuarter = nH / 4;
         QPolygon polygon;
         if ( !bNarrow_ )
            polygon << QPoint( nArrowLeft, nMiddle - nQuarter ) << QPoint( nArrowLeft, nMiddle + nQuarter )
                    << QPoint( nArrowLeft + nH, nMiddle );
         else
            polygon << QPoint( nArrowLeft + nH, nMiddle - nQuarter ) << QPoint( nArrowLeft + nH, nMiddle + nQuarter )
                    << QPoint( nArrowLeft, nMiddle );
         painter.setPen( colorArrow );
         painter.setBrush( colorArrow );
         painter.drawPolygon( polygon );
      }
   }
   if ( nAnimationStart_ >= 0 && timer_.nsecsElapsed() - nAnimationStart_ >= nAnimationNs_qt )
      nAnimationStart_ = -1;
   image_ = image;
   bImageChanged_ = true;
}


// [patched] Qt port (29.2.5.13)
void PerfOverlayQt :: setCornerColors( const QColor& colorApi, const QColor& colorFps,
                                       const QColor& colorGpu )
{
   colorCornerApi_ = colorApi;
   colorCornerFps_ = colorFps;
   colorCornerGpu_ = colorGpu;
   if ( !image_.isNull() ) makeImage();
}


// [patched] Qt port (29.2.5.11)
void PerfOverlayQt :: setHdr( bool bHdr )
{
   if ( bNoHdr_ ) return;   // CowKit 0.37.35.55.04
   const QString so = bHdr ? QStringLiteral( "HDR on" ) : QStringLiteral( "HDR off" );
   if ( so == soHdr_ ) return;
   soHdr_ = so;
   makeImage();
}


// CowKit 0.37.35.55.04 (requested by Forrest Cowcat), from Nestopia Qt 1.540.101
void PerfOverlayQt :: setNoHdr()
{
   if ( bNoHdr_ ) return;
   bNoHdr_ = true;
   soHdr_.clear();
   if ( !image_.isNull() ) makeImage();
}


void PerfOverlayQt :: setAreaSize( const QSize& size )
{
   if ( size == sizeArea_ ) return;
   sizeArea_ = size;
   makeImage();
}


// [patched] Qt port (29.2.5.10): colorLastLine (the last line's own color)
void PerfOverlayQt :: setPlacement( const QRect& rect, int nBaselineY, int nLastLineLeft,
                                    const QFont& font, const QColor& color,
                                    const QColor& colorLastLine )
{
   const QColor colorLast = colorLastLine.isValid() ? colorLastLine : color;
   if ( bPlaced_ && rect == rectPlacement_ && nBaselineY == nBaselineY_ &&
        nLastLineLeft == nLastLineLeft_ && font == fontPlaced_ && color == colorPlaced_ &&
        colorLast == colorPlacedLastLine_ )
      return;
   colorPlacedLastLine_ = colorLast;
   bPlaced_ = true;
   rectPlacement_ = rect;
   nBaselineY_ = nBaselineY;
   nLastLineLeft_ = nLastLineLeft;
   fontPlaced_ = font;
   colorPlaced_ = color;
   makeImage();
}


// [patched] Qt port (29.2.5.15): narrowing / widening the placed display

double PerfOverlayQt :: dNarrowness() const
{
   if ( nAnimationStart_ < 0 ) return bNarrow_ ? 1.0 : 0.0;
   double dT = double( timer_.nsecsElapsed() - nAnimationStart_ ) / double( nAnimationNs_qt );
   dT = std::min( 1.0, std::max( 0.0, dT ) );
   const double dEased = dT * dT * ( 3.0 - 2.0 * dT );   // smoothstep
   return bNarrow_ ? dEased : 1.0 - dEased;
}


bool PerfOverlayQt :: bArrowSpotContains( const QPoint& pointInArea ) const
{
   // [patched] Qt port (29.2.5.22): only while the display is shown
   if ( eMode_ != modeShown_qt || nModeAnimationStart_ >= 0 ) return false;
   // (29.2.5.17: the corner too; the spot is in the image)
   const QPoint pointImage = pointInArea - ( bPlaced_ ? rectPlacement_.topLeft() : pointCornerImage_ );
   return !rectArrowSpot_.isEmpty() && rectArrowSpot_.contains( pointImage );
}


bool PerfOverlayQt :: bSetHover( bool bHover )
{
   if ( bHover == bHover_ ) return false;
   bHover_ = bHover;
   makeImage();
   return true;
}


void PerfOverlayQt :: toggleNarrow()
{
   bNarrow_ = !bNarrow_;
   nAnimationStart_ = timer_.nsecsElapsed();
   makeImage();
}


// the API's short name, for the narrow place
static QString soShortApi_qt( const QString& soApi )
{
   if ( soApi == QLatin1String( "Direct3D 11" ) ) return QStringLiteral( "D3D11" );
   if ( soApi == QLatin1String( "Direct3D 12" ) ) return QStringLiteral( "D3D12" );
   return soApi;
}


// [patched] Qt port (29.2.5.21): Aligned Reads' plate almost clear (1 / 255,
// the user's request; was 150 / 255 as the corner's, 29.2.5.19); its arrow
// stays 150 / 255
static const int nPlacedPlateAlpha_qt = 1;

void PerfOverlayQt :: makePlacedImage( int nFps, const QString& soLow, int nGpu )
{
   const QSize size = rectPlacement_.size().expandedTo( QSize( 1, 1 ) );
   QImage image( size, QImage::Format_ARGB32_Premultiplied );
   image.fill( Qt::transparent );
   const QFontMetrics fm( fontPlaced_ );
   const int nWidth = size.width();
   const QString soApi = soShortApi_qt( soApi_ );
   const QString soGpu = nGpu >= 0 ? QString( "GPU %1%" ).arg( nGpu ) : QString( "GPU n/a" );
   const QString soFps = QString( "%1 FPS" ).arg( nFps );
   const QString soLowItem = QString( "1% low %1" ).arg( soLow );
   const int nBaseline2 = nBaselineY_ - rectPlacement_.top();
   const int nBaseline1 = nBaseline2 - fm.lineSpacing();
   const int nRoom2 = nWidth - std::max( 0, nLastLineLeft_ - rectPlacement_.left() );

   // [patched] Qt port (29.2.5.15): a fixed grid of three columns (the user:
   // no text squeezing or jumping when the columns change, nor when the
   // numbers change): each column as wide as its widest possible item,
   // items left aligned in it, so nothing moves when a number gets a digit
   // more or less.  column 1: the API; column 2: HDR on / off and FPS (and,
   // narrow with HDR off, the API); column 3: the GPU load and 1% low.
   // two spaces between the columns, or one where two do not fit
   const int nCol3 = std::max( { fm.horizontalAdvance( QStringLiteral( "GPU 100%" ) ),
                                 fm.horizontalAdvance( QStringLiteral( "1% low 999" ) ),
                                 fm.horizontalAdvance( soGpu ), fm.horizontalAdvance( soLowItem ) } );
   const int nCol2 = std::max( { fm.horizontalAdvance( QStringLiteral( "HDR off" ) ),
                                 fm.horizontalAdvance( QStringLiteral( "HDR on" ) ),
                                 fm.horizontalAdvance( QStringLiteral( "999 FPS" ) ),
                                 fm.horizontalAdvance( soFps ), fm.horizontalAdvance( soApi ) } );
   const int nCol1 = fm.horizontalAdvance( soApi );
   const int nX3 = nWidth - nCol3;
   int nSep = fm.horizontalAdvance( QStringLiteral( "  " ) );
   if ( nX3 - nSep - nCol2 < nWidth - nRoom2 || nX3 - 2 * nSep - nCol2 - nCol1 < 0 )
      nSep = fm.horizontalAdvance( QLatin1Char( ' ' ) );
   const int nX2 = nX3 - nSep - nCol2;
   const int nX1 = nX2 - nSep - nCol1;
   const bool bGrid = nX1 >= 0 && nX2 >= nWidth - nRoom2 && nBaseline1 - fm.ascent() >= 0;

   const bool bHdrOn = soHdr_ == QLatin1String( "HDR on" );
   const double dNarrow = bGrid ? dNarrowness() : 0.0;
   // up and down while it moves: the glow and the light
   const double dPhase = bNarrow_ ? dNarrow : 1.0 - dNarrow;
   const double dGlow = ( bGrid && nAnimationStart_ >= 0 ) ? std::sin( 3.14159265358979 * dPhase ) : 0.0;
   {
      QPainter painter( &image );
      painter.setFont( fontPlaced_ );
      if ( !bGrid ) {
         // too little room for the grid: as before (as much as fits, the
         // longest first; no arrow)
         auto fit = [&]( int nRoom, const QStringList& aChoices ) {
            for( const QString& so : aChoices )
               if ( fm.horizontalAdvance( so ) <= nRoom ) return so;
            return QString();
         };
         // [patched] Qt port (29.2.5.11): HDR on / off
         const QString soLine1 = fit( nWidth, { soApi + "  " + soHdr_ + "  " + soGpu,
                                                soApi + " " + soHdr_ + " " + soGpu,
                                                soHdr_ + " " + soGpu, soGpu } );
         const QString soLine2 = fit( nRoom2, { soFps + "  " + soLowItem,
                                        QString( "%1 FPS 1%low %2" ).arg( nFps ).arg( soLow ),
                                        QString( "%1/%2 FPS" ).arg( nFps ).arg( soLow ),
                                        soFps } );
         // [patched] Qt port (29.2.5.19): the dark see-through plate behind
         // each line, as the corner display's (150 / 255; the user: the same
         // look in every window)
         const int nPlatePad = 2;
         if ( !soLine2.isEmpty() )
            painter.fillRect( QRect( nWidth - fm.horizontalAdvance( soLine2 ) - nPlatePad, nBaseline2 - fm.ascent(),
                                     fm.horizontalAdvance( soLine2 ) + nPlatePad, fm.height() ),
                              QColor( 0, 0, 0, nPlacedPlateAlpha_qt ) );
         if ( !soLine1.isEmpty() && nBaseline1 - fm.ascent() >= 0 )
            painter.fillRect( QRect( nWidth - fm.horizontalAdvance( soLine1 ) - nPlatePad, nBaseline1 - fm.ascent(),
                                     fm.horizontalAdvance( soLine1 ) + nPlatePad,
                                     std::min( fm.height(), nBaseline2 - fm.ascent() - ( nBaseline1 - fm.ascent() ) ) ),
                              QColor( 0, 0, 0, nPlacedPlateAlpha_qt ) );
         // [patched] Qt port (29.2.5.10): the last line in its own color
         painter.setPen( colorPlacedLastLine_ );
         if ( !soLine2.isEmpty() )
            painter.drawText( nWidth - fm.horizontalAdvance( soLine2 ), nBaseline2, soLine2 );
         painter.setPen( colorPlaced_ );
         if ( !soLine1.isEmpty() && nBaseline1 - fm.ascent() >= 0 )
            painter.drawText( nWidth - fm.horizontalAdvance( soLine1 ), nBaseline1, soLine1 );
         rectArrowSpot_ = QRect();
      }
      else {
         // [patched] Qt port (29.2.5.19): the dark see-through plate behind
         // the columns shown, as the corner display's (150 / 255; the user:
         // the same look in every window), narrowing / widening smoothly
         // with them.  Line 2's part starts right of "CONSENSUS " (the label
         // is not darkened); line 1's at the first column shown.
         const int nPlatePad = std::min( 4, std::max( 0, nBaseline1 - fm.ascent() ) );
         const double dPlateLeft = ( nX1 - nPlatePad ) + ( nX2 - nX1 ) * dNarrow;
         const int nLine1Top = nBaseline1 - fm.ascent() - nPlatePad;
         const int nLine2Top = nBaseline2 - fm.ascent();
         const int nPlateBottom = std::min( size.height(), nBaseline2 + fm.descent() );
         const double dLine2Left = std::max( dPlateLeft, double( nWidth - nRoom2 ) );
         const QRectF rectPlate1( dPlateLeft, nLine1Top, nWidth - dPlateLeft, nLine2Top - nLine1Top );
         const QRectF rectPlate2( dLine2Left, nLine2Top, nWidth - dLine2Left, nPlateBottom - nLine2Top );
         painter.fillRect( rectPlate1, QColor( 0, 0, 0, nPlacedPlateAlpha_qt ) );
         painter.fillRect( rectPlate2, QColor( 0, 0, 0, nPlacedPlateAlpha_qt ) );

         // the text on a layer of its own (29.2.5.19), so that the light
         // passing over it lights the text only, not the plate
         QImage imageText( image.size(), QImage::Format_ARGB32_Premultiplied );
         imageText.fill( Qt::transparent );
         QPainter painterText( &imageText );
         painterText.setFont( fontPlaced_ );
         // an item; what moves or fades has a glow while it does (lighter
         // copies around it)
         auto drawItem = [&]( const QString& so, double dX, int nBaseline, const QColor& colorItem,
                              double dAlpha, bool bAnimated ) {
            if ( dAlpha <= 0.0 ) return;
            if ( bAnimated && dGlow > 0.0 ) {
               QColor colorGlow = colorItem.lighter( 150 );
               colorGlow.setAlphaF( float( 0.22 * dGlow * dAlpha ) );
               painterText.setPen( colorGlow );
               static const int aaOffsets[][ 2 ] = { { -2, 0 }, { 2, 0 }, { 0, -2 }, { 0, 2 },
                                                     { -1, -1 }, { 1, -1 }, { -1, 1 }, { 1, 1 } };
               for( const auto& offset : aaOffsets )
                  painterText.drawText( QPointF( dX + offset[ 0 ], nBaseline + offset[ 1 ] ), so );
            }
            QColor color = colorItem;
            color.setAlphaF( float( dAlpha ) );
            painterText.setPen( color );
            painterText.drawText( QPointF( dX, nBaseline ), so );
         };
         // the right two columns (four items) never move
         drawItem( soGpu, nX3, nBaseline1, colorPlaced_, 1.0, false );
         drawItem( soLowItem, nX3, nBaseline2, colorPlacedLastLine_, 1.0, false );
         drawItem( soFps, nX2, nBaseline2, colorPlacedLastLine_, 1.0, false );
         if ( bHdrOn ) {
            // narrow: the API fades away, drifting towards column 2
            drawItem( soHdr_, nX2, nBaseline1, colorPlaced_, 1.0, false );
            drawItem( soApi, nX1 + ( nSep * 0.75 ) * dNarrow, nBaseline1, colorPlaced_, 1.0 - dNarrow, true );
         }
         else {
            // narrow: "HDR off" fades, the API slides into its place
            drawItem( soHdr_, nX2, nBaseline1, colorPlaced_, 1.0 - dNarrow, true );
            drawItem( soApi, nX1 + ( nX2 - nX1 ) * dNarrow, nBaseline1, colorPlaced_, 1.0, true );
         }
         const int nTop = nBaseline1 - fm.ascent();
         const int nBottom = nBaseline2 + fm.descent();
         // the light: a soft bright band passing over the text (only where
         // the text is), left to right when narrowing, right to left when
         // widening
         if ( dGlow > 0.0 ) {
            const double dFrom = bNarrow_ ? nX1 : nWidth;
            const double dTo = bNarrow_ ? nWidth : nX1;
            const double dCenter = dFrom + ( dTo - dFrom ) * dPhase;
            const double dHalf = fm.height() * 1.5;
            QLinearGradient gradient( dCenter - dHalf, 0, dCenter + dHalf, 0 );
            gradient.setColorAt( 0.0, QColor( 255, 255, 255, 0 ) );
            gradient.setColorAt( 0.5, QColor( 255, 255, 255, int( 150 * dGlow ) ) );
            gradient.setColorAt( 1.0, QColor( 255, 255, 255, 0 ) );
            painterText.setCompositionMode( QPainter::CompositionMode_SourceAtop );
            painterText.fillRect( QRectF( dCenter - dHalf, nTop, 2 * dHalf, nBottom - nTop ), gradient );
            painterText.setCompositionMode( QPainter::CompositionMode_SourceOver );
         }
         painterText.end();
         // the text on the plate; what leaves the plate (the API fading with
         // HDR on) goes under its edge
         {
            QPainterPath pathPlate;
            pathPlate.addRect( rectPlate1 );
            pathPlate.addRect( rectPlate2 );
            painter.save();
            painter.setClipPath( pathPlate );
            painter.drawImage( 0, 0, imageText );
            painter.restore();
         }
         // the arrow: left of the text, its point at the middle of the two
         // lines; the read names' arrow (fontHeight long, half of that
         // high), in their yellow, half transparent.  Wide: it points right
         // (a click narrows); narrow: it points left (a click widens).  It
         // moves with the text's left edge (column 1 or 2), smoothly.
         const int nH = fm.height();
         const int nGap = std::max( 2, nH / 3 );
         const int nBlockLeft = int( nX1 + ( nX2 - nX1 ) * dNarrow + 0.5 );
         const int nArrowLeft = nBlockLeft - nGap - nH;
         const int nTargetBlockLeft = bNarrow_ ? nX2 : nX1;
         const int nTargetArrowLeft = nTargetBlockLeft - nGap - nH;
         rectArrowSpot_ = QRect();
         if ( nX1 - nGap - nH >= 0 ) {
            // where the mouse makes it show: around the arrow, to the text;
            // from the top of line 1 down to the arrow's lower edge only (the
            // CONSENSUS label is on line 2's left: clicks there stay Consed's)
            rectArrowSpot_ = QRect( QPoint( std::max( 0, nTargetArrowLeft - nH / 2 ), nTop ),
                                    QPoint( nTargetBlockLeft + nH / 2, ( nTop + nBottom ) / 2 + nH / 4 ) );
            // [patched] Qt port (29.2.5.22): the floating window's part: the
            // two lines as wide as they are now and the arrow's room; the
            // arrow's spot: the window's left edge, to the text
            const int nCropLeft = std::max( 0, nArrowLeft );
            rectFloatCrop_ = QRect( QPoint( nCropLeft, std::max( 0, nLine1Top ) ),
                                    QPoint( nWidth - 1, std::max( nLine1Top, nPlateBottom - 1 ) ) );
            rectFloatArrowSpot_ = QRect( 0, 0, nBlockLeft - nCropLeft + nH / 2, rectFloatCrop_.height() );
            if ( bHover_ ) {
               QColor colorArrow = colorPlaced_;
               // half transparent; brighter for a moment while it moves
               // [patched] Qt port (29.2.5.19): as opaque as the plate (150 / 255;
               // was 0.5)
               colorArrow.setAlphaF( float( std::min( 1.0, 150.0 / 255.0 + 0.35 * dGlow ) ) );
               const int nMiddle = ( nTop + nBottom ) / 2;
               const int nQuarter = nH / 4;
               QPolygon polygon;
               if ( !bNarrow_ )
                  polygon << QPoint( nArrowLeft, nMiddle - nQuarter ) << QPoint( nArrowLeft, nMiddle + nQuarter )
                          << QPoint( nArrowLeft + nH, nMiddle );
               else
                  polygon << QPoint( nArrowLeft + nH, nMiddle - nQuarter ) << QPoint( nArrowLeft + nH, nMiddle + nQuarter )
                          << QPoint( nArrowLeft, nMiddle );
               painter.setPen( colorArrow );
               painter.setBrush( colorArrow );
               painter.drawPolygon( polygon );
            }
         }
      }
   }
   if ( nAnimationStart_ >= 0 && timer_.nsecsElapsed() - nAnimationStart_ >= nAnimationNs_qt )
      nAnimationStart_ = -1;   // (this was the animation's last frame)
   image_ = image;
   bImageChanged_ = true;
}


// ---------------------------------------------------------------------------
// [patched] Qt port (29.2.5.22): the triangle
// ---------------------------------------------------------------------------

static const qint64 nModeAnimationNs_qt = 360LL * 1000 * 1000;


QPoint PerfOverlayQt :: pointImageInArea() const
{
   return bPlaced_ ? rectPlacement_.topLeft() : pointCornerImage_;
}


// a base's width (the font's), at least 8 pixels
int PerfOverlayQt :: nTriangleLeg() const
{
   QFont font = QFontDatabase::systemFont( QFontDatabase::FixedFont );
   font.setPointSize( 9 );
   if ( bPlaced_ ) font = fontPlaced_;
   else if ( bCornerFontSet_ ) font = fontCorner_;
   return std::max( 8, QFontMetrics( font ).horizontalAdvance( QLatin1Char( 'M' ) ) );
}


bool PerfOverlayQt :: bTriangleContains( const QPoint& pointInArea ) const
{
   if ( image_.isNull() ) return false;
   const QPoint point = pointInArea - pointImageInArea();
   return RhiUiQt::bInCorner( QPointF( point ), QPointF( image_.width(), 0 ), nTriangleLeg() + 2, true );
}


bool PerfOverlayQt :: bDisplayContains( const QPoint& pointInArea ) const
{
   if ( image_.isNull() || eMode_ != modeShown_qt ) return false;
   return QRect( pointImageInArea(), image_.size() ).contains( pointInArea );
}


bool PerfOverlayQt :: bSetTriangleHover( bool bHover )
{
   if ( bHover == bTriangleHover_ ) return false;
   bTriangleHover_ = bHover;
   // CowKit 0.37.35.55.04, from Nestopia Qt (a bug fix): from the display without its triangle (was addTriangle() on
   // image_, which has the triangle already: the new one was drawn over the old, and imageContent_ got it too)
   if ( !imageContent_.isNull() ) {
      image_ = imageContent_;
      addTriangle();
   }
   return true;
}


// CowKit 0.37.35.55.04 (requested by Forrest Cowcat), from Nestopia Qt 1.540.54
bool PerfOverlayQt :: bSetTriangleReveal( double dReveal )
{
   if ( dReveal == dTriangleReveal_ ) return false;
   dTriangleReveal_ = dReveal;
   if ( !imageContent_.isNull() ) {
      image_ = imageContent_;
      addTriangle();
   }
   return true;
}


QPoint PerfOverlayQt :: pointTriangleCorner() const
{
   return pointImageInArea() + QPoint( image_.width(), 0 );
}


QPoint PerfOverlayQt :: pointTriangle() const
{
   const int nLeg = nTriangleLeg();
   return pointImageInArea() + QPoint( image_.width() - 1 - nLeg / 3, nLeg / 3 );
}


// CowKit 0.37.35.55.04, from Nestopia Qt
void PerfOverlayQt :: setModeNow( ModeQt eMode )
{
   eMode_ = eModeFrom_ = eMode;
   nModeAnimationStart_ = -1;
   if ( !image_.isNull() ) makeImage();
}


void PerfOverlayQt :: setMode( ModeQt eMode, const QPoint& pointInArea )
{
   if ( eMode == eMode_ ) return;
   eModeFrom_ = eMode_;
   eMode_ = eMode;
   pointModeCenter_ = pointInArea - pointImageInArea();
   // (x = INT_MIN: from the menu: at the triangle)
   if ( pointInArea.x() == std::numeric_limits<int>::min() && !image_.isNull() ) {
      const int nLeg = nTriangleLeg();
      pointModeCenter_ = QPoint( image_.width() - nLeg / 3, nLeg / 3 );
   }
   // shown <-> hidden: the circle; floating: at once (the window fades in)
   if ( eModeFrom_ == modeShown_qt || eMode_ == modeShown_qt )
      nModeAnimationStart_ = timer_.nsecsElapsed();
   makeImage();
}


// The display as the area shows it: the display (shown), or not, or part
// of it (hiding / showing: inside a circle around the click that closes /
// opens, a ring of light at its edge), and the triangle over its top right
// corner in its mode's color (fading from the last mode's).
void PerfOverlayQt :: addTriangle()
{
   if ( image_.isNull() ) return;
   imageContent_ = image_;
   QImage image = image_;
   const qint64 nNow = timer_.nsecsElapsed();
   double dMode = 1.0;
   if ( nModeAnimationStart_ >= 0 ) {
      dMode = RhiUiQt::dEase( nNow - nModeAnimationStart_, nModeAnimationNs_qt );
      if ( nNow - nModeAnimationStart_ >= nModeAnimationNs_qt ) nModeAnimationStart_ = -1;
   }
   // how much of the display shows: 1 shown, 0 not
   double dShown = eMode_ == modeShown_qt ? 1.0 : 0.0;
   if ( dMode < 1.0 && ( eMode_ == modeShown_qt || eModeFrom_ == modeShown_qt ) )
      dShown = eMode_ == modeShown_qt ? dMode : 1.0 - dMode;
   if ( dShown <= 0.0 ) {
      image.fill( Qt::transparent );
   }
   else if ( dShown < 1.0 ) {
      // the farthest corner of the image from the center: the full circle
      const QPointF pointCenter( pointModeCenter_ );
      double dMax = 0.0;
      for( const QPointF& point : { QPointF( 0, 0 ), QPointF( image.width(), 0 ),
                                    QPointF( 0, image.height() ),
                                    QPointF( image.width(), image.height() ) } )
         dMax = std::max( dMax, std::hypot( point.x() - pointCenter.x(), point.y() - pointCenter.y() ) );
      const double dRadius = std::max( 0.5, dMax * dShown );
      QPainter painter( &image );
      painter.setRenderHint( QPainter::Antialiasing );
      // keep the inside of the circle (a soft edge)
      QRadialGradient gradientMask( pointCenter, dRadius + 2.0 );
      gradientMask.setColorAt( 0.0, QColor( 0, 0, 0, 255 ) );
      gradientMask.setColorAt( std::max( 0.0, 1.0 - 4.0 / ( dRadius + 2.0 ) ), QColor( 0, 0, 0, 255 ) );
      gradientMask.setColorAt( 1.0, QColor( 0, 0, 0, 0 ) );
      painter.setCompositionMode( QPainter::CompositionMode_DestinationIn );
      painter.fillRect( image.rect(), gradientMask );
      // the ring of light at the edge, brightest halfway
      painter.setCompositionMode( QPainter::CompositionMode_SourceOver );
      const int nAlpha = int( 230 * std::sin( dShown * M_PI ) );
      QColor colorRing = RhiUiQt::mix( RhiUiQt::colorPerfShown(), QColor( 255, 255, 255 ), 0.55 );
      colorRing.setAlpha( nAlpha );
      painter.setBrush( Qt::NoBrush );
      painter.setPen( QPen( colorRing, 1.6 ) );
      painter.drawEllipse( pointCenter, dRadius, dRadius );
      colorRing.setAlpha( nAlpha / 4 );
      painter.setPen( QPen( colorRing, 4.0 ) );
      painter.drawEllipse( pointCenter, dRadius, dRadius );
   }
   // the triangle
   auto colorOf = []( ModeQt e ) {
      return e == modeShown_qt ? RhiUiQt::colorPerfShown()
           : e == modeHidden_qt ? RhiUiQt::colorPerfHidden()
           : RhiUiQt::colorHdrOff();
   };
   const QColor color = RhiUiQt::mix( colorOf( eModeFrom_ ), colorOf( eMode_ ), dMode );
   const QImage imageTriangle = RhiUiQt::cornerImage( nTriangleLeg(), true, color,
                                                      bTriangleHover_ ? 1.0 : 0.0,
                                                      dMode < 1.0 ? dMode : -1.0,
                                                      RhiUiQt::bShadows() );
   {
      QPainter painter( &image );
      // see-through as the arrow (150 / 255; the user: the same style); CowKit 0.37.35.55.04: as much as it shows
      painter.setOpacity( RhiUiQt::dPerfTriangleOpacity() * dTriangleReveal_ );
      if ( dTriangleReveal_ > 0.0 )
         painter.drawImage( image.width() - imageTriangle.width(), 0, imageTriangle );
   }
   image_ = image;
   bImageChanged_ = true;
}


// [patched] Qt port (29.2.5.22): the floating window's picture: the display
// as wide as it is now (not the image's fixed size), the arrow's room on
// its left
QImage PerfOverlayQt :: imageFloat() const
{
   if ( imageContent_.isNull() ) return QImage();
   const QRect rect = rectFloatCrop_.intersected( imageContent_.rect() );
   return rect.isEmpty() ? imageContent_ : imageContent_.copy( rect );
}


bool PerfOverlayQt :: bFloatArrowSpotContains( const QPoint& pointInFloatImage ) const
{
   return !rectFloatArrowSpot_.isEmpty() && rectFloatArrowSpot_.contains( pointInFloatImage );
}

}   // namespace cowkit::originals
