/*
 * CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
 * 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
 * cowkit_originals/rhi_qt5: GPU drawing in widgets with Qt 5.15's QRhi, first written for Forrest
 * Cowcat's Qt port of Consed, where it was the port's own code; no Consed code and no Qt code is
 * in it.  It needs Qt 5.15.2 patched with not_cowkit's not_cowkit_qtbase/5.15.2 (public QRhi).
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
// dxbcForQsb_qt5.cpp -- From the Consed Qt port 29.1.0.19 (Qt 5 line), requested by Forrest Cowcat.
// dxbcForQsb_qt5.cpp -- Qt port only , requested by Forrest Cowcat.
//
// Shaders made with Qt 5.15's qsb on Linux (*.qsb) carry HLSL as source.  This puts the compiled bytecode into each
// .qsb, next to the HLSL, and changes nothing else:
//   DXBC 50 from HLSL 50 (vs_5_0 / ps_5_0): Direct3D 11.  Without it Qt
//     5.15 compiles the HLSL at run time with D3DCompiler_47.dll (or _43)
//     from System32, which Windows 10 / 11 have and Vista / 7 may not.
//   DXBC 30 from HLSL 30 (vs_3_0 / ps_3_0), where the .qsb has it:
//     Direct3D 9 ; its backend loads bytecode only.
//
//   dxbcForQsb_qt5 <folder of .qsb>           add (or make again) the bytecode
//   dxbcForQsb_qt5 <folder of .qsb> --check   only say which have it
//
// Compiled with D3DCompile of this computer's d3dcompiler_47.dll
// (every Windows 10 / 11 has it): no Windows SDK is needed on the PATH.  A .qsb is replaced
// only when all its other entries are still there, byte for byte.  Exit code
// 0: all done; 1: an error; 2: done, but the compiler warned.
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <d3dcompiler.h>
#include <QtGui/qshader.h>
#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <cstdio>

typedef HRESULT ( WINAPI *D3DCompileFunctionQt )( LPCVOID, SIZE_T, LPCSTR, const D3D_SHADER_MACRO*, ID3DInclude*,
                                                  LPCSTR, LPCSTR, UINT, UINT, ID3DBlob**, ID3DBlob** );

static QByteArray abRead_qt5( const QString& soPath, bool& bOk )
{
   QFile file( soPath );
   bOk = file.open( QIODevice::ReadOnly );
   return bOk ? file.readAll() : QByteArray();
}

static bool bWrite_qt5( const QString& soPath, const QByteArray& ab )
{
   QFile file( soPath );
   return file.open( QIODevice::WriteOnly | QIODevice::Truncate ) && file.write( ab ) == ab.size() &&
          file.flush();
}

static QShaderKey hlslKey_qt5( int nModel ) { return QShaderKey( QShader::HlslShader, QShaderVersion( nModel ) ); }
static QShaderKey dxbcKey_qt5( int nModel ) { return QShaderKey( QShader::DxbcShader, QShaderVersion( nModel ) ); }

// one shader model of one shader: false: an error (said)
static bool bCompile_qt5( QShader& shader, int nModel, D3DCompileFunctionQt pCompile, bool& bWarned )
{
   const QShaderCode codeHlsl = shader.shader( hlslKey_qt5( nModel ) );
   const char* szStage = shader.stage() == QShader::VertexStage ? "vs"
                       : shader.stage() == QShader::FragmentStage ? "ps"
                       : shader.stage() == QShader::ComputeStage ? "cs" : nullptr;
   if ( !szStage ) {
      std::printf( "  ERROR: a stage this does not know\n" );
      return false;
   }
   const QByteArray abProfile = QByteArray( szStage ) + ( nModel == 30 ? "_3_0" : "_5_0" );
   const QByteArray abEntry = codeHlsl.entryPoint().isEmpty() ? QByteArray( "main" ) : codeHlsl.entryPoint();
   const QByteArray abHlsl = codeHlsl.shader();
   ID3DBlob* pCode = nullptr;
   ID3DBlob* pMessages = nullptr;
   const HRESULT hr = pCompile( abHlsl.constData(), SIZE_T( abHlsl.size() ), nullptr, nullptr, nullptr,
                                abEntry.constData(), abProfile.constData(), 0, 0, &pCode, &pMessages );
   if ( pMessages ) {
      const QByteArray abMessages = QByteArray( static_cast<const char*>( pMessages->GetBufferPointer() ),
                                                int( pMessages->GetBufferSize() ) ).trimmed();
      if ( abMessages.contains( "warning" ) ) bWarned = true;
      if ( !abMessages.isEmpty() ) std::printf( "    %s\n", abMessages.constData() );
      pMessages->Release();
   }
   if ( FAILED( hr ) || !pCode ) {
      std::printf( "  ERROR: D3DCompile %s failed: 0x%08lx\n", abProfile.constData(), static_cast<unsigned long>( hr ) );
      if ( pCode ) pCode->Release();
      return false;
   }
   const QByteArray abBytecode( static_cast<const char*>( pCode->GetBufferPointer() ), int( pCode->GetBufferSize() ) );
   pCode->Release();
   shader.setShader( dxbcKey_qt5( nModel ), QShaderCode( abBytecode, abEntry ) );
   // the HLSL's register map, for the bytecode too (Qt's Direct3D 11 backend
   // looks it up by the key it loads)
   if ( const QShader::NativeResourceBindingMap* pMap = shader.nativeResourceBindingMap( hlslKey_qt5( nModel ) ) ) {
      const QShader::NativeResourceBindingMap map = *pMap;
      shader.setResourceBindingMap( dxbcKey_qt5( nModel ), map );
   }
   std::printf( "  DXBC %d added (%s, %d bytes)\n", nModel, abProfile.constData(), int( abBytecode.size() ) );
   return true;
}

// 0 done, 1 error, 2 done, the compiler warned
static int nAddDxbc_qt5( const QString& soQsb, D3DCompileFunctionQt pCompile )
{
   bool bOk = false;
   const QShader shader = QShader::fromSerialized( abRead_qt5( soQsb, bOk ) );
   if ( !bOk || !shader.isValid() ) {
      std::printf( "  ERROR: cannot be read as a shader pack\n" );
      return 1;
   }
   if ( shader.shader( hlslKey_qt5( 50 ) ).shader().isEmpty() ) {
      std::printf( "  ERROR: no HLSL 50\n" );
      return 1;
   }
   QShader shaderNew = shader;
   bool bWarned = false;
   if ( !bCompile_qt5( shaderNew, 50, pCompile, bWarned ) ) return 1;
   if ( !shader.shader( hlslKey_qt5( 30 ) ).shader().isEmpty() &&
        !bCompile_qt5( shaderNew, 30, pCompile, bWarned ) ) return 1;
   const QByteArray abNew = shaderNew.serialized();
   const QShader shaderCheck = QShader::fromSerialized( abNew );
   for( const QShaderKey& key : shaderNew.availableShaders() ) {
      const QByteArray abWanted = key.source() == QShader::DxbcShader ? shaderNew.shader( key ).shader()
                                                                      : shader.shader( key ).shader();
      if ( shaderCheck.shader( key ).shader() != abWanted ) {
         std::printf( "  ERROR: an entry changed; the file is left as it was\n" );
         return 1;
      }
   }
   if ( shaderCheck.description().toJson() != shader.description().toJson() ) {
      std::printf( "  ERROR: the reflection changed; the file is left as it was\n" );
      return 1;
   }
   const QString soNew = soQsb + QStringLiteral( ".new" );
   if ( !bWrite_qt5( soNew, abNew ) || !QFile::remove( soQsb ) || !QFile::rename( soNew, soQsb ) ) {
      std::printf( "  ERROR: the file cannot be replaced\n" );
      return 1;
   }
   return bWarned ? 2 : 0;
}

int main( int argc, char** argv )
{
   QCoreApplication app( argc, argv );
   const QStringList aArgs = app.arguments();
   if ( aArgs.size() < 2 || aArgs.size() > 3 || ( aArgs.size() == 3 && aArgs.at( 2 ) != QLatin1String( "--check" ) ) ) {
      std::printf( "usage: dxbcForQsb_qt5 <folder of .qsb> [--check]\n" );
      return 1;
   }
   const bool bCheck = aArgs.size() == 3;
   const QDir dir( aArgs.at( 1 ) );
   const QStringList aQsb = dir.entryList( { QStringLiteral( "*.qsb" ) }, QDir::Files, QDir::Name );
   if ( aQsb.isEmpty() ) {
      std::printf( "ERROR: no .qsb in %s\n", qPrintable( dir.absolutePath() ) );
      return 1;
   }
   D3DCompileFunctionQt pCompile = nullptr;
   if ( !bCheck ) {
      HMODULE hCompiler = LoadLibraryW( L"d3dcompiler_47.dll" );
      if ( hCompiler )
         pCompile = reinterpret_cast<D3DCompileFunctionQt>(
            reinterpret_cast<void*>( GetProcAddress( hCompiler, "D3DCompile" ) ) );
      if ( !pCompile ) {
         std::printf( "ERROR: no d3dcompiler_47.dll on this computer\n" );
         return 1;
      }
   }
   int nErrors = 0, nWarned = 0, nWith50 = 0, nWith30 = 0, nWant30 = 0;
   for( const QString& soName : aQsb ) {
      const QString soPath = dir.filePath( soName );
      std::printf( "%s\n", qPrintable( soName ) );
      if ( !bCheck ) {
         const int n = nAddDxbc_qt5( soPath, pCompile );
         if ( n == 1 ) ++nErrors;
         if ( n == 2 ) ++nWarned;
      }
      bool bOk = false;
      const QShader shader = QShader::fromSerialized( abRead_qt5( soPath, bOk ) );
      if ( !shader.isValid() ) {
         if ( bCheck ) ++nErrors;
         continue;
      }
      const bool bHas50 = !shader.shader( dxbcKey_qt5( 50 ) ).shader().isEmpty();
      const bool bHas30 = !shader.shader( dxbcKey_qt5( 30 ) ).shader().isEmpty();
      const bool bWant30 = !shader.shader( hlslKey_qt5( 30 ) ).shader().isEmpty();
      if ( bHas50 ) ++nWith50;
      if ( bHas30 ) ++nWith30;
      if ( bWant30 ) ++nWant30;
      if ( bCheck )
         std::printf( "  DXBC 50: %s; DXBC 30: %s\n", bHas50 ? "yes" : "NO",
                      bHas30 ? "yes" : bWant30 ? "NO" : "not used (no HLSL 30)" );
   }
   std::printf( "DXBC 50: %d of %d; DXBC 30: %d of %d; %d errors; %d with compiler warnings\n",
                nWith50, int( aQsb.size() ), nWith30, nWant30, nErrors, nWarned );
   if ( nErrors || nWith50 != aQsb.size() || nWith30 != nWant30 ) return 1;
   return nWarned ? 2 : 0;
}
