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

// PulseStream.h -- CowKit 0.38.15 (requested by Forrest Cowcat, 2026-12-25: "这个还是没声 我切出去 再回来就卡了", while paplay played on the
// same machine): AlsaSink's way straight to a PulseAudio server, without ALSA's plugin between them.  Everything after open() is only
// sent, never waited for: a server that answers slowly (WSLg's, which waits for Windows) does not hold the program up.
// libpulse.so.0 is loaded when it is needed; no headers of it to build.  AlsaSink uses it in WSL (/mnt/wslg is there);
// COWKIT_SOUND=pulse|alsa: one of the two anywhere.  COWKIT_SOUND_MS=n: how much is kept waiting (in WSL 200, else the caller's).
// KNOWN, left as it is (Forrest Cowcat, 2026-12-25, Windows 10, WSLg, PulseAudio 17.0-25): a game is mostly silent there.  The server said
// Buffer Latency 0 and Sink Latency 1.28 s: it seems to take sound in gulps larger than what a game can keep waiting.  With
// COWKIT_SOUND_MS=2000 it should be continuous, two seconds late (not tried).  A way around WSLg's sound: a small Windows
// program that plays what comes through a pipe: not wanted (Forrest Cowcat, 2026-12-25 22:52); sound is tried on a real Ubuntu.
#ifndef COWKIT_ORIGINALS_AUDIO_PULSE_STREAM_H
#define COWKIT_ORIGINALS_AUDIO_PULSE_STREAM_H

#include <string>

namespace cowkit { namespace originals {

class PulseStream {
public:
   PulseStream();
   ~PulseStream();
   PulseStream( const PulseStream& ) = delete;
   PulseStream& operator=( const PulseStream& ) = delete;

   static bool bWanted();   // is it to be used here?

   bool open( unsigned nRate, unsigned nBits, unsigned nChannels, unsigned nBufferBytes, std::string& soWhy );
   void close();
   void start();
   void stop();             // at once
   bool lost();
   unsigned nBufferBytes() const;
   unsigned nBytesFree();
   unsigned write( const void* pSamples, unsigned nBytes );
   unsigned nKeptMs() const;
   unsigned nHeardMs();     // until what is written now is heard; 0: not known
   unsigned nRanDry() const;

private:
   struct Impl;
   Impl* p_;
};

} }

#endif
