/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_originals: Forrest Cowcat's own parts. This one
 * names the sound output of the system it is compiled for.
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

// SoundSink.h -- CowKit 0.38.07 (requested by Forrest Cowcat): the system's sound output under one name. A program that
// writes to a SoundSink is the same on Windows (WASAPI), Android (AAudio) and Linux (ALSA).
#ifndef COWKIT_ORIGINALS_AUDIO_SOUND_SINK_H
#define COWKIT_ORIGINALS_AUDIO_SOUND_SINK_H

#if defined(_WIN32)
#include "WasapiSink.h"
namespace cowkit { namespace originals { using SoundSink = WasapiSink; } }
#elif defined(__ANDROID__) || defined(COWKIT_AAUDIO_STAND_IN)   // the second: the test on a computer
#include "AaudioSink.h"
namespace cowkit { namespace originals { using SoundSink = AaudioSink; } }
#elif defined(__linux__)
#include "AlsaSink.h"
namespace cowkit { namespace originals { using SoundSink = AlsaSink; } }
#else
#error "SoundSink: NOT PORTED YET to this system"
#endif

#endif
