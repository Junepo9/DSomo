#ifndef DSOMO_GPU_INTERNAL_H
#define DSOMO_GPU_INTERNAL_H

#include <stdint.h>

#include "bus/bus.h"
#include "gpu/gpu.h"

#define GPU_ENGINE_A 0u
#define GPU_ENGINE_B 1u

/* Extended palette storage convention in the upper VRAM banks. */
#define GPU_EXT_BG_BASE  UINT32_C(0x90000)
#define GPU_EXT_OBJ_BASE UINT32_C(0x98000)

typedef struct gpu_view_t {
    const nds_gpu_t *gpu;
    const nds_bus_t *bus;
    unsigned engine;
    uint32_t dispcnt;
} gpu_view_t;

void gpu_view_init(gpu_view_t *v, const nds_gpu_t *gpu,
                   const nds_bus_t *bus, unsigned engine);
uint16_t gpu_reg16(const nds_gpu_t *gpu, unsigned engine, unsigned off);
uint32_t gpu_reg32(const nds_gpu_t *gpu, unsigned engine, unsigned off);
uint8_t gpu_reg8(const nds_gpu_t *gpu, unsigned engine, unsigned off);
uint16_t gpu_pal(const gpu_view_t *v, int obj, unsigned index);
uint16_t gpu_ext_bg(const gpu_view_t *v, unsigned slot, unsigned index);
uint16_t gpu_ext_obj(const gpu_view_t *v, unsigned pal, unsigned index);
uint8_t gpu_vram8(const gpu_view_t *v, uint32_t addr);
uint16_t gpu_vram16(const gpu_view_t *v, uint32_t addr);

int gpu_bg_pixel(const gpu_view_t *v, unsigned bg, int x, int y,
                 uint16_t *color);
int gpu_bg_affine_pixel(const gpu_view_t *v, unsigned bg, int x, int y,
                        uint16_t *color);
int gpu_bg_ext_pixel(const gpu_view_t *v, unsigned bg, int x, int y,
                     uint16_t *color);
void gpu_obj_line(const gpu_view_t *v, int y, uint16_t *colors,
                  uint8_t *semi, uint8_t *window, uint8_t *prio);
uint16_t gpu_blend(uint16_t first, uint16_t second, unsigned eva,
                   unsigned evb);
uint16_t gpu_compose_pixel(const gpu_view_t *v, uint8_t wm,
                           const uint16_t *bg_color,
                           const uint8_t *bg_valid, uint16_t obj_color,
                           int obj_valid, uint8_t obj_semi,
                           uint8_t obj_prio);
uint16_t gpu_brightness(uint16_t color, unsigned evy, int up);
uint8_t gpu_window_mask(const gpu_view_t *v, int x, int y, int obj_window);

#endif
