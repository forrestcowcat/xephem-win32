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

// rhiHdrBrightness_qt.cpp -- see rhiHdrBrightness_qt.h. CowKit 0.37.35.55.03, requested by Forrest Cowcat.

#include <cowkit_originals/rhi/rhiHdrBrightness_qt.h>
#include <utility>

namespace cowkit::originals
{
namespace
{
struct Brightness {
   const void* pOwner = nullptr;
   std::function<int()> fnGet;
   std::function<void( int )> fnSet;
   bool bHdr = false;
   int nOff = 0;   // the HDR-off one while HDR is on
};

struct Store {
   std::function<int()> fnLoad;
   std::function<void( int )> fnSave;
   std::function<void( const std::string& )> fnLog;
};

Brightness& theBrightness()
{
   static Brightness b;
   return b;
}

Store& theStore()
{
   static Store s;
   return s;
}

int loadHdr()
{
   return theStore().fnLoad ? theStore().fnLoad() : 0;
}

void saveHdr( int n )
{
   if ( theStore().fnSave ) theStore().fnSave( n );
}
}  // namespace


void RhiHdrBrightnessQt :: setStore( std::function<int()> fnLoad, std::function<void( int )> fnSave,
                                     std::function<void( const std::string& )> fnLog )
{
   Store& s = theStore();
   s.fnLoad = std::move( fnLoad );
   s.fnSave = std::move( fnSave );
   s.fnLog = std::move( fnLog );
}


void RhiHdrBrightnessQt :: attach( const void* pOwner, std::function<int()> fnGet, std::function<void( int )> fnSet )
{
   Brightness& b = theBrightness();
   b.pOwner = pOwner;
   b.fnGet = std::move( fnGet );
   b.fnSet = std::move( fnSet );
   // HDR on before the program's settings were read: they are the HDR-off ones
   if ( b.bHdr && b.fnGet && b.fnSet ) {
      b.nOff = b.fnGet();
      b.fnSet( loadHdr() );
   }
}


void RhiHdrBrightnessQt :: detach( const void* pOwner )
{
   Brightness& b = theBrightness();
   if ( pOwner != b.pOwner ) return;
   if ( b.bHdr && b.fnGet ) saveHdr( b.fnGet() );
   b.pOwner = nullptr;
   b.fnGet = nullptr;
   b.fnSet = nullptr;
}


void RhiHdrBrightnessQt :: changed( bool bHdr )
{
   Brightness& b = theBrightness();
   if ( bHdr == b.bHdr ) return;
   b.bHdr = bHdr;
   if ( !b.fnGet || !b.fnSet ) return;
   if ( bHdr ) {
      b.nOff = b.fnGet();
      b.fnSet( loadHdr() );
   }
   else {
      saveHdr( b.fnGet() );
      b.fnSet( b.nOff );
   }
   if ( theStore().fnLog )
      theStore().fnLog( std::string( "HDR: brightness " ) + ( bHdr ? "for HDR on" : "for HDR off" ) + ": " +
                        std::to_string( bHdr ? loadHdr() : b.nOff ) );
}


bool RhiHdrBrightnessQt :: bHdr()
{
   return theBrightness().bHdr;
}


int RhiHdrBrightnessQt :: nForConfiguration()
{
   Brightness& b = theBrightness();
   if ( b.bHdr ) {
      if ( b.fnGet ) saveHdr( b.fnGet() );
      return b.nOff;
   }
   return b.fnGet ? b.fnGet() : 0;
}


void RhiHdrBrightnessQt :: reset()
{
   theBrightness() = Brightness();
}
}  // namespace cowkit::originals
