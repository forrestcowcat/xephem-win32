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
// resources_test.cpp -- CowKit 0.16.4: XtSetForegroundBackground / XtGetForegroundBackground

#include <cowkit_motif/Xt/Resources_qt.h>

#include <QApplication>
#include <QLineEdit>
#include <QObject>
#include <QTest>

using namespace cowkit::motif;

class ResourcesTest : public QObject {
   Q_OBJECT
private slots:
   void setAndGet()
   {
      QWidget form;
      QLineEdit* pEdit = new QLineEdit( &form );
      Pixel pixF = 1, pixB = 1;
      XtGetForegroundBackground( pEdit, pixF, pixB );
      QCOMPARE( pixF, Pixel( QApplication::palette().color( QPalette::Text ).rgb() & 0xFFFFFF ) );
      QCOMPARE( pixB, Pixel( QApplication::palette().color( QPalette::Base ).rgb() & 0xFFFFFF ) );
      XtSetForegroundBackground( pEdit, 0xFF0000, 0x00FF7F );   // red on spring green
      const QPalette pal = pEdit->palette();
      for ( QPalette::ColorRole role : { QPalette::WindowText, QPalette::Text, QPalette::ButtonText } )
         QCOMPARE( pal.color( role ), QColor( 0xFF, 0, 0 ) );
      for ( QPalette::ColorRole role : { QPalette::Window, QPalette::Base, QPalette::Button } )
         QCOMPARE( pal.color( role ), QColor( 0, 0xFF, 0x7F ) );
      QVERIFY( pEdit->autoFillBackground() );
      XtGetForegroundBackground( pEdit, pixF, pixB );
      QCOMPARE( pixF, Pixel( 0xFF0000 ) );
      QCOMPARE( pixB, Pixel( 0x00FF7F ) );
      // only the low 24 bits count; the top byte of a Pixel is ignored
      XtSetForegroundBackground( pEdit, 0x12000001, 0x00000002 );
      XtGetForegroundBackground( pEdit, pixF, pixB );
      QCOMPARE( pixF, Pixel( 0x000001 ) );
      QCOMPARE( pixB, Pixel( 0x000002 ) );
   }
   // the application's own Text / Base: the widget's own colours back
   void defaults()
   {
      QWidget form;
      QPalette palForm = form.palette();
      palForm.setColor( QPalette::Window, QColor( 1, 2, 3 ) );
      form.setPalette( palForm );
      QLineEdit* pEdit = new QLineEdit( &form );
      XtSetForegroundBackground( pEdit, 0x101010, 0xEEEEEE );
      const QPalette palApp = QApplication::palette();
      XtSetForegroundBackground( pEdit, palApp.color( QPalette::Text ).rgb() & 0xFFFFFF, palApp.color( QPalette::Base ).rgb() & 0xFFFFFF );
      QVERIFY( !pEdit->autoFillBackground() );
      QCOMPARE( pEdit->palette().color( QPalette::Window ), QColor( 1, 2, 3 ) );   // the parent's again
      QVERIFY( !pEdit->testAttribute( Qt::WA_SetPalette ) );
      // one of the two different: colours of its own
      XtSetForegroundBackground( pEdit, palApp.color( QPalette::Text ).rgb() & 0xFFFFFF, 0x0000FF );
      QVERIFY( pEdit->autoFillBackground() );
      QCOMPARE( pEdit->palette().color( QPalette::Base ), QColor( 0, 0, 0xFF ) );
   }
};

int runResourcesTest( int argc, char** argv )
{
   ResourcesTest test;
   return QTest::qExec( &test, argc, argv );
}

#include "resources_test.moc"
