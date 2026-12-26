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

// AaudioSink.h -- CowKit 0.38.07 (requested by Forrest Cowcat, 2026-12-25: "两个都做"): WasapiSink's brother on Android,
// through AAudio (Android 8.0, API 26, and later). PCM, 8 bits unsigned or 16 bits signed.
//
// How it is used is WasapiSink.h's, method for method: open, start, bytesFree and write every now and then, stop, close;
// lost(): close and open again.
// lost() also becomes true when headphones are plugged in or out: AAudio ends the stream then.
//
// What is different here:
//   8 bits: AAudio has none, write() widens the samples.
//   the rate: the caller's is asked for; if the phone refuses it, its own is taken and write() converts (straight lines
//     between the samples: 48000 from the program itself sounds better).
//   devices(): empty. Android tells its list to Java only (AudioManager); open() takes such a device's number as text.
// NOT PORTED YET: audio focus (a phone call, another player). It is Java's too; the program goes on sounding.
#ifndef COWKIT_ORIGINALS_AUDIO_AAUDIO_SINK_H
#define COWKIT_ORIGINALS_AUDIO_AAUDIO_SINK_H

#include <string>
#include <vector>

namespace cowkit { namespace originals {

class AaudioSink {
public:
   struct Device {
      std::wstring soId;     // the device's number, as AudioDeviceInfo.getId() gives it; empty: the phone chooses
      std::wstring soName;
   };

   // the outputs that are there now (not the default as an entry of its own: an empty id means it)
   static std::vector<Device> devices();

   AaudioSink();
   ~AaudioSink();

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
   AaudioSink( const AaudioSink& );
   AaudioSink& operator=( const AaudioSink& );

   struct Impl;
   Impl* p_;
};

} }

#endif
