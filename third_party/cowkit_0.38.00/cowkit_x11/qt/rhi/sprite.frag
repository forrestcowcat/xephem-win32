// sprite.frag -- CowKit 0.37.35.17 (requested by Forrest Cowcat): "drawn by the GPU" through QRhi
// (qt/rhidraw_qt.cpp).  A picture; with its own alpha where the colour's alpha is 1, else all of it.
// CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
#version 440
layout(location = 0) in vec4 v_at;
layout(location = 1) in vec4 v_color;
layout(location = 2) in vec4 v_clip;
layout(location = 0) out vec4 fragColor;
layout(binding = 0) uniform sampler2D picture;
void main()
{
    if (v_at.x < v_clip.x || v_at.y < v_clip.y || v_at.x >= v_clip.z || v_at.y >= v_clip.w)
        discard;
    vec4 c = texture(picture, v_at.zw);
    fragColor = vec4(c.rgb, v_color.a > 0.5 ? c.a : 1.0);
}
