#version 440
// CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
// 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
// cowkit_ui: Forrest Cowcat's own Qt interface parts (Cowcat Blue, the Glass theme, the
// performance display, the HDR switch), first written for his Qt port of Consed, where they
// were the port's own code (Consed has nothing of them); no Consed code is used.
// cowkit_ui needs Qt 6 (Widgets; the HDR window: Qt 6.6 or later).
//
// 如果我是dj 你会爱我吗
// If I were a DJ, would you love me?
//
// @forrestcowcat | Spotify: ... | ASOT 1251: ...
// https://open.spotify.com/artist/3eb84Zpkfx3p3G3XPa1Gjz
// https://www.youtube.com/watch?v=rkD7QUqlqDw
// "To John Ioannidis, your code fire burns forever in this repository."
//
// Permission is hereby granted, free of charge, to any person obtaining a copy of this software
// and associated documentation files, to deal in the software without restriction, subject to
// the conditions in LICENSE. THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND.
// CowKit 0.3.0: moved from the Consed Qt port (29.2.5.60), where it was the
// port's own code.  The comments still tell of Consed, where it was first
// used: its "CONSED_..." variables, "Consed / QtPort" settings and
// "consed:" log lines are UiSettings' (UiSettings_qt.h) with Consed's
// configuration; with another program's they carry its names.
//
// drawingArea_qt.vert -- Qt port only (29.2.5.00).  RhiDrawingAreaQt
// (rhiDrawingArea_qt.cpp): one quad over the whole drawing area, showing
// the texture that holds the drawing area's pixmap_.  Compiled with Qt's
// qsb into drawingArea_qt.vert.qsb (see rhi_qt/README.txt).

layout( location = 0 ) in vec2 position;   // -1 .. 1, y up
layout( location = 1 ) in vec2 texcoord;   // 0 .. 1, (0, 0) = top left

layout( location = 0 ) out vec2 v_texcoord;

layout( std140, binding = 0 ) uniform buf {
   mat4 clipSpaceCorr;   // QRhi::clipSpaceCorrMatrix()
};

void main()
{
   v_texcoord = texcoord;
   gl_Position = clipSpaceCorr * vec4( position, 0.0, 1.0 );
}
