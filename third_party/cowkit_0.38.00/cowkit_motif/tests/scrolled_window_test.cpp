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
// scrolled_window_test.cpp -- CowKit 0.16.3: XmScrolledWindow (the clip window's resize
// callback, from the event loop)

#include <cowkit_motif/Xm/ScrolledW_qt.h>

#include <QApplication>
#include <QObject>
#include <QTest>

using namespace cowkit::motif;

class ScrolledWindowTest : public QObject {
   Q_OBJECT
private slots:
   void clipWindowResizeCallback()
   {
      XmScrolledWindow sw;
      int n = 0;
      QSize sizeSeen;
      sw.fnClipWindowResizeCallback_ = [&]() { ++n; sizeSeen = sw.viewport()->size(); };
      sw.resize( 200, 150 );
      sw.show();
      QCoreApplication::processEvents();
      QVERIFY( n >= 1 );
      QCOMPARE( sizeSeen, sw.viewport()->size() );
      const int nBefore = n;
      sw.resize( 260, 150 );
      QCOMPARE( n, nBefore );   // not before the code that resized has returned
      QCoreApplication::processEvents();
      QVERIFY( n > nBefore );
      QCOMPARE( sizeSeen, sw.viewport()->size() );
   }
};

int runScrolledWindowTest( int argc, char** argv )
{
   ScrolledWindowTest test;
   return QTest::qExec( &test, argc, argv );
}

#include "scrolled_window_test.moc"
