/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_originals: Forrest Cowcat's own parts. This one was written from the Android NDK's public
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

// AaudioSink.cpp -- CowKit 0.38.07 (requested by Forrest Cowcat). See AaudioSink.h.

#include "AaudioSink.h"

#if defined(__ANDROID__) || defined(COWKIT_AAUDIO_STAND_IN)   // the second: the test on a computer

#include <aaudio/AAudio.h>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cwchar>

namespace cowkit { namespace originals {

struct AaudioSink::Impl {
   AAudioStream* pStream = nullptr;
   // what open() was given: start() after stop() opens again, a stopped stream may still hold old sound
   int32_t nDevice = AAUDIO_UNSPECIFIED;
   unsigned nRate = 0, nBits = 0, nChannels = 0, nWanted = 0;   // nWanted: the buffer, in the caller's frames
   unsigned nBlockAlign = 0;
   int32_t nStreamRate = 0;      // the phone's, if it refused ours
   int64_t nTargetFrames = 0;    // how much is kept waiting, in the stream's frames
   bool bStarted = false;
   std::atomic<bool> bLost{ false };   // also set on AAudio's own thread
   // the conversion to the stream's rate: where the next frame lies after the last one we kept, 0 .. 1
   double dAt = 0;
   std::vector<short> aLast;
   std::vector<short> aIn, aOut, aRest;   // aRest: converted, but the stream was full

   bool bConverts() const { return nStreamRate != int32_t( nRate ); }

   static void error( AAudioStream*, void* pUser, aaudio_result_t nError )
   {
      if (nError != AAUDIO_OK) static_cast<Impl*>( pUser )->bLost = true;   // closed later, by the program's thread
   }

   void shut()
   {
      if (pStream) {
         AAudioStream_requestStop( pStream );
         AAudioStream_close( pStream );   // waits for error() to be done
         pStream = nullptr;
      }
      bStarted = false;
   }

   aaudio_result_t nOpen( int32_t nAskRate, aaudio_performance_mode_t nMode )
   {
      AAudioStreamBuilder* pBuilder = nullptr;
      aaudio_result_t n = AAudio_createStreamBuilder( &pBuilder );
      if (n != AAUDIO_OK) return n;
      AAudioStreamBuilder_setDirection( pBuilder, AAUDIO_DIRECTION_OUTPUT );
      AAudioStreamBuilder_setSharingMode( pBuilder, AAUDIO_SHARING_MODE_SHARED );
      AAudioStreamBuilder_setPerformanceMode( pBuilder, nMode );
      AAudioStreamBuilder_setFormat( pBuilder, AAUDIO_FORMAT_PCM_I16 );
      AAudioStreamBuilder_setChannelCount( pBuilder, int32_t( nChannels ) );
      AAudioStreamBuilder_setSampleRate( pBuilder, nAskRate );
      AAudioStreamBuilder_setDeviceId( pBuilder, nDevice );
      const int64_t nFrames = nAskRate ? int64_t( nWanted ) : int64_t( nWanted ) * 48000 / nRate;
      AAudioStreamBuilder_setBufferCapacityInFrames( pBuilder, int32_t( nFrames ) );
      AAudioStreamBuilder_setErrorCallback( pBuilder, error, this );
      n = AAudioStreamBuilder_openStream( pBuilder, &pStream );
      AAudioStreamBuilder_delete( pBuilder );
      if (n != AAUDIO_OK) { pStream = nullptr; return n; }
      if (AAudioStream_getFormat( pStream ) != AAUDIO_FORMAT_PCM_I16 ||
          AAudioStream_getChannelCount( pStream ) != int32_t( nChannels ) || AAudioStream_getSampleRate( pStream ) <= 0) {
         shut();
         return AAUDIO_ERROR_INVALID_FORMAT;
      }
      return AAUDIO_OK;
   }

   // The buffer as long as the caller's, or as long as the phone lets it be: false then
   bool bSized()
   {
      nStreamRate = AAudioStream_getSampleRate( pStream );
      nTargetFrames = int64_t( nWanted ) * nStreamRate / nRate;
      const aaudio_result_t nGot = AAudioStream_setBufferSizeInFrames( pStream, int32_t( nTargetFrames ) );
      const int64_t nSize = nGot > 0 ? nGot : AAudioStream_getBufferSizeInFrames( pStream );
      if (nSize <= 0 || nSize >= nTargetFrames) return true;
      nTargetFrames = nSize;
      return false;
   }

   bool bOpenStream( std::string& soWhy )
   {
      // The fast way first.  Its buffer can be very short, though, and a program that writes once a picture (16 ms)
      // would let it run dry: with less than the caller's buffer, the ordinary way
      aaudio_result_t n = AAUDIO_OK;
      for (aaudio_performance_mode_t nMode : { AAUDIO_PERFORMANCE_MODE_LOW_LATENCY, AAUDIO_PERFORMANCE_MODE_NONE }) {
         shut();
         bLost = false;
         n = nOpen( int32_t( nRate ), nMode );
         if (n != AAUDIO_OK) n = nOpen( AAUDIO_UNSPECIFIED, nMode );
         if (n == AAUDIO_OK && bSized()) break;
      }
      if (n != AAUDIO_OK) {
         soWhy = std::string( "AAudioStreamBuilder_openStream(): " ) + AAudio_convertResultToText( n );
         return false;
      }
      dAt = 0;
      aLast.assign( nChannels, 0 );
      aRest.clear();
      return true;
   }

   void note( aaudio_result_t n ) { if (n == AAUDIO_ERROR_DISCONNECTED || n == AAUDIO_ERROR_INVALID_STATE || n == AAUDIO_ERROR_NO_SERVICE) bLost = true; }

   int64_t nWaiting() const   // in the stream's frames
   {
      const int64_t n = AAudioStream_getFramesWritten( pStream ) - AAudioStream_getFramesRead( pStream );
      return (n > 0 ? n : 0) + int64_t( aRest.size() / nChannels );
   }

   // the caller's samples as 16 bits, at the stream's rate, into aOut
   void convert( const void* pSamples, size_t nFrames )
   {
      aIn.resize( nFrames * nChannels );
      if (nBits == 8) {
         const unsigned char* p = static_cast<const unsigned char*>( pSamples );
         for (size_t i = 0; i < aIn.size(); ++i) aIn[i] = short( (int( p[i] ) - 128) * 256 );
      } else {
         const short* p = static_cast<const short*>( pSamples );
         aIn.assign( p, p + aIn.size() );
      }
      if (!bConverts()) { aOut.swap( aIn ); return; }
      aOut.clear();
      const double dStep = double( nRate ) / nStreamRate;
      for (size_t i = 0; i < nFrames; ++i) {
         const short* pNow = aIn.data() + i * nChannels;
         for (; dAt < 1; dAt += dStep)
            for (unsigned c = 0; c < nChannels; ++c)
               aOut.push_back( short( aLast[c] + (pNow[c] - aLast[c]) * dAt ) );
         dAt -= 1;
         aLast.assign( pNow, pNow + nChannels );
      }
   }

   // aRest, then aOut, as far as there is room; what does not go in waits in aRest
   void send()
   {
      aRest.insert( aRest.end(), aOut.begin(), aOut.end() );
      aOut.clear();
      const size_t nFrames = aRest.size() / nChannels;
      if (!nFrames) return;
      const aaudio_result_t n = AAudioStream_write( pStream, aRest.data(), int32_t( nFrames ), 0 );   // 0: does not wait
      if (n < 0) { note( n ); return; }
      aRest.erase( aRest.begin(), aRest.begin() + std::ptrdiff_t( n ) * std::ptrdiff_t( nChannels ) );
   }
};

std::vector<AaudioSink::Device> AaudioSink::devices() { return {}; }

AaudioSink::AaudioSink() : p_( new Impl ) {}

AaudioSink::~AaudioSink()
{
   close();
   delete p_;
}

bool AaudioSink::open( const std::wstring& soDeviceId, unsigned nRate, unsigned nBits, unsigned nChannels,
                       unsigned nBufferBytes, std::string& soWhy )
{
   close();
   soWhy.clear();
   if (!nRate || (nBits != 8 && nBits != 16) || !nChannels) { soWhy = "the sample format"; return false; }
   const unsigned nBlockAlign = nBits / 8 * nChannels;
   if (nBufferBytes < nBlockAlign) { soWhy = "the buffer size"; return false; }
   int32_t nDevice = AAUDIO_UNSPECIFIED;
   if (!soDeviceId.empty()) {
      wchar_t* pEnd = nullptr;
      nDevice = int32_t( std::wcstol( soDeviceId.c_str(), &pEnd, 10 ) );
      if (*pEnd) { soWhy = "the device's number"; return false; }
   }
   p_->nDevice = nDevice;
   p_->nRate = nRate;
   p_->nBits = nBits;
   p_->nChannels = nChannels;
   p_->nBlockAlign = nBlockAlign;
   p_->nWanted = nBufferBytes / nBlockAlign;
   if (!p_->bOpenStream( soWhy )) { close(); return false; }
   return true;
}

void AaudioSink::close()
{
   p_->shut();
   p_->bLost = false;
   p_->nTargetFrames = 0;
   p_->nBlockAlign = 0;
   p_->aRest.clear();
}

bool AaudioSink::bOpen() const { return p_->pStream != nullptr; }

bool AaudioSink::start()
{
   if (!bOpen() || p_->bLost) return false;
   std::string soWhy;
   if (AAudioStream_getState( p_->pStream ) != AAUDIO_STREAM_STATE_OPEN && !p_->bOpenStream( soWhy )) {
      p_->bLost = true;   // it was there a moment ago
      return false;
   }
   p_->aOut.assign( size_t( p_->nTargetFrames ) * p_->nChannels, 0 );   // a buffer's worth of silence first
   p_->send();
   p_->aRest.clear();
   const aaudio_result_t n = AAudioStream_requestStart( p_->pStream );
   if (n != AAUDIO_OK) { p_->note( n ); return false; }
   p_->bStarted = true;
   return true;
}

void AaudioSink::stop()
{
   if (bOpen() && p_->bStarted) {
      p_->note( AAudioStream_requestStop( p_->pStream ) );
      p_->bStarted = false;
   }
}

bool AaudioSink::bPlaying() const { return bOpen() && p_->bStarted && !p_->bLost; }
bool AaudioSink::lost() const { return p_->bLost; }

unsigned AaudioSink::nBufferBytes() const
{
   return bOpen() ? unsigned( p_->nTargetFrames * p_->nRate / p_->nStreamRate ) * p_->nBlockAlign : 0;
}

unsigned AaudioSink::nBytesFree()
{
   if (!bPlaying()) return 0;
   const int64_t nFree = p_->nTargetFrames - p_->nWaiting();
   return nFree > 0 ? unsigned( nFree * p_->nRate / p_->nStreamRate ) * p_->nBlockAlign : 0;
}

unsigned AaudioSink::write( const void* pSamples, unsigned nBytes )
{
   if (!bPlaying() || !pSamples) return 0;
   // no more than there is room for: what is taken is heard
   const unsigned nFree = nBytesFree();
   if (nBytes > nFree) nBytes = nFree;
   const size_t nFrames = nBytes / p_->nBlockAlign;
   if (!nFrames) return 0;
   p_->convert( pSamples, nFrames );
   p_->send();
   return p_->bLost ? 0 : unsigned( nFrames ) * p_->nBlockAlign;
}

} }

#endif  // Android
