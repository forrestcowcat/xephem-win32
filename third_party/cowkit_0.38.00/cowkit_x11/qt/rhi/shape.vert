// shape.vert -- CowKit 0.37.35.17 (requested by Forrest Cowcat): "drawn by the GPU" through QRhi
// (qt/rhidraw_qt.cpp).  A corner: its place in the target and in pixels, its texture's, its colour, its clip.
// CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
#version 440
layout(location = 0) in vec4 place;      // the target's coordinates, pixels
layout(location = 1) in vec2 texcoord;
layout(location = 2) in vec4 color;
layout(location = 3) in vec4 clip;       // x0, y0, x1, y1 in pixels
layout(location = 0) out vec4 v_at;      // pixels, texture
layout(location = 1) out vec4 v_color;
layout(location = 2) out vec4 v_clip;
void main()
{
    v_at = vec4(place.zw, texcoord);
    v_color = color;
    v_clip = clip;
    gl_Position = vec4(place.xy, 0.0, 1.0);
}
