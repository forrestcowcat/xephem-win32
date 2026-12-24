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
// menu_help_widget_test.cpp -- CowKit 0.16.4: XmMenuHelpWidget (the Help menu at the right)

#include <cowkit_motif/Xm/MenuHelpWidget_qt.h>

#include <QMainWindow>
#include <QMenu>
#include <QMenuBar>
#include <QObject>
#include <QTest>

using namespace cowkit::motif;

class MenuHelpWidgetTest : public QObject {
   Q_OBJECT
private slots:
   void atTheRight()
   {
      QMainWindow window;
      QMenuBar* pBar = window.menuBar();
      pBar->addMenu( QStringLiteral( "File" ) );
      pBar->addMenu( QStringLiteral( "Edit" ) );
      QMenu* pHelp = XmMenuHelpWidget( pBar );
      QVERIFY( pHelp );
      QCOMPARE( pHelp->title(), QStringLiteral( "Help" ) );
      pHelp->addAction( QStringLiteral( "About" ) );
      QMenuBar* pRight = qobject_cast<QMenuBar*>( pBar->cornerWidget( Qt::TopRightCorner ) );
      QVERIFY( pRight );
      QCOMPARE( pRight->parentWidget(), pBar );
      QCOMPARE( pRight->actions().size(), 1 );
      QCOMPARE( pRight->actions()[ 0 ]->menu(), pHelp );
      QCOMPARE( pBar->actions().size(), 2 );   // the bar's own menus: not Help
      window.resize( 600, 300 );
      window.show();
      QVERIFY( QTest::qWaitForWindowExposed( &window ) );
      // at the right end of the bar, right of the last menu
      const QRect rectHelp( pRight->mapTo( pBar, QPoint( 0, 0 ) ), pRight->size() );
      QVERIFY( rectHelp.right() >= pBar->width() - 12 );
      QVERIFY( rectHelp.left() > pBar->actionGeometry( pBar->actions().last() ).right() );
   }
   void title()
   {
      QMenuBar bar;
      QMenu* pMenu = XmMenuHelpWidget( &bar, QStringLiteral( "Hilfe" ) );
      QCOMPARE( pMenu->title(), QStringLiteral( "Hilfe" ) );
      QCOMPARE( bar.cornerWidget( Qt::TopLeftCorner ), nullptr );
      // a second one takes the corner; the first stays (QMenuBar::setCornerWidget)
      QWidget* pFirst = bar.cornerWidget( Qt::TopRightCorner );
      XmMenuHelpWidget( &bar );
      QVERIFY( bar.cornerWidget( Qt::TopRightCorner ) != pFirst );
      QCOMPARE( pFirst->parentWidget(), &bar );
   }
};

int runMenuHelpWidgetTest( int argc, char** argv )
{
   MenuHelpWidgetTest test;
   return QTest::qExec( &test, argc, argv );
}

#include "menu_help_widget_test.moc"
