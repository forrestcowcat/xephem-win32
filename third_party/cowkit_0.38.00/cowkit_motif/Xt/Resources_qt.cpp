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
// Resources_qt.cpp -- CowKit 0.16.4: see Resources_qt.h.

#include <cowkit_motif/Xt/Resources_qt.h>

#include <QApplication>
#include <QPalette>
#include <QWidget>

namespace cowkit::motif {

void XtSetForegroundBackground( Widget wid, Pixel pixForeground, Pixel pixBackground )
{
   const QPalette paletteApplication = QApplication::palette();
   if ( pixForeground == ( paletteApplication.color( QPalette::Text ).rgb() & 0xFFFFFF ) &&
        pixBackground == ( paletteApplication.color( QPalette::Base ).rgb() & 0xFFFFFF ) ) {
      wid->setPalette( QPalette() );
      wid->setAutoFillBackground( false );
      return;
   }
   QPalette palette = wid->palette();
   const QColor colorForeground( QRgb( 0xFF000000 | pixForeground ) );
   const QColor colorBackground( QRgb( 0xFF000000 | pixBackground ) );
   for ( QPalette::ColorRole role : { QPalette::WindowText, QPalette::Text, QPalette::ButtonText } )
      palette.setColor( role, colorForeground );
   for ( QPalette::ColorRole role : { QPalette::Window, QPalette::Base, QPalette::Button } )
      palette.setColor( role, colorBackground );
   wid->setPalette( palette );
   wid->setAutoFillBackground( true );
}

void XtGetForegroundBackground( Widget wid, Pixel& pixForeground, Pixel& pixBackground )
{
   pixForeground = wid->palette().color( QPalette::Text ).rgb() & 0xFFFFFF;
   pixBackground = wid->palette().color( QPalette::Base ).rgb() & 0xFFFFFF;
}

}   // namespace cowkit::motif
