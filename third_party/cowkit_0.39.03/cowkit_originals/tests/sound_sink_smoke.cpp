// CowKit (c) 2026 Forrest Cowcat. MIT, see LICENSE.
// 0.38.07 (requested by Forrest Cowcat): SoundSink on the system's default output, fed the way an emulator does: every
// 16 ms as much as the sink has free. For four formats: half a second of a quiet 440 Hz tone, never more than the buffer
// at once, never empty. Then: a pause of 200 ms (it runs dry) and on again; stop and start again; what open() must refuse.
// A machine with no sound output: says so and passes (nothing to test).  --listen: a tone of three seconds.
#include "../audio/SoundSink.h"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <thread>
#include <vector>

using cowkit::originals::SoundSink;

namespace {

void sleepMs( int n ) { std::this_thread::sleep_for( std::chrono::milliseconds( n ) ); }

struct Tone {
   unsigned nRate, nBits, nChannels;
   double dPhase = 0;
   unsigned nBlock() const { return nBits / 8 * nChannels; }
   std::vector<unsigned char> make( unsigned nBytes )
   {
      std::vector<unsigned char> a( nBytes );
      for (unsigned i = 0; i < nBytes / nBlock(); ++i) {
         const double d = std::sin( dPhase ) * 0.05;
         dPhase += 2 * 3.14159265358979 * 440 / nRate;
         for (unsigned c = 0; c < nChannels; ++c) {
            if (nBits == 8) a[i * nBlock() + c] = static_cast<unsigned char>( 128 + std::lround( d * 127 ) );
            else {
               const short n = static_cast<short>( d * 32767 );
               std::memcpy( &a[i * nBlock() + c * 2], &n, 2 );
            }
         }
      }
      return a;
   }
};

struct Fed { unsigned nMs, nMost, nEmpty; };

Fed feed( SoundSink& sink, Tone& tone, int nMs )
{
   Fed fed{ 0, 0, 0 };
   unsigned nWritten = 0;
   const auto begin = std::chrono::steady_clock::now();
   while (std::chrono::steady_clock::now() - begin < std::chrono::milliseconds( nMs )) {
      sleepMs( 16 );
      const unsigned nFree = sink.nBytesFree();
      if (nFree > fed.nMost) fed.nMost = nFree;
      // not in the first 50 ms: a sound server may take the whole beginning at once for itself (0.38.11)
      if (nFree >= sink.nBufferBytes() && std::chrono::steady_clock::now() - begin > std::chrono::milliseconds( 50 )) ++fed.nEmpty;
      if (nFree) nWritten += sink.write( tone.make( nFree ).data(), nFree );
   }
   fed.nMs = static_cast<unsigned>( 1000.0 * nWritten / tone.nBlock() / tone.nRate );
   return fed;
}

bool run( unsigned nRate, unsigned nBits, unsigned nChannels )
{
   Tone tone{ nRate, nBits, nChannels };
   const unsigned nBuffer = nRate * 84 / 1000 * tone.nBlock();   // 84 ms, Nestopia's default
   SoundSink sink;
   std::string soWhy;
   auto say = [&]( bool bOk, const std::string& so ) {
      std::printf( "%u Hz %u-bit %u ch: %s: %s\n", nRate, nBits, nChannels, bOk ? "PASS" : "FAIL", so.c_str() );
      return bOk;
   };
   if (!sink.open( std::wstring(), nRate, nBits, nChannels, nBuffer, soWhy )) return say( false, "open: " + soWhy );
   if (sink.bPlaying() || sink.nBytesFree()) return say( false, "it plays before start()" );
   if (!sink.start() || !sink.bPlaying()) return say( false, "start" );
   const Fed first = feed( sink, tone, 500 );
   bool bOk = !sink.lost() && first.nMs >= 350 && first.nMs <= 650 && first.nMost <= sink.nBufferBytes() && !first.nEmpty;
   sleepMs( 200 );   // the program hangs: the sink runs dry
   const unsigned nDry = sink.nBytesFree();
   const Fed again = feed( sink, tone, 300 );
   const bool bDry = nDry == sink.nBufferBytes() && !sink.lost() && again.nMs >= 200 && again.nMs <= 480;
   sink.stop();
   const bool bStopped = !sink.bPlaying() && !sink.lost();
   const bool bAgain = sink.start() && feed( sink, tone, 200 ).nMs >= 100 && !sink.lost();
   sink.stop();
   sink.close();
   bOk = bOk && bDry && bStopped && bAgain && !sink.bOpen();
   char s[240];
   std::snprintf( s, sizeof s, "%u ms of sound taken in 500 ms, at most %u of %u bytes at once, ran dry %u time(s); after a hang %s; stop and start %s",
                  first.nMs, first.nMost, nBuffer, first.nEmpty, bDry ? "it goes on" : "NOT on", bStopped && bAgain ? "good" : "NOT good" );
   return say( bOk, s );
}

bool refuses()
{
   SoundSink sink;
   std::string soWhy;
   bool bOk = true;
   const auto no = [&]( const wchar_t* pDevice, unsigned nRate, unsigned nBits, unsigned nChannels, unsigned nBuffer ) {
      soWhy.clear();
      bOk = !sink.open( pDevice, nRate, nBits, nChannels, nBuffer, soWhy ) && !soWhy.empty() && !sink.bOpen() && bOk;
   };
   no( L"", 0, 16, 2, 4096 );
   no( L"", 48000, 24, 2, 4096 );
   no( L"", 48000, 16, 0, 4096 );
   no( L"", 48000, 16, 2, 3 );
   no( L"no such device", 48000, 16, 2, 4096 );
   std::printf( "what it must refuse: %s (the last: %s)\n", bOk ? "PASS" : "FAIL", soWhy.c_str() );
   return bOk && !sink.start() && !sink.write( "1234", 4 ) && !sink.nBytesFree();
}

}  // namespace

#ifdef COWKIT_SOUND_STAND_IN
int soundSinkMain( int argc, char** argv )
#else
int main( int argc, char** argv )
#endif
{
   if (argc > 1 && !std::strcmp( argv[1], "--listen" )) {
      Tone tone{ 48000, 16, 2 };
      SoundSink sink;
      std::string soWhy;
      if (!sink.open( std::wstring(), 48000, 16, 2, 48000 * 84 / 1000 * 4, soWhy ) || !sink.start()) {
         std::printf( "FAIL %s\n", soWhy.c_str() );
         return 1;
      }
      feed( sink, tone, 3000 );
      return sink.lost();
   }
   for (const SoundSink::Device& device : SoundSink::devices())
      std::printf( "  %ls | %ls\n", device.soId.c_str(), device.soName.c_str() );
   {
      SoundSink sink;
      std::string soWhy;
      if (!sink.open( std::wstring(), 48000, 16, 2, 16128, soWhy )) {
         std::printf( "no sound output here (%s): nothing to test, PASS\n", soWhy.c_str() );
         return 0;
      }
   }
   bool bOk = run( 44100, 16, 1 );
   bOk = run( 48000, 16, 2 ) && bOk;
   bOk = run( 22050, 8, 1 ) && bOk;
   bOk = run( 96000, 16, 2 ) && bOk;
   bOk = refuses() && bOk;
   std::printf( "SoundSink %s\n", bOk ? "PASS" : "FAIL" );
   return bOk ? 0 : 1;
}
