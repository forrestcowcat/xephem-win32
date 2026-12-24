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
// CowKit 0.16.4: moved from the Consed Qt port (29.2.5.64, MusicSlotWidget.h), where it was the
// port's own code (Consed's original code has nothing of it).  The comments still tell of
// Consed, where it was first used.
#ifndef COWKIT_ORIGINALS_SLOTS_MUSICSLOTWIDGET_QT_H
#define COWKIT_ORIGINALS_SLOTS_MUSICSLOTWIDGET_QT_H

#include <QWidget>
#include <QtGlobal>

QT_FORWARD_DECLARE_CLASS(QPushButton)
QT_FORWARD_DECLARE_CLASS(QSlider)
QT_FORWARD_DECLARE_CLASS(QLabel)
QT_FORWARD_DECLARE_CLASS(QMediaPlayer)
#if QT_VERSION >= QT_VERSION_CHECK( 6, 0, 0 )
// [patched] Qt port (29.2.0.00): Qt 6 has no QMediaPlaylist; the sound goes
// through a QAudioOutput
QT_FORWARD_DECLARE_CLASS(QAudioOutput)
#else
QT_FORWARD_DECLARE_CLASS(QMediaPlaylist)
#endif

namespace cowkit::originals {

// Small player for the Consed Qt port ad/branding strip.
// Plays a local file next to the .exe (or a qrc path), NOT a hidden
// YouTube WebEngine view -- that stack is unreliable on MinGW Qt5.
class MusicSlotWidget : public QWidget {
   Q_OBJECT

public:
   explicit MusicSlotWidget( QWidget* pParent = nullptr );

   // Default: cowcat.mp3 next to the executable. Does NOT autoplay.
   void setTrackPath( const QString& soPath );

   // For drag-and-drop: loads soPath AND immediately starts playing
   // it, switching away from whatever was playing before (if
   // anything). Deliberately different from setTrackPath() alone --
   // see MusicSlotWidget.cpp's comment on this method.
   void loadAndPlay( const QString& soPath );

private slots:
   void togglePlay();
   void setVolume( int nPercent );
   void onStateChanged();

protected:
   bool eventFilter( QObject* pObj, QEvent* pEvent ) override;

private:
   // Real fix for a real, reproducible crash: some .mp3 files (found
   // with a 456KB ID3v2.4 tag, almost certainly embedded album art --
   // a normal thing for professionally-tagged DJ tracks) crash Qt
   // Multimedia's Windows backend natively (no QMediaPlayer::error()
   // signal fires at all -- confirmed by testing) the moment they're
   // loaded, while a plainer-tagged file plays fine. This strips any
   // ID3v2 tag off the FRONT of the file (writing a temp copy with
   // just the raw MPEG audio data) before handing it to the player --
   // sidesteps the crash entirely rather than trying to catch or work
   // around it after the fact. Falls back to the original, unmodified
   // path if the file has no ID3v2 tag, or if anything about the tag
   // looks malformed (never risks corrupting playback of a file that
   // was fine as-is).
   QString soStripId3TagIfPresent( const QString& soOriginalPath );

   QMediaPlayer*   pPlayer_;
#if QT_VERSION >= QT_VERSION_CHECK( 6, 0, 0 )
   QAudioOutput*   pAudioOutput_;   // [patched] Qt port (29.2.0.00)
#else
   QMediaPlaylist* pPlaylist_;
#endif
   QPushButton*    pPlayPause_;
   QSlider*        pVolume_;
   QLabel*         pTitle_;
};

}   // namespace cowkit::originals

#endif
