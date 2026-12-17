#include "gl_renderer.h"

#include <cstddef>
#include <cstdint>

#include "gl_shaders.h"
#include "gpu/gpu.h"
#include "nds_log.h"

namespace dsomo {

GlRenderer::GlRenderer() noexcept
    : program_(0), vao_(0), vbo_(0), texture_(0), u_fit_(-1), u_texture_(-1),
      width_(0), height_(0), ready_(false)
{
}

/* GL objects belong to the EGL context; shutdown() runs while it is current. */
GlRenderer::~GlRenderer() noexcept = default;

GLuint GlRenderer::compileShader(GLenum type, const char *source) noexcept
{
    const GLuint shader = glCreateShader(type);
    if (shader == 0) {
        NDS_LOGE("glCreateShader failed (type=0x%x)", static_cast<unsigned>(type));
        return 0;
    }
    glShaderSource(shader, 1, &source, nullptr);
    glCompileShader(shader);
    GLint compiled = GL_FALSE;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
    if (compiled != GL_TRUE) {
        GLchar log[512];
        GLsizei length = 0;
        glGetShaderInfoLog(shader, sizeof(log), &length, log);
        log[sizeof(log) - 1] = '\0';
        NDS_LOGE("shader compile failed: %s", log);
        glDeleteShader(shader);
        return 0;
    }
    return shader;
}

bool GlRenderer::createProgram() noexcept
{
    const GLuint vertex = compileShader(GL_VERTEX_SHADER, kVertexShader);
    if (vertex == 0) {
        return false;
    }
    const GLuint fragment = compileShader(GL_FRAGMENT_SHADER, kFragmentShader);
    if (fragment == 0) {
        glDeleteShader(vertex);
        return false;
    }
    const GLuint program = glCreateProgram();
    if (program == 0) {
        glDeleteShader(vertex);
        glDeleteShader(fragment);
        return false;
    }
    glAttachShader(program, vertex);
    glAttachShader(program, fragment);
    glLinkProgram(program);
    glDeleteShader(vertex);
    glDeleteShader(fragment);

    GLint linked = GL_FALSE;
    glGetProgramiv(program, GL_LINK_STATUS, &linked);
    if (linked != GL_TRUE) {
        GLchar log[512];
        GLsizei length = 0;
        glGetProgramInfoLog(program, sizeof(log), &length, log);
        log[sizeof(log) - 1] = '\0';
        NDS_LOGE("program link failed: %s", log);
        glDeleteProgram(program);
        return false;
    }
    program_ = program;
    return true;
}

bool GlRenderer::initialize() noexcept
{
    if (ready_) {
        shutdown();
    }
    if (!createProgram()) {
        return false;
    }
    u_fit_ = glGetUniformLocation(program_, "uFit");
    u_texture_ = glGetUniformLocation(program_, "uTex");

    glGenVertexArrays(1, &vao_);
    glBindVertexArray(vao_);
    glGenBuffers(1, &vbo_);
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(GL_ARRAY_BUFFER, sizeof(kQuadVertices), kQuadVertices,
                 GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(GLfloat),
                          reinterpret_cast<const void *>(0));
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(
        1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(GLfloat),
        reinterpret_cast<const void *>(static_cast<uintptr_t>(
            2u * sizeof(GLfloat))));

    glGenTextures(1, &texture_);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture_);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, NDS_FRAMEBUFFER_WIDTH,
                 NDS_FRAMEBUFFER_HEIGHT, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);

    glUseProgram(program_);
    glUniform1i(u_texture_, 0);

    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindTexture(GL_TEXTURE_2D, 0);
    ready_ = true;
    return true;
}

void GlRenderer::resize(int width, int height) noexcept
{
    width_ = width > 0 ? width : 0;
    height_ = height > 0 ? height : 0;
    glViewport(0, 0, width_, height_);
    updateFitUniform();
}

void GlRenderer::updateFitUniform() noexcept
{
    if (!ready_ || u_fit_ < 0 || width_ <= 0 || height_ <= 0) {
        return;
    }
    const float surfaceAspect =
        static_cast<float>(width_) / static_cast<float>(height_);
    const float frameAspect = static_cast<float>(NDS_FRAMEBUFFER_WIDTH) /
                              static_cast<float>(NDS_FRAMEBUFFER_HEIGHT);
    float fitX = 1.0f;
    float fitY = 1.0f;
    if (surfaceAspect > frameAspect) {
        fitX = frameAspect / surfaceAspect;
    } else if (surfaceAspect < frameAspect) {
        fitY = surfaceAspect / frameAspect;
    }
    glUseProgram(program_);
    glUniform2f(u_fit_, fitX, fitY);
}

void GlRenderer::drawFrame(const uint32_t *pixels) noexcept
{
    if (!ready_ || pixels == nullptr || width_ <= 0 || height_ <= 0) {
        return;
    }
    glViewport(0, 0, width_, height_);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    updateFitUniform();
    glUseProgram(program_);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, texture_);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, NDS_FRAMEBUFFER_WIDTH,
                    NDS_FRAMEBUFFER_HEIGHT, GL_RGBA, GL_UNSIGNED_BYTE, pixels);
    glBindVertexArray(vao_);
    glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
    glBindVertexArray(0);
}

void GlRenderer::shutdown() noexcept
{
    if (texture_ != 0) {
        glDeleteTextures(1, &texture_);
        texture_ = 0;
    }
    if (vbo_ != 0) {
        glDeleteBuffers(1, &vbo_);
        vbo_ = 0;
    }
    if (vao_ != 0) {
        glDeleteVertexArrays(1, &vao_);
        vao_ = 0;
    }
    if (program_ != 0) {
        glDeleteProgram(program_);
        program_ = 0;
    }
    u_fit_ = -1;
    u_texture_ = -1;
    ready_ = false;
}

} // namespace dsomo
