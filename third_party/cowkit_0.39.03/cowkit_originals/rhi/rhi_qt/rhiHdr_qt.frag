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
// rhiHdr_qt.frag -- Qt port only (29.2.5.11).  RhiHdrWindowQt
// (rhiHdr_qt.cpp): shows a drawing area's finished picture (the QRhiWidget's
// texture: the same 8-bit pixels as QPainter's) in the area's own window.
// mode 0: as it is (an SDR window).  mode 1: HDR, the window's swap chain
// in extended linear sRGB (scRGB on Windows: 1.0 = 80 nits): the pixel
// decoded from sRGB to linear, black stays black, white and grays at the
// SDR white level (as the rest of the screen), colors brighter the more
// saturated they are, up to the display's peak (the user's choice: every
// colored thing, as bright as the display goes).
// Compiled with Qt's qsb into rhiHdr_qt.frag.qsb (see rhi_qt/README.txt).

layout( location = 0 ) in vec2 v_texcoord;
layout( location = 0 ) out vec4 fragColor;

layout( binding = 1 ) uniform sampler2D picture;

layout( std140, binding = 2 ) uniform params {
   vec4 hdr;   // x: mode (0 SDR, 1 HDR), y: SDR white, z: peak (in the swap chain's units)
               // w: (29.2.5.22) 1: alpha below 0.5 marks the UI layer (the HDR
               //    switch's triangles): kept at SDR white, never brightened
};

vec3 linearFromSrgb( vec3 c )
{
   vec3 cLow = c / 12.92;
   vec3 cHigh = pow( ( c + 0.055 ) / 1.055, vec3( 2.4 ) );
   return mix( cLow, cHigh, step( vec3( 0.04045 ), c ) );
}

void main()
{
   vec4 c = texture( picture, v_texcoord );
   if ( hdr.x < 0.5 ) {
      fragColor = vec4( c.rgb, 1.0 );
      return;
   }
   float fMax = max( c.r, max( c.g, c.b ) );
   float fMin = min( c.r, min( c.g, c.b ) );
   float fSaturation = fMax > 0.0 ? ( fMax - fMin ) / fMax : 0.0;
   float fScale = mix( hdr.y, hdr.z, fSaturation );
   // [patched] Qt port (29.2.5.22): the UI layer as the rest of the screen
   if ( hdr.w > 0.5 && c.a < 0.5 ) fScale = hdr.y;
   fragColor = vec4( linearFromSrgb( c.rgb ) * fScale, 1.0 );
}
