// present.vert -- CowKit 0.37.7 (requested by Forrest Cowcat): cowkit_x11's QRhi presenter. One
// quad over the whole window; the X picture is a texture on it (qt/rhipresent_qt.cpp).
// CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
#version 440
layout(location = 0) in vec2 position;
layout(location = 1) in vec2 texcoord;
layout(location = 0) out vec2 v_texcoord;
void main()
{
    v_texcoord = texcoord;
    gl_Position = vec4(position, 0.0, 1.0);
}
