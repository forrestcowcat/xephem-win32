#version 440
// CowKit 0.37.35.55.02 (requested by Forrest Cowcat): QrhiPresenter_qt's fragment shader. The image as it is; its top
// byte is not alpha (0x00RRGGBB), so the result is opaque.
layout(location = 0) in vec2 v_uv;
layout(location = 0) out vec4 fragColor;
layout(binding = 1) uniform sampler2D tex;
void main()
{
    fragColor = vec4(texture(tex, v_uv).rgb, 1.0);
}
