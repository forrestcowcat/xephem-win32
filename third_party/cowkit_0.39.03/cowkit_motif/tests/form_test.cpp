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
// form_test.cpp -- CowKit 0.16.3: XmForm (XmATTACH_POSITION out of XmNfractionBase)

#include <cowkit_motif/Xm/Form_qt.h>

#include <QApplication>
#include <QObject>
#include <QTest>

using namespace cowkit::motif;

// a child whose own minimum size hint is 30 x 20 (what XmForm asks its children)
class MinChild : public QWidget {
public:
   using QWidget::QWidget;
   QSize minimumSizeHint() const override { return QSize( 30, 20 ); }
};

class FormTest : public QObject {
   Q_OBJECT
private slots:
   void positions()
   {
      XmForm form;
      QWidget* a = new QWidget( &form );
      QWidget* b = new QWidget( &form );
      form.setXmFractionBase( 10 );
      form.setXmTopPosition( a, 0 );  form.setXmBottomPosition( a, 3 );
      form.setXmTopPosition( b, 3 );  form.setXmBottomPosition( b, 10 );
      QCOMPARE( form.nXmTopPosition( b ), 3 );
      QCOMPARE( form.nXmBottomPosition( b ), 10 );
      form.resize( 200, 101 );
      QCoreApplication::processEvents();
      // Motif: edge = position * height / fractionBase (integer)
      QCOMPARE( a->geometry(), QRect( 0, 0, 200, 30 ) );
      QCOMPARE( b->geometry(), QRect( 0, 30, 200, 71 ) );
   }
   void hiddenChildLeftOut()
   {
      XmForm form;
      QWidget* a = new QWidget( &form );
      form.setXmTopPosition( a, 0 ); form.setXmBottomPosition( a, 50 );
      form.resize( 100, 100 );
      QCoreApplication::processEvents();
      QCOMPARE( a->geometry(), QRect( 0, 0, 100, 50 ) );
      a->hide();
      form.setXmBottomPosition( a, 100 );   // unmanaged: not placed
      QCOMPARE( a->geometry(), QRect( 0, 0, 100, 50 ) );
      a->show();
      QCOMPARE( a->geometry(), QRect( 0, 0, 100, 100 ) );
   }
   void minimumSize()
   {
      XmForm form;
      QWidget* a = new MinChild( &form );
      form.setXmTopPosition( a, 0 ); form.setXmBottomPosition( a, 25 );
      // the form's height that gives a its 20 pixels: ceil( 20 * 100 / 25 )
      QCOMPARE( form.minimumSizeHint(), QSize( 30, 80 ) );
      QCOMPARE( form.sizeHint(), QSize( 30, 80 ) );
   }
};

int runFormTest( int argc, char** argv )
{
   FormTest test;
   return QTest::qExec( &test, argc, argv );
}

#include "form_test.moc"
