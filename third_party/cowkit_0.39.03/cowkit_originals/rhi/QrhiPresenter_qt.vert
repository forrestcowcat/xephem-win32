#version 440
// CowKit 0.37.35.55.02 (requested by Forrest Cowcat): QrhiPresenter_qt's vertex shader. A quad in 0..1, top-left
// first, turned into clip space by mvp (an orthographic matrix with QRhi's clip space correction for the back-end).
layout(location = 0) in vec2 position;
layout(location = 1) in vec2 texcoord;
layout(location = 0) out vec2 v_uv;
layout(std140, binding = 0) uniform buf {
    mat4 mvp;
};
void main()
{
    v_uv = texcoord;
    gl_Position = mvp * vec4(position, 0.0, 1.0);
}
