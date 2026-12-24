// shape.frag -- CowKit 0.37.35.17 (requested by Forrest Cowcat): "drawn by the GPU" through QRhi
// (qt/rhidraw_qt.cpp).  A plain colour, or as much of it as the atlas says (text).
// CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
#version 440
layout(location = 0) in vec4 v_at;
layout(location = 1) in vec4 v_color;
layout(location = 2) in vec4 v_clip;
layout(location = 0) out vec4 fragColor;
layout(binding = 0) uniform sampler2D atlas;
void main()
{
    if (v_at.x < v_clip.x || v_at.y < v_clip.y || v_at.x >= v_clip.z || v_at.y >= v_clip.w)
        discard;
    float a = texture(atlas, v_at.zw).r;
    if (v_at.z < 0.0)
        a = 1.0;
    fragColor = vec4(v_color.rgb * a, a);
}
