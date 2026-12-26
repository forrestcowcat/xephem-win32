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
// rhiCornerSwitch_qt.cpp -- Qt port only (29.2.5.22): see rhiCornerSwitch_qt.h
#include <cowkit_originals/rhi/rhiCornerSwitch_qt.h>
#include <cowkit_originals/settings/UiSettings_qt.h>   // CowKit 0.3.0
#include <cowkit_originals/theme/UiTheme_qt.h>   // [patched] Qt port (29.2.5.25)

#include <QApplication>
#include <QGuiApplication>
#include <QScreen>
#include <QPainter>
#include <QPainterPath>
#include <QLinearGradient>
#include <QRadialGradient>
#include <QMenu>
#include <QMouseEvent>
#include <QSettings>
#include <QTimer>
#include <QFontMetrics>
#include <QTextLayout>
#include <QPalette>
#include <QSurfaceFormat>
#include <cmath>
#include <algorithm>
#include <vector>

namespace cowkit::originals {


// ---------------------------------------------------------------------------
// RhiUiQt
// ---------------------------------------------------------------------------

static QSettings& settings_qt()
{
   return UiSettings::settings();
}

static int s_nGeneration_qt = 1;
static int s_nShadows_qt = -1;   // -1: not read yet


bool RhiUiQt :: bShadows()
{
   if ( s_nShadows_qt < 0 )
      s_nShadows_qt = settings_qt().value( QStringLiteral( "rhiCornerShadows" ), true ).toBool() ? 1 : 0;
   return s_nShadows_qt == 1;
}


void RhiUiQt :: setShadows( bool bOn )
{
   s_nShadows_qt = bOn ? 1 : 0;
   settings_qt().setValue( QStringLiteral( "rhiCornerShadows" ), bOn );
   settings_qt().sync();   // CowKit 0.37.35.55.04, from Nestopia Qt (kept at once)
   ++s_nGeneration_qt;
}


int RhiUiQt :: nGeneration()
{
   return s_nGeneration_qt;
}


// [patched] Qt port (29.2.5.24): anti-aliasing, vertical sync

static int s_nAntiAliasing_qt = -1;   // -1: not read yet

static int nAntiAliasingFromString_qt( const QString& so )
{
   if ( so == QLatin1String( "fxaa" ) ) return RhiUiQt::aaFxaa_qt;
   if ( so == QLatin1String( "msaa" ) || so == QLatin1String( "msaa4" ) ) return RhiUiQt::aaMsaa_qt;
   // CowKit 0.37.35.55.04, from Nestopia Qt 1.540.52: "1" off too; the supersampling grids
   if ( so == QLatin1String( "off" ) || so == QLatin1String( "0" ) || so == QLatin1String( "none" ) ||
        so == QLatin1String( "1" ) )
      return RhiUiQt::aaOff_qt;
   if ( so == QLatin1String( "ssaa4" ) || so == QLatin1String( "2" ) || so == QLatin1String( "4x" ) )
      return RhiUiQt::aaSsaa4_qt;
   if ( so == QLatin1String( "ssaa9" ) || so == QLatin1String( "3" ) || so == QLatin1String( "9x" ) )
      return RhiUiQt::aaSsaa9_qt;
   if ( so == QLatin1String( "ssaa16" ) || so == QLatin1String( "4" ) || so == QLatin1String( "16x" ) ||
        so == QLatin1String( "ssaa" ) )
      return RhiUiQt::aaSsaa16_qt;
   return -1;
}


int RhiUiQt :: nSsaaGrid( AntiAliasingQt e )
{
   return e == aaSsaa4_qt ? 2 : e == aaSsaa9_qt ? 3 : e == aaSsaa16_qt ? 4 : 1;
}


RhiUiQt::AntiAliasingQt RhiUiQt :: eSsaa( int nGrid )
{
   return nGrid == 2 ? aaSsaa4_qt : nGrid == 3 ? aaSsaa9_qt : nGrid == 4 ? aaSsaa16_qt : aaOff_qt;
}


bool RhiUiQt :: bAntiAliasingFromEnv()
{
   return nAntiAliasingFromString_qt( qEnvironmentVariable( UiSettings::envName( "RHI_AA" ).constData() ).trimmed().toLower() ) >= 0;
}


RhiUiQt::AntiAliasingQt RhiUiQt :: eAntiAliasing()
{
   if ( s_nAntiAliasing_qt < 0 ) {
      int n = nAntiAliasingFromString_qt( qEnvironmentVariable( UiSettings::envName( "RHI_AA" ).constData() ).trimmed().toLower() );
      if ( n < 0 )
         n = nAntiAliasingFromString_qt( settings_qt().value( QStringLiteral( "rhiAntiAliasing" ) )
                                         .toString().trimmed().toLower() );
      s_nAntiAliasing_qt = n < 0 ? aaOff_qt : n;
   }
   return AntiAliasingQt( s_nAntiAliasing_qt );
}


void RhiUiQt :: setAntiAliasing( AntiAliasingQt e )
{
   s_nAntiAliasing_qt = e;
   settings_qt().setValue( QStringLiteral( "rhiAntiAliasing" ),
                           e == aaFxaa_qt ? QStringLiteral( "fxaa" )
                           : e == aaMsaa_qt ? QStringLiteral( "msaa" )
                           : e == aaSsaa4_qt ? QStringLiteral( "ssaa4" )      // 0.37.35.55.04
                           : e == aaSsaa9_qt ? QStringLiteral( "ssaa9" )
                           : e == aaSsaa16_qt ? QStringLiteral( "ssaa16" ) : QStringLiteral( "off" ) );
   settings_qt().sync();   // CowKit 0.37.35.55.04, from Nestopia Qt (kept at once)
   ++s_nGeneration_qt;
}


static int s_nVsyncThisStart_qt = -1;

bool RhiUiQt :: bVsyncSaved()
{
   return settings_qt().value( QStringLiteral( "rhiVsync" ), true ).toBool();
}


void RhiUiQt :: setVsyncSaved( bool bOn )
{
   settings_qt().setValue( QStringLiteral( "rhiVsync" ), bOn );
   settings_qt().sync();
}


bool RhiUiQt :: bVsync()
{
   if ( s_nVsyncThisStart_qt < 0 ) applyVsyncBeforeStart();
   return s_nVsyncThisStart_qt == 1;
}


// Qt's windows present with vertical sync unless their surface format's swap
// interval is 0 (QBackingStoreRhiSupport: QRhiSwapChain::NoVSync), and a
// window takes the default format when it is made: so before any window
void RhiUiQt :: applyVsyncBeforeStart()
{
   if ( s_nVsyncThisStart_qt >= 0 ) return;
   const QString soEnv = qEnvironmentVariable( UiSettings::envName( "RHI_VSYNC" ).constData() ).trimmed().toLower();
   bool bOn = bVsyncSaved();
   if ( soEnv == QLatin1String( "off" ) || soEnv == QLatin1String( "0" ) ) bOn = false;
   else if ( soEnv == QLatin1String( "on" ) || soEnv == QLatin1String( "1" ) ) bOn = true;
   s_nVsyncThisStart_qt = bOn ? 1 : 0;
   if ( !bOn ) {
      QSurfaceFormat format = QSurfaceFormat::defaultFormat();
      format.setSwapInterval( 0 );
      QSurfaceFormat::setDefaultFormat( format );
   }
}


QString RhiUiQt :: soSavedBackend()
{
   return settings_qt().value( QStringLiteral( "rhiBackend" ) ).toString().trimmed().toLower();
}


void RhiUiQt :: setSavedBackend( const QString& so )
{
   settings_qt().setValue( QStringLiteral( "rhiBackend" ), so );
   settings_qt().sync();
}


QColor RhiUiQt :: colorHdrOff()
{
   // the system's window gray, a little darker so that it shows on white
   // [patched] Qt port (29.2.5.26): with a dark palette (Options > Glass
   // Theme) a light steel gray (the window color would vanish on Aligned
   // Reads' black)
   const QColor colorWindow = QApplication::palette().color( QPalette::Window );
   if ( colorWindow.lightness() < 128 ) return QColor( 150, 160, 175 );
   return colorWindow.darker( 112 );
}


QColor RhiUiQt :: mix( const QColor& color0, const QColor& color1, double d )
{
   d = std::min( 1.0, std::max( 0.0, d ) );
   return QColor::fromRgbF( float( color0.redF() + ( color1.redF() - color0.redF() ) * d ),
                            float( color0.greenF() + ( color1.greenF() - color0.greenF() ) * d ),
                            float( color0.blueF() + ( color1.blueF() - color0.blueF() ) * d ),
                            float( color0.alphaF() + ( color1.alphaF() - color0.alphaF() ) * d ) );
}


double RhiUiQt :: dEase( qint64 nElapsedNs, qint64 nNs )
{
   double dT = double( nElapsedNs ) / double( std::max<qint64>( 1, nNs ) );
   dT = std::min( 1.0, std::max( 0.0, dT ) );
   return dT * dT * ( 3.0 - 2.0 * dT );
}


bool RhiUiQt :: bInCorner( const QPointF& point, const QPointF& corner, double dLeg, bool bTopRight )
{
   // distances from the two legs, toward the area
   const double dX = bTopRight ? corner.x() - point.x() : point.x() - corner.x();
   const double dY = bTopRight ? point.y() - corner.y() : corner.y() - point.y();
   return dX >= -1.0 && dY >= -1.0 && dX + dY <= dLeg + 2.0;   // (2 pixels of slack: easier to hit)
}


int RhiUiQt :: nShadowPad( int nLeg )
{
   return std::max( 4, nLeg / 3 );
}


// a box blur of a premultiplied image, three passes (almost a Gaussian)
static void blur_qt( QImage& image, int nRadius )
{
   if ( nRadius < 1 ) return;
   const int nW = image.width(), nH = image.height();
   std::vector<int> aSum( 4 * std::max( nW, nH ) );
   for( int nPass = 0; nPass < 3; ++nPass ) {
      for( int nDir = 0; nDir < 2; ++nDir ) {
         const int nLines = nDir == 0 ? nH : nW;
         const int nLength = nDir == 0 ? nW : nH;
         std::vector<QRgb> aLine( nLength );
         for( int nL = 0; nL < nLines; ++nL ) {
            for( int n = 0; n < nLength; ++n )
               aLine[ n ] = nDir == 0 ? reinterpret_cast<const QRgb*>( image.constScanLine( nL ) )[ n ]
                                      : reinterpret_cast<const QRgb*>( image.constScanLine( n ) )[ nL ];
            for( int n = 0; n < nLength; ++n ) {
               int anSum[ 4 ] = { 0, 0, 0, 0 };
               int nCount = 0;
               for( int k = n - nRadius; k <= n + nRadius; ++k ) {
                  if ( k < 0 || k >= nLength ) { ++nCount; continue; }   // (outside: clear)
                  const QRgb rgb = aLine[ k ];
                  anSum[ 0 ] += qAlpha( rgb ); anSum[ 1 ] += qRed( rgb );
                  anSum[ 2 ] += qGreen( rgb ); anSum[ 3 ] += qBlue( rgb );
                  ++nCount;
               }
               const QRgb rgb = qRgba( anSum[ 1 ] / nCount, anSum[ 2 ] / nCount,
                                       anSum[ 3 ] / nCount, anSum[ 0 ] / nCount );
               if ( nDir == 0 ) reinterpret_cast<QRgb*>( image.scanLine( nL ) )[ n ] = rgb;
               else reinterpret_cast<QRgb*>( image.scanLine( n ) )[ nL ] = rgb;
            }
         }
      }
   }
}


// The photo corner: a right triangle of paper laid over the picture's
// corner.  Its face shaded from the corner (a little darker) to the edge
// (a little lighter); along the edge (the hypotenuse) the paper's
// thickness: a dark line, and a light line just inside it; under the edge
// a soft shadow on the picture.  The light passing over it (dSweep): a
// bright band crossing the edge from one end to the other.
QImage RhiUiQt :: cornerImage( int nLeg, bool bTopRight, const QColor& colorIn, double dHover,
                               double dSweep, bool bShadow )
{
   nLeg = std::max( 4, nLeg );
   const int nPad = nShadowPad( nLeg );
   const int nSize = nLeg + nPad;
   QImage image( nSize, nSize, QImage::Format_ARGB32_Premultiplied );
   image.fill( Qt::transparent );
   const double dLeg = nLeg;
   // the right angle and the two other corners
   const QPointF pointCorner = bTopRight ? QPointF( nSize, 0 ) : QPointF( 0, nSize );
   const QPointF pointA = bTopRight ? QPointF( nSize - dLeg, 0 ) : QPointF( 0, nSize - dLeg );
   const QPointF pointB = bTopRight ? QPointF( nSize, dLeg ) : QPointF( dLeg, nSize );
   QPainterPath path;
   path.moveTo( pointCorner );
   path.lineTo( pointA );
   path.lineTo( pointB );
   path.closeSubpath();
   // toward the picture (perpendicular to the edge)
   const QPointF pointOut = bTopRight ? QPointF( -1.0, 1.0 ) / std::sqrt( 2.0 )
                                      : QPointF( 1.0, -1.0 ) / std::sqrt( 2.0 );

   if ( bShadow ) {
      QImage imageShadow( nSize, nSize, QImage::Format_ARGB32_Premultiplied );
      imageShadow.fill( Qt::transparent );
      {
         QPainter painter( &imageShadow );
         painter.setRenderHint( QPainter::Antialiasing );
         painter.translate( pointOut * std::max( 1.5, dLeg / 9.0 ) );
         painter.fillPath( path, QColor( 0, 0, 0, 120 ) );
      }
      blur_qt( imageShadow, std::max( 1, nPad / 3 ) );
      QPainter painter( &image );
      painter.drawImage( 0, 0, imageShadow );
   }

   QColor color = colorIn;
   if ( dHover > 0.0 ) color = mix( color, color.lighter( 125 ), dHover );
   QPainter painter( &image );
   painter.setRenderHint( QPainter::Antialiasing );
   // the face
   const QPointF pointEdgeMiddle = ( pointA + pointB ) / 2.0;
   QLinearGradient gradient( pointCorner, pointEdgeMiddle );
   gradient.setColorAt( 0.0, color.darker( 122 ) );
   gradient.setColorAt( 0.65, color );
   gradient.setColorAt( 1.0, color.lighter( 118 ) );
   painter.fillPath( path, gradient );
   // a faint sheen across the face (the paper's gloss)
   {
      QLinearGradient gradientSheen( pointA, pointB );
      gradientSheen.setColorAt( 0.0, QColor( 255, 255, 255, 0 ) );
      gradientSheen.setColorAt( 0.5, QColor( 255, 255, 255, 38 ) );
      gradientSheen.setColorAt( 1.0, QColor( 255, 255, 255, 0 ) );
      painter.fillPath( path, gradientSheen );
   }
   // the light passing over it
   if ( dSweep >= 0.0 && dSweep <= 1.0 ) {
      const QPointF pointAlong = ( pointB - pointA ) / dLeg / std::sqrt( 2.0 );   // unit, along the edge
      const QPointF pointBand = pointA + ( pointB - pointA ) * ( -0.2 + 1.4 * dSweep );
      const double dHalf = dLeg * 0.35;
      QLinearGradient gradientBand( pointBand - pointAlong * dHalf, pointBand + pointAlong * dHalf );
      const int nAlpha = int( 200 * std::sin( dSweep * M_PI ) );
      gradientBand.setColorAt( 0.0, QColor( 255, 255, 255, 0 ) );
      gradientBand.setColorAt( 0.5, QColor( 255, 255, 255, nAlpha ) );
      gradientBand.setColorAt( 1.0, QColor( 255, 255, 255, 0 ) );
      painter.save();
      painter.setClipPath( path );
      painter.setCompositionMode( QPainter::CompositionMode_Plus );
      painter.fillRect( image.rect(), gradientBand );
      painter.restore();
   }
   // the edge: the paper's thickness, a light line inside it
   painter.setPen( QPen( color.darker( 175 ), 1.0 ) );
   painter.drawLine( pointA, pointB );
   painter.setPen( QPen( QColor( 255, 255, 255, 150 ), 1.0 ) );
   const QPointF pointIn = -pointOut * 1.2;
   painter.drawLine( pointA + pointIn + ( pointB - pointA ) * 0.08,
                     pointB + pointIn - ( pointB - pointA ) * 0.08 );
   return image;
}


void RhiUiQt :: styleMenu( QMenu* pMenu )
{
   pMenu->setWindowFlags( pMenu->windowFlags() | Qt::FramelessWindowHint | Qt::NoDropShadowWindowHint );
   pMenu->setAttribute( Qt::WA_TranslucentBackground );
   // [patched] Qt port (29.2.5.25): the sheet shared with Options > Glass
   // Theme (UiTheme_qt.cpp; the same text as before)
   pMenu->setStyleSheet( UiTheme::soGlassMenuStyleSheet() );
}


// CowKit 0.37.35.55.04 (requested by Forrest Cowcat), from Nestopia Qt 1.540.54: was the start of
// HdrNoticeQt::paintEvent
void RhiUiQt :: paintGlass( QPainter& painter, const QRectF& rect )
{
   painter.save();
   // the glass
   QLinearGradient gradientGlass( rect.topLeft(), rect.bottomLeft() );
   gradientGlass.setColorAt( 0.0, QColor( 26, 32, 44, 242 ) );
   gradientGlass.setColorAt( 1.0, QColor( 12, 15, 22, 242 ) );
   painter.setPen( Qt::NoPen );
   painter.setBrush( gradientGlass );
   painter.drawRoundedRect( rect, 10, 10 );
   // a glow along the top
   QRadialGradient gradientGlow( QPointF( rect.left() + 40, rect.top() ), rect.width() * 0.7 );
   gradientGlow.setColorAt( 0.0, QColor( 110, 200, 255, 50 ) );
   gradientGlow.setColorAt( 1.0, QColor( 110, 200, 255, 0 ) );
   painter.setBrush( gradientGlow );
   painter.drawRoundedRect( rect, 10, 10 );
   // the border: cyan to purple
   QLinearGradient gradientBorder( rect.topLeft(), rect.bottomRight() );
   gradientBorder.setColorAt( 0.0, QColor( 110, 200, 255, 220 ) );
   gradientBorder.setColorAt( 1.0, QColor( 160, 32, 240, 200 ) );
   painter.setBrush( Qt::NoBrush );
   painter.setPen( QPen( QBrush( gradientBorder ), 1.2 ) );
   painter.drawRoundedRect( rect, 10, 10 );
   painter.restore();
}


// CowKit 0.37.35.55.04 (requested by Forrest Cowcat), from Nestopia Qt 1.540.54
bool RhiUiQt :: bSwitchesAlways()
{
   return settings_qt().value( QStringLiteral( "rhiSwitches" ) ).toString() == QLatin1String( "always" );
}


void RhiUiQt :: setSwitchesAlways( bool bAlways )
{
   settings_qt().setValue( QStringLiteral( "rhiSwitches" ), bAlways ? QStringLiteral( "always" ) : QStringLiteral( "hover" ) );
   settings_qt().sync();
   ++s_nGeneration_qt;   // (the triangles made again)
}


// ---------------------------------------------------------------------------
// HdrNoticeQt
// ---------------------------------------------------------------------------

QPointer<HdrNoticeQt> HdrNoticeQt::s_pNotice;

static const int nNoticeWidth_qt = 330;
static const qint64 nNoticeFadeNs_qt = 220LL * 1000 * 1000;


HdrNoticeQt :: HdrNoticeQt()
   : QWidget( nullptr, Qt::ToolTip | Qt::FramelessWindowHint | Qt::NoDropShadowWindowHint )
{
   setAttribute( Qt::WA_TranslucentBackground );
   setAttribute( Qt::WA_ShowWithoutActivating );
   setAttribute( Qt::WA_DeleteOnClose );
   pTimerHide_ = new QTimer( this );
   pTimerHide_->setSingleShot( true );
   connect( pTimerHide_, &QTimer::timeout, this, [this]() { fadeOut(); } );
   pTimerAnim_ = new QTimer( this );
   pTimerAnim_->setInterval( 15 );
   connect( pTimerAnim_, &QTimer::timeout, this, [this]() {
      const double d = RhiUiQt::dEase( timer_.nsecsElapsed(), nNoticeFadeNs_qt );
      if ( bFadingOut_ ) {
         setWindowOpacity( 1.0 - d );
         move( pointTarget_ + QPoint( 0, int( -6 * d ) ) );
         if ( d >= 1.0 ) { pTimerAnim_->stop(); close(); }
      } else {
         setWindowOpacity( d );
         move( pointTarget_ + QPoint( 0, int( 8 * ( 1.0 - d ) ) ) );
         if ( d >= 1.0 ) pTimerAnim_->stop();
      }
      update();
   } );
}


void HdrNoticeQt :: showAt( const QPoint& pointGlobal, const QString& soTitle, const QString& soText,
                           QWidget* pNear )
{
   (void) pNear;
   if ( !s_pNotice ) s_pNotice = new HdrNoticeQt;
   HdrNoticeQt* p = s_pNotice;
   p->soTitle_ = soTitle;
   p->soText_ = soText;
   p->bFadingOut_ = false;
   // the size: the text wrapped in the panel's width
   QFont fontText = QApplication::font();
   const QFontMetrics fmText( fontText );
   const QRect rectText = fmText.boundingRect( QRect( 0, 0, nNoticeWidth_qt - 58, 2000 ),
                                               Qt::TextWordWrap, soText );
   const int nHeight = 16 + fmText.height() + 6 + rectText.height() + 16;
   p->resize( nNoticeWidth_qt, nHeight );
   // below right of the mouse, kept on the screen
   QPoint point = pointGlobal + QPoint( 14, 16 );
   QScreen* pScreen = QGuiApplication::screenAt( pointGlobal );
   if ( pScreen ) {
      const QRect rectScreen = pScreen->availableGeometry();
      if ( point.x() + p->width() > rectScreen.right() ) point.setX( pointGlobal.x() - 14 - p->width() );
      if ( point.y() + p->height() > rectScreen.bottom() ) point.setY( pointGlobal.y() - 16 - p->height() );
      point.setX( std::max( point.x(), rectScreen.left() ) );
      point.setY( std::max( point.y(), rectScreen.top() ) );
   }
   p->pointTarget_ = point;
   p->setWindowOpacity( 0.0 );
   p->move( point + QPoint( 0, 8 ) );
   p->show();
   p->raise();
   p->timer_.restart();
   p->pTimerAnim_->start();
   p->pTimerHide_->start( 4500 );
}


void HdrNoticeQt :: fadeOut()
{
   if ( bFadingOut_ ) return;
   bFadingOut_ = true;
   timer_.restart();
   pTimerAnim_->start();
}


void HdrNoticeQt :: mousePressEvent( QMouseEvent* )
{
   fadeOut();
}


void HdrNoticeQt :: paintEvent( QPaintEvent* )
{
   QPainter painter( this );
   painter.setRenderHint( QPainter::Antialiasing );
   const QRectF rect = QRectF( this->rect() ).adjusted( 1.5, 1.5, -1.5, -1.5 );
   RhiUiQt::paintGlass( painter, rect );   // CowKit 0.37.35.55.04: the glass, the glow, the border (was here)
   // the switch's two triangles, small, gray, at the left
   const int nIcon = 18;
   const QImage imageTR = RhiUiQt::cornerImage( nIcon, true, RhiUiQt::colorHdrOff(), 0.0, -1.0, false );
   const QImage imageBL = RhiUiQt::cornerImage( nIcon, false, RhiUiQt::colorHdrOff(), 0.0, -1.0, false );
   const int nIconBox = imageTR.width();
   const QPoint pointIcon( 16, 17 );
   painter.drawImage( pointIcon, imageBL );
   painter.drawImage( pointIcon + QPoint( 4, -4 ), imageTR );
   (void) nIconBox;
   // the title and the text
   QFont fontTitle = QApplication::font();
   fontTitle.setBold( true );
   fontTitle.setLetterSpacing( QFont::PercentageSpacing, 104 );
   const QFontMetrics fmTitle( fontTitle );
   painter.setFont( fontTitle );
   // [patched] Qt port (29.2.5.37): the title in the read names' yellow (the
   // user's request; was QColor( 255, 214, 120 )): consed.colorScale, the
   // color Aligned Reads draws the read names and the ruler in
   // (pGctFragmentNames_ = pGctScaleNumbers_); never destroyed (as the other
   // statics made after the main loop starts: nothing at exit)
   // CowKit 0.3.0: the color is UiSettings' (Consed gives its read names' yellow)
   painter.setPen( UiSettings::colorNoticeTitle() );
   painter.drawText( QPointF( 50, 16 + fmTitle.ascent() ), soTitle_ );
   QFont fontText = QApplication::font();
   const QFontMetrics fmText( fontText );
   painter.setFont( fontText );
   painter.setPen( RhiUiQt::colorGlassText() );   // 0.37.35.55.04 (the same color)
   painter.drawText( QRect( 50, 16 + fmTitle.height() + 6, width() - 50 - 8, height() ),
                     Qt::TextWordWrap, soText_ );
   // how long it stays: a thin line under it, running out
   if ( !bFadingOut_ && pTimerHide_->isActive() ) {
      const double d = double( pTimerHide_->remainingTime() ) / 4500.0;
      QLinearGradient gradientLine( rect.bottomLeft(), rect.bottomRight() );
      gradientLine.setColorAt( 0.0, QColor( 110, 200, 255, 160 ) );
      gradientLine.setColorAt( 1.0, QColor( 160, 32, 240, 160 ) );
      painter.setPen( QPen( QBrush( gradientLine ), 2.0, Qt::SolidLine, Qt::RoundCap ) );
      painter.drawLine( QPointF( rect.left() + 12, rect.bottom() - 3 ),
                        QPointF( rect.left() + 12 + ( rect.width() - 24 ) * d, rect.bottom() - 3 ) );
      if ( !pTimerAnim_->isActive() ) QTimer::singleShot( 40, this, [this]() { update(); } );
   }
}


// ---------------------------------------------------------------------------
// PerfFloatWindowQt
// ---------------------------------------------------------------------------

PerfFloatWindowQt :: PerfFloatWindowQt( QWidget* pTopLevel )
   : QWidget( pTopLevel, Qt::Tool | Qt::FramelessWindowHint | Qt::NoDropShadowWindowHint )
{
   setAttribute( Qt::WA_TranslucentBackground );
   setAttribute( Qt::WA_ShowWithoutActivating );
   setMouseTracking( true );
   setWindowTitle( QStringLiteral( "Performance" ) );
   pTimer_ = new QTimer( this );
   pTimer_->setInterval( 33 );   // (the narrowing / widening is seen smoothly)
   connect( pTimer_, &QTimer::timeout, this, [this]() { refresh(); } );
   pTimer_->start();
   timerShown_.start();
}


void PerfFloatWindowQt :: refresh()
{
   image_ = fnImage ? fnImage() : QImage();
   nLeg_ = 10;
   // CowKit 0.37.35.55.03 (requested by Forrest Cowcat), from Nestopia Qt 1.540.83 (there: floated, the display was three
   // times the size at 300 %): an image in the screen's own pixels (bImageInScreenPixels) is drawn one image pixel to
   // one screen pixel, as the area draws it docked, not one to each device-independent pixel
   image_.setDevicePixelRatio( bImageInScreenPixels ? devicePixelRatioF() : 1.0 );
   const QSize size = image_.isNull() ? QSize( 120, 40 )
      : image_.deviceIndependentSize().toSize() + QSize( 2 * nMargin_qt + nLeg_ / 2, 2 * nMargin_qt );
   if ( size != this->size() ) {
      // the right edge stays where it is (the display narrows / widens
      // toward its right, as in the area)
      if ( isVisible() ) {
         const QRect rect = geometry();
         setGeometry( rect.right() + 1 - size.width(), rect.top(), size.width(), size.height() );
      }
      else resize( size );
   }
   update();
}


bool PerfFloatWindowQt :: bOnTriangle( const QPoint& point ) const
{
   return RhiUiQt::bInCorner( QPointF( point ), QPointF( width() - 2, 2 ), nLeg_ + 4, true );
}


bool PerfFloatWindowQt :: bOnArrow( const QPoint& point ) const
{
   // (0.37.35.55.03) the arrow's spot is in the image's pixels
   const QPointF inside = QPointF( point - QPoint( nMargin_qt, nMargin_qt ) ) * ( bImageInScreenPixels ? devicePixelRatioF() : 1.0 );
   return fnArrowSpot && !bOnTriangle( point ) && fnArrowSpot( inside.toPoint() );
}


void PerfFloatWindowQt :: setArrowHover( bool bHover )
{
   if ( bHover == bArrowHover_ ) return;
   bArrowHover_ = bHover;
   if ( fnArrowHover ) fnArrowHover( bHover );
}


void PerfFloatWindowQt :: paintEvent( QPaintEvent* )
{
   QPainter painter( this );
   painter.setRenderHint( QPainter::Antialiasing );
   // fades in
   const double dIn = RhiUiQt::dEase( timerShown_.nsecsElapsed(), 260LL * 1000 * 1000 );
   if ( dIn < 1.0 ) {
      painter.setOpacity( dIn );
      QTimer::singleShot( 16, this, [this]() { update(); } );
   }
   const QRectF rect = QRectF( this->rect() ).adjusted( 0.5, 0.5, -0.5, -0.5 );
   QLinearGradient gradientGlass( rect.topLeft(), rect.bottomLeft() );
   gradientGlass.setColorAt( 0.0, QColor( 24, 30, 42, 225 ) );
   gradientGlass.setColorAt( 1.0, QColor( 8, 10, 16, 225 ) );
   painter.setPen( Qt::NoPen );
   painter.setBrush( gradientGlass );
   painter.drawRoundedRect( rect, 7, 7 );
   QLinearGradient gradientBorder( rect.topLeft(), rect.bottomRight() );
   gradientBorder.setColorAt( 0.0, QColor( 50, 190, 90, 200 ) );
   gradientBorder.setColorAt( 1.0, QColor( 110, 200, 255, 150 ) );
   painter.setBrush( Qt::NoBrush );
   painter.setPen( QPen( QBrush( gradientBorder ), 1.0 ) );
   painter.drawRoundedRect( rect, 7, 7 );
   if ( !image_.isNull() ) painter.drawImage( nMargin_qt, nMargin_qt, image_ );
   // the green triangle (top right, inside the rounded corner)
   const QImage imageTriangle = RhiUiQt::cornerImage( nLeg_, true, RhiUiQt::colorPerfFloating(),
                                                      bHover_ ? 1.0 : 0.0, -1.0, RhiUiQt::bShadows() );
   painter.setOpacity( RhiUiQt::dPerfTriangleOpacity() * ( dIn < 1.0 ? dIn : 1.0 ) );
   painter.drawImage( width() - 2 - imageTriangle.width(), 2, imageTriangle );
}


void PerfFloatWindowQt :: mousePressEvent( QMouseEvent* pEvent )
{
   if ( pEvent->button() == Qt::RightButton ) {
      if ( fnMenu ) fnMenu( pEvent->globalPosition().toPoint() );
      return;
   }
   if ( pEvent->button() == Qt::LeftButton && bOnArrow( pEvent->position().toPoint() ) ) {
      if ( fnArrowClick ) fnArrowClick();
      return;
   }
   if ( pEvent->button() == Qt::LeftButton && !bOnTriangle( pEvent->position().toPoint() ) ) {
      bDragging_ = true;
      pointDrag_ = pEvent->globalPosition().toPoint() - frameGeometry().topLeft();
   }
}


void PerfFloatWindowQt :: mouseMoveEvent( QMouseEvent* pEvent )
{
   if ( bDragging_ ) {
      move( pEvent->globalPosition().toPoint() - pointDrag_ );
      return;
   }
   const bool bHover = bOnTriangle( pEvent->position().toPoint() );
   const bool bArrow = bOnArrow( pEvent->position().toPoint() );
   setArrowHover( bArrow );
   if ( bHover != bHover_ ) {
      bHover_ = bHover;
      update();
   }
   const Qt::CursorShape eShape = bHover || bArrow ? Qt::PointingHandCursor : Qt::SizeAllCursor;
   if ( cursor().shape() != eShape ) setCursor( eShape );
}


void PerfFloatWindowQt :: mouseReleaseEvent( QMouseEvent* )
{
   bDragging_ = false;
}


void PerfFloatWindowQt :: mouseDoubleClickEvent( QMouseEvent* pEvent )
{
   if ( pEvent->button() == Qt::LeftButton && bOnTriangle( pEvent->position().toPoint() ) && fnDock )
      QTimer::singleShot( 0, this, [this]() { if ( fnDock ) fnDock(); } );   // (it deletes this)
}


void PerfFloatWindowQt :: leaveEvent( QEvent* )
{
   setArrowHover( false );
   if ( bHover_ ) { bHover_ = false; update(); }
}

}   // namespace cowkit::originals
