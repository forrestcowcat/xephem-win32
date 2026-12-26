/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_originals/rhi_qt5: GPU drawing in widgets with Qt 5.15's QRhi, first written for Forrest
 * Cowcat's Qt port of Consed, where it was the port's own code; no Consed code and no Qt code is
 * in it.  It needs Qt 5.15.2 patched with not_cowkit's not_cowkit_qtbase/5.15.2 (public QRhi).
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
// rhiHdr_qt5.h -- From the Consed Qt port 29.1.0.19 (Qt 5 line), requested by Forrest Cowcat.
//
// HDR for RhiWidgetQt5: Direct3D 11 on Windows 10 / 11, a display with "Use
// HDR" on.  On Vista / 7 / 8 the same program runs without it.  White, gray
// and black stay as bright as the rest of the screen; colors get brighter,
// up to fHdrBoost() x white, never above the display's peak.  Off until the
// user turns it on (setUserOn, saved).  The Qt 6 counterpart is
// rhi/rhiHdr_qt.h, which needs a second window for this; here HDR is another
// format of RhiWidgetQt5's own swap chain.
//
//   <prefix>RHI_HDR=off | on             never | tried on every display, and on
//   <prefix>RHI_HDR_BOOST=<n> | peak     how far above white colors go (1.5)
//   QT_D3D11_SIMULATE_HDR=<white>,<peak>   (testing, in nits; the patched Qt's)
// Saved with UiSettings: rhiHdrOn (false), rhiHdrBoost.
#ifndef COWKIT_ORIGINALS_RHI_HDR_QT5_H
#define COWKIT_ORIGINALS_RHI_HDR_QT5_H

#include <QObject>
#include <QString>
#include <functional>

namespace cowkit::originals {

class RhiWidgetQt5;

class RhiHdrQt5 {
public:
   // once, at startup, after the backend was chosen; logs what was decided
   static void decide( bool bD3d11, bool bD3d9 );
   // HDR may be possible: make an RhiHdrSwitchQt5 for each widget
   static bool bAllowed();
   // for a notice: why there is no HDR (bArea: allowed, but not on this
   // widget's display)
   static void whyNoHdr( bool bArea, QString& soTitle, QString& soText );
   // as the user left it
   static bool bUserOn();
   static void setUserOn( bool bOn );
   // 0: up to the display's peak
   static float fHdrBoost();
   // what RhiWidgetQt5::fHdrColorsUpTo should give back
   static float fColorsUpTo( float fSdrWhite, float fPeak );
};

// one widget's HDR (the widget is its parent)
class RhiHdrSwitchQt5 : public QObject {
public:
   explicit RhiHdrSwitchQt5( RhiWidgetQt5* pWidget );
   bool bHdr() const;            // the display has HDR on
   void setUserOn( bool bOn );   // this widget; RhiHdrQt5::setUserOn saves it
   bool bUserOn() const { return bUserOn_; }
   bool bHdrShown() const { return bHdr() && bUserOn_; }
   std::function<void( bool )> fnHdrChanged;   // when bHdr() changes
private:
   RhiWidgetQt5* pWidget_;
   bool bUserOn_ = false;
};

}   // namespace cowkit::originals

#endif
