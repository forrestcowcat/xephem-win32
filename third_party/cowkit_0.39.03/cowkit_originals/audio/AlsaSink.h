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

// AlsaSink.h -- CowKit 0.38.07 (requested by Forrest Cowcat, 2026-12-25: "那也得做啊", "两个都做"): WasapiSink's brother on
// Linux, for the original Nestopia 1.40 there. Sound through ALSA's device "default", which PipeWire and PulseAudio take
// over on a desktop that has them, so that other programs are heard too. PCM, 8 bits unsigned or 16 bits signed.
//
// How it is used is WasapiSink.h's, method for method: open, start, bytesFree and write every now and then, stop, close;
// lost(): close and open again.
// A sink that ran dry goes on by itself with the next write().
//
// Compiled without alsa-lib's headers (COWKIT_HAVE_ALSA not defined) it is there, and open() says so. Linux only.
#ifndef COWKIT_ORIGINALS_AUDIO_ALSA_SINK_H
#define COWKIT_ORIGINALS_AUDIO_ALSA_SINK_H

#include <string>
#include <vector>

namespace cowkit { namespace originals {

class AlsaSink {
public:
   struct Device {
      std::wstring soId;     // ALSA's name ("pulse", "plughw:CARD=PCH,DEV=0"); empty: "default", else "pulse", "pipewire"
      std::wstring soName;   // "HDA Intel PCH, ALC295 Analog"
   };

   // the outputs that are there now (not the default as an entry of its own: an empty id means it)
   static std::vector<Device> devices();

   AlsaSink();
   ~AlsaSink();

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
   bool delay( Delay& ) const;
   unsigned nBytesFree();           // what write() takes now (whole sample frames)
   unsigned write( const void* pSamples, unsigned nBytes );   // returns the bytes taken

private:
   AlsaSink( const AlsaSink& );
   AlsaSink& operator=( const AlsaSink& );

   struct Impl;
   Impl* p_;
};

} }

#endif
