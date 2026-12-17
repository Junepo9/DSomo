#ifndef DSOMO_GL_SHADERS_H
#define DSOMO_GL_SHADERS_H

namespace dsomo {

/* Fullscreen textured quad; uFit preserves the 256:384 screen aspect ratio. */
inline constexpr const char *kVertexShader = R"(#version 300 es
layout(location = 0) in vec2 aPos;
layout(location = 1) in vec2 aUv;
uniform vec2 uFit;
out vec2 vUv;
void main() {
    gl_Position = vec4(aPos * uFit, 0.0, 1.0);
    vUv = aUv;
}
)";

inline constexpr const char *kFragmentShader = R"(#version 300 es
precision mediump float;
uniform sampler2D uTex;
in vec2 vUv;
out vec4 fragColor;
void main() {
    fragColor = texture(uTex, vUv);
}
)";

/* Triangle strip vertices: x, y, u, v; V is flipped so row 0 is at the top. */
inline constexpr float kQuadVertices[] = {
    -1.0f, -1.0f, 0.0f, 1.0f,
     1.0f, -1.0f, 1.0f, 1.0f,
    -1.0f,  1.0f, 0.0f, 0.0f,
     1.0f,  1.0f, 1.0f, 0.0f,
};

} // namespace dsomo

#endif
