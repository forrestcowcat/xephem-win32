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
// CowKit 0.16.4: moved from the Consed Qt port (29.2.5.64, AdSlotWidget.cpp), where it was the
// port's own code (Consed's original code has nothing of it).  The comments still tell of
// Consed, where it was first used.
#include <cowkit_originals/slots/AdSlotWidget_qt.h>

#include <QVBoxLayout>
#include <QLabel>
#include <QFont>
#include <QDesktopServices>
#include <QMouseEvent>
#include <QApplication>   // [patched] Qt port (29.2.5.25)
#include <QEvent>
#include <QPalette>

namespace cowkit::originals {

AdSlotWidget :: AdSlotWidget( QWidget* pParent )
   : QWidget( pParent )
{
   setFixedSize( 220, 90 );
   setStyleSheet( "cowkit--originals--AdSlotWidget { border: 1px solid gray; background-color: #f5f5f5; }" );
   bDarkStyled_ = false;

   QVBoxLayout* pLayout = new QVBoxLayout( this );
   pLayout->setContentsMargins( 4, 4, 4, 4 );
   pLayout->setSpacing( 2 );

   pImageLabel_ = new QLabel( "(Ad space)", this );
   pImageLabel_->setAlignment( Qt::AlignCenter );
   pImageLabel_->setStyleSheet( "color: gray; border: none;" );
   pLayout->addWidget( pImageLabel_, 1 );

   pTitleLabel_ = new QLabel( this );
   pTitleLabel_->setAlignment( Qt::AlignCenter );
   pTitleLabel_->setStyleSheet( "border: none;" );
   QFont f = pTitleLabel_->font();
   f.setPointSize( qMax( 7, f.pointSize() - 2 ) );
   pTitleLabel_->setFont( f );
   pLayout->addWidget( pTitleLabel_ );
   setColorsForTheme();   // [patched] Qt port (29.2.5.25)
}


// [patched] Qt port (29.2.5.25): Options > Glass Theme (UiTheme_qt.h): with
// a dark palette the slot is a dark glass panel (was always #f5f5f5, which
// stays the light theme's)
void AdSlotWidget :: setColorsForTheme()
{
   const bool bDark = QApplication::palette().color( QPalette::Window ).lightness() < 128;
   if ( bDark == bDarkStyled_ ) return;
   bDarkStyled_ = bDark;
   setStyleSheet( bDark
      ? "cowkit--originals--AdSlotWidget { border: 1px solid rgba(110, 200, 255, 90); border-radius: 6px;"
        " background-color: #10141c; }"
      : "cowkit--originals--AdSlotWidget { border: 1px solid gray; background-color: #f5f5f5; }" );
}


void AdSlotWidget :: changeEvent( QEvent* pEvent )
{
   QWidget::changeEvent( pEvent );
   if ( pEvent->type() == QEvent::PaletteChange || pEvent->type() == QEvent::StyleChange )
      setColorsForTheme();
}

void AdSlotWidget :: setAdInfo( const QString& soTitle, const QString& soSponsor,
                               const QUrl& targetUrl )
{
   soTargetUrl_ = targetUrl;
   pTitleLabel_->setText( soTitle + "  --  " + soSponsor );
   setCursor( Qt::PointingHandCursor );
   setToolTip( targetUrl.toString() );
}

void AdSlotWidget :: setBannerImage( const QPixmap& pixmap )
{
   pImageLabel_->setPixmap( pixmap.scaled(
      pImageLabel_->size(), Qt::KeepAspectRatio, Qt::SmoothTransformation ) );
}

void AdSlotWidget :: mousePressEvent( QMouseEvent* pEvent )
{
   if ( !soTargetUrl_.isEmpty() )
      QDesktopServices::openUrl( soTargetUrl_ );
   QWidget::mousePressEvent( pEvent );
}

}   // namespace cowkit::originals
