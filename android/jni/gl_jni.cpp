#include <jni.h>

#include <cstdint>

#include "gl_renderer.h"
#include "jni_state.h"
#include "nds/nds.h"
#include "nds_log.h"

namespace {
dsomo::GlRenderer g_renderer;
}

#define NDS_GL_JNI_EXPORT extern "C" JNIEXPORT

NDS_GL_JNI_EXPORT jint JNICALL
Java_org_dsomo_nds_NdsNative_nativeGlInit(JNIEnv *env, jclass clazz)
{
    (void)env;
    (void)clazz;
    return g_renderer.initialize() ? static_cast<jint>(NDS_OK)
                                   : static_cast<jint>(NDS_ERR_IO);
}

NDS_GL_JNI_EXPORT void JNICALL
Java_org_dsomo_nds_NdsNative_nativeGlResize(JNIEnv *env, jclass clazz,
                                            jint width, jint height)
{
    (void)env;
    (void)clazz;
    g_renderer.resize(static_cast<int>(width), static_cast<int>(height));
}

NDS_GL_JNI_EXPORT jint JNICALL
Java_org_dsomo_nds_NdsNative_nativeGlDrawFrame(JNIEnv *env, jclass clazz)
{
    (void)env;
    (void)clazz;
    const uint32_t *pixels = nds_jni_acquire_framebuffer();
    if (pixels == nullptr) {
        return static_cast<jint>(NDS_ERR_INVALID_STATE);
    }
    g_renderer.drawFrame(pixels);
    nds_jni_release_framebuffer();
    return static_cast<jint>(NDS_OK);
}

NDS_GL_JNI_EXPORT void JNICALL
Java_org_dsomo_nds_NdsNative_nativeGlShutdown(JNIEnv *env, jclass clazz)
{
    (void)env;
    (void)clazz;
    g_renderer.shutdown();
}
