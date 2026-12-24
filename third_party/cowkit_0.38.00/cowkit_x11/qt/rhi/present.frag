// present.frag -- CowKit 0.37.7 (requested by Forrest Cowcat): cowkit_x11's QRhi presenter. The X
// picture as it is: nearest sampling, alpha 1 (X has no alpha), so the screen shows the same pixels
// as the QPainter path.
// CowKit Copyright (c) 2026 Forrest Cowcat. MIT License (see LICENSE).
#version 440
layout(location = 0) in vec2 v_texcoord;
layout(location = 0) out vec4 fragColor;
layout(binding = 0) uniform sampler2D picture;
void main()
{
    fragColor = vec4(texture(picture, v_texcoord).rgb, 1.0);
}
