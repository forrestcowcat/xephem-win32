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

// rhiHdrBrightness_qt.h -- CowKit 0.37.35.55.03 (requested by Forrest Cowcat), from Nestopia Qt 1.540.83 (QtPort::
// HdrBrightness), where it was the port's own code. There, on 1.540.81, HDR on looked best at Brightness -0.06 and HDR
// off at +0.13: "turning HDR on and off should change the brightness with it". A companion of rhiHdr_qt: the program's
// picture brightness kept twice, one for HDR on (shown), one for HDR off. Turning HDR on or off puts the other one in;
// the program's slider sets the one in use.
//
// The program says how: get / set its brightness now (Attach), where the HDR one is kept (load / save, e.g. a
// QSettings key), and optionally a log line. The HDR-off one stays where the program kept it before (its own
// configuration): ForConfiguration gives the value to write there while HDR is on. Plain C++ and <functional>: no Qt.
#ifndef COWKIT_ORIGINALS_RHI_HDR_BRIGHTNESS_QT_H
#define COWKIT_ORIGINALS_RHI_HDR_BRIGHTNESS_QT_H

#include <functional>
#include <string>

namespace cowkit::originals
{
class RhiHdrBrightnessQt {
public:
   // where the HDR one is kept (load: the saved one, or the program's default the first time); log: one line, or none
   static void setStore( std::function<int()> fnLoad, std::function<void( int )> fnSave,
                         std::function<void( const std::string& )> fnLog = nullptr );
   // the brightness now, the program's: get / set it; Detach when it goes (owner: who attached; Detach by another
   // owner does nothing)
   static void attach( const void* pOwner, std::function<int()> fnGet, std::function<void( int )> fnSet );
   static void detach( const void* pOwner );
   // HDR (on and shown) or not, now; the same again: nothing
   static void changed( bool bHdr );
   // whether the HDR one is in use
   static bool bHdr();
   // the HDR-off brightness, for the program's configuration: the one now, or the one put aside while HDR is on (the
   // HDR one is then saved)
   static int nForConfiguration();
   // (tests) as at start; the store stays
   static void reset();
};
}  // namespace cowkit::originals

#endif
