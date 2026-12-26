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
// UiSettings_qt.cpp -- CowKit 0.3.0: see UiSettings_qt.h

#include <cowkit_originals/settings/UiSettings_qt.h>

#include <QCoreApplication>
#include <QSettings>
#include <QtDebug>
#include <memory>

namespace cowkit::originals {

namespace {

bool s_bSet_ck = false;
UiSettings::Config s_config_ck;
std::unique_ptr<QSettings> s_pSettings_ck;

void fillDefaults_ck( UiSettings::Config& config )
{
   if ( config.soOrganization.isEmpty() ) {
      config.soOrganization = QCoreApplication::organizationName();
      if ( config.soOrganization.isEmpty() ) config.soOrganization = QStringLiteral( "CowKit" );
   }
   if ( config.soApplication.isEmpty() ) {
      config.soApplication = QCoreApplication::applicationName();
      if ( config.soApplication.isEmpty() ) config.soApplication = QStringLiteral( "UI" );
   }
   if ( config.abEnvPrefix.isEmpty() ) config.abEnvPrefix = QByteArrayLiteral( "COWKIT_" );
   if ( config.abLogPrefix.isEmpty() ) config.abLogPrefix = QByteArrayLiteral( "cowkit" );
   if ( config.soProductName.isEmpty() ) {
      config.soProductName = QCoreApplication::applicationName();
      if ( config.soProductName.isEmpty() ) config.soProductName = QStringLiteral( "this program" );
   }
   if ( config.soPackagePrefix.isEmpty() ) config.soPackagePrefix = config.soApplication.toLower();
   if ( !config.colorNoticeTitle.isValid() ) config.colorNoticeTitle = QColor( 255, 214, 120 );
}

}   // namespace


void UiSettings :: setConfig( const Config& config )
{
   s_config_ck = config;
   fillDefaults_ck( s_config_ck );
   s_bSet_ck = true;
   s_pSettings_ck.reset();
}


const UiSettings::Config& UiSettings :: config()
{
   if ( !s_bSet_ck ) setConfig( Config() );
   return s_config_ck;
}


QSettings& UiSettings :: settings()
{
   if ( config().fnSettings ) return config().fnSettings();   // CowKit 0.37.35.55.04
   if ( !s_pSettings_ck ) {
      const Config& c = config();
      s_pSettings_ck = std::make_unique<QSettings>( c.format, QSettings::UserScope, c.soOrganization, c.soApplication );
   }
   return *s_pSettings_ck;
}


QByteArray UiSettings :: envName( const char* szName )
{
   return config().abEnvPrefix + QByteArray( szName );
}


const char* UiSettings :: logPrefix()
{
   return config().abLogPrefix.constData();
}


QString UiSettings :: productName()
{
   return config().soProductName;
}


QColor UiSettings :: colorNoticeTitle()
{
   return config().colorNoticeTitle;
}


void UiSettings :: afterStyleChange()
{
   if ( config().fnAfterStyleChange ) config().fnAfterStyleChange();
}


// CowKit 0.37.35.55.04 (requested by Forrest Cowcat), from Nestopia Qt 1.540.103: the lines go to the program's log
void UiSettings :: log( const QString& soLine )
{
   if ( config().fnLog ) {
      config().fnLog( soLine );
      return;
   }
   qInfo( "%s: %s", logPrefix(), qPrintable( soLine ) );
}

}   // namespace cowkit::originals
