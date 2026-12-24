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
// from Consed's Qt 6 GUI (gui/qt6/androidSwapchain_qt.cpp, the Android line 29.3.0.28), where it was the port's own code.  What
// named Consed there (the product's name, its folder, its settings, its file names) comes from
// UiSettings and AndroidConfig (androidConfig_qt.h) here; with Consed's values the names are the same.
// The notes below are the Consed port's, kept as its history ("Consed" in them: the program this was
// written for).
//
// androidSwapchain_qt.cpp -- Qt port only (29.3.0.25), requested by Forrest
// Cowcat: the black screen after switching apps (see androidSwapchain_qt.h).

#include "androidSwapchain_qt.h"

#include <QApplication>
#include <QWidget>
#include <QWindow>
#include <QEvent>
#include <QElapsedTimer>
#include <QTimer>
#include <QString>
#include <qpa/qwindowsysteminterface.h>

#include <atomic>
#include <cstdio>
#include "androidConfig_qt.h"
#include "../settings/UiSettings_qt.h"

namespace cowkit::originals {

namespace {

// Vulkan's VK_ERROR_NATIVE_WINDOW_IN_USE_KHR, as qrhivulkan.cpp prints it
const char* szInUse_qt = "Failed to create swapchain: -1000000001";

const qint64 nMinApartMs_qt = 300;    // between two tries
const qint64 nEpisodeEndMs_qt = 5000; // no warning for this long: a new episode
const int nMaxTries_qt = 5;           // in one episode

std::atomic<bool> s_bQueued_qt { false };   // a try is waiting in the event loop

QElapsedTimer s_lastTry_qt;     // (GUI thread only from here on)
QElapsedTimer s_lastWarning_qt;
int s_nTries_qt = 0;
bool s_bGaveUp_qt = false;


// one try: the swapchains of all shown top-level windows dropped, as when
// Android takes the surface away and gives it back
void dropSwapchains_qt()
{
   s_bQueued_qt = false;
   // a new episode: the last warning was long ago
   if ( s_lastWarning_qt.isValid() && s_lastWarning_qt.elapsed() > nEpisodeEndMs_qt ) {
      s_nTries_qt = 0;
      s_bGaveUp_qt = false;
   }
   s_lastWarning_qt.start();
   if ( s_bGaveUp_qt ) return;
   if ( s_lastTry_qt.isValid() && s_lastTry_qt.elapsed() < nMinApartMs_qt ) {
      // too soon after the last try: once more when it is time (a warning
      // printed meanwhile does not queue a second one)
      if ( !s_bQueued_qt.exchange( true ) )
         QTimer::singleShot( int( nMinApartMs_qt - s_lastTry_qt.elapsed() ) + 1, qApp, []() { dropSwapchains_qt(); } );
      return;
   }
   if ( s_nTries_qt >= nMaxTries_qt ) {
      s_bGaveUp_qt = true;
      fprintf( stderr, "swapchain: still failing after %d tries; switching to another app and back, "
                       "or closing %s, may help\n", s_nTries_qt, soAndroidProduct_qt().toUtf8().constData() );
      return;
   }
   ++s_nTries_qt;
   s_lastTry_qt.start();

   int nWindows = 0;
   const QList<QWindow*> aWindows = QGuiApplication::topLevelWindows();
   for( QWindow* pWindow : aWindows ) {
      if ( !pWindow->isVisible() || !pWindow->handle() ) continue;
      // Qt's own pair (qandroidplatformwindow.cpp, onSurfaceCreated: "New
      // Surface without a surfaceDestroyed"): the backing store deletes
      // this window's swapchain; the widget lets go of its native state and
      // takes it back
      QPlatformSurfaceEvent eventGone( QPlatformSurfaceEvent::SurfaceAboutToBeDestroyed );
      QCoreApplication::sendEvent( pWindow, &eventGone );
      QPlatformSurfaceEvent eventBack( QPlatformSurfaceEvent::SurfaceCreated );
      QCoreApplication::sendEvent( pWindow, &eventBack );
      QWindowSystemInterface::handleExposeEvent( pWindow, QRegion( QRect( QPoint( 0, 0 ), pWindow->size() ) ) );
      ++nWindows;
   }
   QWindowSystemInterface::flushWindowSystemEvents();
   // everything drawn again (into the new swapchains)
   for( QWidget* pWidget : QApplication::topLevelWidgets() )
      if ( pWidget->isVisible() ) pWidget->update();
   fprintf( stderr, "swapchain: Android refused the old one (window in use); try %d: "
                    "dropped the swapchains of %d windows\n", s_nTries_qt, nWindows );
}

}   // namespace


void androidSwapchainWarning_qt( const QString& soMessage )
{
   if ( !soMessage.startsWith( QLatin1String( szInUse_qt ) ) ) return;
   if ( !qApp ) return;
   // one try at a time, in the GUI thread, after the repaint that failed
   if ( s_bQueued_qt.exchange( true ) ) return;
   QMetaObject::invokeMethod( qApp, []() { dropSwapchains_qt(); }, Qt::QueuedConnection );
}

}   // namespace cowkit::originals
