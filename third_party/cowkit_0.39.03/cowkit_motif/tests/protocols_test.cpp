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
// protocols_test.cpp -- CowKit 0.16.4: XmAddWMProtocolCallback (the window manager's close)

#include <cowkit_motif/Xm/Protocols_qt.h>

#include <QCloseEvent>
#include <QObject>
#include <QPointer>
#include <QTest>
#include <QWidget>

using namespace cowkit::motif;

namespace {

struct Calls { int n = 0; Widget wid = nullptr; XtPointer closure = nullptr; XtPointer callData = reinterpret_cast<XtPointer>( 1 ); };
void cbClose( Widget wid, XtPointer closure, XtPointer callData )
{
   Calls* p = static_cast<Calls*>( closure );
   ++p->n; p->wid = wid; p->closure = closure; p->callData = callData;
}

}   // namespace

class ProtocolsTest : public QObject {
   Q_OBJECT
private slots:
   void staysOpen()
   {
      QWidget shell;
      Calls calls;
      XmAddWMProtocolCallback( &shell, cbClose, &calls );
      shell.show();
      QVERIFY( QTest::qWaitForWindowExposed( &shell ) );
      QCloseEvent close;   // as the window system's
      QCoreApplication::sendEvent( &shell, &close );
      QVERIFY( !close.isAccepted() );
      QCOMPARE( calls.n, 1 );
      QCOMPARE( calls.wid, &shell );
      QCOMPARE( calls.closure, &calls );
      QCOMPARE( calls.callData, nullptr );
      QVERIFY( shell.isVisible() );
      QVERIFY( !shell.close() );   // QWidget::close() is a close event too
      QCOMPARE( calls.n, 2 );
      QVERIFY( shell.isVisible() );
   }
   // only the shell's own close events; a child's are its own business
   void onlyTheShell()
   {
      QWidget shell;
      QWidget* pChild = new QWidget( &shell );
      Calls calls;
      XmAddWMProtocolCallback( &shell, cbClose, &calls );
      shell.show();
      QVERIFY( QTest::qWaitForWindowExposed( &shell ) );
      QVERIFY( pChild->close() );
      QCOMPARE( calls.n, 0 );
      QVERIFY( !pChild->isVisible() );
   }
   // the filter is the shell's: deleted with it
   void ownedByTheShell()
   {
      QWidget* pShell = new QWidget;
      Calls calls;
      XmAddWMProtocolCallback( pShell, cbClose, &calls );
      QList<QPointer<QObject>> filters;
      for ( QObject* p : pShell->children() ) filters << p;
      QCOMPARE( filters.size(), 1 );
      delete pShell;
      QVERIFY( filters[ 0 ].isNull() );
   }
};

int runProtocolsTest( int argc, char** argv )
{
   ProtocolsTest test;
   return QTest::qExec( &test, argc, argv );
}

#include "protocols_test.moc"
