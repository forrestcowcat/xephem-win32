/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_originals: Forrest Cowcat's own parts. This one was written from alsa-lib's public
 * interfaces alone: no code of Nestopia, of Qt or of anyone else is used.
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

// AlsaSink.cpp -- CowKit 0.38.07 (requested by Forrest Cowcat). See AlsaSink.h.

#include "AlsaSink.h"
#include "PulseStream.h"

#if defined(__linux__) && !defined(__ANDROID__)

#ifdef COWKIT_HAVE_ALSA
#include <string>
#include <vector>
#include <cstdio>
#include <cstdarg>
#include <alsa/asoundlib.h>
#include <chrono>
#include <condition_variable>
#include <memory>
#include <mutex>
#include <thread>
#include <unistd.h>
#include <cerrno>
#include <cstdint>
#include <cstdlib>
#endif

namespace cowkit { namespace originals {

#ifdef COWKIT_HAVE_ALSA

namespace {

std::string soNarrow( const std::wstring& so )
{
   std::string soOut;
   for (wchar_t c : so) {
      const uint32_t n = uint32_t( c );
      if (n < 0x80) soOut += char( n );
      else if (n < 0x800) { soOut += char( 0xC0 | n >> 6 ); soOut += char( 0x80 | (n & 63) ); }
      else {
         if (n < 0x10000) soOut += char( 0xE0 | n >> 12 );
         else { soOut += char( 0xF0 | n >> 18 ); soOut += char( 0x80 | (n >> 12 & 63) ); }
         soOut += char( 0x80 | (n >> 6 & 63) );
         soOut += char( 0x80 | (n & 63) );
      }
   }
   return soOut;
}

std::wstring soWide( const std::string& so )
{
   std::wstring soOut;
   for (size_t i = 0; i < so.size();) {
      const unsigned char b = static_cast<unsigned char>( so[i++] );
      const int nMore = b >= 0xF0 ? 3 : b >= 0xE0 ? 2 : b >= 0xC0 ? 1 : 0;
      uint32_t n = nMore ? b & (0x3Fu >> nMore) : b;
      for (int k = 0; k < nMore && i < so.size(); ++k) n = n << 6 | (static_cast<unsigned char>( so[i++] ) & 0x3F);
      soOut += wchar_t( n );
   }
   return soOut;
}

}  // namespace

struct AlsaSink::Impl {
   snd_pcm_t* pPcm = nullptr;
   unsigned nBlockAlign = 0;            // the caller's bytes a sample frame
   unsigned nChannels = 0;
   bool bWiden = false;                 // the caller gives 8 bits, the device takes 16
   snd_pcm_uframes_t nTargetFrames = 0; // how much is kept waiting: the caller's buffer
   snd_pcm_uframes_t nStreamFrames = 0; // ALSA's own
   bool bStarted = false;
   unsigned nRate = 0;                  // delay()
   unsigned nDry = 0;
   std::unique_ptr<PulseStream> pPulse; // set: everything goes to it (CowKit 0.38.15)
   bool bLost = false;
   std::vector<short> aWide;

   // after an error: true if the sink can go on (it ran dry, or the computer slept): empty and ready again
   bool bRecover( long nError )
   {
      if (nError == -EAGAIN || nError == -EINTR) return true;
      if (nError == -EPIPE || nError == -ESTRPIPE) {
         if (snd_pcm_prepare( pPcm ) >= 0) return true;
      }
      bLost = true;
      return false;
   }

   // the frames waiting to be heard
   bool bWaiting( snd_pcm_uframes_t& nWaiting )
   {
      nWaiting = 0;
      if (!pPcm || bLost) return false;
      const snd_pcm_sframes_t nAvail = snd_pcm_avail_update( pPcm );
      if (nAvail < 0) return bRecover( nAvail );
      if (snd_pcm_uframes_t( nAvail ) < nStreamFrames) nWaiting = nStreamFrames - snd_pcm_uframes_t( nAvail );
      return true;
   }

   // the caller's samples; how many frames were taken
   snd_pcm_uframes_t nPut( const void* pSamples, snd_pcm_uframes_t nFrames )
   {
      const char* pFrom = static_cast<const char*>( pSamples );
      unsigned nBlock = nBlockAlign;
      if (bWiden) {
         const unsigned char* p8 = static_cast<const unsigned char*>( pSamples );
         aWide.resize( size_t( nFrames ) * nChannels );
         for (size_t i = 0; i < aWide.size(); ++i) aWide[i] = short( (int( p8[i] ) - 128) * 256 );
         pFrom = reinterpret_cast<const char*>( aWide.data() );
         nBlock *= 2;
      }
      snd_pcm_uframes_t nDone = 0;
      for (int nTry = 0; nDone < nFrames && nTry < 3;) {
         const snd_pcm_sframes_t n = snd_pcm_writei( pPcm, pFrom + size_t( nDone ) * nBlock, nFrames - nDone );
         if (n == -EAGAIN) break;   // full
         if (n < 0) {
            ++nTry;
            if (!bRecover( n )) break;
            continue;
         }
         nDone += snd_pcm_uframes_t( n );
      }
      return nDone;
   }

   bool bRun()   // it plays what is waiting; also after it ran dry
   {
      if (snd_pcm_state( pPcm ) != SND_PCM_STATE_PREPARED) return true;
      const int n = snd_pcm_start( pPcm );
      return n >= 0 || bRecover( n );
   }
};

std::vector<AlsaSink::Device> AlsaSink::devices()
{
   std::vector<Device> aDevices;
   void** ppHints = nullptr;
   if (snd_device_name_hint( -1, "pcm", &ppHints ) < 0) return aDevices;
   for (void** pp = ppHints; *pp; ++pp) {
      char* pName = snd_device_name_get_hint( *pp, "NAME" );
      char* pText = snd_device_name_get_hint( *pp, "DESC" );
      char* pWay = snd_device_name_get_hint( *pp, "IOID" );   // nullptr: in and out
      const std::string soName = pName ? pName : "";
      // ALSA's own converters stand in the same list: not outputs (0.38.09)
      static const char* const apTools[] = { "null", "lavrate", "samplerate", "speexrate", "speex", "upmix", "vdownmix", "oss" };
      bool bTool = false;
      for (const char* p : apTools) bTool = bTool || soName == p;
      if (!soName.empty() && !bTool && (!pWay || std::string( pWay ) == "Output")) {
         std::string soText = pText ? pText : soName;
         for (char& c : soText) if (c == '\n') c = ',';
         aDevices.push_back( { soWide( soName ), soWide( soText ) } );
      }
      std::free( pName );
      std::free( pText );
      std::free( pWay );
   }
   snd_device_name_free_hint( ppHints );
   return aDevices;
}

AlsaSink::AlsaSink() : p_( new Impl ) {}

AlsaSink::~AlsaSink()
{
   close();
   delete p_;
}

static std::string& soAlsaSaid()
{
   static thread_local std::string so;
   return so;
}
static void keepError( const char*, int, const char* pFunction, int nError, const char* pForm, ... )
{
   char acText[400];
   va_list v;
   va_start( v, pForm );
   std::vsnprintf( acText, sizeof acText, pForm, v );
   va_end( v );
   soAlsaSaid() += std::string( "ALSA: " ) + pFunction + ": " + acText + (nError ? std::string( ": " ) + snd_strerror( nError ) : std::string()) + "\n";
}

bool AlsaSink::open( const std::wstring& soDeviceId, unsigned nRate, unsigned nBits, unsigned nChannels,
                     unsigned nBufferBytes, std::string& soWhy )
{
   close();
   soWhy.clear();
   if (!nRate || (nBits != 8 && nBits != 16) || !nChannels) { soWhy = "the sample format"; return false; }
   const unsigned nBlockAlign = nBits / 8 * nChannels;
   const snd_pcm_uframes_t nFrames = nBufferBytes / nBlockAlign;
   if (!nFrames) { soWhy = "the buffer size"; return false; }

   // CowKit 0.38.15: see PulseStream.h.  Without an answer from it ALSA is tried as before
   if ((soDeviceId.empty() || soDeviceId == L"pulse") && PulseStream::bWanted()) {
      auto pPulse = std::make_unique<PulseStream>();
      if (pPulse->open( nRate, nBits, nChannels, nBufferBytes, soWhy )) {
         p_->pPulse = std::move( pPulse );
         p_->nBlockAlign = nBlockAlign;
         return true;
      }
   }

   // CowKit 0.38.10, requested by Forrest Cowcat: "default" is the first sound card unless a file says otherwise, and WSL has
   // no card, only a PulseAudio server (Ubuntu installs the file that would make it the default as an .example).  So the
   // sound servers by their own names after it.
   std::vector<std::string> aNames;
   if (soDeviceId.empty()) aNames = { "default", "pulse", "pipewire" };
   else aNames = { soNarrow( soDeviceId ) };
   // What ALSA would print for a name that is not there is only of interest if none of them is
   soAlsaSaid().clear();
   snd_lib_error_set_handler( keepError );
   int nError = 0;
   for (const std::string& soName : aNames) {
      nError = snd_pcm_open( &p_->pPcm, soName.c_str(), SND_PCM_STREAM_PLAYBACK, SND_PCM_NONBLOCK );
      if (nError >= 0) break;
      p_->pPcm = nullptr;
      soWhy += (soWhy.empty() ? "" : "; ") + ("snd_pcm_open( " + soName + " ): ") + snd_strerror( nError );
   }
   snd_lib_error_set_handler( nullptr );
   if (nError < 0) {
      std::fputs( soAlsaSaid().c_str(), stderr );
      return false;
   }
   soWhy.clear();
   auto bFail = [&]( const char* pWhat ) {
      soWhy = std::string( pWhat ) + ": " + snd_strerror( nError );
      close();
      return false;
   };

   snd_pcm_hw_params_t* pHw = nullptr;
   snd_pcm_hw_params_alloca( &pHw );
   if ((nError = snd_pcm_hw_params_any( p_->pPcm, pHw )) < 0) return bFail( "snd_pcm_hw_params_any()" );
   snd_pcm_hw_params_set_rate_resample( p_->pPcm, pHw, 1 );   // ALSA converts (what a sound server does for itself)
   if ((nError = snd_pcm_hw_params_set_access( p_->pPcm, pHw, SND_PCM_ACCESS_RW_INTERLEAVED )) < 0)
      return bFail( "snd_pcm_hw_params_set_access()" );
   p_->bWiden = false;
   nError = snd_pcm_hw_params_set_format( p_->pPcm, pHw, nBits == 8 ? SND_PCM_FORMAT_U8 : SND_PCM_FORMAT_S16 );
   if (nError < 0 && nBits == 8) {
      nError = snd_pcm_hw_params_set_format( p_->pPcm, pHw, SND_PCM_FORMAT_S16 );
      p_->bWiden = true;
   }
   if (nError < 0) return bFail( "snd_pcm_hw_params_set_format()" );
   if ((nError = snd_pcm_hw_params_set_channels( p_->pPcm, pHw, nChannels )) < 0) return bFail( "snd_pcm_hw_params_set_channels()" );
   if ((nError = snd_pcm_hw_params_set_rate( p_->pPcm, pHw, nRate, 0 )) < 0) return bFail( "snd_pcm_hw_params_set_rate()" );
   // four pieces: that often the device says how far it is
   snd_pcm_uframes_t nBuffer = nFrames, nPeriod = nFrames / 4 ? nFrames / 4 : 1;
   if ((nError = snd_pcm_hw_params_set_period_size_near( p_->pPcm, pHw, &nPeriod, nullptr )) < 0)
      return bFail( "snd_pcm_hw_params_set_period_size_near()" );
   if ((nError = snd_pcm_hw_params_set_buffer_size_near( p_->pPcm, pHw, &nBuffer )) < 0)
      return bFail( "snd_pcm_hw_params_set_buffer_size_near()" );
   if ((nError = snd_pcm_hw_params( p_->pPcm, pHw )) < 0) return bFail( "snd_pcm_hw_params()" );
   if ((nError = snd_pcm_hw_params_get_buffer_size( pHw, &nBuffer )) < 0 || !nBuffer) return bFail( "snd_pcm_hw_params_get_buffer_size()" );

   snd_pcm_sw_params_t* pSw = nullptr;
   snd_pcm_sw_params_alloca( &pSw );
   if ((nError = snd_pcm_sw_params_current( p_->pPcm, pSw )) < 0) return bFail( "snd_pcm_sw_params_current()" );
   snd_pcm_uframes_t nNever = 0;
   snd_pcm_sw_params_get_boundary( pSw, &nNever );
   snd_pcm_sw_params_set_start_threshold( p_->pPcm, pSw, nNever );   // it starts when start() or write() says so
   if ((nError = snd_pcm_sw_params( p_->pPcm, pSw )) < 0) return bFail( "snd_pcm_sw_params()" );

   p_->nBlockAlign = nBlockAlign;
   p_->nChannels = nChannels;
   p_->nStreamFrames = nBuffer;
   p_->nTargetFrames = nFrames < nBuffer ? nFrames : nBuffer;
   p_->nRate = nRate;
   p_->nDry = 0;
   return true;
}

void AlsaSink::close()
{
   p_->pPulse.reset();
   if (p_->pPcm) {
      // CowKit 0.38.14, requested by Forrest Cowcat ("想退出 感觉卡好久"): both ask the sound server and wait for its answer, and
      // WSLg's can take long.  So a thread of its own does it, and nobody waits for it longer than 0.2 s
      struct Done { std::mutex mutex; std::condition_variable wake; bool b = false; };
      auto pDone = std::make_shared<Done>();
      snd_pcm_t* const pPcm = p_->pPcm;
      p_->pPcm = nullptr;
      std::thread( [pPcm, pDone] {
         snd_pcm_drop( pPcm );   // at once: what is waiting is not played to its end
         snd_pcm_close( pPcm );
         const std::lock_guard<std::mutex> lock( pDone->mutex );
         pDone->b = true;
         pDone->wake.notify_all();
      } ).detach();
      std::unique_lock<std::mutex> lock( pDone->mutex );
      pDone->wake.wait_for( lock, std::chrono::milliseconds( 200 ), [&] { return pDone->b; } );
   }
   p_->bStarted = p_->bLost = p_->bWiden = false;
   p_->nTargetFrames = p_->nStreamFrames = 0;
   p_->nBlockAlign = 0;
}

bool AlsaSink::bOpen() const { return p_->pPcm != nullptr || p_->pPulse; }

bool AlsaSink::start()
{
   if (!bOpen() || p_->bLost) return false;
   if (p_->pPulse) {
      if (p_->pPulse->lost()) return false;
      p_->pPulse->start();
      return p_->bStarted = true;
   }
   p_->bStarted = false;
   snd_pcm_drop( p_->pPcm );
   const int n = snd_pcm_prepare( p_->pPcm );
   if (n < 0) { p_->bRecover( n ); return false; }
   // a buffer's worth of silence first (8 bits: 128 is silence)
   const std::vector<unsigned char> aSilence( size_t( p_->nTargetFrames ) * p_->nBlockAlign,
                                              p_->nBlockAlign == p_->nChannels ? 128 : 0 );
   if (p_->nPut( aSilence.data(), p_->nTargetFrames ) == 0 || !p_->bRun()) return false;
   p_->bStarted = true;
   return true;
}

void AlsaSink::stop()
{
   if (p_->pPulse) p_->pPulse->stop();
   // CowKit 0.38.14, requested by Forrest Cowcat (menus were slow to answer): no snd_pcm_drop(), which waits for the sound server:
   // what is waiting (less than a buffer) is played, then it is dry, and start() begins anew as ever
   p_->bStarted = false;
}

bool AlsaSink::bPlaying() const { return bOpen() && p_->bStarted && !lost(); }
bool AlsaSink::lost() const { return p_->pPulse ? p_->pPulse->lost() : p_->bLost; }
unsigned AlsaSink::nBufferBytes() const { return p_->pPulse ? p_->pPulse->nBufferBytes() : unsigned( p_->nTargetFrames ) * p_->nBlockAlign; }

// The server is not asked how long until it is heard: asking it hundreds of times a second was new in 0.38.11, and so was the silence
// on WSLg.  0: not known
bool AlsaSink::delay( Delay& d ) const
{
   if (!bPlaying()) return false;
   if (p_->pPulse) {   // it knows without asking the server
      d.nKeptMs = p_->pPulse->nKeptMs();
      d.nHeardMs = p_->pPulse->nHeardMs();
      d.nRanDry = p_->pPulse->nRanDry();
      return true;
   }
   if (!p_->nRate) return false;
   d.nKeptMs = unsigned( 1000 * p_->nTargetFrames / p_->nRate );
   d.nHeardMs = 0;
   d.nRanDry = p_->nDry;
   return true;
}

unsigned AlsaSink::nBytesFree()
{
   if (p_->pPulse) return bPlaying() ? p_->pPulse->nBytesFree() : 0;
   snd_pcm_uframes_t nWaiting = 0;
   if (!bPlaying() || !p_->bWaiting( nWaiting )) return 0;
   if (nWaiting == 0) ++p_->nDry;
   return nWaiting < p_->nTargetFrames ? unsigned( p_->nTargetFrames - nWaiting ) * p_->nBlockAlign : 0;
}

unsigned AlsaSink::write( const void* pSamples, unsigned nBytes )
{
   if (!bPlaying() || !pSamples) return 0;
   if (p_->pPulse) return p_->pPulse->write( pSamples, nBytes );
   const snd_pcm_uframes_t nFrames = nBytes / p_->nBlockAlign;
   if (!nFrames) return 0;
   const snd_pcm_uframes_t nDone = p_->nPut( pSamples, nFrames );
   if (nDone) p_->bRun();
   return unsigned( nDone ) * p_->nBlockAlign;
}

#else   // no alsa-lib when this was compiled

struct AlsaSink::Impl {};
std::vector<AlsaSink::Device> AlsaSink::devices() { return {}; }
AlsaSink::AlsaSink() : p_( new Impl ) {}
AlsaSink::~AlsaSink() { delete p_; }
bool AlsaSink::open( const std::wstring&, unsigned, unsigned, unsigned, unsigned, std::string& soWhy )
{
   soWhy = "built without ALSA (libasound2-dev)";
   return false;
}
void AlsaSink::close() {}
bool AlsaSink::bOpen() const { return false; }
bool AlsaSink::start() { return false; }
void AlsaSink::stop() {}
bool AlsaSink::bPlaying() const { return false; }
bool AlsaSink::lost() const { return false; }
bool AlsaSink::delay( Delay& ) const { return false; }
unsigned AlsaSink::nBufferBytes() const { return 0; }
unsigned AlsaSink::nBytesFree() { return 0; }
unsigned AlsaSink::write( const void*, unsigned ) { return 0; }

#endif

} }

#endif  // Linux
