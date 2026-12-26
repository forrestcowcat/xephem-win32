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
// MenuHelpWidget_qt.h -- CowKit 0.16.4 (requested by Forrest Cowcat): Motif's XmNmenuHelpWidget,
// the Help menu at the right end of a menu bar (Motif puts it there; Qt has no such place: the
// menu bar's top right corner widget is used, another small menu bar holding the menu).  Written
// anew; first done inline in the Consed Qt port (29, from 26 v469: "Motif puts the Help menu at
// the right"), in eight of its windows.
#ifndef COWKIT_MOTIF_XM_MENUHELPWIDGET_QT_H
#define COWKIT_MOTIF_XM_MENUHELPWIDGET_QT_H

#include <QString>
#include <QtGlobal>   // QT_FORWARD_DECLARE_CLASS

QT_FORWARD_DECLARE_CLASS(QMenu)
QT_FORWARD_DECLARE_CLASS(QMenuBar)

namespace cowkit::motif {

// A menu called soTitle at the right of pMenuBar (in a new menu bar in its top right corner;
// a corner widget it had before is replaced, not deleted, as QMenuBar::setCornerWidget does).
// The menu, to put the items in.
QMenu* XmMenuHelpWidget( QMenuBar* pMenuBar, const QString& soTitle = QStringLiteral( "Help" ) );

}   // namespace cowkit::motif

#endif
