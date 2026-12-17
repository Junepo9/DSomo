#include <jni.h>

#include <cstddef>
#include <cstdint>
#include <cstdlib>

#include "cart/cart.h"
#include "fd_io.h"
#include "jni_state.h"
#include "nds/nds.h"

#define NDS_JNI_EXPORT extern "C" JNIEXPORT

NDS_JNI_EXPORT jint JNICALL
Java_org_dsomo_nds_NdsNative_nativeInit(JNIEnv *env, jclass clazz)
{
    (void)env;
    (void)clazz;
    return static_cast<jint>(nds_jni_init());
}

NDS_JNI_EXPORT jint JNICALL
Java_org_dsomo_nds_NdsNative_nativeLoadRom(JNIEnv *env, jclass clazz,
                                           jbyteArray rom_data)
{
    (void)clazz;
    if (rom_data == nullptr) {
        return NDS_ERR_INVALID_ARG;
    }
    const jsize length = env->GetArrayLength(rom_data);
    if (length <= 0) {
        return NDS_ERR_INVALID_ARG;
    }
    if (static_cast<size_t>(length) > static_cast<size_t>(NDS_MAX_ROM_SIZE)) {
        return NDS_ERR_BAD_ROM;
    }
    jbyte *bytes = env->GetByteArrayElements(rom_data, nullptr);
    if (bytes == nullptr) {
        return NDS_ERR_OUT_OF_MEMORY;
    }
    const int rc = nds_jni_load_rom(reinterpret_cast<const uint8_t *>(bytes),
                                    static_cast<size_t>(length));
    env->ReleaseByteArrayElements(rom_data, bytes, JNI_ABORT);
    return static_cast<jint>(rc);
}

NDS_JNI_EXPORT jint JNICALL
Java_org_dsomo_nds_NdsNative_nativeLoadRomFd(JNIEnv *env, jclass clazz,
                                             jint fd, jlong size)
{
    (void)env;
    (void)clazz;
    if (size <= 0) {
        return NDS_ERR_INVALID_ARG;
    }
    uint8_t *data = nullptr;
    int rc = dsomo_read_fd(static_cast<int>(fd),
                           static_cast<uint64_t>(size),
                           static_cast<size_t>(NDS_MAX_ROM_SIZE), &data);
    if (rc != NDS_OK) {
        return static_cast<jint>(rc);
    }
    rc = nds_jni_load_rom(data, static_cast<size_t>(size));
    std::free(data);
    return static_cast<jint>(rc);
}

NDS_JNI_EXPORT jint JNICALL
Java_org_dsomo_nds_NdsNative_nativeRunFrame(JNIEnv *env, jclass clazz)
{
    (void)env;
    (void)clazz;
    return static_cast<jint>(nds_jni_run_frame());
}

NDS_JNI_EXPORT jlong JNICALL
Java_org_dsomo_nds_NdsNative_nativeGetFramebuffer(JNIEnv *env, jclass clazz)
{
    (void)env;
    (void)clazz;
    const uintptr_t pointer =
        reinterpret_cast<uintptr_t>(nds_jni_acquire_framebuffer());
    return static_cast<jlong>(pointer);
}

NDS_JNI_EXPORT jint JNICALL
Java_org_dsomo_nds_NdsNative_nativeSetInput(JNIEnv *env, jclass clazz,
                                            jint key_mask, jint touch_x,
                                            jint touch_y, jint touch_down)
{
    (void)env;
    (void)clazz;
    if (touch_x < 0 || touch_x > 65535 || touch_y < 0 || touch_y > 65535 ||
        touch_down < 0 || touch_down > 1) {
        return NDS_ERR_INVALID_ARG;
    }
    return static_cast<jint>(nds_jni_set_input(
        static_cast<uint32_t>(key_mask & 0xFFFFFFFF),
        static_cast<uint16_t>(touch_x), static_cast<uint16_t>(touch_y),
        static_cast<uint8_t>(touch_down)));
}

NDS_JNI_EXPORT void JNICALL
Java_org_dsomo_nds_NdsNative_nativeReleaseFramebuffer(JNIEnv *env, jclass clazz)
{
    (void)env;
    (void)clazz;
    nds_jni_release_framebuffer();
}

NDS_JNI_EXPORT jint JNICALL
Java_org_dsomo_nds_NdsNative_nativeDestroy(JNIEnv *env, jclass clazz)
{
    (void)env;
    (void)clazz;
    return static_cast<jint>(nds_jni_destroy());
}
