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

// OnsetBeatDetector.cpp -- see OnsetBeatDetector.h. CowKit 0.37.35.55.03, requested by Forrest Cowcat.

#include <cowkit_originals/audio/OnsetBeatDetector.h>
#include <algorithm>
#include <cmath>

namespace cowkit { namespace originals {

OnsetBeatDetector :: OnsetBeatDetector()
: OnsetBeatDetector( Params() )
{
}


OnsetBeatDetector :: OnsetBeatDetector( const Params& params )
: params_( params ),
  aOnsets_( params.nHistory, 0.0 )
{
   reset();
}


void OnsetBeatDetector :: reset()
{
   std::fill( aOnsets_.begin(), aOnsets_.end(), 0.0 );
   aEstimates_.clear();
   nPos_ = 0;
   nCount_ = 0;
   nSinceEstimate_ = 0;
   dLast_ = 0;
   dFramesPerBeat_ = 0;
}


void OnsetBeatDetector :: add( double dLoudness )
{
   if ( aOnsets_.empty() ) return;
   const unsigned nHistory = static_cast<unsigned>( aOnsets_.size() );

   // a note's start: the loudness rises (on a log scale, so quiet and loud parts count alike)
   const double dLevel = std::log1p( dLoudness );
   aOnsets_[nPos_] = std::max( 0.0, dLevel - dLast_ );
   dLast_ = dLevel;
   nPos_ = ( nPos_ + 1 ) % nHistory;

   if ( nCount_ < nHistory ) ++nCount_;

   if ( ++nSinceEstimate_ >= params_.nEvery && nCount_ >= params_.nMinData ) {
      nSinceEstimate_ = 0;
      estimate();
   }
}


void OnsetBeatDetector :: estimate()
{
   const unsigned nHistory = static_cast<unsigned>( aOnsets_.size() );
   const unsigned nMinLag = params_.nMinLag;
   const unsigned nMaxLag = params_.nMaxLag;
   const unsigned n = nCount_;
   if ( n == 0 || nMinLag == 0 || nMaxLag < nMinLag ) return;

   std::vector<double> x( n );
   double dMean = 0;

   for ( unsigned i = 0; i < n; ++i ) {
      x[i] = aOnsets_[( nPos_ + nHistory - n + i ) % nHistory];
      dMean += x[i];
   }

   dMean /= n;
   double r0 = 0;

   for ( unsigned i = 0; i < n; ++i ) {
      x[i] -= dMean;
      r0 += x[i] * x[i];
   }

   r0 /= n;
   if ( r0 <= 1e-12 ) return;

   // the autocorrelation at every lag up to twice the longest beat
   std::vector<double> r( 2 * nMaxLag + 2, 0.0 );

   for ( unsigned nLag = 1; nLag < r.size() && nLag < n; ++nLag ) {
      double dSum = 0;
      for ( unsigned i = nLag; i < n; ++i ) dSum += x[i] * x[i - nLag];
      r[nLag] = dSum / ( n - nLag );
   }

   // a beat also repeats at twice its length: that favours the beat over its half
   const auto score = [&r]( unsigned nLag ) { return r[nLag] + 0.5 * r[2 * nLag]; };

   unsigned nBest = nMinLag;

   for ( unsigned nLag = nMinLag + 1; nLag <= nMaxLag; ++nLag ) {
      if ( score( nLag ) > score( nBest ) ) nBest = nLag;
   }

   if ( r[nBest] / r0 < 0.1 ) return;   // no clear beat (yet)

   // between whole frames: the top of the parabola through the best lag and its neighbours
   double dLag = nBest;

   if ( nBest > nMinLag && nBest < nMaxLag ) {
      const double a = score( nBest - 1 ), b = score( nBest ), c = score( nBest + 1 );
      const double d = a - 2 * b + c;
      if ( d < 0 ) dLag += std::max( -0.5, std::min( 0.5, 0.5 * ( a - c ) / d ) );
   }

   // the median of the last few, so one odd half second does not make the number jump
   aEstimates_.push_back( dLag );
   if ( aEstimates_.size() > 7 ) aEstimates_.erase( aEstimates_.begin() );

   std::vector<double> aSorted( aEstimates_ );
   std::sort( aSorted.begin(), aSorted.end() );
   dFramesPerBeat_ = aSorted[aSorted.size() / 2];
}


double OnsetBeatDetector :: framesPerBeat() const
{
   return dFramesPerBeat_;
}

} }  // namespace cowkit::originals
