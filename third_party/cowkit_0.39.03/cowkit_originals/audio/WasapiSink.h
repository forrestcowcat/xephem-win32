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

// WasapiSink.h -- CowKit 0.37.35.55.07 (requested by Forrest Cowcat, 2026-12-23: the original Nestopia 1.40's
// DirectSound stutters on today's Windows, where DirectSound is emulated; "DirectSound 给 Windows XP 专属", the
// modern builds through WASAPI). A sound output that is pushed samples: Windows' own audio interface since Vista
// (WASAPI, shared mode), without Qt. PCM, 8 bits unsigned or 16 bits signed, any rate and channel count the
// system can convert (AUDCLNT_STREAMFLAGS_AUTOCONVERTPCM: Windows 7 and later).
//
// How it is used (as a looping buffer that is kept full, or a QAudioSink in push mode):
//   open( device, rate, bits, channels, bufferBytes )   bufferBytes: how much sound waits in the sink (the latency)
//   start()                                             a buffer's worth of silence goes first, then it plays
//   every now and then: n = bytesFree(); write( samples, n )   as much as was played since the last time
//   stop() / close()
// lost(): the device went away (unplugged, the default changed in a way that ended the stream): close(), open() again.
//
// One thread (the one that made it); COM is initialized there if it was not. Plain C++11 in this header: no
// <windows.h> (the Windows parts are in the .cpp). Windows only.
#ifndef COWKIT_ORIGINALS_AUDIO_WASAPI_SINK_H
#define COWKIT_ORIGINALS_AUDIO_WASAPI_SINK_H

#include <string>
#include <vector>

namespace cowkit { namespace originals {

class WasapiSink {
public:
   struct Device {
      std::wstring soId;     // the endpoint's id ("{0.0.0.00000000}.{...}"); empty: the system's default output
      std::wstring soName;   // "Speakers (Realtek Audio)"
   };

   // the outputs that are there now (not the default as an entry of its own: an empty id means it)
   static std::vector<Device> devices();

   WasapiSink();
   ~WasapiSink();

   // false: not possible (soWhy says which call failed, for a log); nothing is left open
   bool open( const std::wstring& soDeviceId, unsigned nRate, unsigned nBits, unsigned nChannels,
              unsigned nBufferBytes, std::string& soWhy );
   void close();
   bool bOpen() const;

   bool start();          // from silence; false: could not (lost() says if the device went)
   void stop();
   bool bPlaying() const; // started, and the device still there
   bool lost() const;

   unsigned nBufferBytes() const;   // what open() was given, rounded down to whole sample frames
   // CowKit 0.38.12, requested by Forrest Cowcat, for a HUD: how much is kept waiting, how long until what is written now is heard
   // (as the sound system says; 0: it does not), how often it ran dry.  false: not known
   struct Delay { unsigned nKeptMs = 0, nHeardMs = 0, nRanDry = 0; };
   bool delay( Delay& ) const { return false; }   // NOT PORTED YET
   unsigned nBytesFree();           // what write() takes now (whole sample frames)
   unsigned write( const void* pSamples, unsigned nBytes );   // returns the bytes taken

private:
   WasapiSink( const WasapiSink& );
   WasapiSink& operator=( const WasapiSink& );

   struct Impl;
   Impl* p_;
};

} }

#endif
