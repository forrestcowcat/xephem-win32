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
// CowKit 0.16.4: moved from the Consed Qt port (29.2.5.64, AdSlotWidget.h), where it was the
// port's own code (Consed's original code has nothing of it).  The comments still tell of
// Consed, where it was first used.
// ---------------------------------------------------------------------
// AdSlotWidget -- a small clickable panel showing a sponsor's banner
// image + title, opening the sponsor's URL in the system browser when
// clicked. Starts out showing a plain "(Ad space)" placeholder; real
// content (image + link) is filled in later by guiTopWindow's
// fetchAds(), once/if a response comes back from the ad server. No
// ad-fetching failure of any kind (server not reachable yet, bad
// JSON, image download failure) should ever be visible to the user
// as an error -- worst case, the slot just keeps showing the plain
// placeholder, same as if ads were disabled entirely.
// ---------------------------------------------------------------------
#ifndef COWKIT_ORIGINALS_SLOTS_ADSLOTWIDGET_QT_H
#define COWKIT_ORIGINALS_SLOTS_ADSLOTWIDGET_QT_H

#include <QtGlobal>   // QT_FORWARD_DECLARE_CLASS

#include <QWidget>
#include <QUrl>
#include <QPixmap>

QT_FORWARD_DECLARE_CLASS(QLabel)
QT_FORWARD_DECLARE_CLASS(QMouseEvent)

namespace cowkit::originals {

class AdSlotWidget : public QWidget {
   Q_OBJECT

public:
   explicit AdSlotWidget( QWidget* pParent = nullptr );

   void setAdInfo( const QString& soTitle, const QString& soSponsor,
                  const QUrl& targetUrl );
   void setBannerImage( const QPixmap& pixmap );

protected:
   void mousePressEvent( QMouseEvent* pEvent ) override;
   // [patched] Qt port (29.2.5.25): the theme changed (UiTheme_qt.h)
   void changeEvent( QEvent* pEvent ) override;

private:
   QLabel* pImageLabel_;
   QLabel* pTitleLabel_;
   QUrl soTargetUrl_;
   void setColorsForTheme();   // [patched] Qt port (29.2.5.25)
   bool bDarkStyled_ = false;
};

}   // namespace cowkit::originals

#endif
