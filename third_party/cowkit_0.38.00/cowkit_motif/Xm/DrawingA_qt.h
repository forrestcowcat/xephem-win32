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
// CowKit 0.16.3: moved from the Consed Qt port (29.2.5.63, drawingArea_qt.h), where it was
// the port's own code (Consed's original code has nothing of it).  The comments still tell
// of Consed, where it was first used.
// drawingArea_qt.h -- Qt port only (29).  What an XmDrawingArea is in the
// original: a window the original code draws into with Xlib (XDrawLine,
// XDrawString, XClearArea ...) and that calls the original expose, resize
// and input callbacks.  As in 26 (class XmDrawingAreaQt, v437-v482), the
// window keeps what was drawn in a pixmap, as an X server with backing
// store does: the [patched] drawing code paints into pixmap_ with a
// QPainter and calls damaged(); paintEvent() shows the pixmap.
// The callbacks are the original functions, called with the original
// arguments (Widget, XtPointer client data, XmDrawingAreaCallbackStruct* /
// XEvent* with Xlib's fields).
// (In Consed, from 29.2.5.00, a GPU child shows pixmap_ when it can; that part stays in
// Consed.  CowKit 0.16.3: here pixmap_ is always shown by paintEvent().)
#ifndef COWKIT_MOTIF_XM_DRAWINGA_QT_H
#define COWKIT_MOTIF_XM_DRAWINGA_QT_H

#include <QWidget>
#include <QPixmap>
#include <QColor>
#include <functional>
#include <cowkit_motif/Xt/xtTypes_qt.h>

QT_FORWARD_DECLARE_CLASS(QPaintEvent)
QT_FORWARD_DECLARE_CLASS(QShowEvent)
QT_FORWARD_DECLARE_CLASS(QResizeEvent)
QT_FORWARD_DECLARE_CLASS(QMouseEvent)
QT_FORWARD_DECLARE_CLASS(QWheelEvent)
QT_FORWARD_DECLARE_CLASS(QEvent)
QT_FORWARD_DECLARE_CLASS(QKeyEvent)


namespace cowkit::motif {

class XmDrawingArea : public QWidget {
public:
   explicit XmDrawingArea( QWidget* pParent = nullptr );

   QPixmap pixmap_;          // what X would have in the window
   QColor  colorBackground_; // XmNbackground: XClearArea() fills with it

   // XmNexposeCallback, XmNresizeCallback, XmNinputCallback
   std::function<void()> fnExposeCallback_;
   std::function<void()> fnResizeCallback_;
   std::function<void( XmDrawingAreaCallbackStruct* )> fnInputCallback_;
   // XtAddEventHandler: PointerMotionMask, ButtonPressMask,
   // ButtonReleaseMask, Button1MotionMask, Button2MotionMask,
   // LeaveWindowMask
   std::function<void( XEvent* )> fnPointerMotionHandler_;
   std::function<void( XEvent* )> fnButtonPressHandler_;
   std::function<void( XEvent* )> fnButtonReleaseHandler_;
   std::function<void( XEvent* )> fnButton1MotionHandler_;
   std::function<void( XEvent* )> fnButton2MotionHandler_;
   std::function<void( XEvent* )> fnLeaveHandler_;
   // KeyPressMask (29.0.0.6); with no handler, key presses go to the input
   // callback, as Motif's XmDrawingArea does.  The event's keycode is the
   // X keysym of the key (see xtTypes_qt.h)
   std::function<void( XEvent* )> fnKeyPressHandler_;

   // XmNwidth / XmNheight asked for by the original
   QSize sizePreferred_;
   QSize sizeHint() const override;

   // after painting into pixmap_: show that part
   void damaged( const QRect& rect );
   // XClearArea( ..., exposures = True ): X then sends an Expose event,
   // which reaches the expose callback through the event queue
   void exposeLater();

   // (29.0.0.15) the "consed*NAME.background: COLOR" lines that
   // GuiApp::changeDefaultToLightBackground puts into X's resource database
   // (XrmPutLineResource): a drawing area named NAME takes that background
   // when it is first shown, as X gives a widget its resources when it is
   // made
   static void putBackgroundResource( const char* szName, const char* szColor );

protected:
   void showEvent( QShowEvent* pEvent ) override;
   void paintEvent( QPaintEvent* pEvent ) override;
   void resizeEvent( QResizeEvent* pEvent ) override;
   void mousePressEvent( QMouseEvent* pEvent ) override;
   void mouseReleaseEvent( QMouseEvent* pEvent ) override;
   void mouseMoveEvent( QMouseEvent* pEvent ) override;
   void wheelEvent( QWheelEvent* pEvent ) override;
   void leaveEvent( QEvent* pEvent ) override;
   void keyPressEvent( QKeyEvent* pEvent ) override;

private:
   bool bExposePending_;
   bool bResizePending_;
   void sendButtonEvent( QMouseEvent* pEvent, int nType );
private:
   bool bBackgroundResourceLookedUp_ = false;
};

}   // namespace cowkit::motif

#endif
