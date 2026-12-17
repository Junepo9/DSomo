#include "gpu/gpu_internal.h"

#include <stddef.h>

static uint32_t vram_base(const gpu_view_t *v)
{
    return v->engine == GPU_ENGINE_B ? UINT32_C(0x06200000)
                                     : UINT32_C(0x06000000);
}

static uint32_t char_base(const gpu_view_t *v, uint16_t cnt)
{
    uint32_t base = ((uint32_t)((cnt >> 2) & 0xFu)) * 0x4000u;
    if (v->engine == GPU_ENGINE_A) {
        base += ((uint32_t)((v->dispcnt >> 24) & 7u)) * 0x10000u;
    }
    return vram_base(v) + base;
}

static uint32_t screen_base(const gpu_view_t *v, uint16_t cnt)
{
    uint32_t base = ((uint32_t)((cnt >> 8) & 0x1Fu)) * 0x800u;
    if (v->engine == GPU_ENGINE_A) {
        base += ((uint32_t)((v->dispcnt >> 27) & 7u)) * 0x10000u;
    }
    return vram_base(v) + base;
}

static int text_pixel(const gpu_view_t *v, unsigned bg, int x, int y,
                      uint16_t *color)
{
    const uint16_t cnt = gpu_reg16(v->gpu, v->engine, 0x08u + bg * 2u);
    const unsigned size = (unsigned)(cnt >> 14);
    const int map_w = (size & 1u) != 0u ? 64 : 32;
    const int map_h = (size & 2u) != 0u ? 64 : 32;
    const int hofs = gpu_reg16(v->gpu, v->engine, 0x10u + bg * 4u) & 0x1FF;
    const int vofs =
        gpu_reg16(v->gpu, v->engine, 0x12u + bg * 4u) & 0x1FF;
    const int depth256 = (cnt & 0x80u) != 0u;
    unsigned tx;
    unsigned ty;
    unsigned block = 0u;
    uint32_t entry_addr;
    uint16_t entry;
    unsigned tile;
    unsigned pal;
    unsigned px;
    unsigned py;
    uint8_t packed;
    unsigned index;
    uint32_t addr;

    x = (x + hofs) & (map_w * 8 - 1);
    y = (y + vofs) & (map_h * 8 - 1);
    tx = (unsigned)x >> 3;
    ty = (unsigned)y >> 3;
    if (map_w == 64) {
        block += tx >> 5;
        tx &= 31u;
    }
    if (map_h == 64) {
        block += (ty >> 5) * 2u;
        ty &= 31u;
    }
    entry_addr = screen_base(v, cnt) + block * 0x800u +
                 (ty * 32u + tx) * 2u;
    entry = gpu_vram16(v, entry_addr);
    tile = entry & 0x3FFu;
    pal = (entry >> 12) & 0xFu;
    px = (unsigned)x & 7u;
    py = (unsigned)y & 7u;
    if ((entry & 0x0400u) != 0u) {
        px = 7u - px;
    }
    if ((entry & 0x0800u) != 0u) {
        py = 7u - py;
    }
    addr = char_base(v, cnt) + tile * (depth256 ? 64u : 32u) +
           py * (depth256 ? 8u : 4u) + (depth256 ? px : (px >> 1));
    packed = gpu_vram8(v, addr);
    if (depth256) {
        index = packed;
    } else {
        index = ((px & 1u) != 0u) ? (packed >> 4) : (packed & 0xFu);
    }
    if (index == 0u) {
        return 0;
    }
    if (depth256) {
        if ((v->dispcnt & 0x40000000u) != 0u) {
            unsigned slot = bg;
            if (bg < 2u && (cnt & 0x2000u) != 0u) {
                slot += 2u;
            }
            *color = gpu_ext_bg(v, slot, index);
        } else {
            *color = gpu_pal(v, 0, index);
        }
    } else {
        *color = gpu_pal(v, 0, pal * 16u + index);
    }
    return 1;
}

int gpu_bg_pixel(const gpu_view_t *v, unsigned bg, int x, int y,
                 uint16_t *color)
{
    const unsigned mode = v->dispcnt & 7u;
    int affine = 0;
    int extended = 0;

    switch (mode) {
    case 0u:
        break;
    case 1u:
        affine = bg == 2u || bg == 3u;
        break;
    case 2u:
        affine = bg >= 2u;
        break;
    case 3u:
        extended = bg == 3u;
        break;
    case 4u:
        affine = bg == 2u;
        extended = bg == 3u;
        break;
    case 5u:
        extended = bg >= 2u;
        break;
    default:
        return 0;
    }
    if (extended != 0) {
        return gpu_bg_ext_pixel(v, bg, x, y, color);
    }
    if (affine != 0) {
        return gpu_bg_affine_pixel(v, bg, x, y, color);
    }
    return text_pixel(v, bg, x, y, color);
}
