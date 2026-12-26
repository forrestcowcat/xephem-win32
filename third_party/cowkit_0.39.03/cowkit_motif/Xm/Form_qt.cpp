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
// CowKit 0.16.3: moved from the Consed Qt port (29.2.5.63, form_qt.cpp), where it was
// the port's own code (Consed's original code has nothing of it).  The comments still tell
// of Consed, where it was first used.
// form_qt.cpp -- Qt port only (29).  See form_qt.h.
#include <cowkit_motif/Xm/Form_qt.h>
#include <QResizeEvent>
#include <QChildEvent>
#include <QTimer>
#include <QVariant>
#include <QLayout>

namespace cowkit::motif {


XmForm :: XmForm( QWidget* pParent )
   : QWidget( pParent ),
     nFractionBase_( 100 )   // Motif's default XmNfractionBase
{
}


void XmForm :: setXmFractionBase( const int n )
{
   nFractionBase_ = n;
   updateGeometry();
   layoutChildren();
}


void XmForm :: setXmTopPosition( QWidget* pChild, const int n )
{
   pChild->setProperty( "xmTopPosition", n );
   updateGeometry();
   layoutChildren();
}


void XmForm :: setXmBottomPosition( QWidget* pChild, const int n )
{
   pChild->setProperty( "xmBottomPosition", n );
   updateGeometry();
   layoutChildren();
}


int XmForm :: nXmTopPosition( QWidget* pChild ) const
{
   return pChild->property( "xmTopPosition" ).toInt();
}


int XmForm :: nXmBottomPosition( QWidget* pChild ) const
{
   return pChild->property( "xmBottomPosition" ).toInt();
}


void XmForm :: layoutChildren()
{
   const int nFraction = nFractionBase_ > 0 ? nFractionBase_ : 1;
   for( QObject* pObject : children() ) {
      QWidget* pChild = qobject_cast<QWidget*>( pObject );
      if ( !pChild || pChild->isWindow() ) continue;
      // hidden by the program (unmanaged); a child not shown yet still counts
      if ( pChild->isHidden() && pChild->testAttribute( Qt::WA_WState_ExplicitShowHide ) ) continue;
      const QVariant top = pChild->property( "xmTopPosition" );
      const QVariant bottom = pChild->property( "xmBottomPosition" );
      if ( !top.isValid() || !bottom.isValid() ) continue;
      // Motif: the edge is at position * height / fractionBase
      const int nTop = top.toInt() * height() / nFraction;
      const int nBottom = bottom.toInt() * height() / nFraction;
      pChild->setGeometry( 0, nTop, width(), qMax( 1, nBottom - nTop ) );
   }
}


QSize XmForm :: minimumSizeHint() const
{
   if ( layout() ) return QWidget::minimumSizeHint();   // the scrolled window
   const int nFraction = nFractionBase_ > 0 ? nFractionBase_ : 1;
   int nWidth = 0;
   int nHeight = 0;
   for( QObject* pObject : children() ) {
      QWidget* pChild = qobject_cast<QWidget*>( pObject );
      if ( !pChild || pChild->isWindow() ) continue;
      if ( pChild->isHidden() && pChild->testAttribute( Qt::WA_WState_ExplicitShowHide ) ) continue;
      const QVariant top = pChild->property( "xmTopPosition" );
      const QVariant bottom = pChild->property( "xmBottomPosition" );
      if ( !top.isValid() || !bottom.isValid() ) continue;
      const int nPositions = bottom.toInt() - top.toInt();
      if ( nPositions <= 0 ) continue;
      const QSize sizeChild = pChild->minimumSizeHint();
      nWidth = qMax( nWidth, sizeChild.width() );
      // the form's height that gives this child its minimum height
      nHeight = qMax( nHeight, ( sizeChild.height() * nFraction + nPositions - 1 ) / nPositions );
   }
   return QSize( nWidth, nHeight );
}


QSize XmForm :: sizeHint() const
{
   if ( layout() ) return QWidget::sizeHint();
   return minimumSizeHint();
}


void XmForm :: updateWindowLayout()
{
   for( QWidget* pWidget = this; pWidget && !pWidget->isWindow(); pWidget = pWidget->parentWidget() )
      pWidget->updateGeometry();
   for( QWidget* pWidget = this; pWidget; pWidget = pWidget->parentWidget() ) {
      if ( pWidget->layout() ) pWidget->layout()->invalidate();
      if ( pWidget->isWindow() ) break;
   }
   if ( window()->layout() ) window()->layout()->activate();
}


void XmForm :: resizeEvent( QResizeEvent* pEvent )
{
   QWidget::resizeEvent( pEvent );
   layoutChildren();
}


void XmForm :: childEvent( QChildEvent* pEvent )
{
   QWidget::childEvent( pEvent );
   // a child added (managed) or removed: place them again once it is done
   if ( pEvent->type() == QEvent::ChildAdded && pEvent->child()->isWidgetType() )
      pEvent->child()->installEventFilter( this );
   if ( pEvent->type() == QEvent::ChildAdded || pEvent->type() == QEvent::ChildRemoved )
      QTimer::singleShot( 0, this, [this]() { updateGeometry(); layoutChildren(); } );
}


bool XmForm :: eventFilter( QObject* pWatched, QEvent* pEvent )
{
   if ( pWatched->parent() == this &&
        ( pEvent->type() == QEvent::HideToParent || pEvent->type() == QEvent::ShowToParent ) ) {
      updateGeometry();
      layoutChildren();
   }
   return QWidget::eventFilter( pWatched, pEvent );
}

}   // namespace cowkit::motif
