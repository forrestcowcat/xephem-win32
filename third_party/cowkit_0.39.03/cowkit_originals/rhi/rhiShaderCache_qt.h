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

// rhiShaderCache_qt.h -- CowKit 0.37.35.55.03 (requested by Forrest Cowcat), from Nestopia Qt 1.540.55's shader cache
// (QtPort::ShaderCache), where it was the port's own code: the shaders compiled once. QRhi turns the shaders into the
// GPU's own code when a pipeline is made (Direct3D: HLSL compiled; OpenGL: the program linked; Vulkan: the pipeline)
// and keeps that only while it runs. With QRhi::EnablePipelineCacheDataSave its pipeline cache is kept in a file, one
// for each graphics API and GPU, read before the first pipeline (load) and written when the QRhi goes (save). With no
// file there the program makes its pipelines once at the start (warmUp: its own steps, a progress window showing
// them). The program decides the folder, the steps and the words; Qt 6 Core, Gui (QRhi: Qt 6.6's <rhi/qrhi.h>, the
// private headers before) and Widgets (the progress window).
#ifndef COWKIT_ORIGINALS_RHI_SHADER_CACHE_QT_H
#define COWKIT_ORIGINALS_RHI_SHADER_CACHE_QT_H

#include <QString>
#include <functional>
#include <vector>

QT_BEGIN_NAMESPACE   // (0.39.00: a Qt built with -qtnamespace, Vital's VST3)
class QRhi;
QT_END_NAMESPACE

namespace cowkit::originals
{
class RhiShaderCacheQt {
public:
   // the file in folder for this QRhi: pipelines-<api>-<12 hex of the GPU's name and ids>.bin; empty: folder empty,
   // or the QRhi keeps no cache (Null, or no PipelineCacheDataLoadSave)
   static QString path( QRhi& rhi, const QString& sFolder, const char* szApi );

   // the file read into the QRhi: its size; 0: none (not there, or empty)
   static qsizetype load( QRhi& rhi, const QString& sPath );

   enum class Saved { nothing, written, failed };
   // what the QRhi has compiled, written (only when it differs from the file); nBytes: its size; sError: why not
   static Saved save( QRhi& rhi, const QString& sPath, qsizetype* pBytes = nullptr, QString* pError = nullptr );

   // the program's pipelines made now, one step each, a progress window while it goes (modal; the program's main
   // window not up yet): sLabel then "sLabel: step's text...", sDone at the end; the steps done (+ 1 for the file)
   struct Step {
      QString sText;
      std::function<void()> fnDo;
   };
   static int warmUp( const std::vector<Step>& aSteps, const QString& sTitle, const QString& sLabel,
                      const QString& sDone, const QString& sObjectName = QString() );
};
}  // namespace cowkit::originals

#endif
