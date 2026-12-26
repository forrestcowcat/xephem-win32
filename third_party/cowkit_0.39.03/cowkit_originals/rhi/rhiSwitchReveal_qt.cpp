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

// rhiSwitchReveal_qt.cpp -- see rhiSwitchReveal_qt.h. CowKit 0.37.35.55.05, requested by Forrest Cowcat; the code as it
// was in Nestopia Qt 1.540.54-103's NstQtHud.cpp.

#include <cowkit_originals/rhi/rhiSwitchReveal_qt.h>
#include <cowkit_originals/rhi/rhiCornerSwitch_qt.h>   // RhiUiQt::bSwitchesAlways, dEase

#include <algorithm>

namespace cowkit::originals
{
RhiSwitchRevealQt :: RhiSwitchRevealQt( int nSwitches )
   : aSwitches_( size_t( std::max( 0, nSwitches ) ) )
{
   clock_.start();
}


double RhiSwitchRevealQt :: dShown( int n ) const
{
   if ( RhiUiQt::bSwitchesAlways() ) return 1.0;
   if ( n < 0 || n >= nSwitches() ) return 0.0;
   const Switch& s = aSwitches_[size_t( n )];
   const double dTo = s.bNear ? 1.0 : 0.0;
   if ( s.nStart < 0 ) return dTo;
   const qint64 nElapsed = clock_.nsecsElapsed() - s.nStart;
   if ( nElapsed >= nFadeNs ) {
      const_cast<Switch&>( s ).nStart = -1;   // (done)
      return dTo;
   }
   return s.dFrom + ( dTo - s.dFrom ) * RhiUiQt::dEase( nElapsed, nFadeNs );
}


bool RhiSwitchRevealQt :: bSetNear( int n, bool bNear )
{
   if ( n < 0 || n >= nSwitches() ) return false;
   Switch& s = aSwitches_[size_t( n )];
   if ( s.bNear == bNear ) return false;
   s.dFrom = dShown( n );
   s.bNear = bNear;
   s.nStart = clock_.nsecsElapsed();
   return true;
}


bool RhiSwitchRevealQt :: bFading( int n ) const
{
   return n >= 0 && n < nSwitches() && aSwitches_[size_t( n )].nStart >= 0;
}


// near: within four legs of its right angle (at least 48 pixels), or on it
bool RhiSwitchRevealQt :: bNear( const QPoint& point, const QPoint& pointCorner, int nLeg )
{
   const double dReach = std::max( 48, nLeg * 4 );
   const QPoint d = point - pointCorner;
   return double( d.x() ) * d.x() + double( d.y() ) * d.y() <= dReach * dReach;
}
}  // namespace cowkit::originals
