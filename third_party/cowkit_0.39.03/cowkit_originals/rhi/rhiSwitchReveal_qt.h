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

// rhiSwitchReveal_qt.h -- CowKit 0.37.35.55.05 (requested by Forrest Cowcat), from Nestopia Qt 1.540.54 (the HUD's
// Reveal, RevealNow, SetNear, NearSwitch), where it was the port's own code: the switches' triangles (the HDR
// corners, the performance display's) show only when the mouse comes near them, fading in and out in 180 ms; with
// RhiUiQt::bSwitchesAlways (the menu's "Always Show Switches") always. A program keeps one for its switches, says
// when the mouse is near each (bNear: within four legs of the right angle, at least 48 pixels), and draws each
// triangle as much as dShown says. Qt 6 Core (and RhiUiQt).
#ifndef COWKIT_ORIGINALS_RHI_SWITCH_REVEAL_QT_H
#define COWKIT_ORIGINALS_RHI_SWITCH_REVEAL_QT_H

#include <QElapsedTimer>
#include <QPoint>
#include <vector>

namespace cowkit::originals
{
class RhiSwitchRevealQt {
public:
   static const qint64 nFadeNs = 180LL * 1000 * 1000;

   explicit RhiSwitchRevealQt( int nSwitches );

   int nSwitches() const { return int( aSwitches_.size() ); }
   // how much switch n shows now, 0..1 (always 1 with RhiUiQt::bSwitchesAlways)
   double dShown( int n ) const;
   // the mouse is (not) near switch n; true if that changed (it fades from what showed)
   bool bSetNear( int n, bool bNear );
   // fading now (the program draws again until it is not, and once more as it ends)
   bool bFading( int n ) const;
   // the mouse at point near a switch with its right angle at pointCorner and legs nLeg
   static bool bNear( const QPoint& point, const QPoint& pointCorner, int nLeg );

private:
   struct Switch {
      bool bNear = false;
      double dFrom = 0.0;      // what showed when near changed
      qint64 nStart = -1;      // ns (clock_); -1: not fading
   };
   std::vector<Switch> aSwitches_;
   QElapsedTimer clock_;
};
}  // namespace cowkit::originals

#endif
