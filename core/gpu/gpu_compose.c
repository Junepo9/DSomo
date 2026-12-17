#include "gpu/gpu_internal.h"

typedef struct gpu_cand_t {
    int key;
    unsigned layer;
    uint16_t color;
    uint8_t semi;
} gpu_cand_t;

uint16_t gpu_compose_pixel(const gpu_view_t *v, uint8_t wm,
                           const uint16_t *bg_color,
                           const uint8_t *bg_valid, uint16_t obj_color,
                           int obj_valid, uint8_t obj_semi,
                           uint8_t obj_prio)
{
    gpu_cand_t best1;
    gpu_cand_t best2;
    const uint16_t backdrop = gpu_pal(v, 0, 0u);
    unsigned bg;

    best1.key = 0xFFFF;
    best1.layer = 5u;
    best1.color = backdrop;
    best1.semi = 0u;
    best2 = best1;
    for (bg = 0u; bg < 4u; ++bg) {
        const uint16_t cnt = gpu_reg16(v->gpu, v->engine, 0x08u + bg * 2u);
        gpu_cand_t c;

        if (bg_valid[bg] == 0u || (wm & (1u << bg)) == 0u) {
            continue;
        }
        c.key = (int)(((cnt & 3u) << 3) | (1u + bg));
        c.layer = bg;
        c.color = bg_color[bg];
        c.semi = 0u;
        if (c.key < best1.key) {
            best2 = best1;
            best1 = c;
        } else if (c.key < best2.key) {
            best2 = c;
        }
    }
    if (obj_valid != 0 && (wm & 0x10u) != 0u) {
        gpu_cand_t c;
        c.key = (int)(((unsigned)obj_prio << 3) | 0u);
        c.layer = 4u;
        c.color = obj_color;
        c.semi = obj_semi;
        if (c.key < best1.key) {
            best2 = best1;
            best1 = c;
        } else if (c.key < best2.key) {
            best2 = c;
        }
    }
    if ((wm & 0x20u) == 0u) {
        return best1.color;
    }
    if (best1.semi != 0u) {
        const uint16_t alpha = gpu_reg16(v->gpu, v->engine, 0x52u);
        return gpu_blend(best1.color, best2.color, alpha & 31u,
                         (alpha >> 8) & 31u);
    }
    {
        const uint16_t bld = gpu_reg16(v->gpu, v->engine, 0x50u);
        const unsigned mode = (bld >> 6) & 3u;
        const int t1 = (int)((bld >> best1.layer) & 1u);
        const int t2 = (int)((bld >> (8u + best2.layer)) & 1u);
        if (mode == 1u && t1 != 0 && t2 != 0) {
            const uint16_t alpha = gpu_reg16(v->gpu, v->engine, 0x52u);
            return gpu_blend(best1.color, best2.color, alpha & 31u,
                             (alpha >> 8) & 31u);
        }
        if ((mode == 2u || mode == 3u) && t1 != 0) {
            const unsigned evy =
                gpu_reg16(v->gpu, v->engine, 0x54u) & 31u;
            return gpu_brightness(best1.color, evy, mode == 2u);
        }
    }
    return best1.color;
}
