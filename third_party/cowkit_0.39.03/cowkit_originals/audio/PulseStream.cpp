/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_originals: Forrest Cowcat's own parts. This one was written from PulseAudio's public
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

// PulseStream.cpp -- see PulseStream.h
#if defined(__linux__) && !defined(__ANDROID__)

#include "PulseStream.h"

#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <dlfcn.h>
#include <thread>
#include <unistd.h>

namespace cowkit { namespace originals {

namespace {

struct Mainloop; struct Api; struct Context; struct Stream; struct Operation;   // libpulse's own, only pointed at
struct Spec { int nFormat; uint32_t nRate; uint8_t nChannels; };
struct Attr { uint32_t nMax, nTarget, nPrebuf, nMinReq, nFragment; };
enum { FormatU8 = 0, FormatS16 = 3, FormatS16Swapped = 4 };
enum { ContextReady = 4, ContextFailed = 5, ContextEnded = 6 };
enum { StreamReady = 2, StreamFailed = 3, StreamEnded = 4 };
enum { StartCorked = 1, Interpolate = 2, AutoTiming = 8, AdjustLatency = 0x2000 };
enum { NoAutospawn = 1 };
enum { SeekRelative = 0 };

struct Pulse {
   Mainloop* (*mainloopNew)();
   int (*mainloopStart)( Mainloop* );
   void (*mainloopStop)( Mainloop* );
   void (*mainloopFree)( Mainloop* );
   void (*lock)( Mainloop* );
   void (*unlock)( Mainloop* );
   Api* (*api)( Mainloop* );
   Context* (*contextNew)( Api*, const char* );
   int (*contextConnect)( Context*, const char*, int, const void* );
   int (*contextState)( Context* );
   int (*contextErrno)( Context* );
   void (*contextDisconnect)( Context* );
   void (*contextUnref)( Context* );
   Stream* (*streamNew)( Context*, const char*, const Spec*, const void* );
   int (*connectPlayback)( Stream*, const char*, const Attr*, int, const void*, Stream* );
   int (*streamState)( Stream* );
   int (*streamDisconnect)( Stream* );
   void (*streamUnref)( Stream* );
   int (*streamWrite)( Stream*, const void*, size_t, void (*)( void* ), int64_t, int );
   size_t (*writable)( Stream* );
   Operation* (*cork)( Stream*, int, void (*)( Stream*, int, void* ), void* );
   Operation* (*flush)( Stream*, void (*)( Stream*, int, void* ), void* );
   void (*operationUnref)( Operation* );
   int (*latency)( Stream*, uint64_t*, int* );
   void (*underflow)( Stream*, void (*)( Stream*, void* ), void* );
   const Attr* (*attr)( Stream* );
   const char* (*strerror)( int );

   bool bThere = false;
   Pulse()
   {
      void* const p = dlopen( "libpulse.so.0", RTLD_NOW );   // stays
      if (!p) return;
      bThere = true;
      auto take = [&]( auto& f, const char* pName ) {
         f = reinterpret_cast<std::decay_t<decltype( f )>>( dlsym( p, pName ) );
         bThere = bThere && f;
      };
      take( mainloopNew, "pa_threaded_mainloop_new" );
      take( mainloopStart, "pa_threaded_mainloop_start" );
      take( mainloopStop, "pa_threaded_mainloop_stop" );
      take( mainloopFree, "pa_threaded_mainloop_free" );
      take( lock, "pa_threaded_mainloop_lock" );
      take( unlock, "pa_threaded_mainloop_unlock" );
      take( api, "pa_threaded_mainloop_get_api" );
      take( contextNew, "pa_context_new" );
      take( contextConnect, "pa_context_connect" );
      take( contextState, "pa_context_get_state" );
      take( contextErrno, "pa_context_errno" );
      take( contextDisconnect, "pa_context_disconnect" );
      take( contextUnref, "pa_context_unref" );
      take( streamNew, "pa_stream_new" );
      take( connectPlayback, "pa_stream_connect_playback" );
      take( streamState, "pa_stream_get_state" );
      take( streamDisconnect, "pa_stream_disconnect" );
      take( streamUnref, "pa_stream_unref" );
      take( streamWrite, "pa_stream_write" );
      take( writable, "pa_stream_writable_size" );
      take( cork, "pa_stream_cork" );
      take( flush, "pa_stream_flush" );
      take( operationUnref, "pa_operation_unref" );
      take( latency, "pa_stream_get_latency" );
      take( underflow, "pa_stream_set_underflow_callback" );
      take( attr, "pa_stream_get_buffer_attr" );
      take( strerror, "pa_strerror" );
   }
};
Pulse& pulse()
{
   static Pulse p;
   return p;
}
bool bWsl() { return access( "/mnt/wslg", F_OK ) == 0; }

}  // namespace

struct PulseStream::Impl {
   Mainloop* pLoop = nullptr;
   Context* pContext = nullptr;
   Stream* pStream = nullptr;
   unsigned nBlockAlign = 0;
   unsigned nBytesSecond = 0;
   size_t nTarget = 0;                  // bytes: how much is kept waiting
   std::atomic<unsigned> nDry{ 0 };
   std::atomic<bool> bOn{ false };

   struct Lock {
      Mainloop* p;
      explicit Lock( Mainloop* p ) : p( p ) { pulse().lock( p ); }
      ~Lock() { pulse().unlock( p ); }
      Lock( const Lock& ) = delete;
      Lock& operator=( const Lock& ) = delete;
   };
   static void forget( Operation* p ) { if (p) pulse().operationUnref( p ); }   // sent; nobody waits for the answer
   static void ranDry( Stream*, void* p )
   {
      Impl* const pImpl = static_cast<Impl*>( p );
      if (pImpl->bOn) ++pImpl->nDry;
   }

   // until f() is not 0, or the time is over
   template <class F> int wait( F f, unsigned nMs )
   {
      const auto end = std::chrono::steady_clock::now() + std::chrono::milliseconds( nMs );
      for (;;) {
         {
            const Lock lock( pLoop );
            if (const int n = f()) return n;
         }
         if (std::chrono::steady_clock::now() > end) return 0;
         std::this_thread::sleep_for( std::chrono::milliseconds( 2 ) );
      }
   }
};

PulseStream::PulseStream() : p_( new Impl ) {}
PulseStream::~PulseStream()
{
   close();
   delete p_;
}

bool PulseStream::bWanted()
{
   const char* const p = std::getenv( "COWKIT_SOUND" );
   if (p && std::strcmp( p, "alsa" ) == 0) return false;
   return (p && std::strcmp( p, "pulse" ) == 0) || bWsl();
}

bool PulseStream::open( unsigned nRate, unsigned nBits, unsigned nChannels, unsigned nBufferBytes, std::string& soWhy )
{
   close();
   Pulse& pa = pulse();
   if (!pa.bThere) { soWhy = "no libpulse.so.0"; return false; }
   const Spec spec{ nBits == 8 ? FormatU8 : __BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__ ? FormatS16 : FormatS16Swapped, nRate, uint8_t( nChannels ) };
   p_->nBlockAlign = nBits / 8 * nChannels;

   // Just after WSL has started its sound server is not there yet ("Connection refused"); some seconds later it is.  Only the
   // first time: later on nobody wants to wait for it
   static bool bFirst = true;
   const auto end = std::chrono::steady_clock::now() + std::chrono::seconds( bFirst && bWsl() ? 5 : 1 );
   bFirst = false;
   for (;;) {
      p_->pLoop = pa.mainloopNew();
      if (!p_->pLoop) { soWhy = "pa_threaded_mainloop_new()"; return false; }
      p_->pContext = pa.contextNew( pa.api( p_->pLoop ), "CowKit" );
      int nError = 0;
      int nState = 0;
      if (p_->pContext && pa.contextConnect( p_->pContext, nullptr, NoAutospawn, nullptr ) >= 0 && pa.mainloopStart( p_->pLoop ) >= 0) {
         const auto left = std::chrono::duration_cast<std::chrono::milliseconds>( end - std::chrono::steady_clock::now() ).count();
         nState = p_->wait( [&] {
            const int n = pa.contextState( p_->pContext );
            return n == ContextReady || n == ContextFailed || n == ContextEnded ? n : 0;
         }, left > 500 ? unsigned( left ) : 500 );
      }
      if (nState == ContextReady) break;
      if (p_->pContext) nError = pa.contextErrno( p_->pContext );
      soWhy = std::string( "PulseAudio: " ) + (nState ? pa.strerror( nError ) : "no answer");
      close();
      p_->nBlockAlign = nBits / 8 * nChannels;
      if (std::chrono::steady_clock::now() > end) { p_->nBlockAlign = 0; return false; }
      std::this_thread::sleep_for( std::chrono::milliseconds( 250 ) );
   }

   // In WSL the way to Windows is long and uneven: 0.2 s, whatever the caller thinks is enough
   unsigned nMs = 0;
   if (const char* p = std::getenv( "COWKIT_SOUND_MS" )) nMs = unsigned( std::strtoul( p, nullptr, 10 ) );
   else if (bWsl()) nMs = 200;
   size_t nTarget = nBufferBytes / p_->nBlockAlign;
   const size_t nAsked = size_t( nRate ) * nMs / 1000;
   if (std::getenv( "COWKIT_SOUND_MS" ) ? nAsked != 0 : nAsked > nTarget) nTarget = nAsked;
   nTarget *= p_->nBlockAlign;
   Attr attr{};
   attr.nMax = uint32_t( -1 );
   attr.nTarget = uint32_t( nTarget );
   attr.nPrebuf = uint32_t( nTarget / 2 / p_->nBlockAlign * p_->nBlockAlign );
   attr.nMinReq = uint32_t( (nTarget / 10 / p_->nBlockAlign + 1) * p_->nBlockAlign );
   attr.nFragment = uint32_t( -1 );
   {
      const Impl::Lock lock( p_->pLoop );
      p_->pStream = pa.streamNew( p_->pContext, "sound", &spec, nullptr );
      if (p_->pStream) {
         pa.underflow( p_->pStream, Impl::ranDry, p_ );
         if (pa.connectPlayback( p_->pStream, nullptr, &attr, StartCorked | Interpolate | AutoTiming | AdjustLatency, nullptr, nullptr ) < 0) {
            pa.streamUnref( p_->pStream );
            p_->pStream = nullptr;
         }
      }
   }
   const int nState = !p_->pStream ? int( StreamFailed ) : p_->wait( [&] {
      const int n = pa.streamState( p_->pStream );
      return n == StreamReady || n == StreamFailed || n == StreamEnded ? n : 0;
   }, 4000 );
   if (nState != StreamReady) {
      {
         const Impl::Lock lock( p_->pLoop );
         soWhy = std::string( "PulseAudio's stream: " ) + (nState ? pa.strerror( pa.contextErrno( p_->pContext ) ) : "no answer");
      }
      close();
      return false;
   }
   const Impl::Lock lock( p_->pLoop );
   const Attr* const pGot = pa.attr( p_->pStream );   // the server may have wanted more
   p_->nTarget = pGot && pGot->nTarget && pGot->nTarget != uint32_t( -1 ) ? pGot->nTarget / p_->nBlockAlign * p_->nBlockAlign : nTarget;
   p_->nBytesSecond = nRate * p_->nBlockAlign;
   p_->nDry = 0;
   return true;
}

void PulseStream::close()
{
   Pulse& pa = pulse();
   p_->bOn = false;
   if (p_->pLoop) {
      {
         const Impl::Lock lock( p_->pLoop );
         if (p_->pStream) {
            pa.underflow( p_->pStream, nullptr, nullptr );
            pa.streamDisconnect( p_->pStream );
            pa.streamUnref( p_->pStream );
         }
         if (p_->pContext) {
            pa.contextDisconnect( p_->pContext );
            pa.contextUnref( p_->pContext );
         }
      }
      pa.mainloopStop( p_->pLoop );
      pa.mainloopFree( p_->pLoop );
   }
   p_->pLoop = nullptr;
   p_->pContext = nullptr;
   p_->pStream = nullptr;
   p_->nTarget = 0;
   p_->nBlockAlign = 0;
}

void PulseStream::start()
{
   if (!p_->pStream) return;
   const Impl::Lock lock( p_->pLoop );
   if (p_->bOn) p_->forget( pulse().flush( p_->pStream, nullptr, nullptr ) );
   p_->forget( pulse().cork( p_->pStream, 0, nullptr, nullptr ) );
   p_->bOn = true;
}

void PulseStream::stop()
{
   if (!p_->pStream || !p_->bOn) return;
   const Impl::Lock lock( p_->pLoop );
   p_->bOn = false;
   p_->forget( pulse().cork( p_->pStream, 1, nullptr, nullptr ) );
   p_->forget( pulse().flush( p_->pStream, nullptr, nullptr ) );
}

bool PulseStream::lost()
{
   if (!p_->pStream) return false;
   const Impl::Lock lock( p_->pLoop );
   return pulse().streamState( p_->pStream ) != StreamReady || pulse().contextState( p_->pContext ) != ContextReady;
}

unsigned PulseStream::nBufferBytes() const { return unsigned( p_->nTarget ); }
unsigned PulseStream::nKeptMs() const { return p_->nBytesSecond ? unsigned( 1000 * uint64_t( p_->nTarget ) / p_->nBytesSecond ) : 0; }
unsigned PulseStream::nRanDry() const { return p_->nDry; }

unsigned PulseStream::nBytesFree()
{
   if (!p_->pStream || !p_->bOn) return 0;
   const Impl::Lock lock( p_->pLoop );
   size_t n = pulse().writable( p_->pStream );
   if (n == size_t( -1 )) return 0;
   if (n > p_->nTarget) n = p_->nTarget;
   return unsigned( n / p_->nBlockAlign * p_->nBlockAlign );
}

unsigned PulseStream::write( const void* pSamples, unsigned nBytes )
{
   const unsigned nFree = nBytesFree();
   if (nBytes > nFree) nBytes = nFree;
   if (!nBytes || !pSamples) return 0;
   nBytes = nBytes / p_->nBlockAlign * p_->nBlockAlign;
   const Impl::Lock lock( p_->pLoop );
   return pulse().streamWrite( p_->pStream, pSamples, nBytes, nullptr, 0, SeekRelative ) < 0 ? 0 : nBytes;
}

unsigned PulseStream::nHeardMs()
{
   if (!p_->pStream || !p_->bOn) return 0;
   const Impl::Lock lock( p_->pLoop );
   uint64_t n = 0;
   int bNegative = 0;
   return pulse().latency( p_->pStream, &n, &bNegative ) < 0 || bNegative ? 0 : unsigned( n / 1000 );
}

} }

#endif  // Linux
