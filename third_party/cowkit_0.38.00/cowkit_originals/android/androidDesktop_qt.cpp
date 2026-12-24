/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_originals: Forrest Cowcat's own Qt interface parts (Cowcat Blue, the Glass theme, the
 * performance display, the HDR switch), first written for his Qt port of Consed, where they
 * were the port's own code (Consed has nothing of them); no Consed code is used.
 * cowkit_originals needs Qt 6 (Widgets; the HDR window: Qt 6.7 or later).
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
// CowKit 0.37.41.00, requested by Forrest Cowcat (2026-12-23 14:13: the Android line's own parts join CowKit):
// from Consed's Qt 6 GUI (gui/qt6/androidDesktop_qt.cpp, the Android line 29.3.0.28), where it was the port's own code.  What
// named Consed there (the product's name, its folder, its settings, its file names) comes from
// UiSettings and AndroidConfig (androidConfig_qt.h) here; with Consed's values the names are the same.
// The notes below are the Consed port's, kept as its history ("Consed" in them: the program this was
// written for).
//
// androidDesktop_qt.cpp -- Qt port only (29.2.5.54), requested by Forrest
// Cowcat: the Android build's desktop (see androidDesktop_qt.h).
//
// How a window gets onto the desktop: when one of Consed's windows is
// first shown (QEvent::Show on a top-level QWidget), the filter waits for
// the show to finish (a queued call), then gives the window a
// QMdiSubWindow in the desktop's QMdiArea at the same size and place.
// From then on the window is a child widget inside its frame, so the
// filter turns what Consed does to the window into the same on the frame:
//   show() / hide() / close()   ShowToParent / HideToParent: the frame
//                               shown / hidden (close() hides a child)
//   raise()                     ZOrderChange: the frame to the front
//                               (keepRaisable(): so that raise() sends it)
//   resize() / adjustSize()     Resize not made by the frame's layout:
//                               the frame resized to fit it
//   move()                      Move not made by the frame's layout: the
//                               frame moved there (the window stays at
//                               its place inside the frame)
//   setWindowTitle()            the frame shows it (QMdiSubWindow)
//   delete / deleteLater        destroyed: the frame deleted
// The frame's close button calls the window's close(), so Consed's own
// close handling (its "dismiss" callbacks) runs as with a window
// manager's close.
// Everything is clamped to the desktop: a window never starts larger than
// the area or outside it.  (29.3.0.06) A window starts at the size Consed
// gave it (not the screen size Android gives a shown window), and every
// frame is fitted again when the area changes size.
// [patched] Qt port (29.3.0.09), requested by Forrest Cowcat: "whatever the
// screen cannot show, give the whole window scroll bars".  A frame smaller
// than its window (UI Size 200%, the phone's small screen) used to squeeze
// the window, and Consed's forms then drew their parts over each other.
// Now the frame holds a scroll area (WindowScrollQt) that holds the window:
// the window keeps Consed's size (never smaller), the frame still fits the
// desktop, and the scroll area's bars (right, bottom) show the rest.  A
// frame larger than the window (dragged larger, maximized): the window
// fills it, as before.  Because the window is no longer the frame's own
// widget, the desktop passes on what the frame did for it: the title, the
// close button (WindowScrollQt::closeEvent), raise() (keepRaisable).

#include "androidDesktop_qt.h"

#include <QApplication>
#include <QMainWindow>
#include <QMdiArea>
#include <QMdiSubWindow>
#include <QMenuBar>
#include <QMenu>
#include <QAction>
#include <QActionGroup>
#include <QPointer>
#include <QHash>
#include <QTimer>
#include <QEvent>
#include <QResizeEvent>
#include <QMoveEvent>
#include <QStyle>
#include <QScreen>
#include <QScrollArea>   // [patched] Qt port (29.3.0.08)
#include <QScrollBar>    // [patched] Qt port (29.3.0.09)
#include <QCloseEvent>   // [patched] Qt port (29.3.0.09)
#include "androidConfig_qt.h"
#include "../settings/UiSettings_qt.h"

namespace cowkit::originals {

namespace {

// [patched] Qt port (29.3.0.09): the scroll area between a frame and its
// window; the frame's close button closes the window (Consed's own close
// handling), the scroll area itself never closes
class WindowScrollQt : public QScrollArea {
public:
   QPointer<QWidget> pInner_;
   explicit WindowScrollQt( QWidget* pInner ) : pInner_( pInner ) {}
protected:
   void closeEvent( QCloseEvent* pEvent ) override {
      if ( pInner_ ) pInner_->close();   // hidden: the frame follows (HideToParent)
      pEvent->ignore();
   }
};

struct DesktopWindowQt {
   QPointer<QMdiSubWindow> pFrame;
   QSize sizeFrameExtra;     // the frame's size minus the window's
   QPoint posInFrame;        // where the frame's layout puts the window
   bool bMeasured = false;
   QPointer<QWidget> pAbove; // see keepRaisable()
   // [patched] Qt port (29.3.0.06): the frame's size as Consed (or the user,
   // dragging the frame's edge) wants it; shown clamped to the area, and
   // again whenever the area changes size (refitAll)
   QSize sizeWantedFrame;
   // [patched] Qt port (29.3.0.09): the scroll area in the frame, and the
   // window's size as Consed gave it (the least it is shown at)
   QPointer<WindowScrollQt> pScroll;
   QSize sizeContent;
};


class AndroidDesktopQt : public QObject {
public:
   QMainWindow* pDesktop_ = nullptr;
   QMdiArea* pArea_ = nullptr;
   QScrollArea* pScroll_ = nullptr;   // (29.3.0.08) holds the area: zoom (androidZoom_qt.h)
   QHash<QWidget*, DesktopWindowQt> windows_;
   QHash<QMdiSubWindow*, QWidget*> frames_;   // (29.3.0.06) frame -> its window
   QHash<QWidget*, QWidget*> viewports_;      // (29.3.0.09) scroll area's viewport -> its window
   bool bRefitQueued_ = false;
   int nOwnChange_ = 0;      // > 0 while the desktop itself changes a window

   bool eventFilter( QObject* pObject, QEvent* pEvent ) override;
   void adopt( QWidget* pWidget );
   void measure( QWidget* pWidget );
   void fitContent( QWidget* pWidget );   // (29.3.0.09)
   QPoint posScrolled( const DesktopWindowQt& info ) const;   // (29.3.0.09)
   void keepRaisable( DesktopWindowQt& info );
   QSize sizeArea() const;
   QSize sizeClamped( const QSize& size ) const;
   QSize sizeFrameFitted( const QSize& sizeWantedFrame ) const;   // (29.3.0.09)
   QPoint posClamped( const QPoint& pos, const QSize& size ) const;
   QPoint posNotOnTop( QPoint pos, const QSize& size, QMdiSubWindow* pSelf,
                       const QList<QMdiSubWindow*>* paOthers = nullptr ) const;
   void fillWindowsMenu( QMenu* pMenu );
   void refitAll();
};

AndroidDesktopQt* s_pDesktop_qt = nullptr;
const char* szPending_qt = "cowkitAndroidDesktopPending_qt";

// [patched] Qt port (29.3.0.13), requested by Forrest Cowcat: Consed "started
// over" after switching to another app about half the time: a crash
// (consed_android_exits_qt.txt: CRASH_NATIVE, SIGABRT "FORTIFY:
// pthread_mutex_lock called on a destroyed mutex"; 3 times, the same stack:
// QWidgetRepaintManager::sync -> QPlatformBackingStore::rhiFlush ->
// QRhi::beginFrame -> Vulkan AcquireNextImageKHR -> Android's
// Surface::dequeueBuffer).  When Consed leaves the front, Android destroys
// the window's surface; a repaint Qt still had queued then flushed into it
// (the 23:09 crash: 2 seconds after "inactive").  A race, hence "half the
// time".  Now every top-level window stops repainting as soon as Consed is
// no longer the active app (Qt's QWidgetRepaintManager::paintAndFlush()
// paints and flushes nothing while the top level's updates are disabled,
// and keeps what is dirty), and repaints when Consed is active again.  Only
// the windows this turned off are turned on again.
QList<QPointer<QWidget>> s_aPausedWindows_qt;

void pauseRepaints_qt( const bool bPause )
{
   if ( bPause ) {
      for( QWidget* pWidget : QApplication::topLevelWidgets() ) {
         if ( pWidget->updatesEnabled() ) {
            pWidget->setUpdatesEnabled( false );
            s_aPausedWindows_qt.append( pWidget );
         }
      }
   } else {
      const QList<QPointer<QWidget>> aPaused = s_aPausedWindows_qt;
      s_aPausedWindows_qt.clear();
      for( const QPointer<QWidget>& pWidget : aPaused )
         if ( pWidget ) pWidget->setUpdatesEnabled( true );   // (it repaints: update())
   }
}
// [patched] Qt port (29.3.0.06): the size Consed gave the window before it
// was shown (resize(), adjustSize()): Android makes every shown window as
// large as the screen, so the size the window has when it is put on the
// desktop is Android's, not Consed's
const char* szWantedSize_qt = "cowkitAndroidDesktopWantedSize_qt";


// the room for the windows: the area's.  [patched] Qt port (29.3.0.06),
// requested by Forrest Cowcat: no longer the larger of the area and the
// screen less the menu bar (29.2.5.54): on the phone the screen's size can
// be the other way round (portrait) or count the bars, which made frames
// taller or wider than the area.  The desktop gets its full size a little
// after it is shown; when the area changes size (that, turning the phone,
// DeX's window) every frame is fitted again from the size it wants
// (refitAll).
QSize AndroidDesktopQt :: sizeArea() const
{
   return pArea_->viewport()->size();
}


// [patched] Qt port (29.3.0.06): every frame at the size it wants, as far
// as the area has room (not the maximized / minimized ones: the area does
// those)
void AndroidDesktopQt :: refitAll()
{
   bRefitQueued_ = false;
   ++nOwnChange_;
   // in the order the frames were made: a frame that now sits exactly on
   // an earlier one (both clamped into a small area) cascades from it
   QList<QMdiSubWindow*> aPlaced;
   const QList<QMdiSubWindow*> aFrames = pArea_->subWindowList( QMdiArea::CreationOrder );
   for( QMdiSubWindow* pFrame : aFrames ) {
      auto itFrame = frames_.find( pFrame );
      if ( itFrame == frames_.end() ) continue;
      auto it = windows_.find( itFrame.value() );
      if ( it == windows_.end() ) continue;
      if ( pFrame->isHidden() || pFrame->isMaximized() || pFrame->isMinimized() ) continue;
      if ( it->sizeWantedFrame.isValid() ) {
         const QSize sizeFrame = sizeFrameFitted( it->sizeWantedFrame );   // (29.3.0.09: was sizeClamped)
         if ( pFrame->size() != sizeFrame ) pFrame->resize( sizeFrame );
      }
      const QPoint pos = posNotOnTop( posClamped( pFrame->pos(), pFrame->size() ), pFrame->size(),
                                      pFrame, &aPlaced );
      if ( pos != pFrame->pos() ) pFrame->move( pos );
      aPlaced.append( pFrame );
   }
   --nOwnChange_;
}


QSize AndroidDesktopQt :: sizeClamped( const QSize& size ) const
{
   const QSize sizeArea = this->sizeArea();
   return QSize( qMax( 120, qMin( size.width(), sizeArea.width() ) ),
                 qMax( 80, qMin( size.height(), sizeArea.height() ) ) );
}


// [patched] Qt port (29.3.0.09): the frame's size for the size it wants:
// too tall for the area, it gets a vertical scroll bar, so it is made wider
// by the bar (where the area has room) and needs no horizontal one; the
// same the other way round
QSize AndroidDesktopQt :: sizeFrameFitted( const QSize& sizeWantedFrame ) const
{
   const QSize sizeArea = this->sizeArea();
   const int nBar = pArea_->style()->pixelMetric( QStyle::PM_ScrollBarExtent, nullptr, pArea_ );
   QSize size = sizeWantedFrame;
   const bool bTooTall = size.height() > sizeArea.height();
   const bool bTooWide = size.width() > sizeArea.width();
   if ( bTooTall && !bTooWide ) size.rwidth() += nBar;
   if ( bTooWide && !bTooTall ) size.rheight() += nBar;
   return sizeClamped( size );
}


QPoint AndroidDesktopQt :: posClamped( const QPoint& pos, const QSize& size ) const
{
   const QSize sizeArea = this->sizeArea();
   const int nX = qMax( 0, qMin( pos.x(), sizeArea.width() - size.width() ) );
   const int nY = qMax( 0, qMin( pos.y(), sizeArea.height() - size.height() ) );
   return QPoint( nX, nY );
}


// a new window that would sit exactly on another one (most of Consed's
// windows start at 0,0 here: Android gave them no place) goes down and to
// the right of it, by a title bar, as a window manager's cascade
// (29.3.0.06: paOthers, the frames to keep clear of; all others if none)
QPoint AndroidDesktopQt :: posNotOnTop( QPoint pos, const QSize& size, QMdiSubWindow* pSelf,
                                        const QList<QMdiSubWindow*>* paOthers ) const
{
   const int nStep = qMax( 20, pSelf->style()->pixelMetric( QStyle::PM_TitleBarHeight, nullptr, pSelf ) );
   const QList<QMdiSubWindow*> aFrames = paOthers ? *paOthers : pArea_->subWindowList();
   for( int nTry = 0; nTry < 30; ++nTry ) {
      const QPoint posTry = posClamped( pos + QPoint( nStep * nTry, nStep * nTry ), size );
      bool bOnTop = false;
      for( QMdiSubWindow* pOther : aFrames ) {
         if ( pOther == pSelf || pOther->isHidden() ) continue;
         if ( qAbs( pOther->x() - posTry.x() ) < 8 && qAbs( pOther->y() - posTry.y() ) < 8 ) { bOnTop = true; break; }
      }
      if ( !bOnTop ) return posTry;
   }
   return posClamped( pos, size );
}


// the frame's own size around the window and the window's place in it,
// once the frame's layout has placed it.  (29.3.0.09) Around the scroll
// area, which has no border: at the window's size it shows no bars.
void AndroidDesktopQt :: measure( QWidget* pWidget )
{
   auto it = windows_.find( pWidget );
   if ( it == windows_.end() || !it->pFrame ) return;
   it->sizeFrameExtra = it->pFrame->size() -
      ( it->pScroll ? it->pScroll->size() : pWidget->size() );
   it->posInFrame = pWidget->pos();
   it->bMeasured = true;
}


// [patched] Qt port (29.3.0.09): the window in its scroll area: Consed's
// size, larger where the scroll area is larger (it fills it); bars where
// the window is larger than the scroll area
void AndroidDesktopQt :: fitContent( QWidget* pWidget )
{
   auto it = windows_.find( pWidget );
   if ( it == windows_.end() || !it->pScroll || !it->sizeContent.isValid() ) return;
   WindowScrollQt* pScroll = it->pScroll;
   const QSize sizeMax = pScroll->maximumViewportSize();   // without bars
   const int nBar = pScroll->style()->pixelMetric( QStyle::PM_ScrollBarExtent, nullptr, pScroll );
   const QSize sizeContent = it->sizeContent;
   bool bBarH = sizeContent.width() > sizeMax.width();
   bool bBarV = sizeContent.height() > sizeMax.height();
   if ( bBarH && !bBarV ) bBarV = sizeContent.height() > sizeMax.height() - nBar;
   if ( bBarV && !bBarH ) bBarH = sizeContent.width() > sizeMax.width() - nBar;
   const QSize sizeView( sizeMax.width() - ( bBarV ? nBar : 0 ),
                         sizeMax.height() - ( bBarH ? nBar : 0 ) );
   const QSize sizeNow = sizeContent.expandedTo( sizeView );
   if ( pWidget->size() != sizeNow ) {
      ++nOwnChange_;
      pWidget->resize( sizeNow );
      --nOwnChange_;
   }
}


// [patched] Qt port (29.3.0.09): where the scroll area keeps the window
// (scrolled by its bars)
QPoint AndroidDesktopQt :: posScrolled( const DesktopWindowQt& info ) const
{
   if ( !info.pScroll ) return info.posInFrame;
   return QPoint( -info.pScroll->horizontalScrollBar()->value(),
                  -info.pScroll->verticalScrollBar()->value() );
}


// QWidget::raise() on a child that is already its parent's last child does
// nothing, not even the ZOrderChange event the filter turns into "frame to
// the front".  So a hidden, empty widget stays above the window in its
// frame: raise() then always moves the window, and sends the event.
void AndroidDesktopQt :: keepRaisable( DesktopWindowQt& info )
{
   if ( !info.pFrame ) return;
   if ( !info.pAbove ) {
      // [patched] Qt port (29.3.0.09): beside the window, in the scroll
      // area's viewport (was the frame)
      QWidget* pParent = info.pScroll ? info.pScroll->viewport() : info.pFrame.data();
      info.pAbove = new QWidget( pParent );
      info.pAbove->setObjectName( QStringLiteral( "cowkitAndroidDesktopRaise_qt" ) );
      info.pAbove->resize( 0, 0 );
      info.pAbove->hide();
   }
   ++nOwnChange_;
   info.pAbove->raise();
   --nOwnChange_;
}


void AndroidDesktopQt :: adopt( QWidget* pWidget )
{
   pWidget->setProperty( szPending_qt, QVariant() );
   if ( windows_.contains( pWidget ) || !pWidget->isWindow() || pWidget->isHidden() )
      return;

   // [patched] Qt port (29.3.0.06), requested by Forrest Cowcat: Consed's
   // size for the window (szWantedSize_qt), not the screen-sized one Android
   // gave it when it was shown (29.2.5.54 used that: every window as wide as
   // the screen's long side and as tall as the area); else its size hint
   QSize sizeWanted = pWidget->property( szWantedSize_qt ).toSize();
   if ( !sizeWanted.isValid() || sizeWanted.isEmpty() ) sizeWanted = pWidget->sizeHint();
   if ( !sizeWanted.isValid() || sizeWanted.isEmpty() ) sizeWanted = pWidget->size();
   sizeWanted = sizeWanted.expandedTo( pWidget->minimumSize() );
   const QPoint posWanted = pWidget->pos();

   ++nOwnChange_;
   QMdiSubWindow* pFrame = new QMdiSubWindow();
   pFrame->setObjectName( QStringLiteral( "cowkitAndroidDesktopFrame_qt" ) );
   pFrame->setAttribute( Qt::WA_DeleteOnClose, false );
   // [patched] Qt port (29.3.0.09), requested by Forrest Cowcat: the window
   // in a scroll area in the frame (was the frame's own widget): bars when
   // the frame is smaller than the window
   WindowScrollQt* pScroll = new WindowScrollQt( pWidget );
   pScroll->setObjectName( QStringLiteral( "cowkitAndroidDesktopWindowScroll_qt" ) );
   pScroll->setFrameShape( QFrame::NoFrame );
   pScroll->setWidgetResizable( false );   // fitContent() sizes the window
   pScroll->setHorizontalScrollBarPolicy( Qt::ScrollBarAsNeeded );
   pScroll->setVerticalScrollBarPolicy( Qt::ScrollBarAsNeeded );
   pScroll->setWidget( pWidget );       // the window becomes a child (hidden)
   pWidget->resize( sizeWanted );
   pFrame->setWidget( pScroll );
   pFrame->setWindowTitle( pWidget->windowTitle() );
   pFrame->setWindowIcon( pWidget->windowIcon() );
   pArea_->addSubWindow( pFrame );
   DesktopWindowQt infoNew;
   infoNew.pFrame = pFrame;
   infoNew.pScroll = pScroll;
   infoNew.sizeContent = sizeWanted;
   windows_.insert( pWidget, infoNew );
   viewports_.insert( pScroll->viewport(), pWidget );
   pWidget->show();
   pFrame->show();

   // the frame's extra size, from a first layout at the wanted size
   pFrame->resize( sizeWanted );
   QCoreApplication::sendPostedEvents( pFrame, QEvent::LayoutRequest );
   measure( pWidget );
   DesktopWindowQt& info = windows_[ pWidget ];
   info.sizeWantedFrame = sizeWanted + info.sizeFrameExtra;
   const QSize sizeFrame = sizeFrameFitted( info.sizeWantedFrame );   // (29.3.0.09: was sizeClamped)
   pFrame->resize( sizeFrame );
   pFrame->move( posNotOnTop( posClamped( posWanted, sizeFrame ), sizeFrame, pFrame ) );
   QCoreApplication::sendPostedEvents( pFrame, QEvent::LayoutRequest );
   measure( pWidget );
   pArea_->setActiveSubWindow( pFrame );
   --nOwnChange_;
   fitContent( pWidget );
   keepRaisable( windows_[ pWidget ] );
   frames_.insert( pFrame, pWidget );

   QWidget* pViewport = pScroll->viewport();
   QObject::connect( pWidget, &QObject::destroyed, this, [this, pWidget, pViewport]() {
      viewports_.remove( pViewport );
      auto it = windows_.find( pWidget );
      if ( it == windows_.end() ) return;
      QPointer<QMdiSubWindow> pGone = it->pFrame;
      windows_.erase( it );
      if ( pGone ) {
         frames_.remove( pGone );
         pGone->deleteLater();
      }
   } );
   QObject::connect( pFrame, &QObject::destroyed, this, [this, pFrame]() {
      frames_.remove( pFrame );
   } );
}


bool AndroidDesktopQt :: eventFilter( QObject* pObject, QEvent* pEvent )
{
   if ( !pObject->isWidgetType() ) return false;
   QWidget* pWidget = static_cast<QWidget*>( pObject );
   const QEvent::Type type = pEvent->type();

   // [patched] Qt port (29.3.0.06): the area changed size (its full size
   // after the start, the phone turned, DeX's window): every frame fitted
   // again, once the resizing is over
   if ( type == QEvent::Resize && pArea_ && pObject == pArea_->viewport() ) {
      if ( !bRefitQueued_ ) {
         bRefitQueued_ = true;
         QMetaObject::invokeMethod( this, [this]() { refitAll(); }, Qt::QueuedConnection );
      }
      return false;
   }
   // [patched] Qt port (29.3.0.06): a frame resized by the user (its edge
   // dragged), Tile or Cascade: that is the size it wants from now on
   if ( type == QEvent::Resize && nOwnChange_ == 0 ) {
      // CowKit 0.37.45.00, requested by Forrest Cowcat: asked first (was a static_cast of any widget, only looked up; found by the
      // YOURS tests with -fsanitize=undefined)
      QMdiSubWindow* pResized = qobject_cast<QMdiSubWindow*>( pWidget );
      auto itFrame = pResized ? frames_.find( pResized ) : frames_.end();
      if ( itFrame != frames_.end() ) {
         QMdiSubWindow* pFrame = itFrame.key();
         auto itWindow = windows_.find( itFrame.value() );
         if ( itWindow != windows_.end() && itWindow->bMeasured &&
              !pFrame->isMaximized() && !pFrame->isMinimized() )
            itWindow->sizeWantedFrame = static_cast<QResizeEvent*>( pEvent )->size();
         return false;
      }
   }

   // [patched] Qt port (29.3.0.09): a window's scroll area changed size (its
   // frame resized, a bar shown or hidden): the window fitted into it
   if ( type == QEvent::Resize ) {
      auto itView = viewports_.find( pWidget );
      if ( itView != viewports_.end() ) {
         fitContent( itView.value() );
         return false;
      }
   }

   auto it = windows_.find( pWidget );
   if ( it == windows_.end() ) {
      // [patched] Qt port (29.3.0.06): the size Consed gives a window before
      // it is shown (not the platform's: those are spontaneous)
      if ( type == QEvent::Resize && !pEvent->spontaneous() && pWidget->isWindow() &&
           !pWidget->isVisible() )
         pWidget->setProperty( szWantedSize_qt, static_cast<QResizeEvent*>( pEvent )->size() );
      // a window shown for the first time: onto the desktop once the show
      // has finished
      if ( type == QEvent::Show && !pWidget->property( szPending_qt ).toBool() &&
           bAndroidDesktopCandidate_qt( pWidget ) ) {
         pWidget->setProperty( szPending_qt, true );
         QPointer<QWidget> pLater( pWidget );
         QMetaObject::invokeMethod( this, [this, pLater]() {
            if ( pLater ) adopt( pLater );
         }, Qt::QueuedConnection );
      }
      return false;
   }

   QMdiSubWindow* pFrame = it->pFrame;
   if ( !pFrame || nOwnChange_ > 0 ) return false;

   switch( type ) {
   // [patched] Qt port (29.3.0.09): the frame no longer sees the window's
   // title and icon itself (the scroll area is its widget)
   case QEvent::WindowTitleChange:
      pFrame->setWindowTitle( pWidget->windowTitle() );
      break;
   case QEvent::WindowIconChange:
      pFrame->setWindowIcon( pWidget->windowIcon() );
      break;
   case QEvent::ShowToParent:
      pFrame->show();
      pArea_->setActiveSubWindow( pFrame );
      break;
   case QEvent::HideToParent:
      if ( !pFrame->isHidden() ) {
         ++nOwnChange_;
         pFrame->hide();
         --nOwnChange_;
      }
      break;
   case QEvent::ZOrderChange:
      if ( !pFrame->isHidden() ) {
         pFrame->raise();
         pArea_->setActiveSubWindow( pFrame );
      }
      keepRaisable( *it );
      break;
   case QEvent::Resize: {
      if ( !it->bMeasured ) break;
      // [patched] Qt port (29.3.0.09): every resize the desktop does not do
      // itself (fitContent) is Consed's: its new size for the window
      const QSize size = static_cast<QResizeEvent*>( pEvent )->size();
      it->sizeContent = size;
      ++nOwnChange_;
      it->sizeWantedFrame = size + it->sizeFrameExtra;   // (29.3.0.06)
      const QSize sizeFrame = sizeFrameFitted( it->sizeWantedFrame );   // (29.3.0.09: was sizeClamped)
      pFrame->resize( sizeFrame );
      pFrame->move( posClamped( pFrame->pos(), sizeFrame ) );
      QCoreApplication::sendPostedEvents( pFrame, QEvent::LayoutRequest );
      --nOwnChange_;
      fitContent( pWidget );
      break;
   }
   case QEvent::Move: {
      if ( !it->bMeasured ) break;
      const QPoint pos = static_cast<QMoveEvent*>( pEvent )->pos();
      // [patched] Qt port (29.3.0.09): the scroll area moves the window when
      // its bars move; those are not Consed's
      const QPoint posKept = posScrolled( *it );
      if ( pos != posKept ) {
         // Consed moved the window: the frame goes there, the window back
         // to its place in the frame
         ++nOwnChange_;
         pWidget->move( posKept );
         pFrame->move( posClamped( pos, pFrame->size() ) );
         --nOwnChange_;
      }
      break;
   }
   default:
      break;
   }
   return false;
}


void AndroidDesktopQt :: fillWindowsMenu( QMenu* pMenu )
{
   pMenu->clear();
   pMenu->addAction( QStringLiteral( "Tile" ), pArea_, &QMdiArea::tileSubWindows );
   pMenu->addAction( QStringLiteral( "Cascade" ), pArea_, &QMdiArea::cascadeSubWindows );
   pMenu->addAction( QStringLiteral( "Next Window" ), pArea_, &QMdiArea::activateNextSubWindow );
   pMenu->addSeparator();
   QActionGroup* pGroup = new QActionGroup( pMenu );
   const QList<QMdiSubWindow*> aFrames = pArea_->subWindowList( QMdiArea::StackingOrder );
   for( QMdiSubWindow* pFrame : aFrames ) {
      if ( pFrame->isHidden() ) continue;
      QString soTitle = pFrame->windowTitle();
      if ( soTitle.isEmpty() ) soTitle = QStringLiteral( "(untitled)" );
      QAction* pAction = pMenu->addAction( soTitle );
      pAction->setCheckable( true );
      pAction->setActionGroup( pGroup );
      pAction->setChecked( pFrame == pArea_->activeSubWindow() );
      QPointer<QMdiSubWindow> pTarget( pFrame );
      QObject::connect( pAction, &QAction::triggered, pArea_, [this, pTarget]() {
         if ( !pTarget ) return;
         if ( pTarget->isMinimized() ) pTarget->showNormal();
         pTarget->raise();
         pArea_->setActiveSubWindow( pTarget );
      } );
   }
}

}   // namespace


bool bAndroidDesktopCandidate_qt( QWidget* pWidget )
{
   if ( !pWidget || !pWidget->isWindow() ) return false;
   if ( s_pDesktop_qt && pWidget == s_pDesktop_qt->pDesktop_ ) return false;
   if ( qobject_cast<QMdiSubWindow*>( pWidget ) ) return false;
   switch( pWidget->windowType() ) {
   case Qt::Window:
   case Qt::Dialog:
   case Qt::Tool:
      break;
   default:          // menus, tool tips, the splash, sub-windows ...
      return false;
   }
   if ( pWidget->windowFlags().testFlag( Qt::FramelessWindowHint ) ) return false;   // (also the touchpad's pointer, 29.3.0.05)
   if ( pWidget->testAttribute( Qt::WA_TranslucentBackground ) ) return false;
   if ( pWidget->windowModality() != Qt::NonModal ) return false;   // modal: above the desktop
   return true;
}


QMainWindow* pAndroidDesktop_qt()
{
   return s_pDesktop_qt ? s_pDesktop_qt->pDesktop_ : nullptr;
}


QScrollArea* pAndroidDesktopScroll_qt()
{
   return s_pDesktop_qt ? s_pDesktop_qt->pScroll_ : nullptr;
}


QMdiArea* pAndroidDesktopArea_qt()
{
   return s_pDesktop_qt ? s_pDesktop_qt->pArea_ : nullptr;
}


void androidDesktopStart_qt()
{
   if ( s_pDesktop_qt ) return;
   s_pDesktop_qt = new AndroidDesktopQt();
   AndroidDesktopQt* pD = s_pDesktop_qt;

   pD->pDesktop_ = new QMainWindow();
   pD->pDesktop_->setObjectName( QStringLiteral( "cowkitAndroidDesktop_qt" ) );
   pD->pDesktop_->setWindowTitle( soAndroidProduct_qt() );
   // [patched] Qt port (29.3.0.08), requested by Forrest Cowcat: the area in
   // a scroll area, which is the desktop's central widget: at 100% zoom it
   // fills it (widgetResizable); zoomed in, the area keeps its size and the
   // scroll area's bars (right, bottom) and the joystick move the view
   // (androidZoom_qt.h)
   pD->pScroll_ = new QScrollArea( pD->pDesktop_ );
   pD->pScroll_->setObjectName( QStringLiteral( "cowkitAndroidDesktopScroll_qt" ) );
   pD->pScroll_->setFrameShape( QFrame::NoFrame );
   pD->pScroll_->setWidgetResizable( true );
   pD->pScroll_->setHorizontalScrollBarPolicy( Qt::ScrollBarAsNeeded );
   pD->pScroll_->setVerticalScrollBarPolicy( Qt::ScrollBarAsNeeded );
   pD->pArea_ = new QMdiArea();
   pD->pArea_->setObjectName( QStringLiteral( "cowkitAndroidDesktopArea_qt" ) );
   pD->pArea_->setHorizontalScrollBarPolicy( Qt::ScrollBarAsNeeded );
   pD->pArea_->setVerticalScrollBarPolicy( Qt::ScrollBarAsNeeded );
   pD->pArea_->setBackground( QColor( 0x20, 0x24, 0x2a ) );
   pD->pScroll_->setWidget( pD->pArea_ );
   pD->pDesktop_->setCentralWidget( pD->pScroll_ );

   QMenu* pWindows = pD->pDesktop_->menuBar()->addMenu( QStringLiteral( "Windows" ) );
   QObject::connect( pWindows, &QMenu::aboutToShow, pWindows, [pD, pWindows]() {
      pD->fillWindowsMenu( pWindows );
   } );

   qApp->installEventFilter( pD );
   // [patched] Qt port (29.3.0.13), requested by Forrest Cowcat: no repaint
   // while Consed is not the active app (see pauseRepaints_qt above)
   QObject::connect( qApp, &QGuiApplication::applicationStateChanged, pD,
                     []( Qt::ApplicationState state ) {
      pauseRepaints_qt( state != Qt::ApplicationActive );
   } );
   pD->pDesktop_->showMaximized();
}

}   // namespace cowkit::originals
