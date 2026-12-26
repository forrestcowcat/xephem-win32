/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_originals: Forrest Cowcat's own parts. This one was first written for his Qt port of
 * Nestopia (nestopia-qt), where it was the port's own code (Nestopia has nothing of it); no
 * Nestopia code is used.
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

// PortableSettings_qt.cpp -- see PortableSettings_qt.h. CowKit 0.37.35.55.05, requested by Forrest Cowcat; the code as
// it was in Nestopia Qt 1.540.77-103's NstQtSettings.cpp.

#include <cowkit_originals/settings/PortableSettings_qt.h>

#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QSettings>

namespace cowkit::originals
{
namespace
{
PortableSettingsQt::Config& theConfig()
{
   static PortableSettingsQt::Config config;
   return config;
}
}  // namespace


void PortableSettingsQt :: setConfig( const Config& config )
{
   theConfig() = config;
}


const PortableSettingsQt::Config& PortableSettingsQt :: config()
{
   return theConfig();
}


bool PortableSettingsQt :: bFolderMoved()
{
   return !theConfig().abFolderEnv.isEmpty() && !qEnvironmentVariable( theConfig().abFolderEnv.constData() ).isEmpty();
}


QString PortableSettingsQt :: soFolder()
{
   // (Nestopia Qt 1.540.62) the variable wins over the program's folder
   const QString soMoved = theConfig().abFolderEnv.isEmpty() ? QString() : qEnvironmentVariable( theConfig().abFolderEnv.constData() );
   return soMoved.isEmpty() ? QCoreApplication::applicationDirPath() : QDir::cleanPath( QDir( soMoved ).absolutePath() );
}


QString PortableSettingsQt :: soFile()
{
   return soFolder() + QLatin1Char( '/' ) + theConfig().soFileName;
}


QSettings& PortableSettingsQt :: settings()
{
#ifdef _WIN32
   // (Nestopia Qt 1.540.77, requested by Forrest Cowcat) on Windows in the registry, so it stays when a new version is
   // unpacked into a new folder. A settings file next to the program is copied in the first time.
   if ( !bFolderMoved() && !theConfig().soRegistryKey.isEmpty() ) {
      static QSettings registry( theConfig().soRegistryKey, QSettings::NativeFormat );
      static const bool bImported = [] {
         if ( !registry.allKeys().isEmpty() || !QFileInfo::exists( soFile() ) ) return false;
         QSettings ini( soFile(), QSettings::IniFormat );
         for ( const QString& soKey : ini.allKeys() ) registry.setValue( soKey, ini.value( soKey ) );
         registry.sync();
         return true;
      }();
      Q_UNUSED( bImported );
      return registry;
   }
#endif
   static QSettings settings( soFile(), QSettings::IniFormat );
   return settings;
}
}  // namespace cowkit::originals
