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
// androidConfig_qt.cpp -- CowKit 0.37.41.00, requested by Forrest Cowcat: see androidConfig_qt.h.
#include "androidConfig_qt.h"
#include "../settings/UiSettings_qt.h"
#include <QCoreApplication>

namespace cowkit::originals {

namespace {
AndroidConfig& theConfig_qt()
{
   static AndroidConfig s_config;
   return s_config;
}
}   // namespace


void setAndroidConfig_qt( const AndroidConfig& config )
{
   theConfig_qt() = config;
}


const AndroidConfig& androidConfig_qt()
{
   return theConfig_qt();
}


QString soAndroidProduct_qt()
{
   QString soName = UiSettings::config().soProductName;
   // UiSettings' own stand-in for "no name at all" would be a folder's name here
   if ( soName == QLatin1String( "this program" ) ) soName.clear();
   if ( soName.isEmpty() ) soName = QCoreApplication::applicationName();
   if ( soName.isEmpty() ) soName = QStringLiteral( "App" );
   return soName;
}


QString soAndroidFilePrefix_qt()
{
   const QByteArray abPrefix = UiSettings::config().abLogPrefix;
   if ( !abPrefix.isEmpty() ) return QString::fromUtf8( abPrefix );
   return QStringLiteral( "cowkit" );   // as UiSettings' own
}


QString soAndroidSharedFolder_qt()
{
   if ( !theConfig_qt().soSharedFolder.isEmpty() ) return theConfig_qt().soSharedFolder;
   return QStringLiteral( "/storage/emulated/0/" ) + soAndroidProduct_qt();
}


QString soAndroidVersion_qt()
{
   QString soVersion = UiSettings::config().soVersion;
   if ( soVersion.isEmpty() ) soVersion = QCoreApplication::applicationVersion();
   if ( soVersion.isEmpty() ) soVersion = QStringLiteral( "?" );
   return soVersion;
}

}   // namespace cowkit::originals
