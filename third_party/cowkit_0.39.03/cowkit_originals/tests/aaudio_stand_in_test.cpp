// CowKit (c) 2026 Forrest Cowcat. MIT, see LICENSE.
// 0.38.07 (requested by Forrest Cowcat): AaudioSink without a phone. The AAudio functions it calls are played here by a
// stand-in that has a phone's habits: it plays in bursts of 192 frames by the clock; refuses other rates than its own
// if told to; gives the fast way a very short buffer if told to; and lets the headphones be pulled out. What it "hears"
// is kept and its pitch measured. sound_sink_smoke's tests run on it too.
// Needs the NDK's own <aaudio/AAudio.h> (cmake -DCOWKIT_AAUDIO_INCLUDE=.../sysroot/usr/include, or AOSP's
// media/libaaudio/include). What only a phone can tell -- its real buffer sizes, the sound -- this does not.
#include "../audio/SoundSink.h"
#include <aaudio/AAudio.h>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <string>
#include <thread>
#include <vector>

using cowkit::originals::SoundSink;
int soundSinkMain( int argc, char** argv );

namespace {
struct Phone { bool bOnly48000 = false, bShortFast = false, bPlugged = true; int nOpen = 0, nBad = 0; aaudio_performance_mode_t nMode = 0; } phone;
std::vector<short> aHeard;
int nHeardChannels = 0;
using Clock = std::chrono::steady_clock;
}

struct AAudioStreamBuilderStruct {
   int32_t nRate = 0, nChannels = 0, nCapacity = 0;
   aaudio_format_t nFormat = 0;
   aaudio_performance_mode_t nMode = AAUDIO_PERFORMANCE_MODE_NONE;
   AAudioStream_errorCallback pError = nullptr;
   void* pUser = nullptr;
};
struct AAudioStreamStruct {
   AAudioStreamBuilderStruct b;
   int64_t nWritten = 0, nRead = 0;
   int32_t nSize = 0;
   aaudio_stream_state_t nState = AAUDIO_STREAM_STATE_OPEN;
   Clock::time_point last{};
   std::vector<short> aWaiting{};
   void run()
   {
      if (nState != AAUDIO_STREAM_STATE_STARTED) return;
      const Clock::duration burst = std::chrono::duration_cast<Clock::duration>( std::chrono::duration<double>( 192.0 / b.nRate ) );
      while (Clock::now() - last >= burst) {
         last += burst;
         const int64_t n = std::min<int64_t>( 192, nWritten - nRead );   // less: silence, the stream goes on
         aHeard.insert( aHeard.end(), aWaiting.begin(), aWaiting.begin() + n * b.nChannels );
         aWaiting.erase( aWaiting.begin(), aWaiting.begin() + n * b.nChannels );
         nRead += n;
      }
   }
};

extern "C" {
aaudio_result_t AAudio_createStreamBuilder( AAudioStreamBuilder** pp ) { *pp = new AAudioStreamBuilderStruct; return AAUDIO_OK; }
const char* AAudio_convertResultToText( aaudio_result_t n ) { return n == AAUDIO_ERROR_INVALID_RATE ? "AAUDIO_ERROR_INVALID_RATE" : "an AAudio error"; }
void AAudioStreamBuilder_setDirection( AAudioStreamBuilder*, aaudio_direction_t n ) { phone.nBad += n != AAUDIO_DIRECTION_OUTPUT; }
void AAudioStreamBuilder_setSharingMode( AAudioStreamBuilder*, aaudio_sharing_mode_t n ) { phone.nBad += n != AAUDIO_SHARING_MODE_SHARED; }
void AAudioStreamBuilder_setPerformanceMode( AAudioStreamBuilder* p, aaudio_performance_mode_t n ) { p->nMode = n; }
void AAudioStreamBuilder_setFormat( AAudioStreamBuilder* p, aaudio_format_t n ) { p->nFormat = n; }
void AAudioStreamBuilder_setChannelCount( AAudioStreamBuilder* p, int32_t n ) { p->nChannels = n; }
void AAudioStreamBuilder_setSampleRate( AAudioStreamBuilder* p, int32_t n ) { p->nRate = n; }
void AAudioStreamBuilder_setDeviceId( AAudioStreamBuilder*, int32_t ) {}
void AAudioStreamBuilder_setBufferCapacityInFrames( AAudioStreamBuilder* p, int32_t n ) { p->nCapacity = n; }
void AAudioStreamBuilder_setErrorCallback( AAudioStreamBuilder* p, AAudioStream_errorCallback f, void* u ) { p->pError = f; p->pUser = u; }
aaudio_result_t AAudioStreamBuilder_delete( AAudioStreamBuilder* p ) { delete p; return AAUDIO_OK; }
aaudio_result_t AAudioStreamBuilder_openStream( AAudioStreamBuilder* p, AAudioStream** pp )
{
   *pp = nullptr;
   if (!phone.bPlugged) return AAUDIO_ERROR_NO_SERVICE;
   if (p->nFormat != AAUDIO_FORMAT_PCM_I16) return AAUDIO_ERROR_INVALID_FORMAT;
   if (phone.bOnly48000 && p->nRate && p->nRate != 48000) return AAUDIO_ERROR_INVALID_RATE;
   auto s = new AAudioStreamStruct{ *p };
   if (!s->b.nRate) s->b.nRate = 48000;
   if (phone.bShortFast && p->nMode == AAUDIO_PERFORMANCE_MODE_LOW_LATENCY) s->b.nCapacity = std::min( p->nCapacity, 960 );
   s->nSize = std::min( s->b.nCapacity, 384 );   // as a phone: short at first
   phone.nMode = p->nMode;
   ++phone.nOpen;
   *pp = s;
   return AAUDIO_OK;
}
aaudio_result_t AAudioStream_close( AAudioStream* p ) { --phone.nOpen; delete p; return AAUDIO_OK; }
aaudio_result_t AAudioStream_requestStart( AAudioStream* p )
{
   if (p->nState != AAUDIO_STREAM_STATE_OPEN) { ++phone.nBad; return AAUDIO_ERROR_INVALID_STATE; }
   p->nState = AAUDIO_STREAM_STATE_STARTED;
   p->last = Clock::now();
   nHeardChannels = p->b.nChannels;
   return AAUDIO_OK;
}
aaudio_result_t AAudioStream_requestStop( AAudioStream* p ) { p->nState = AAUDIO_STREAM_STATE_STOPPED; return AAUDIO_OK; }
aaudio_stream_state_t AAudioStream_getState( AAudioStream* p ) { return p->nState; }
aaudio_result_t AAudioStream_write( AAudioStream* p, const void* pFrom, int32_t n, int64_t nWait )
{
   phone.nBad += nWait != 0;
   if (!phone.bPlugged) {
      std::thread( p->b.pError, p, p->b.pUser, AAUDIO_ERROR_DISCONNECTED ).join();   // on a thread of its own, as there
      return AAUDIO_ERROR_DISCONNECTED;
   }
   p->run();
   n = int32_t( std::min<int64_t>( n, p->nSize - (p->nWritten - p->nRead) ) );
   if (n < 0) n = 0;
   const short* s = static_cast<const short*>( pFrom );
   p->aWaiting.insert( p->aWaiting.end(), s, s + n * p->b.nChannels );
   p->nWritten += n;
   return n;
}
aaudio_result_t AAudioStream_setBufferSizeInFrames( AAudioStream* p, int32_t n ) { return p->nSize = std::min( n, p->b.nCapacity ); }
int32_t AAudioStream_getBufferSizeInFrames( AAudioStream* p ) { return p->nSize; }
int32_t AAudioStream_getSampleRate( AAudioStream* p ) { return p->b.nRate; }
int32_t AAudioStream_getChannelCount( AAudioStream* p ) { return p->b.nChannels; }
aaudio_format_t AAudioStream_getFormat( AAudioStream* p ) { return p->b.nFormat; }
int64_t AAudioStream_getFramesWritten( AAudioStream* p ) { return p->nWritten; }
int64_t AAudioStream_getFramesRead( AAudioStream* p ) { p->run(); return p->nRead; }
}

namespace {

// the pitch of what was heard, by its rising zero crossings; and no step larger than the tone makes
bool pitch( const char* pWhat )
{
   std::vector<short> a;
   for (size_t i = 0; i < aHeard.size(); i += size_t( nHeardChannels )) a.push_back( aHeard[i] );
   while (!a.empty() && std::abs( a.back() ) < 200) a.pop_back();
   size_t nFrom = 0;
   while (nFrom < a.size() && std::abs( a[nFrom] ) < 200) ++nFrom;
   int nUp = 0, nStep = 0;
   for (size_t i = nFrom; i + 1 < a.size(); ++i) {
      nUp += a[i] < 0 && a[i + 1] >= 0;
      nStep = std::max( nStep, std::abs( a[i + 1] - a[i] ) );
   }
   const double dHz = a.size() > nFrom ? nUp * 48000.0 / double( a.size() - nFrom ) : 0;
   const bool bOk = dHz > 437 && dHz < 443 && nStep <= 100;
   std::printf( "%s: %s: %.1f Hz, largest step %d (a clean tone: 95)\n", pWhat, bOk ? "PASS" : "FAIL", dHz, nStep );
   return bOk;
}

bool listen()
{
   char s0[] = "t", s1[] = "--listen";
   char* args[] = { s0, s1 };
   aHeard.clear();
   return soundSinkMain( 2, args ) == 0;
}

// 22050 Hz, 8 bits on a phone that has 48000 only: converted and widened
bool converted()
{
   SoundSink sink;
   std::string soWhy;
   phone.bOnly48000 = true;
   aHeard.clear();
   if (!sink.open( L"", 22050, 8, 1, 1852, soWhy ) || !sink.start()) return false;
   const unsigned nBuffer = sink.nBufferBytes();
   double dPhase = 0;
   for (int i = 0; i < 60; ++i) {
      std::this_thread::sleep_for( std::chrono::milliseconds( 16 ) );
      std::vector<unsigned char> a( sink.nBytesFree() );
      for (unsigned char& c : a) { c = static_cast<unsigned char>( 128 + std::lround( std::sin( dPhase ) * 6.4 ) ); dPhase += 2 * 3.14159265358979 * 440 / 22050; }
      if (!a.empty() && sink.write( a.data(), unsigned( a.size() ) ) != a.size()) return false;
   }
   phone.bOnly48000 = false;
   // 8 bits are coarse: only the pitch
   int nUp = 0;
   size_t nFrom = 0;
   while (nFrom < aHeard.size() && !aHeard[nFrom]) ++nFrom;
   for (size_t i = nFrom; i + 1 < aHeard.size(); ++i) nUp += aHeard[i] < 0 && aHeard[i + 1] >= 0;
   const double dHz = nUp * 48000.0 / double( aHeard.size() - nFrom );
   const bool bOk = dHz > 435 && dHz < 445 && nBuffer >= 1845 && nBuffer <= 1852;
   std::printf( "22050 Hz 8-bit on a phone with 48000 only: %s: %.1f Hz, buffer %u of 1852 bytes\n", bOk ? "PASS" : "FAIL", dHz, nBuffer );
   return bOk;
}

bool pulledOut()
{
   SoundSink sink;
   std::string soWhy;
   std::vector<char> a( 16128 );
   bool bOk = sink.open( L"7", 48000, 16, 2, 16128, soWhy ) && sink.start();
   phone.bPlugged = false;
   for (int i = 0; i < 50 && !sink.lost(); ++i) {
      std::this_thread::sleep_for( std::chrono::milliseconds( 16 ) );
      if (const unsigned n = sink.nBytesFree()) sink.write( a.data(), n );
   }
   bOk = bOk && sink.lost() && !sink.bPlaying() && !sink.start();
   sink.close();
   bOk = bOk && !sink.open( L"", 48000, 16, 2, 16128, soWhy );
   phone.bPlugged = true;
   bOk = bOk && sink.open( L"", 48000, 16, 2, 16128, soWhy ) && sink.start() && !sink.lost();
   std::printf( "headphones pulled out, then the speaker: %s\n", bOk ? "PASS" : "FAIL" );
   return bOk;
}

}  // namespace

int main( int argc, char** argv )
{
   bool bOk = soundSinkMain( argc, argv ) == 0;
   bOk = listen() && pitch( "48000 Hz" ) && phone.nMode == AAUDIO_PERFORMANCE_MODE_LOW_LATENCY && bOk;
   phone.bShortFast = true;
   bOk = listen() && pitch( "a fast way with 20 ms only" ) && phone.nMode == AAUDIO_PERFORMANCE_MODE_NONE && bOk;
   phone.bShortFast = false;
   bOk = converted() && bOk;
   bOk = pulledOut() && bOk;
   if (phone.nOpen || phone.nBad) { std::printf( "FAIL: %d stream(s) left open, %d wrong call(s)\n", phone.nOpen, phone.nBad ); bOk = false; }
   std::printf( "AaudioSink on the stand-in %s\n", bOk ? "PASS" : "FAIL" );
   return bOk ? 0 : 1;
}
