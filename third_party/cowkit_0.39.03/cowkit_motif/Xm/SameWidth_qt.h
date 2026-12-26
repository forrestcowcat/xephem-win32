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
// SameWidth_qt.h -- CowKit 0.16.4 (requested by Forrest Cowcat): what a column of Motif Form
// attachments gives, one width for all its widgets (the widest one's, for the font they have now),
// and the same again whenever the font changes.  Written anew; first done in the Consed Qt port
// (29.1.0.0, the main window's right-hand column).
#ifndef COWKIT_MOTIF_XM_SAMEWIDTH_QT_H
#define COWKIT_MOTIF_XM_SAMEWIDTH_QT_H

#include <QObject>
#include <functional>
#include <initializer_list>

QT_FORWARD_DECLARE_CLASS(QEvent)
QT_FORWARD_DECLARE_CLASS(QWidget)

namespace cowkit::motif {

// every widget gets the width of the widest one's size hint (a fixed width; the old fixed width
// is forgotten first)
void sameWidth( std::initializer_list<QWidget*> listWidgets );

// an event filter: when the object it is installed on gets a font change (its own, or the
// application's), fitToFont is called -- once for all the font change events that come together,
// after them, when the widgets have their new fonts (queued)
class FitToFontOnChange : public QObject {
public:
   FitToFontOnChange( QObject* pParent, std::function<void()> fitToFont );
protected:
   bool eventFilter( QObject* pObject, QEvent* pEvent ) override;
private:
   std::function<void()> fitToFont_;
   bool bQueued_ = false;
};

}   // namespace cowkit::motif

#endif
