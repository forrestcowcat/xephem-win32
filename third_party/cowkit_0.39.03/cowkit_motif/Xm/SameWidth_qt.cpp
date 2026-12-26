/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_motif: things Motif, Xt and Xlib give a program and Qt does not, written from scratch
 * (first for Forrest Cowcat's Qt port of Consed, where they were the port's own code; no Consed,
 * Motif or X code is used). Names are Motif's / X's own (XmDrawingArea, XSetFunction ...),
 * in namespace cowkit::motif, so that ported code keeps its call sites. Needs Qt (Widgets).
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
// SameWidth_qt.cpp -- CowKit 0.16.4: see SameWidth_qt.h.

#include <cowkit_motif/Xm/SameWidth_qt.h>

#include <QEvent>
#include <QTimer>
#include <QWidget>

namespace cowkit::motif {

void sameWidth( std::initializer_list<QWidget*> listWidgets )
{
   int nWidest = 0;
   for ( QWidget* pWidget : listWidgets ) {
      pWidget->setMinimumWidth( 0 );
      pWidget->setMaximumWidth( QWIDGETSIZE_MAX );
      nWidest = qMax( nWidest, pWidget->sizeHint().width() );
   }
   for ( QWidget* pWidget : listWidgets )
      pWidget->setFixedWidth( nWidest );
}

FitToFontOnChange::FitToFontOnChange( QObject* pParent, std::function<void()> fitToFont )
   : QObject( pParent ), fitToFont_( std::move( fitToFont ) )
{
}

bool FitToFontOnChange::eventFilter( QObject* pObject, QEvent* pEvent )
{
   if ( ( pEvent->type() == QEvent::FontChange || pEvent->type() == QEvent::ApplicationFontChange ) && !bQueued_ ) {
      bQueued_ = true;
      QTimer::singleShot( 0, this, [this]() {
         bQueued_ = false;
         fitToFont_();
      } );
   }
   return QObject::eventFilter( pObject, pEvent );
}

}   // namespace cowkit::motif
