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

static void affine_params(const gpu_view_t *v, unsigned bg, int16_t *pa,
                          int16_t *pb, int16_t *pc, int16_t *pd,
                          int32_t *x0, int32_t *y0)
{
    const unsigned base = 0x20u + (bg - 2u) * 0x10u;
    *pa = (int16_t)gpu_reg16(v->gpu, v->engine, base);
    *pb = (int16_t)gpu_reg16(v->gpu, v->engine, base + 2u);
    *pc = (int16_t)gpu_reg16(v->gpu, v->engine, base + 4u);
    *pd = (int16_t)gpu_reg16(v->gpu, v->engine, base + 6u);
    *x0 = (int32_t)((uint32_t)gpu_reg16(v->gpu, v->engine, base + 0xAu)
                        << 16 |
                    gpu_reg16(v->gpu, v->engine, base + 8u));
    *y0 = (int32_t)((uint32_t)gpu_reg16(v->gpu, v->engine, base + 0xEu)
                        << 16 |
                    gpu_reg16(v->gpu, v->engine, base + 0xCu));
}

static int source_point(const gpu_view_t *v, unsigned bg, int x, int y,
                        int dim_w, int dim_h, int wrap, int64_t *sx,
                        int64_t *sy)
{
    int16_t pa, pb, pc, pd;
    int32_t x0, y0;

    affine_params(v, bg, &pa, &pb, &pc, &pd, &x0, &y0);
    *sx = ((int64_t)x0 + (int64_t)pb * y + (int64_t)pa * x) / 256;
    *sy = ((int64_t)y0 + (int64_t)pd * y + (int64_t)pc * x) / 256;
    if (*sx < 0 || *sy < 0 || *sx >= dim_w || *sy >= dim_h) {
        if (wrap == 0) {
            return 0;
        }
        *sx %= dim_w;
        *sy %= dim_h;
        if (*sx < 0) {
            *sx += dim_w;
        }
        if (*sy < 0) {
            *sy += dim_h;
        }
    }
    return 1;
}

int gpu_bg_affine_pixel(const gpu_view_t *v, unsigned bg, int x, int y,
                        uint16_t *color)
{
    const uint16_t cnt = gpu_reg16(v->gpu, v->engine, 0x08u + bg * 2u);
    const int dim = 128 << (cnt >> 14);
    const uint32_t screen =
        vram_base(v) + ((uint32_t)((cnt >> 8) & 0x1Fu)) * 0x4000u;
    const uint32_t chars = char_base(v, cnt);
    int64_t sx;
    int64_t sy;
    uint32_t map;
    unsigned index;
    uint32_t addr;

    if (source_point(v, bg, x, y, dim, dim, (cnt & 0x2000u) != 0u, &sx,
                     &sy) == 0) {
        return 0;
    }
    map = screen + ((uint32_t)(sy >> 3) * (uint32_t)(dim >> 3) +
                    (uint32_t)(sx >> 3));
    index = gpu_vram8(v, map);
    addr = chars + index * 64u + ((uint32_t)sy & 7u) * 8u +
           ((uint32_t)sx & 7u);
    index = gpu_vram8(v, addr);
    if (index == 0u) {
        return 0;
    }
    if ((v->dispcnt & 0x40000000u) != 0u) {
        *color = gpu_ext_bg(v, bg, index);
    } else {
        *color = gpu_pal(v, 0, index);
    }
    return 1;
}

static int ext_tile_pixel(const gpu_view_t *v, unsigned bg, int x, int y,
                          uint16_t cnt, uint16_t *color)
{
    const int dim = 128 << (cnt >> 14);
    const uint32_t screen =
        vram_base(v) + ((uint32_t)((cnt >> 8) & 0x1Fu)) * 0x800u;
    const uint32_t chars = char_base(v, cnt);
    int64_t sx;
    int64_t sy;
    uint16_t entry;
    unsigned tile;
    unsigned pal;
    unsigned index;
    uint32_t addr;

    if (source_point(v, bg, x, y, dim, dim, (cnt & 0x2000u) != 0u, &sx,
                     &sy) == 0) {
        return 0;
    }
    entry = gpu_vram16(v, screen + ((uint32_t)(sy >> 3) *
                                       (uint32_t)(dim >> 3) +
                                   (uint32_t)(sx >> 3)) * 2u);
    tile = entry & 0x3FFu;
    pal = (entry >> 12) & 0xFu;
    addr = chars + tile * 64u + ((uint32_t)sy & 7u) * 8u +
           ((uint32_t)sx & 7u);
    index = gpu_vram8(v, addr);
    if (index == 0u) {
        return 0;
    }
    if ((v->dispcnt & 0x40000000u) != 0u) {
        unsigned slot = bg;
        if (bg < 2u && (cnt & 0x2000u) != 0u) {
            slot += 2u;
        }
        *color = gpu_ext_bg(v, slot, index);
    } else {
        *color = gpu_pal(v, 0, pal * 16u + (index & 0xFu));
    }
    return 1;
}

int gpu_bg_ext_pixel(const gpu_view_t *v, unsigned bg, int x, int y,
                     uint16_t *color)
{
    static const int widths[4] = {128, 256, 512, 512};
    static const int heights[4] = {128, 256, 256, 512};
    const uint16_t cnt = gpu_reg16(v->gpu, v->engine, 0x08u + bg * 2u);
    uint32_t base;
    int w;
    int h;
    int64_t sx;
    int64_t sy;
    uint16_t value;
    unsigned index;

    if ((cnt & 0x80u) == 0u) {
        return ext_tile_pixel(v, bg, x, y, cnt, color);
    }
    w = widths[(cnt >> 14) & 3u];
    h = heights[(cnt >> 14) & 3u];
    if (source_point(v, bg, x, y, w, h, (cnt & 0x2000u) != 0u, &sx,
                     &sy) == 0) {
        return 0;
    }
    {
        const uint32_t linear =
            (uint32_t)sy * (uint32_t)w + (uint32_t)sx;
        base = vram_base(v) +
               ((uint32_t)((cnt >> 8) & 0x1Fu)) * 0x4000u +
               (((cnt & 0x04u) != 0u) ? linear * 2u : linear);
    }
    if ((cnt & 0x04u) != 0u) {
        value = gpu_vram16(v, base);
        if ((value & 0x8000u) == 0u) {
            return 0;
        }
        *color = value & 0x7FFFu;
        return 1;
    }
    index = gpu_vram8(v, base);
    if (index == 0u) {
        return 0;
    }
    if ((v->dispcnt & 0x40000000u) != 0u) {
        *color = gpu_ext_bg(v, bg, index);
    } else {
        *color = gpu_pal(v, 0, index);
    }
    return 1;
}
