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
// from Consed's Qt 6 GUI (gui/qt6/androidUiScale_qt.cpp, the Android line 29.3.0.28), where it was the port's own code.  What
// named Consed there (the product's name, its folder, its settings, its file names) comes from
// UiSettings and AndroidConfig (androidConfig_qt.h) here; with Consed's values the names are the same.
// The notes below are the Consed port's, kept as its history ("Consed" in them: the program this was
// written for).
//
// androidUiScale_qt.cpp -- Qt port only (29.3.0.05), requested by Forrest
// Cowcat: the UI Size menu (see androidUiScale_qt.h).

#include "androidUiScale_qt.h"

#include <QMenuBar>
#include <QMenu>
#include <QAction>
#include <QActionGroup>
#include <QMessageBox>
#include <QString>

#include <stdio.h>
#include <stdlib.h>
#include "androidConfig_qt.h"
#include "../settings/UiSettings_qt.h"

namespace cowkit::originals {

namespace {
// [patched] Qt port (29.3.0.07), requested by Forrest Cowcat: up to 400%,
// as Windows offers on a high-resolution screen: Qt for Android draws one
// pixel per screen pixel, so 100% is a desktop's 100% on a 6.6" screen of
// 2340 x 1080 (tiny); about 250% matches Android's own text size.  The 50%
// and 75% of 29.3.0.06 are gone (they assumed Android scaled already).
// [patched] Qt port (29.3.0.09), requested by Forrest Cowcat: 200% is the
// right size on the phone (the UI and the bases); above it is not needed:
// 100% ... 200% again; 200% when nothing (or a size no longer offered) is
// kept
const int anPercents_qt[] = { 100, 125, 150, 175, 200 };
const int nDefaultPercent_qt = 200;

bool bKnownPercent_qt( int nPercent )
{
   for( int n : anPercents_qt ) if ( n == nPercent ) return true;
   return false;
}
}


std::string soAndroidUiScaleFile_qt()
{
   const char* szHome = getenv( "HOME" );
   std::string soHome = ( szHome && *szHome ) ? szHome : ".";
   return soHome + "/." + soAndroidFilePrefix_qt().toStdString() + "_ui_scale_qt";   // CowKit 0.37.41.00: the program's name (Consed: .consed_ui_scale_qt)
}


int nAndroidUiScalePercent_qt()
{
   FILE* pFile = fopen( soAndroidUiScaleFile_qt().c_str(), "r" );
   if ( !pFile ) return nDefaultPercent_qt;   // [patched] Qt port (29.3.0.09): was 100
   int nPercent = nDefaultPercent_qt;
   if ( fscanf( pFile, "%d", &nPercent ) != 1 ) nPercent = nDefaultPercent_qt;
   fclose( pFile );
   return bKnownPercent_qt( nPercent ) ? nPercent : nDefaultPercent_qt;
}


bool bAndroidSetUiScalePercent_qt( int nPercent )
{
   if ( !bKnownPercent_qt( nPercent ) ) return false;
   FILE* pFile = fopen( soAndroidUiScaleFile_qt().c_str(), "w" );
   if ( !pFile ) return false;
   const bool bOk = fprintf( pFile, "%d\n", nPercent ) > 0;
   return ( fclose( pFile ) == 0 ) && bOk;
}


void androidApplyUiScale_qt()
{
   const char* szSet = getenv( "QT_SCALE_FACTOR" );
   if ( szSet && *szSet ) return;   // set from outside: that one
   const int nPercent = nAndroidUiScalePercent_qt();
   if ( nPercent == 100 ) return;
   char szFactor[ 16 ];
   snprintf( szFactor, sizeof( szFactor ), "%d.%02d", nPercent / 100, nPercent % 100 );
   setenv( "QT_SCALE_FACTOR", szFactor, 1 );
}


void androidUiScaleMenu_qt( QMenuBar* pMenuBar )
{
   if ( !pMenuBar ) return;
   QMenu* pMenu = pMenuBar->addMenu( QStringLiteral( "UI Size" ) );
   QActionGroup* pGroup = new QActionGroup( pMenu );
   const int nNow = nAndroidUiScalePercent_qt();
   for( int nPercent : anPercents_qt ) {
      QAction* pAction = pMenu->addAction( QStringLiteral( "%1%" ).arg( nPercent ) );
      pAction->setCheckable( true );
      pAction->setActionGroup( pGroup );
      pAction->setChecked( nPercent == nNow );
      QObject::connect( pAction, &QAction::triggered, pMenu, [nPercent]() {
         if ( !bAndroidSetUiScalePercent_qt( nPercent ) ) {
            QMessageBox::warning( nullptr, soAndroidProduct_qt(),
               QStringLiteral( "Could not keep the UI size in %1" )
                  .arg( QString::fromStdString( soAndroidUiScaleFile_qt() ) ) );
            return;
         }
         QMessageBox::information( nullptr, soAndroidProduct_qt(),
            QStringLiteral( "UI size %1%: takes effect when %2 starts again\n"
                            "(quit %2, then open it again)." ).arg( nPercent ).arg( soAndroidProduct_qt() ) );
      } );
   }
   pMenu->addSeparator();
   QAction* pNote = pMenu->addAction( QStringLiteral( "Takes effect when %1 starts again" ).arg( soAndroidProduct_qt() ) );
   pNote->setEnabled( false );
}

}   // namespace cowkit::originals
