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
// CowKit 0.16.3: moved from the Consed Qt port (29.2.5.63, xtTypes_qt.h), where it was
// the port's own code (Consed's original code has nothing of it).  The comments still tell
// of Consed, where it was first used.
#ifndef COWKIT_MOTIF_XT_XTTYPES_QT_H
#define COWKIT_MOTIF_XT_XTTYPES_QT_H
// xtTypes_qt.h -- Qt port only (29).  Type names only (and the reason codes
// the Motif callback structs carry), so the original headers and function
// signatures that mention Motif / X types compile word for word.  Never a
// function, a macro or any behaviour: every Xt / Xm / Xlib call is
// rewritten directly in Qt in the [patched] parts.

#include <stdint.h>
#include <QtGlobal>
QT_FORWARD_DECLARE_CLASS(QWidget)

// CowKit 0.16.3: in namespace cowkit::motif.  The event types and masks are enums here; X11's
// own <X11/X.h> makes them macros (KeyPress, Button1 ...), so a file must not include both.
namespace cowkit::motif {

typedef QWidget* Widget;
typedef void* XtPointer;
typedef char* String;
typedef void (*XtCallbackProc)( Widget, XtPointer, XtPointer );

typedef uintptr_t XtInputId;   // Xt: unsigned long; pointer-sized here (the port keeps a QSocketNotifier* in it)
typedef uintptr_t XtIntervalId;   // Xt: unsigned long; pointer-sized here (the port keeps a QTimer* in it)
typedef unsigned long Pixel;
typedef char Boolean;
typedef unsigned int Cardinal;
typedef unsigned short Dimension;
typedef short Position;
typedef uintptr_t Window;   // X: unsigned long; pointer-sized here, since the port stores the QWidget* (Windows: long is 32 bits)
typedef unsigned long Colormap;
typedef struct _XmStringRec* XmString;
typedef struct { short x, y; } XPoint;

// X events, with Xlib's fields and values (29.0.0.5: the drawing areas
// hand them to the original input callbacks and event handlers, which read
// the fields)
typedef struct _XDisplay Display;
typedef unsigned long Time;
typedef int Bool;
typedef struct { int type; unsigned long serial; Bool send_event;
                 Display* display; Window window; } XAnyEvent;
typedef struct { int type; unsigned long serial; Bool send_event;
                 Display* display; Window window; Window root;
                 Window subwindow; Time time; int x, y; int x_root, y_root;
                 unsigned int state; unsigned int button;
                 Bool same_screen; } XButtonEvent;
typedef XButtonEvent XButtonPressedEvent;
typedef XButtonEvent XButtonReleasedEvent;
typedef struct { int type; unsigned long serial; Bool send_event;
                 Display* display; Window window; Window root;
                 Window subwindow; Time time; int x, y; int x_root, y_root;
                 unsigned int state; unsigned int keycode;
                 Bool same_screen; } XKeyEvent;
typedef struct { int type; unsigned long serial; Bool send_event;
                 Display* display; Window window; Window root;
                 Window subwindow; Time time; int x, y; int x_root, y_root;
                 unsigned int state; char is_hint;
                 Bool same_screen; } XMotionEvent;
typedef struct { int type; unsigned long serial; Bool send_event;
                 Display* display; Window window; int x, y;
                 int width, height; int count; } XExposeEvent;
typedef union _XEvent { int type; XAnyEvent xany; XButtonEvent xbutton;
                        XKeyEvent xkey; XMotionEvent xmotion;
                        XExposeEvent xexpose; long pad[ 24 ]; } XEvent;
// event types, buttons and state masks (X.h's values)
enum { KeyPress = 2, KeyRelease = 3, ButtonPress = 4, ButtonRelease = 5,
       MotionNotify = 6, EnterNotify = 7, LeaveNotify = 8, Expose = 12 };
enum { Button1 = 1, Button2 = 2, Button3 = 3, Button4 = 4, Button5 = 5 };
// key presses: XmDrawingArea puts the X keysym of the key in the event's
// keycode (29.0.0.6); the [patched] code reads it where the original
// called XLookupString.  The keysyms Consed uses (keysymdef.h's values;
// Latin-1 characters are their own keysyms)
typedef unsigned long KeySym;
typedef struct { char* compose_ptr; int chars_matched; } XComposeStatus;
enum { XK_BackSpace = 0xff08, XK_Tab = 0xff09, XK_Return = 0xff0d,
       XK_Escape = 0xff1b, XK_Home = 0xff50, XK_Left = 0xff51, XK_Up = 0xff52,
       XK_Right = 0xff53, XK_Down = 0xff54, XK_Page_Up = 0xff55,
       XK_Page_Down = 0xff56, XK_End = 0xff57, XK_Shift_L = 0xffe1,
       XK_Shift_R = 0xffe2, XK_Control_L = 0xffe3, XK_Control_R = 0xffe4,
       XK_Delete = 0xffff };
// an event handler (XtAddEventHandler), as Xt declares it
typedef void (*XtEventHandler)( Widget, XtPointer, XEvent*, Boolean* );
enum { ShiftMask = 1 << 0, LockMask = 1 << 1, ControlMask = 1 << 2,
       Mod1Mask = 1 << 3, Button1Mask = 1 << 8, Button2Mask = 1 << 9,
       Button3Mask = 1 << 10 };
// X.h's line styles (29.0.0.7: GuiTedWin's dashed traces set the pens'
// style from them)
enum { LineSolid = 0, LineOnOffDash = 1, LineDoubleDash = 2 };

// Motif callback structs, with Motif's fields: the [patched] Qt code
// fills them in when a Qt signal calls an original callback
typedef struct { int reason; XEvent* event; } XmAnyCallbackStruct;
typedef struct { int reason; XEvent* event; Window window; } XmDrawingAreaCallbackStruct;
typedef struct { int reason; XEvent* event; int click_count; } XmPushButtonCallbackStruct;
typedef struct { int reason; XEvent* event; int set; } XmToggleButtonCallbackStruct;
typedef struct { int reason; XEvent* event; int value; int pixel; } XmScrollBarCallbackStruct;
typedef struct { int reason; XEvent* event; int value; } XmScaleCallbackStruct;
typedef struct { int reason; XEvent* event; XmString item; int item_length;
                 int item_position; XmString* selected_items;
                 int selected_item_count; int* selected_item_positions;
                 char selection_type; char auto_selection_type; } XmListCallbackStruct;
typedef struct { int reason; XEvent* event; XmString value; int length; } XmSelectionBoxCallbackStruct;
typedef struct { int reason; XEvent* event; XmString value; int length;
                 XmString mask; int mask_length; XmString dir; int dir_length;
                 XmString pattern; int pattern_length; } XmFileSelectionBoxCallbackStruct;

// the reason codes the callback structs above carry (Motif's values);
// the original checks them (e.g. reason != XmCR_SINGLE_SELECT)
enum { XmCR_NONE = 0, XmCR_VALUE_CHANGED = 2, XmCR_ACTIVATE = 10,
       XmCR_SINGLE_SELECT = 23, XmCR_MULTIPLE_SELECT = 24,
       XmCR_EXTENDED_SELECT = 25, XmCR_BROWSE_SELECT = 26,
       XmCR_DEFAULT_ACTION = 27, XmCR_OK = 31, XmCR_CANCEL = 32,
       XmCR_EXPOSE = 38, XmCR_RESIZE = 39, XmCR_INPUT = 40 };

}   // namespace cowkit::motif

#endif
