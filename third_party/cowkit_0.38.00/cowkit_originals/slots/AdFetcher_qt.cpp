/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_originals: Forrest Cowcat's own Qt interface parts (Cowcat Blue, the Glass theme, the
 * performance display, the HDR switch), first written for his Qt port of Consed, where they
 * were the port's own code (Consed has nothing of them); no Consed code is used.
 * cowkit_originals needs Qt 6 (Widgets; the HDR window: Qt 6.7 or later).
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
// CowKit 0.16.4: moved from the Consed Qt port (29.2.5.64, AdFetcher.cpp), where it was the
// port's own code (Consed's original code has nothing of it).  The comments still tell of
// Consed, where it was first used.
// AdFetcher.cpp -- genuinely new feature, no real Consed equivalent.
// Holds guiTopWindow::fetchAds()'s own implementation, kept in its own
// file per this project's own rule: files meant to align 1:1 with a
// real Consed source file should stay free of Qt/Windows-only
// additions like this one.
// (v502, from v483: here fetchAds() is a member of adAndMusic_qt, which
// holds the ad slots, instead of v483's guiTopWindow; the rest is v483's.)
#include <cowkit_originals/slots/adAndMusic_qt.h>
#include <cowkit_originals/slots/AdSlotWidget_qt.h>
#include <QNetworkAccessManager>
#include <QNetworkReply>
#include <QNetworkRequest>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonParseError>
#include <QPixmap>

namespace cowkit::originals {

void adAndMusic_qt :: fetchAds()
{
   // Fetches from the user's own ad server. Endpoint URL is a
   // placeholder matching the JSON shape already sketched out
   // (ads.forrestcowcat.com not live yet at the time this was
   // written) -- change this one line once the real server/endpoint
   // path is finalized; nothing else in this function needs to
   // change as long as the response JSON keeps this shape:
   //   {"status": "success", "ads": [
   //      {"sponsor":.., "title":.., "target_url":.., "banner_image":..},
   //      ...
   //   ]}
   //
   // Entirely best-effort: if the server isn't up yet, times out,
   // returns malformed JSON, or a banner image fails to download,
   // this just silently leaves whichever slot(s) affected showing
   // their plain "(Ad space)" placeholder -- no error dialog, no
   // popup, since failing to show an ad is never worth interrupting
   // someone over.
   const QUrl adServerUrl(
      "https://ads.forrestcowcat.com/api/v1/get_ad?target=bioinformatics" );
   QNetworkRequest request( adServerUrl );
   QNetworkReply* pReply = pNetworkManager_->get( request );

   connect( pReply, &QNetworkReply::finished, this, [this, pReply]() {
      pReply->deleteLater();

      if ( pReply->error() != QNetworkReply::NoError )
         return;

      const QByteArray aResponse = pReply->readAll();
      QJsonParseError parseError;
      const QJsonDocument doc = QJsonDocument::fromJson( aResponse, &parseError );
      if ( parseError.error != QJsonParseError::NoError || !doc.isObject() )
         return;

      const QJsonObject obj = doc.object();
      if ( obj.value( "status" ).toString() != "success" )
         return;

      const QJsonArray aAds = obj.value( "ads" ).toArray();
      AdSlotWidget* aSlots[] = { pAdSlot1_, pAdSlot2_ };
      const int nSlots = 2;

      for ( int n = 0; n < aAds.size() && n < nSlots; ++n ) {
         const QJsonObject ad = aAds.at( n ).toObject();
         const QString soTitle = ad.value( "title" ).toString();
         const QString soSponsor = ad.value( "sponsor" ).toString();
         const QUrl targetUrl( ad.value( "target_url" ).toString() );
         const QUrl bannerUrl( ad.value( "banner_image" ).toString() );

         AdSlotWidget* pSlot = aSlots[ n ];
         if ( !pSlot )
            continue;
         pSlot->setAdInfo( soTitle, soSponsor, targetUrl );

         if ( bannerUrl.isEmpty() )
            continue;

         // Separate request per banner image -- the first request
         // only got us the ad METADATA (including image URLs), the
         // actual image bytes need their own fetch.
         QNetworkReply* pImgReply = pNetworkManager_->get( QNetworkRequest( bannerUrl ) );
         connect( pImgReply, &QNetworkReply::finished, this, [pImgReply, pSlot]() {
            pImgReply->deleteLater();
            if ( pImgReply->error() != QNetworkReply::NoError )
               return;
            QPixmap pixmap;
            if ( pixmap.loadFromData( pImgReply->readAll() ) )
               pSlot->setBannerImage( pixmap );
         } );
      }
   } );
}

}   // namespace cowkit::originals
