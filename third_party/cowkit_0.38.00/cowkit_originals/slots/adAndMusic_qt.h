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
// CowKit 0.16.4: moved from the Consed Qt port (29.2.5.64, adAndMusic_qt.h), where it was the
// port's own code (Consed's original code has nothing of it).  The comments still tell of
// Consed, where it was first used.
// adAndMusic_qt.h -- Qt port only (v502), from 26 v483
// (guiTopWindow::createAdAndMusicWidgets, startFetchingAds, fetchAds,
// dragEnterEvent, dropEvent).  As in v483: the two ad slots (AdSlotWidget)
// and the music player (MusicSlotWidget) are made but not shown; the ads
// are fetched in the background (AdFetcher.cpp) and fill the hidden slots;
// an .mp3 file dropped on the main window plays in the hidden player.
// Here they belong to this object instead of v483's guiTopWindow, so the
// original guiTopWindow class is not changed.
#ifndef COWKIT_ORIGINALS_SLOTS_ADANDMUSIC_QT_H
#define COWKIT_ORIGINALS_SLOTS_ADANDMUSIC_QT_H

#include <QtGlobal>   // QT_FORWARD_DECLARE_CLASS

#include    <QObject>

QT_FORWARD_DECLARE_CLASS(QWidget)
QT_FORWARD_DECLARE_CLASS(QEvent)
QT_FORWARD_DECLARE_CLASS(QNetworkAccessManager)
namespace cowkit::originals {

class AdSlotWidget;
class MusicSlotWidget;

class adAndMusic_qt : public QObject {
 public:
   // widWindow: the main window (the top level of guiTopWindow)
   adAndMusic_qt( QWidget* widWindow );

   void fetchAds();   // AdFetcher.cpp

   AdSlotWidget* pAdSlot1_;
   AdSlotWidget* pAdSlot2_;
   MusicSlotWidget* pMusicPlayer_;
   QNetworkAccessManager* pNetworkManager_;

 protected:
   bool eventFilter( QObject* pObject, QEvent* pEvent ) override;

 private:
   QWidget* widWindow_;
};

// called at the end of guiTopWindow's constructor
void createAdAndMusicWidgets_qt( QWidget* widWindow );

}   // namespace cowkit::originals

#endif
