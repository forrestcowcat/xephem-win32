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

// rhiShaderCache_qt.cpp -- see rhiShaderCache_qt.h. CowKit 0.37.35.55.03, requested by Forrest Cowcat.

#include <cowkit_originals/rhi/rhiShaderCache_qt.h>
#include <QApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProgressDialog>
#include <QSaveFile>
#include <QtGlobal>
#if QT_VERSION >= QT_VERSION_CHECK( 6, 6, 0 )
#include <rhi/qrhi.h>
#else
#include <QtGui/private/qrhi_p.h>
#endif

namespace cowkit::originals
{
// one file for each API and GPU (and driver: QRhi's data has its own checks and is not taken from another driver;
// the name only keeps two GPUs' apart)
QString RhiShaderCacheQt :: path( QRhi& rhi, const QString& sFolder, const char* szApi )
{
   if ( rhi.backend() == QRhi::Null || !rhi.isFeatureSupported( QRhi::PipelineCacheDataLoadSave ) ) return QString();
   if ( sFolder.isEmpty() ) return QString();

   const QRhiDriverInfo info( rhi.driverInfo() );
   const QByteArray gpu( info.deviceName + '/' + QByteArray::number( info.deviceId ) + '/' +
                         QByteArray::number( info.vendorId ) );
   const QString sHash( QString::fromLatin1( QCryptographicHash::hash( gpu, QCryptographicHash::Sha1 ).toHex().left( 12 ) ) );

   QString sName( QString::fromLatin1( szApi ? szApi : "" ).toLower() );
   for ( QChar& c : sName ) {
      if ( !c.isLetterOrNumber() ) c = QLatin1Char( '-' );
   }

   return QDir( sFolder ).filePath( QStringLiteral( "pipelines-%1-%2.bin" ).arg( sName, sHash ) );
}


qsizetype RhiShaderCacheQt :: load( QRhi& rhi, const QString& sPath )
{
   if ( sPath.isEmpty() ) return 0;
   QFile file( sPath );
   if ( !file.open( QIODevice::ReadOnly ) ) return 0;
   const QByteArray data( file.readAll() );
   if ( data.isEmpty() ) return 0;
   rhi.setPipelineCacheData( data );
   return data.size();
}


RhiShaderCacheQt::Saved RhiShaderCacheQt :: save( QRhi& rhi, const QString& sPath, qsizetype* pBytes, QString* pError )
{
   if ( sPath.isEmpty() ) return Saved::nothing;

   const QByteArray data( rhi.pipelineCacheData() );
   if ( pBytes ) *pBytes = data.size();
   if ( data.isEmpty() ) return Saved::nothing;

   // the same as there: nothing to write
   {
      QFile old( sPath );
      if ( old.open( QIODevice::ReadOnly ) && old.readAll() == data ) return Saved::nothing;
   }

   QDir().mkpath( QFileInfo( sPath ).absolutePath() );

   QSaveFile file( sPath );
   if ( file.open( QIODevice::WriteOnly ) && file.write( data ) == data.size() && file.commit() ) return Saved::written;

   if ( pError ) *pError = file.errorString();
   return Saved::failed;
}


int RhiShaderCacheQt :: warmUp( const std::vector<Step>& aSteps, const QString& sTitle, const QString& sLabel,
                                const QString& sDone, const QString& sObjectName )
{
   const int nSteps = int( aSteps.size() ) + 1;   // and the file

   QProgressDialog progress( sLabel, QString(), 0, nSteps );
   if ( !sObjectName.isEmpty() ) progress.setObjectName( sObjectName );
   progress.setWindowTitle( sTitle );
   progress.setWindowModality( Qt::ApplicationModal );
   progress.setMinimumDuration( 0 );
   progress.setAutoClose( false );
   progress.setAutoReset( false );
   progress.setValue( 0 );
   progress.show();
   QApplication::processEvents();

   int nDone = 0;

   for ( const Step& step : aSteps ) {
      progress.setLabelText( QStringLiteral( "%1: %2..." ).arg( sLabel.endsWith( QLatin1String( "..." ) ) ? sLabel.chopped( 3 ) : sLabel, step.sText ) );
      QApplication::processEvents();
      if ( step.fnDo ) step.fnDo();
      progress.setValue( ++nDone );
      QApplication::processEvents();
   }

   progress.setLabelText( sDone );
   progress.setValue( nSteps );
   QApplication::processEvents();
   return nSteps;
}
}  // namespace cowkit::originals
