#version 440
// CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
// 兽人ID(ORCID): https://orcid.org/0000-0001-6239-5720
// cowkit_originals/rhi_qt5: GPU drawing in widgets with Qt 5.15's QRhi, first written for Forrest
// Cowcat's Qt port of Consed, where it was the port's own code; no Consed code and no Qt code is
// in it.  It needs Qt 5.15.2 patched with not_cowkit's not_cowkit_qtbase/5.15.2 (public QRhi).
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
// rhiHdr_qt5.frag -- the last step with HDR (rhiHdr_qt5.h): sRGB to linear,
// 1.0 = 80 nits; grays at the SDR white, saturated colors brighter.  Pixels
// with alpha < 0.5 stay at the SDR white (controls drawn into the picture).
layout( location = 0 ) in vec2 vTexcoord;
layout( location = 0 ) out vec4 fragColor;

layout( binding = 1 ) uniform sampler2D picture;

layout( std140, binding = 2 ) uniform params {
   vec4 hdr;   // x: mode (0 SDR, 1 HDR), y: SDR white, z: peak (in the swap chain's units)
               // w: (29.2.5.22) 1: alpha below 0.5 marks the UI layer (the HDR
               //    switch's triangles): kept at SDR white, never brightened
} ubuf;

vec3 linearFromSrgb( vec3 c )
{
   vec3 cLow = c / 12.92;
   // abs: nothing changes (c is never
   // negative), but fxc does not know that (warning X3571)
   vec3 cHigh = pow( abs( ( c + 0.055 ) / 1.055 ), vec3( 2.4 ) );
   return mix( cLow, cHigh, step( vec3( 0.04045 ), c ) );
}

void main()
{
   vec4 c = texture( picture, vTexcoord );
   if ( ubuf.hdr.x < 0.5 ) {
      fragColor = vec4( c.rgb, 1.0 );
      return;
   }
   float fMax = max( c.r, max( c.g, c.b ) );
   float fMin = min( c.r, min( c.g, c.b ) );
   float fSaturation = fMax > 0.0 ? ( fMax - fMin ) / fMax : 0.0;
   float fScale = mix( ubuf.hdr.y, ubuf.hdr.z, fSaturation );
   // [patched] Qt port (29.2.5.22): the UI layer as the rest of the screen
   if ( ubuf.hdr.w > 0.5 && c.a < 0.5 ) fScale = ubuf.hdr.y;
   fragColor = vec4( linearFromSrgb( c.rgb ) * fScale, 1.0 );
}
