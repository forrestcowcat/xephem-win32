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
// motif_main.cpp -- CowKit 0.16.3: runs every cowkit_motif test class (a QApplication;
// offscreen unless QT_QPA_PLATFORM says otherwise).  The exit code is the number of classes
// with failures.

#include <QApplication>

int runColorNamesTest( int argc, char** argv );
int runDrawingAreaTest( int argc, char** argv );
int runFormTest( int argc, char** argv );
int runScrollBarTest( int argc, char** argv );
int runScrolledWindowTest( int argc, char** argv );
// 0.16.4
int runGCTest( int argc, char** argv );
int runFixedFontsTest( int argc, char** argv );
int runMenuHelpWidgetTest( int argc, char** argv );
int runProtocolsTest( int argc, char** argv );
int runSameWidthTest( int argc, char** argv );
int runResourcesTest( int argc, char** argv );

int main( int argc, char** argv )
{
   if ( !qEnvironmentVariableIsSet( "QT_QPA_PLATFORM" ) ) qputenv( "QT_QPA_PLATFORM", "offscreen" );
   QApplication app( argc, argv );
   int nFailed = 0;
   nFailed += runColorNamesTest( argc, argv ) != 0;
   nFailed += runDrawingAreaTest( argc, argv ) != 0;
   nFailed += runFormTest( argc, argv ) != 0;
   nFailed += runScrollBarTest( argc, argv ) != 0;
   nFailed += runScrolledWindowTest( argc, argv ) != 0;
   nFailed += runGCTest( argc, argv ) != 0;
   nFailed += runFixedFontsTest( argc, argv ) != 0;
   nFailed += runMenuHelpWidgetTest( argc, argv ) != 0;
   nFailed += runProtocolsTest( argc, argv ) != 0;
   nFailed += runSameWidthTest( argc, argv ) != 0;
   nFailed += runResourcesTest( argc, argv ) != 0;
   return nFailed;
}
