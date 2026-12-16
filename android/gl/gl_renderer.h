#ifndef DSOMO_GL_RENDERER_H
#define DSOMO_GL_RENDERER_H

#include <cstdint>

#include "gles3_headers.h"

namespace dsomo {

/* OpenGL ES 3.0 blitter for the 256x384 RGBA8888 NDS framebuffer. */
class GlRenderer {
public:
    GlRenderer() noexcept;
    ~GlRenderer() noexcept;

    bool initialize() noexcept;
    void resize(int width, int height) noexcept;
    void drawFrame(const uint32_t *pixels) noexcept;
    void shutdown() noexcept;

    GlRenderer(const GlRenderer &) = delete;
    GlRenderer &operator=(const GlRenderer &) = delete;

private:
    bool createProgram() noexcept;
    GLuint compileShader(GLenum type, const char *source) noexcept;
    void updateFitUniform() noexcept;

    GLuint program_;
    GLuint vao_;
    GLuint vbo_;
    GLuint texture_;
    GLint u_fit_;
    GLint u_texture_;
    int width_;
    int height_;
    bool ready_;
};

} // namespace dsomo

#endif
