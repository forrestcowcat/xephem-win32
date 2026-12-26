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
// scroll_bar_test.cpp -- CowKit 0.16.3: XmScrollBar (Motif's scroll bar numbers on a QScrollBar)

#include <cowkit_motif/Xm/ScrollBar_qt.h>

#include <QObject>
#include <QSignalSpy>
#include <QTest>

using namespace cowkit::motif;

class ScrollBarTest : public QObject {
   Q_OBJECT
private slots:
   void motifNumbers()
   {
      XmScrollBar bar( Qt::Vertical );
      QCOMPARE( bar.nXmMinimum(), 0 ); QCOMPARE( bar.nXmMaximum(), 100 );
      QCOMPARE( bar.nXmSliderSize(), 10 ); QCOMPARE( bar.nXmIncrement(), 1 );
      QCOMPARE( bar.nXmPageIncrement(), 10 );
      bar.setXmMaximum( 1000 ); bar.setXmSliderSize( 200 ); bar.setXmIncrement( 5 );
      // the value goes up to maximum - sliderSize
      QCOMPARE( bar.maximum(), 800 );
      QCOMPARE( bar.pageStep(), 200 ); QCOMPARE( bar.singleStep(), 5 );
      bar.setXmValue( 5000 );
      QCOMPARE( bar.nXmValue(), 800 );
      bar.setXmSliderSize( 2000 );   // larger than the range: value 0 only
      QCOMPARE( bar.maximum(), 0 );
      QCOMPARE( bar.nXmValue(), 0 );
   }
   void settingCallsNoCallback()
   {
      XmScrollBar bar( Qt::Horizontal );
      QSignalSpy spyValue( &bar, &QAbstractSlider::valueChanged );
      QSignalSpy spyRange( &bar, &QAbstractSlider::rangeChanged );
      bar.setXmValue( 50 );
      bar.setXmMaximum( 40 );   // clamps the value: still no signal
      QCOMPARE( spyValue.count(), 0 );
      QCOMPARE( spyRange.count(), 0 );
      QCOMPARE( bar.nXmValue(), 30 );
   }
   void pageMovesByPageIncrement()
   {
      XmScrollBar bar( Qt::Vertical );
      bar.setXmMaximum( 1000 ); bar.setXmSliderSize( 300 ); bar.setXmPageIncrement( 45 );
      bar.setXmValue( 100 );
      bar.triggerAction( QAbstractSlider::SliderPageStepAdd );
      QCOMPARE( bar.nXmValue(), 145 );   // Qt alone would move by the slider size (300)
      bar.triggerAction( QAbstractSlider::SliderPageStepSub );
      bar.triggerAction( QAbstractSlider::SliderPageStepSub );
      bar.triggerAction( QAbstractSlider::SliderPageStepSub );
      QCOMPARE( bar.nXmValue(), 10 );   // 145 - 3 x 45
      bar.triggerAction( QAbstractSlider::SliderPageStepSub );
      QCOMPARE( bar.nXmValue(), 0 );    // not below the minimum
      bar.triggerAction( QAbstractSlider::SliderSingleStepAdd );
      QCOMPARE( bar.nXmValue(), 1 );
   }
};

int runScrollBarTest( int argc, char** argv )
{
   ScrollBarTest test;
   return QTest::qExec( &test, argc, argv );
}

#include "scroll_bar_test.moc"
