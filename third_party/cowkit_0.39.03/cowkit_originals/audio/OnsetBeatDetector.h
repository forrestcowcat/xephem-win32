/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_originals: Forrest Cowcat's own parts. This one was first written for his Qt port of
 * Nestopia (nestopia-qt), where it was the port's own code (Nestopia has nothing of it); no
 * Nestopia code is used.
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

// OnsetBeatDetector.h -- CowKit 0.37.35.55.03 (requested by Forrest Cowcat), from Nestopia Qt 1.540.48's BPM Adjust
// (QtPort::BpmAdjust::Detector), where it was the port's own code. A song's beat from its loudness, one number a
// frame (a video frame, or any block of samples at a steady rate): the rises of the loudness (on a log scale, so
// quiet and loud parts count alike) are the notes' starts; their autocorrelation over the last frames gives the
// beat's length in frames, a beat scored with its double (so the beat wins over its half), between whole frames
// by a parabola, the median of the last seven estimates. Plain C++11, no Qt.
//
// The defaults are Nestopia's, 60 frames a second: 12 s looked at, a beat of 20 to 46 frames (78 to 180 BPM), a new
// estimate every half second after 6 s.
#ifndef COWKIT_ORIGINALS_AUDIO_ONSET_BEAT_DETECTOR_H
#define COWKIT_ORIGINALS_AUDIO_ONSET_BEAT_DETECTOR_H

#include <vector>

namespace cowkit { namespace originals {

class OnsetBeatDetector {
public:
   struct Params {
      unsigned nHistory = 720;   // frames looked at
      unsigned nMinLag = 20;     // the beat's length in frames: nMinLag to nMaxLag
      unsigned nMaxLag = 46;
      unsigned nEvery = 30;      // a new estimate every so many frames
      unsigned nMinData = 360;   // after at least so many frames
   };

   OnsetBeatDetector();
   explicit OnsetBeatDetector( const Params& params );

   void reset();
   void add( double dLoudness );        // one frame's (0 or more)
   double framesPerBeat() const;        // 0: not sure yet
   const Params& params() const { return params_; }

private:
   void estimate();

   Params params_;
   std::vector<double> aOnsets_;
   std::vector<double> aEstimates_;
   unsigned nPos_ = 0;
   unsigned nCount_ = 0;
   unsigned nSinceEstimate_ = 0;
   double dLast_ = 0;
   double dFramesPerBeat_ = 0;
};

} }  // namespace cowkit::originals

#endif
