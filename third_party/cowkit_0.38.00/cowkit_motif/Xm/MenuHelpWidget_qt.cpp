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
// MenuHelpWidget_qt.cpp -- CowKit 0.16.4: see MenuHelpWidget_qt.h.

#include <cowkit_motif/Xm/MenuHelpWidget_qt.h>

#include <QMenu>
#include <QMenuBar>

namespace cowkit::motif {

QMenu* XmMenuHelpWidget( QMenuBar* pMenuBar, const QString& soTitle )
{
   QMenuBar* pRight = new QMenuBar( pMenuBar );
   QMenu* pMenu = pRight->addMenu( soTitle );
   pMenuBar->setCornerWidget( pRight, Qt::TopRightCorner );
   return pMenu;
}

}   // namespace cowkit::motif
