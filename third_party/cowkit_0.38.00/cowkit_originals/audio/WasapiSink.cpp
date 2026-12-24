/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_originals: Forrest Cowcat's own parts. This one was written for the modern builds of the
 * original Nestopia 1.40 Win32 GUI in his nestopia-qt, from Microsoft's public WASAPI interfaces
 * alone: no code of Nestopia, of Qt or of anyone else is used.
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

// WasapiSink.cpp -- CowKit 0.37.35.55.07 (requested by Forrest Cowcat). See WasapiSink.h.

#include "WasapiSink.h"

#ifdef _WIN32

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <objbase.h>
#include <mmreg.h>
#include <mmdeviceapi.h>
#include <audioclient.h>
#include <propidl.h>
#include <cstring>

namespace cowkit { namespace originals {

namespace {

// the interfaces' ids, said here (the SDK has them through __uuidof or uuid.lib, a compiler's or the other's)
const CLSID clsidEnumerator = { 0xBCDE0395, 0xE52F, 0x467C, { 0x8E, 0x3D, 0xC4, 0x57, 0x92, 0x91, 0x69, 0x2E } };
const IID iidEnumerator = { 0xA95664D2, 0x9614, 0x4F35, { 0xA7, 0x46, 0xDE, 0x8D, 0xB6, 0x36, 0x17, 0xE6 } };
const IID iidAudioClient = { 0x1CB9AD4C, 0xDBFA, 0x4C32, { 0xB1, 0x78, 0xC2, 0xF5, 0x68, 0xA7, 0x03, 0xB2 } };
const IID iidRenderClient = { 0xF294ACFC, 0x3146, 0x4483, { 0xA7, 0xBF, 0xAD, 0xDC, 0xA7, 0xC2, 0x60, 0xE2 } };
// PKEY_Device_FriendlyName
const PROPERTYKEY keyFriendlyName = { { 0xA45C254E, 0xDF1C, 0x4EFD, { 0x80, 0x20, 0x67, 0xD1, 0x46, 0xA8, 0x50, 0xE0 } }, 14 };

// AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM, AUDCLNT_STREAMFLAGS_SRC_DEFAULT_QUALITY (older SDK headers lack the names)
const DWORD flagAutoConvert = 0x80000000u;
const DWORD flagSrcDefaultQuality = 0x08000000u;

template<class T> void release( T*& p )
{
   if (p) { p->Release(); p = nullptr; }
}

// COM on this thread: true if CoUninitialize is owed
bool bStartCom()
{
   const HRESULT hr = CoInitializeEx( nullptr, COINIT_APARTMENTTHREADED );
   return hr == S_OK || hr == S_FALSE;   // (RPC_E_CHANGED_MODE: the thread has COM another way, which is fine)
}

IMMDeviceEnumerator* pMakeEnumerator()
{
   void* p = nullptr;
   if (FAILED( CoCreateInstance( clsidEnumerator, nullptr, CLSCTX_ALL, iidEnumerator, &p ) )) return nullptr;
   return static_cast<IMMDeviceEnumerator*>( p );
}

}  // namespace

struct WasapiSink::Impl {
   bool bCom = false;
   IAudioClient* pClient = nullptr;
   IAudioRenderClient* pRender = nullptr;
   unsigned nBlockAlign = 0;     // the caller's bytes a sample frame
   unsigned nBits = 0;           // the caller's
   unsigned nChannels = 0;
   bool bWiden = false;          // the caller gives 8 bits, the stream is 16 (the system refused 8)
   UINT32 nTargetFrames = 0;     // how much is kept waiting: the caller's buffer
   UINT32 nStreamFrames = 0;     // the stream's own buffer (at least the target)
   bool bStarted = false;
   bool bLost = false;

   void note( HRESULT hr )
   {
      // (AUDCLNT_E_RESOURCES_INVALIDATED by its number: older SDK headers lack the name)
      if (hr == AUDCLNT_E_DEVICE_INVALIDATED || hr == AUDCLNT_E_SERVICE_NOT_RUNNING ||
          hr == static_cast<HRESULT>( 0x88890026u )) bLost = true;
   }

   bool bPadding( UINT32& nPadding )
   {
      if (!pClient) return false;
      const HRESULT hr = pClient->GetCurrentPadding( &nPadding );
      if (FAILED( hr )) { note( hr ); return false; }
      return true;
   }

   // nFrames of the caller's samples (pSamples) or of silence (nullptr) into the stream
   bool bPut( const void* pSamples, UINT32 nFrames )
   {
      if (!nFrames) return true;
      BYTE* pTo = nullptr;
      HRESULT hr = pRender->GetBuffer( nFrames, &pTo );
      if (FAILED( hr )) { note( hr ); return false; }
      if (!pSamples) {
         hr = pRender->ReleaseBuffer( nFrames, 2 /* AUDCLNT_BUFFERFLAGS_SILENT */ );
      } else {
         if (bWiden) {
            const unsigned char* pFrom = static_cast<const unsigned char*>( pSamples );
            short* pWide = reinterpret_cast<short*>( pTo );
            const size_t n = size_t( nFrames ) * nChannels;
            for (size_t i = 0; i < n; ++i) pWide[i] = short( (int( pFrom[i] ) - 128) * 256 );
         } else {
            std::memcpy( pTo, pSamples, size_t( nFrames ) * nBlockAlign );
         }
         hr = pRender->ReleaseBuffer( nFrames, 0 );
      }
      if (FAILED( hr )) { note( hr ); return false; }
      return true;
   }
};

std::vector<WasapiSink::Device> WasapiSink::devices()
{
   std::vector<Device> aDevices;
   const bool bCom = bStartCom();
   IMMDeviceEnumerator* pEnumerator = pMakeEnumerator();
   IMMDeviceCollection* pAll = nullptr;
   if (pEnumerator && SUCCEEDED( pEnumerator->EnumAudioEndpoints( eRender, DEVICE_STATE_ACTIVE, &pAll ) )) {
      UINT nCount = 0;
      pAll->GetCount( &nCount );
      for (UINT i = 0; i < nCount; ++i) {
         IMMDevice* pDevice = nullptr;
         if (FAILED( pAll->Item( i, &pDevice ) )) continue;
         Device device;
         LPWSTR pId = nullptr;
         if (SUCCEEDED( pDevice->GetId( &pId ) ) && pId) {
            device.soId = pId;
            CoTaskMemFree( pId );
         }
         IPropertyStore* pStore = nullptr;
         if (SUCCEEDED( pDevice->OpenPropertyStore( STGM_READ, &pStore ) )) {
            PROPVARIANT value;
            PropVariantInit( &value );
            if (SUCCEEDED( pStore->GetValue( keyFriendlyName, &value ) ) && value.vt == VT_LPWSTR && value.pwszVal)
               device.soName = value.pwszVal;
            PropVariantClear( &value );
            pStore->Release();
         }
         pDevice->Release();
         if (!device.soId.empty()) aDevices.push_back( device );
      }
   }
   release( pAll );
   release( pEnumerator );
   if (bCom) CoUninitialize();
   return aDevices;
}

WasapiSink::WasapiSink() : p_( new Impl )
{
   p_->bCom = bStartCom();
}

WasapiSink::~WasapiSink()
{
   close();
   if (p_->bCom) CoUninitialize();
   delete p_;
}

bool WasapiSink::open( const std::wstring& soDeviceId, unsigned nRate, unsigned nBits, unsigned nChannels,
                       unsigned nBufferBytes, std::string& soWhy )
{
   close();
   soWhy.clear();
   if (!nRate || (nBits != 8 && nBits != 16) || !nChannels) { soWhy = "the sample format"; return false; }
   const unsigned nBlockAlign = nBits / 8 * nChannels;
   const UINT32 nFrames = nBufferBytes / nBlockAlign;
   if (!nFrames) { soWhy = "the buffer size"; return false; }

   IMMDeviceEnumerator* pEnumerator = pMakeEnumerator();
   if (!pEnumerator) { soWhy = "CoCreateInstance( MMDeviceEnumerator )"; return false; }
   IMMDevice* pDevice = nullptr;
   const HRESULT hrDevice = soDeviceId.empty() ? pEnumerator->GetDefaultAudioEndpoint( eRender, eConsole, &pDevice )
                                               : pEnumerator->GetDevice( soDeviceId.c_str(), &pDevice );
   release( pEnumerator );
   if (FAILED( hrDevice ) || !pDevice) {
      soWhy = soDeviceId.empty() ? "IMMDeviceEnumerator::GetDefaultAudioEndpoint()" : "IMMDeviceEnumerator::GetDevice()";
      return false;
   }

   // the stream: the caller's format; the system converts it to the device's (rate, channels, bits). 8 bits
   // refused: 16 asked for, and write() widens the samples
   const REFERENCE_TIME nDuration = REFERENCE_TIME( (10000000.0 * nFrames) / nRate + 0.5 );
   bool bWiden = false;
   HRESULT hr = E_FAIL;
   for (int nTry = 0; nTry < (nBits == 8 ? 2 : 1); ++nTry) {
      void* pClient = nullptr;
      hr = pDevice->Activate( iidAudioClient, CLSCTX_ALL, nullptr, &pClient );
      if (FAILED( hr )) { soWhy = "IMMDevice::Activate( IAudioClient )"; break; }
      p_->pClient = static_cast<IAudioClient*>( pClient );
      bWiden = nTry == 1;
      WAVEFORMATEX format;
      std::memset( &format, 0, sizeof format );
      format.wFormatTag = WAVE_FORMAT_PCM;
      format.nChannels = WORD( nChannels );
      format.nSamplesPerSec = nRate;
      format.wBitsPerSample = WORD( bWiden ? 16 : nBits );
      format.nBlockAlign = WORD( format.wBitsPerSample / 8 * nChannels );
      format.nAvgBytesPerSec = nRate * format.nBlockAlign;
      hr = p_->pClient->Initialize( AUDCLNT_SHAREMODE_SHARED, flagAutoConvert | flagSrcDefaultQuality,
                                    nDuration, 0, &format, nullptr );
      if (SUCCEEDED( hr )) break;
      soWhy = "IAudioClient::Initialize()";
      release( p_->pClient );
   }
   pDevice->Release();
   if (FAILED( hr )) { close(); return false; }

   UINT32 nStreamFrames = 0;
   hr = p_->pClient->GetBufferSize( &nStreamFrames );
   if (FAILED( hr ) || !nStreamFrames) { soWhy = "IAudioClient::GetBufferSize()"; close(); return false; }
   void* pRender = nullptr;
   hr = p_->pClient->GetService( iidRenderClient, &pRender );
   if (FAILED( hr )) { soWhy = "IAudioClient::GetService( IAudioRenderClient )"; close(); return false; }
   p_->pRender = static_cast<IAudioRenderClient*>( pRender );

   p_->nBlockAlign = nBlockAlign;
   p_->nBits = nBits;
   p_->nChannels = nChannels;
   p_->bWiden = bWiden;
   p_->nStreamFrames = nStreamFrames;
   p_->nTargetFrames = nFrames < nStreamFrames ? nFrames : nStreamFrames;
   p_->bStarted = false;
   p_->bLost = false;
   return true;
}

void WasapiSink::close()
{
   if (p_->pClient && p_->bStarted) p_->pClient->Stop();
   release( p_->pRender );
   release( p_->pClient );
   p_->bStarted = false;
   p_->bLost = false;
   p_->nTargetFrames = p_->nStreamFrames = 0;
   p_->nBlockAlign = 0;
}

bool WasapiSink::bOpen() const { return p_->pClient && p_->pRender; }

bool WasapiSink::start()
{
   if (!bOpen() || p_->bLost) return false;
   if (p_->bStarted) { p_->pClient->Stop(); p_->bStarted = false; }
   HRESULT hr = p_->pClient->Reset();
   if (FAILED( hr )) { p_->note( hr ); return false; }
   if (!p_->bPut( nullptr, p_->nTargetFrames )) return false;   // a buffer's worth of silence first
   hr = p_->pClient->Start();
   if (FAILED( hr )) { p_->note( hr ); return false; }
   p_->bStarted = true;
   return true;
}

void WasapiSink::stop()
{
   if (bOpen() && p_->bStarted) {
      p_->note( p_->pClient->Stop() );
      p_->bStarted = false;
   }
}

bool WasapiSink::bPlaying() const { return bOpen() && p_->bStarted && !p_->bLost; }
bool WasapiSink::lost() const { return p_->bLost; }
unsigned WasapiSink::nBufferBytes() const { return unsigned( p_->nTargetFrames ) * p_->nBlockAlign; }

unsigned WasapiSink::nBytesFree()
{
   UINT32 nPadding = 0;
   if (!bOpen() || !p_->bPadding( nPadding )) return 0;
   return nPadding < p_->nTargetFrames ? unsigned( p_->nTargetFrames - nPadding ) * p_->nBlockAlign : 0;
}

unsigned WasapiSink::write( const void* pSamples, unsigned nBytes )
{
   UINT32 nPadding = 0;
   if (!bOpen() || !pSamples || !p_->bPadding( nPadding )) return 0;
   UINT32 nFrames = nBytes / p_->nBlockAlign;
   const UINT32 nRoom = nPadding < p_->nStreamFrames ? p_->nStreamFrames - nPadding : 0;
   if (nFrames > nRoom) nFrames = nRoom;
   if (!p_->bPut( pSamples, nFrames )) return 0;
   return unsigned( nFrames ) * p_->nBlockAlign;
}

} }

#endif  // _WIN32
