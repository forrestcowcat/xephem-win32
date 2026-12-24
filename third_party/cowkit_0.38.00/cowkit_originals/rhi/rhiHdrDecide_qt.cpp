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
// rhiHdrDecide_qt.cpp -- CowKit 0.37.35.55.04 (requested by Forrest Cowcat): RhiHdrQt, the decision (was the first
// part of rhiHdr_qt.cpp, the same code), in a file of its own: it needs no QRhi, so a program can build it without
// the HDR window (RhiHdrWindowQt: QRhi, Qt 6.7 or later). Nestopia Qt 1.540.103 builds only this one: its picture
// is its own swap chain. Also from Nestopia Qt: decided once (reset() for the tests), soDecision(), the picture's
// peak (fPicturePeak, 1.540.81); the log lines through UiSettings::log.
// Windows first (see rhiHdr_qt.cpp)
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <dxgi1_6.h>
#endif

#include <QWidget>   // (rhiHdr_qt.h's setContainer needs the whole class)
#include <cowkit_originals/rhi/rhiHdr_qt.h>
#include <cowkit_originals/settings/UiSettings_qt.h>

#include <QString>
#include <QStringList>

namespace cowkit::originals {

namespace {

enum HdrModeQt { HdrOffQt, HdrWindowsQt, HdrWindowsSdrQt };
HdrModeQt s_eHdrMode_qt = HdrOffQt;
// [patched] Qt port (29.2.5.22): what decide() saw, for whyNoHdr()
bool s_bD3d_qt = false;
bool s_bOffByEnv_qt = false;
bool s_bDecided_qt = false;   // CowKit 0.37.35.55.04
QString s_soDecision_qt;      // CowKit 0.37.35.55.04


// Windows: is any display output in the HDR10 color space now (Windows'
// "Use HDR" on)?  As Qt's own check (qdxgihdrinfo.cpp), for all outputs.
bool bAnyHdrOutput_qt( QString& soWhat )
{
#ifdef _WIN32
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
   soWhat = QStringLiteral( "the HDR check is for Windows (%1=on tries anyway)" ).arg( QString::fromLatin1( UiSettings::envName( "RHI_HDR" ) ) );
   return false;
#endif
}


// CowKit 0.37.35.55.04: the decision, kept (soDecision) and logged ("HDR: ...")
void logDecision_qt( const QString& so )
{
   s_soDecision_qt = so;
   UiSettings::log( QStringLiteral( "HDR: " ) + so );
}

}   // namespace


// ---------------------------------------------------------------------------
// once per program
// ---------------------------------------------------------------------------

void RhiHdrQt :: decide( bool bD3d )
{
   // CowKit 0.37.35.55.04, from Nestopia Qt: once (later calls do nothing; reset() for the tests)
   if ( s_bDecided_qt ) return;
   s_bDecided_qt = true;
   s_bOffByEnv_qt = false;
   s_bD3d_qt = bD3d;   // [patched] Qt port (29.2.5.22)
   const QString soEnv = qEnvironmentVariable( UiSettings::envName( "RHI_HDR" ).constData() ).trimmed().toLower();
   if ( soEnv == QLatin1String( "off" ) || soEnv == QLatin1String( "0" ) || soEnv == QLatin1String( "no" ) ) {
      s_eHdrMode_qt = HdrOffQt;
      s_bOffByEnv_qt = true;   // [patched] Qt port (29.2.5.22)
      logDecision_qt( QStringLiteral( "off (%1=%2)" ).arg( QString::fromLatin1( UiSettings::envName( "RHI_HDR" ) ), soEnv ) );
      return;
   }
   if ( soEnv == QLatin1String( "sdr" ) ) {
      s_eHdrMode_qt = HdrWindowsSdrQt;
      logDecision_qt( QStringLiteral( "off, the drawing areas in their own windows all the same (%1=sdr, testing)" )
                         .arg( QString::fromLatin1( UiSettings::envName( "RHI_HDR" ) ) ) );
      return;
   }
   if ( soEnv == QLatin1String( "on" ) || soEnv == QLatin1String( "1" ) || soEnv == QLatin1String( "yes" ) ) {
      s_eHdrMode_qt = HdrWindowsQt;
      logDecision_qt( QStringLiteral( "tried on every drawing area's display (%1=on)" )
                         .arg( QString::fromLatin1( UiSettings::envName( "RHI_HDR" ) ) ) );
      return;
   }
   QString soWhat;
   if ( !bD3d ) {
      s_eHdrMode_qt = HdrOffQt;
      logDecision_qt( QStringLiteral( "off (automatic HDR is for Direct3D; %1=on tries anyway)" )
                         .arg( QString::fromLatin1( UiSettings::envName( "RHI_HDR" ) ) ) );
      return;
   }
   const bool bHdr = bAnyHdrOutput_qt( soWhat );
   s_eHdrMode_qt = bHdr ? HdrWindowsQt : HdrOffQt;
   logDecision_qt( bHdr ? QStringLiteral( "on where the display is HDR (%1)" ).arg( soWhat )
                        : QStringLiteral( "off: no display has HDR on (Windows: Settings > Display > Use HDR, then start %1 again) (%2)" )
                          .arg( UiSettings::productName(), soWhat ) );
}


bool RhiHdrQt :: bWindows()
{
   return s_eHdrMode_qt != HdrOffQt;
}


bool RhiHdrQt :: bHdrAllowed()
{
   return s_eHdrMode_qt == HdrWindowsQt;
}


// [patched] Qt port (29.2.5.22): the reasons, most specific first
void RhiHdrQt :: whyNoHdr( bool bWindow, bool bWindowHdr, QString& soTitle, QString& soText )
{
   // [patched] Qt port (29.2.5.38): "Unavailable" capitalized (the user's
   // request; was "HDR unavailable")
   soTitle = QStringLiteral( "HDR Unavailable" );
   if ( bWindow && bWindowHdr ) {
      soText = QStringLiteral( "HDR is available here." );
      return;
   }
   if ( s_bOffByEnv_qt ) {
      soText = QStringLiteral( "HDR is turned off for %1 (%2=off). "
                               "Start %1 without it to use HDR." ).arg( UiSettings::productName(), QString::fromLatin1( UiSettings::envName( "RHI_HDR" ) ) );
      return;
   }
   if ( s_eHdrMode_qt == HdrWindowsSdrQt ) {
      soText = QStringLiteral( "HDR is turned off for testing (%1=sdr)." ).arg( QString::fromLatin1( UiSettings::envName( "RHI_HDR" ) ) );
      return;
   }
   if ( bWindow ) {
      soText = QStringLiteral( "This window is on a display without HDR. Move it to an HDR display, "
                               "or turn on \"Use HDR\" for this display in Windows' display settings." );
      return;
   }
#ifdef _WIN32
   if ( !s_bD3d_qt ) {
      soText = QStringLiteral( "HDR works with Direct3D. %1 is drawing with another graphics API "
                               "(right-click the performance display's triangle: Graphics API)." ).arg( UiSettings::productName() );
      return;
   }
   QString soWhat;
   if ( bAnyHdrOutput_qt( soWhat ) ) {
      soText = QStringLiteral( "HDR was turned on in Windows after %1 started. "
                               "Start %1 again to use it." ).arg( UiSettings::productName() );
      return;
   }
   soText = QStringLiteral( "HDR is not turned on in Windows, so %1 cannot turn it on. "
                            "Turn on Settings > System > Display > \"Use HDR\", then start %1 again." ).arg( UiSettings::productName() );
#else
   soText = QStringLiteral( "HDR in %1 needs Windows with an HDR display "
                            "(\"Use HDR\" on in Windows' display settings)." ).arg( UiSettings::productName() );
#endif
}


// CowKit 0.37.35.55.04, from Nestopia Qt
QString RhiHdrQt :: soDecision()
{
   return s_soDecision_qt;
}


void RhiHdrQt :: reset()
{
   s_eHdrMode_qt = HdrOffQt;
   s_bD3d_qt = false;
   s_bOffByEnv_qt = false;
   s_bDecided_qt = false;
   s_soDecision_qt.clear();
}


// CowKit 0.37.35.55.04 (requested by Forrest Cowcat), from Nestopia Qt 1.540.81: the display's peak, at most
// fMaxBoost times SDR white, at least SDR white
float RhiHdrQt :: fPicturePeak( float fSdrWhite, float fDisplayPeak )
{
   const float fMost = fSdrWhite * fMaxBoost;
   return fDisplayPeak < fSdrWhite ? fSdrWhite : fDisplayPeak > fMost ? fMost : fDisplayPeak;
}

}   // namespace cowkit::originals
