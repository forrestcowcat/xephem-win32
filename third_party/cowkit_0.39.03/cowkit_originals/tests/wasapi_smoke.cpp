// CowKit (c) 2026 Forrest Cowcat. MIT, see LICENSE.
// 0.37.35.55.07 (requested by Forrest Cowcat): WasapiSink on the system's default output. Lists the outputs, then
// for 44100 Hz 16-bit mono, 48000 Hz 16-bit stereo and 22050 Hz 8-bit mono: opens, starts, feeds a quiet 440 Hz
// tone for half a second the way an emulator does (every 16 ms: as much as the sink has free), and checks that the
// sink took about half a second of sound, never more than its buffer at once, and never ran empty after the start.
// A machine with no sound output: says so and passes (nothing to test).
#include "../audio/WasapiSink.h"
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

using cowkit::originals::WasapiSink;

static bool run( unsigned nRate, unsigned nBits, unsigned nChannels )
{
   const unsigned nBlock = nBits / 8 * nChannels;
   const unsigned nBuffer = nRate * 84 / 1000 * nBlock;   // 84 ms, Nestopia's default
   WasapiSink sink;
   std::string soWhy;
   if (!sink.open( std::wstring(), nRate, nBits, nChannels, nBuffer, soWhy )) {
      std::printf( "%u Hz %u-bit %u ch: FAIL open: %s\n", nRate, nBits, nChannels, soWhy.c_str() );
      return false;
   }
   if (!sink.start() || !sink.bPlaying()) {
      std::printf( "%u Hz %u-bit %u ch: FAIL start\n", nRate, nBits, nChannels );
      return false;
   }
   std::vector<unsigned char> aBlock;
   double dPhase = 0;
   unsigned nWritten = 0, nMost = 0, nEmpty = 0, nRounds = 0;
   const DWORD nBegin = GetTickCount();
   while (GetTickCount() - nBegin < 500) {
      Sleep( 16 );
      const unsigned nFree = sink.nBytesFree();
      ++nRounds;
      if (nFree > nMost) nMost = nFree;
      if (nFree >= sink.nBufferBytes() && nRounds > 1) ++nEmpty;   // nothing waiting: it ran dry
      aBlock.resize( nFree );
      for (unsigned i = 0; i < nFree / nBlock; ++i) {
         const double d = std::sin( dPhase ) * 0.05;
         dPhase += 2 * 3.14159265358979 * 440 / nRate;
         for (unsigned c = 0; c < nChannels; ++c) {
            if (nBits == 8) aBlock[i * nBlock + c] = static_cast<unsigned char>( 128 + int( d * 127 ) );
            else {
               const short n = static_cast<short>( d * 32767 );
               aBlock[i * nBlock + c * 2] = static_cast<unsigned char>( n & 0xFF );
               aBlock[i * nBlock + c * 2 + 1] = static_cast<unsigned char>( (n >> 8) & 0xFF );
            }
         }
      }
      if (nFree) nWritten += sink.write( aBlock.data(), nFree );
   }
   const bool bLost = sink.lost();
   sink.stop();
   const unsigned nMs = static_cast<unsigned>( 1000.0 * nWritten / nBlock / nRate );
   const bool bOk = !bLost && nMs >= 350 && nMs <= 650 && nMost <= sink.nBufferBytes() && nEmpty == 0;
   std::printf( "%u Hz %u-bit %u ch: %s: %u ms of sound taken in 500 ms, at most %u of %u bytes at once, ran dry %u time(s)%s\n",
                nRate, nBits, nChannels, bOk ? "PASS" : "FAIL", nMs, nMost, sink.nBufferBytes(), nEmpty, bLost ? ", device lost" : "" );
   return bOk;
}

int main()
{
   const std::vector<WasapiSink::Device> aDevices = WasapiSink::devices();
   std::printf( "%u output(s)\n", static_cast<unsigned>( aDevices.size() ) );
   for (const WasapiSink::Device& device : aDevices) std::printf( "  %ls\n", device.soName.c_str() );
   if (aDevices.empty()) {
      std::puts( "no sound output here: nothing to test, PASS" );
      return 0;
   }
   bool bOk = run( 44100, 16, 1 );
   bOk = run( 48000, 16, 2 ) && bOk;
   bOk = run( 22050, 8, 1 ) && bOk;
   std::printf( "WasapiSink %s\n", bOk ? "PASS" : "FAIL" );
   return bOk ? 0 : 1;
}
