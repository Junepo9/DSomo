#ifndef DSOMO_JNI_STATE_H
#define DSOMO_JNI_STATE_H

#include <cstddef>
#include <cstdint>

/* Internal bridge API shared by nds_jni.cpp and gl_jni.cpp. */
int nds_jni_init() noexcept;
int nds_jni_destroy() noexcept;
int nds_jni_load_rom(const uint8_t *rom_data, size_t rom_size) noexcept;
int nds_jni_run_frame() noexcept;
int nds_jni_set_input(uint32_t keys, uint16_t touch_x, uint16_t touch_y,
                      uint8_t touch_down) noexcept;
uint32_t *nds_jni_acquire_framebuffer() noexcept;
void nds_jni_release_framebuffer() noexcept;

#endif
