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
// same_width_test.cpp -- CowKit 0.16.4: sameWidth and FitToFontOnChange

#include <cowkit_motif/Xm/SameWidth_qt.h>

#include <QApplication>
#include <QLabel>
#include <QObject>
#include <QPushButton>
#include <QTest>
#include <QVBoxLayout>

using namespace cowkit::motif;

class SameWidthTest : public QObject {
   Q_OBJECT
private slots:
   void widest()
   {
      QWidget form;
      QPushButton* pShort = new QPushButton( QStringLiteral( "OK" ), &form );
      QPushButton* pLong = new QPushButton( QStringLiteral( "A much longer button text" ), &form );
      QLabel* pLabel = new QLabel( QStringLiteral( "label" ), &form );
      const int nWidest = qMax( qMax( pShort->sizeHint().width(), pLong->sizeHint().width() ), pLabel->sizeHint().width() );
      sameWidth( { pShort, pLong, pLabel } );
      for ( QWidget* p : std::initializer_list<QWidget*>{ pShort, pLong, pLabel } ) {
         QCOMPARE( p->minimumWidth(), nWidest );
         QCOMPARE( p->maximumWidth(), nWidest );
      }
      // the old fixed width is forgotten: a shorter text gives a narrower column
      pLong->setText( QStringLiteral( "Mid" ) );
      sameWidth( { pShort, pLong, pLabel } );
      const int nNow = qMax( qMax( pShort->sizeHint().width(), pLong->sizeHint().width() ), pLabel->sizeHint().width() );
      QVERIFY( nNow < nWidest );
      QCOMPARE( pLong->width() <= nNow || !pLong->isVisible(), true );
      QCOMPARE( pShort->maximumWidth(), nNow );
   }
   // a font change: fitToFont once, after the change events, when the widgets have the new font
   void fitToFont()
   {
      QWidget form;
      QPushButton* pA = new QPushButton( QStringLiteral( "Clear" ), &form );
      QPushButton* pB = new QPushButton( QStringLiteral( "Show Contig" ), &form );
      int nCalls = 0;
      auto fit = [&]() { ++nCalls; sameWidth( { pA, pB } ); };
      form.installEventFilter( new FitToFontOnChange( &form, fit ) );
      fit();
      const int nBefore = pA->maximumWidth();
      nCalls = 0;
      QFont font = form.font();
      font.setPixelSize( font.pixelSize() > 0 ? font.pixelSize() * 2 : 30 );
      form.setFont( font );
      QCOMPARE( nCalls, 0 );   // queued
      form.setFont( font );
      QCoreApplication::processEvents();
      QCOMPARE( nCalls, 1 );   // once
      QVERIFY( pA->maximumWidth() > nBefore );
      QCOMPARE( pA->maximumWidth(), pB->maximumWidth() );
      // the application's font too (a form with no font of its own: one with its own font is not
      // told of the application's)
      QWidget form2;
      QPushButton* pC = new QPushButton( QStringLiteral( "Clear" ), &form2 );
      int nCalls2 = 0;
      form2.installEventFilter( new FitToFontOnChange( &form2, [&]() { ++nCalls2; sameWidth( { pC } ); } ) );
      const QFont fontApplication = QApplication::font();
      QFont fontBig = fontApplication;
      fontBig.setPixelSize( 40 );
      QApplication::setFont( fontBig );   // (the widgets are told by posted events)
      QTRY_COMPARE( nCalls2, 1 );
      QCOMPARE( pC->maximumWidth(), pC->sizeHint().width() );
      QApplication::setFont( fontApplication );
      QTRY_COMPARE( nCalls2, 2 );
      QTest::qWait( 50 );
      QCOMPARE( nCalls2, 2 );   // once each time
      // other events: nothing
      nCalls = 0;
      form.resize( 300, 200 );
      form.setWindowTitle( QStringLiteral( "x" ) );
      QCoreApplication::processEvents();
      QCOMPARE( nCalls, 0 );
   }
};

int runSameWidthTest( int argc, char** argv )
{
   SameWidthTest test;
   return QTest::qExec( &test, argc, argv );
}

#include "same_width_test.moc"
