#ifndef DSOMO_NDS_H
#define DSOMO_NDS_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stddef.h>
#include <stdint.h>

#include "audio/audio.h"
#include "bios/bios.h"
#include "bus/bus.h"
#include "cart/cart.h"
#include "cpu/arm7.h"
#include "cpu/arm9.h"
#include "gpu/gpu.h"
#include "input/input.h"
#include "rtc/rtc.h"

/* Stable error codes shared by the core and every JNI entry point. */
typedef enum nds_result_t {
    NDS_OK = 0,
    NDS_ERR_INVALID_ARG = -1,
    NDS_ERR_OUT_OF_MEMORY = -2,
    NDS_ERR_BAD_ROM = -3,
    NDS_ERR_NOT_IMPLEMENTED = -4,
    NDS_ERR_IO = -5,
    NDS_ERR_INVALID_STATE = -6,
    NDS_ERR_QUEUE_FULL = -7
} nds_result_t;

/*
 * Complete emulator context. Every module is owned by this structure so the
 * core has no mutable globals and instances can be created independently by
 * tests or savestates.
 */
typedef struct nds_t {
    uint32_t magic;
    uint64_t frame_count;
    nds_arm9_t arm9;
    nds_arm7_t arm7;
    nds_bus_t bus;
    nds_gpu_t gpu;
    nds_audio_t audio;
    nds_cart_t cart;
    nds_input_t input;
    nds_rtc_t rtc;
    nds_bios_t bios;
} nds_t;

/* Allocate a zeroed context and initialise all core resources. */
nds_t *nds_create(void);

/* Shut down resources and release a context returned by nds_create(). */
void nds_destroy(nds_t *nds);

/* Initialise/shut down a caller-owned nds_t (for stack or arena storage). */
int nds_init(nds_t *nds);
void nds_shutdown(nds_t *nds);

/* Reset all modules and the frame counter, keeping allocations alive. */
void nds_reset(nds_t *nds);

/*
 * Load an NDS ROM image from a caller-owned, immutable buffer. The core keeps
 * its own copy, parses the cartridge header and maps the image at 0x08000000.
 */
int nds_load_rom(nds_t *nds, const uint8_t *rom_data, size_t rom_size);

/* Advance one full DS frame (both screens, 1/60 s). */
int nds_run_frame(nds_t *nds);

/* Latest completed RGBA8888 256x384 frame, valid until the next run_frame. */
const uint32_t *nds_get_framebuffer(const nds_t *nds);

/*
 * Update controller state. key_mask uses NDS_KEY_* bits. Touch coordinates
 * are ignored when touch_down is zero and range-checked when it is nonzero.
 */
int nds_set_input(nds_t *nds, uint32_t key_mask, uint16_t touch_x,
                  uint16_t touch_y, uint8_t touch_down);


#ifdef __cplusplus
}
#endif
#endif
