/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_originals/rhi_qt5: GPU drawing in widgets with Qt 5.15's QRhi, first written for Forrest
 * Cowcat's Qt port of Consed, where it was the port's own code; no Consed code and no Qt code is
 * in it.  It needs Qt 5.15.2 patched with not_cowkit's not_cowkit_qtbase/5.15.2 (public QRhi).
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
// rhiHdr_qt5.cpp -- From the Consed Qt port 29.1.0.19 (Qt 5 line), requested by Forrest Cowcat.
// See rhiHdr_qt5.h.  Built only with COWKIT_RHI_QT5_HDR.
#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <dxgi1_6.h>
#endif
#include <cowkit_originals/rhi_qt5/rhiHdr_qt5.h>
#include <cowkit_originals/rhi_qt5/rhiWidget_qt5.h>
#include <cowkit_originals/settings/UiSettings_qt.h>
#include <QOperatingSystemVersion>
#include <QStringList>
#include <QTimer>
#include <QtDebug>
#include <algorithm>

namespace cowkit::originals {

namespace {

// what decide() saw
bool s_bAllowed_qt = false;
bool s_bD3d11_qt = false;
bool s_bD3d9_qt = false;
bool s_bOffByEnv_qt = false;

bool bWindows10_qt()
{
   return QOperatingSystemVersion::current() >= QOperatingSystemVersion::Windows10;
}

QString soEnv_qt( const char* szName )
{
   return qEnvironmentVariable( UiSettings::envName( szName ).constData() ).trimmed().toLower();
}

bool bOnWord_qt( const QString& so )
{
   return so == QLatin1String( "on" ) || so == QLatin1String( "1" ) || so == QLatin1String( "yes" );
}

// Windows: is any display output in the HDR10 color space now (Windows'
// "Use HDR" on)?  As Qt's own check (qdxgihdrinfo.cpp), for all outputs.
bool bAnyHdrOutput_qt( QString& soWhat )
{
#ifdef _WIN32
   if ( qEnvironmentVariableIsSet( "QT_D3D11_SIMULATE_HDR" ) ) {
      soWhat = QStringLiteral( "simulated: QT_D3D11_SIMULATE_HDR=%1" ).arg( qEnvironmentVariable( "QT_D3D11_SIMULATE_HDR" ) );
      return true;
   }
   typedef HRESULT ( WINAPI *CreateFactoryQt )( REFIID, void** );
   HMODULE hDxgi = LoadLibraryW( L"dxgi.dll" );
   if ( !hDxgi ) {
      soWhat = QStringLiteral( "no dxgi.dll" );
      return false;
   }
   CreateFactoryQt pCreate = reinterpret_cast<CreateFactoryQt>(
      reinterpret_cast<void*>( GetProcAddress( hDxgi, "CreateDXGIFactory1" ) ) );
   IDXGIFactory1* pFactory = nullptr;
   if ( !pCreate || FAILED( pCreate( __uuidof( IDXGIFactory1 ), reinterpret_cast<void**>( &pFactory ) ) ) ||
        !pFactory ) {
      soWhat = QStringLiteral( "CreateDXGIFactory1 failed" );
      return false;
   }
   bool bHdr = false;
   QStringList aOutputs;
   IDXGIAdapter1* pAdapter = nullptr;
   for( UINT nAdapter = 0; pFactory->EnumAdapters1( nAdapter, &pAdapter ) != DXGI_ERROR_NOT_FOUND; ++nAdapter ) {
      IDXGIOutput* pOutput = nullptr;
      for( UINT nOutput = 0; pAdapter->EnumOutputs( nOutput, &pOutput ) != DXGI_ERROR_NOT_FOUND; ++nOutput ) {
         IDXGIOutput6* pOutput6 = nullptr;
         if ( SUCCEEDED( pOutput->QueryInterface( __uuidof( IDXGIOutput6 ),
                                                  reinterpret_cast<void**>( &pOutput6 ) ) ) && pOutput6 ) {
            DXGI_OUTPUT_DESC1 desc;
            if ( SUCCEEDED( pOutput6->GetDesc1( &desc ) ) ) {
               const bool bThisHdr = desc.ColorSpace == DXGI_COLOR_SPACE_RGB_FULL_G2084_NONE_P2020;
               aOutputs << QStringLiteral( "%1: %2, peak %3 nits" )
                  .arg( QString::fromWCharArray( desc.DeviceName ) )
                  .arg( bThisHdr ? QStringLiteral( "HDR" ) : QStringLiteral( "SDR" ) )
                  .arg( int( desc.MaxLuminance ) );
               if ( bThisHdr ) bHdr = true;
            }
            pOutput6->Release();
         }
         pOutput->Release();
      }
      pAdapter->Release();
   }
   pFactory->Release();
   soWhat = aOutputs.isEmpty() ? QStringLiteral( "no display outputs found" ) : aOutputs.join( QStringLiteral( "; " ) );
   return bHdr;
#else
   soWhat = QStringLiteral( "HDR is for Windows" );
   return false;
#endif
}

}   // namespace


void RhiHdrQt5 :: decide( bool bD3d11, bool bD3d9 )
{
   const char* const szLog = UiSettings::logPrefix();
   s_bAllowed_qt = false;
   s_bOffByEnv_qt = false;
   s_bD3d11_qt = bD3d11;
   s_bD3d9_qt = bD3d9;
   const QString soEnv = soEnv_qt( "RHI_HDR" );
   if ( soEnv == QLatin1String( "off" ) || soEnv == QLatin1String( "0" ) || soEnv == QLatin1String( "no" ) ) {
      s_bOffByEnv_qt = true;
      qInfo( "%s: HDR: off (%s=%s)", szLog, UiSettings::envName( "RHI_HDR" ).constData(), qPrintable( soEnv ) );
      return;
   }
   if ( !bD3d11 ) {
      qInfo( "%s: HDR: off (it is for Direct3D 11 only)", szLog );
      return;
   }
   if ( !bWindows10_qt() ) {
      qInfo( "%s: HDR: off (Windows has it from Windows 10 on)", szLog );
      return;
   }
   if ( bOnWord_qt( soEnv ) ) {
      s_bAllowed_qt = true;
      qInfo( "%s: HDR: tried on every display (%s=on)", szLog, UiSettings::envName( "RHI_HDR" ).constData() );
      return;
   }
   QString soWhat;
   s_bAllowed_qt = bAnyHdrOutput_qt( soWhat );
   if ( s_bAllowed_qt )
      qInfo( "%s: HDR: possible where the display is HDR (%s); the switches start %s", szLog,
             qPrintable( soWhat ), bUserOn() ? "on" : "off" );
   else
      qInfo( "%s: HDR: off: no display has HDR on (Windows: Settings > Display > Use HDR, "
             "then start the program again) (%s)", szLog, qPrintable( soWhat ) );
}


bool RhiHdrQt5 :: bAllowed()
{
   return s_bAllowed_qt;
}


// the reasons, most specific first
void RhiHdrQt5 :: whyNoHdr( bool bArea, QString& soTitle, QString& soText )
{
   const QString soProduct = UiSettings::productName();
   soTitle = QStringLiteral( "HDR Unavailable" );
   if ( s_bOffByEnv_qt )
      soText = QStringLiteral( "HDR is turned off for %1 (%2=off). Start %1 without it to use HDR." )
               .arg( soProduct, QString::fromLatin1( UiSettings::envName( "RHI_HDR" ) ) );
   else if ( bArea )
      soText = QStringLiteral( "This window is on a display without HDR. Move it to an HDR display, "
                               "or turn on \"Use HDR\" for this display in Windows' display settings." );
   else if ( !bWindows10_qt() )
      soText = QStringLiteral( "HDR needs Windows 10 or 11 and an HDR display." );
   else if ( !s_bD3d11_qt )
      soText = QStringLiteral( "HDR works with Direct3D 11. %1 is drawing with %2." )
               .arg( soProduct, s_bD3d9_qt ? QStringLiteral( "Direct3D 9" ) : QStringLiteral( "another graphics API" ) );
   else {
      QString soWhat;
      if ( bAnyHdrOutput_qt( soWhat ) )
         soText = QStringLiteral( "HDR was turned on in Windows after %1 started. Start %1 again to use it." )
                  .arg( soProduct );
      else
         soText = QStringLiteral( "HDR is not turned on in Windows, so %1 cannot turn it on. "
                                  "Turn on Settings > System > Display > \"Use HDR\", then start %1 again." )
                  .arg( soProduct );
   }
}


bool RhiHdrQt5 :: bUserOn()
{
   if ( bOnWord_qt( soEnv_qt( "RHI_HDR" ) ) ) return true;
   return UiSettings::settings().value( QStringLiteral( "rhiHdrOn" ), false ).toBool();
}


void RhiHdrQt5 :: setUserOn( bool bOn )
{
   UiSettings::settings().setValue( QStringLiteral( "rhiHdrOn" ), bOn );
}


float RhiHdrQt5 :: fHdrBoost()
{
   static float fBoost = -1.0f;
   if ( fBoost < 0.0f ) {
      QString so = soEnv_qt( "RHI_HDR_BOOST" );
      if ( so.isEmpty() )
         so = UiSettings::settings().value( QStringLiteral( "rhiHdrBoost" ) ).toString().trimmed().toLower();
      bool bOk = false;
      const float f = so.toFloat( &bOk );
      if ( so == QLatin1String( "peak" ) ) fBoost = 0.0f;
      else fBoost = bOk && f >= 1.0f ? f : 1.5f;
   }
   return fBoost;
}


float RhiHdrQt5 :: fColorsUpTo( float fSdrWhite, float fPeak )
{
   const float fBoost = fHdrBoost();
   return fBoost > 0.0f ? std::min( fSdrWhite * fBoost, fPeak ) : fPeak;
}


RhiHdrSwitchQt5 :: RhiHdrSwitchQt5( RhiWidgetQt5* pWidget )
   : QObject( pWidget ), pWidget_( pWidget ), bUserOn_( RhiHdrQt5::bUserOn() )
{
   pWidget_->setHdrWanted( bUserOn_ );
   connect( pWidget_, &RhiWidgetQt5::hdrChanged, this, [this]() {
      if ( fnHdrChanged ) fnHdrChanged( bHdr() );
   } );
   // the display may change: the window moved to another one, HDR or the SDR
   // brightness changed in Windows' settings
   QTimer* pTimer = new QTimer( this );
   connect( pTimer, &QTimer::timeout, this, [this]() {
      if ( pWidget_->isVisible() ) pWidget_->checkHdr();
   } );
   pTimer->start( 3000 );
}


bool RhiHdrSwitchQt5 :: bHdr() const
{
   return pWidget_->bHdrPossible();
}


void RhiHdrSwitchQt5 :: setUserOn( bool bOn )
{
   bUserOn_ = bOn;
   pWidget_->setHdrWanted( bOn );
}

}   // namespace cowkit::originals
