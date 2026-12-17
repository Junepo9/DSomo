#include "gpu/gpu_internal.h"

#include <stddef.h>

static const uint8_t obj_dims[3][4][2] = {
    {{8, 8}, {16, 16}, {32, 32}, {64, 64}},
    {{16, 8}, {32, 8}, {32, 16}, {64, 32}},
    {{8, 16}, {8, 32}, {16, 32}, {32, 64}},
};

static uint16_t oam16(const nds_bus_t *bus, unsigned engine, uint32_t off)
{
    const uint8_t *oam = bus->oam + (engine == GPU_ENGINE_B ? 0x400u : 0u);
    return (uint16_t)(oam[off & 0x3FFu] |
                      ((uint16_t)oam[(off + 1u) & 0x3FFu] << 8));
}

static void obj_affine(const nds_bus_t *bus, unsigned engine, unsigned index,
                       int *pa, int *pb, int *pc, int *pd)
{
    const uint32_t base = (index & 31u) * 0x20u;
    *pa = (int16_t)oam16(bus, engine, base + 0x06u);
    *pb = (int16_t)oam16(bus, engine, base + 0x0Eu);
    *pc = (int16_t)oam16(bus, engine, base + 0x16u);
    *pd = (int16_t)oam16(bus, engine, base + 0x1Eu);
}

static int obj_tile_pixel(const gpu_view_t *v, uint32_t obj_base,
                          uint16_t a0, uint16_t a2, int tiles_w, int sx,
                          int sy, uint16_t *color)
{
    const int depth256 = (a0 & 0x2000u) != 0u;
    const unsigned tile_bytes = depth256 ? 64u : 32u;
    const unsigned tile = a2 & 0x3FFu;
    const unsigned pal = (a2 >> 12) & 0xFu;
    const unsigned tx = (unsigned)sx >> 3;
    const unsigned ty = (unsigned)sy >> 3;
    const unsigned px = (unsigned)sx & 7u;
    const unsigned py = (unsigned)sy & 7u;
    uint32_t addr;
    uint8_t packed;
    unsigned index;

    if ((v->dispcnt & 0x0010u) != 0u) {
        const unsigned n = tile + tx + ty * (unsigned)tiles_w;
        addr = obj_base + n * tile_bytes;
    } else {
        const unsigned n = tile + tx + ty * 32u;
        addr = obj_base + (n & 31u) * tile_bytes +
               (n >> 5) * 32u * tile_bytes;
    }
    packed = gpu_vram8(v, addr + py * (depth256 ? 8u : 4u) +
                              (depth256 ? px : (px >> 1)));
    index = depth256 ? packed
                     : (((px & 1u) != 0u) ? (packed >> 4) : (packed & 0xFu));
    if (index == 0u) {
        return 0;
    }
    if (depth256) {
        *color = (v->dispcnt & 0x80000000u) != 0u
                     ? gpu_ext_obj(v, pal, index)
                     : gpu_pal(v, 1, index);
    } else {
        *color = gpu_pal(v, 1, pal * 16u + index);
    }
    return 1;
}

static int obj_bitmap_pixel(const gpu_view_t *v, uint32_t obj_base,
                            uint16_t a2, int sx, int sy, uint16_t *color)
{
    const unsigned width = (v->dispcnt & 0x20u) != 0u ? 256u : 128u;
    const unsigned tile = a2 & 0x3FFu;
    const unsigned boundary = (v->dispcnt & 0x20u) != 0u ? 256u : 128u;
    uint32_t addr;

    if ((v->dispcnt & 0x40u) != 0u) {
        addr = obj_base + tile * boundary +
               (uint32_t)(sy * 8 + sx) * 2u;
    } else {
        addr = obj_base + (tile * 8u + (unsigned)sy) * width * 2u +
               (unsigned)sx * 2u;
    }
    {
        const uint16_t value = gpu_vram16(v, addr);
        if ((value & 0x8000u) == 0u) {
            return 0;
        }
        *color = value & 0x7FFFu;
    }
    return 1;
}

void gpu_obj_line(const gpu_view_t *v, int y, uint16_t *colors,
                  uint8_t *semi, uint8_t *window, uint8_t *prio_out)
{
    uint16_t best[NDS_SCREEN_WIDTH];
    const uint32_t obj_base =
        (v->engine == GPU_ENGINE_B ? UINT32_C(0x06600000)
                                   : UINT32_C(0x06400000));
    const uint16_t mosaic = gpu_reg16(v->gpu, v->engine, 0x4Cu);
    unsigned n;
    unsigned x;

    for (x = 0u; x < NDS_SCREEN_WIDTH; ++x) {
        colors[x] = 0u;
        best[x] = 0xFFFFu;
        semi[x] = 0u;
        window[x] = 0u;
        prio_out[x] = 0xFFu;
    }
    for (n = 0u; n < 128u; ++n) {
        const uint16_t a0 = oam16(v->bus, v->engine, n * 8u);
        const uint16_t a1 = oam16(v->bus, v->engine, n * 8u + 2u);
        const uint16_t a2 = oam16(v->bus, v->engine, n * 8u + 4u);
        const unsigned shape = a0 >> 14;
        const unsigned sz = (a0 >> 12) & 3u;
        const int affine = (a0 & 0x0100u) != 0u;
        const unsigned mode = (a0 >> 10) & 3u;
        const int bw = obj_dims[shape == 3u ? 0u : shape][sz][0];
        const int bh = obj_dims[shape == 3u ? 0u : shape][sz][1];
        const int w = affine ? bw * 2 : bw;
        const int h = affine ? bh * 2 : bh;
        const int xpos = (int16_t)((a1 & 0x1FFu) << 7) >> 7;
        const int ypos = (int16_t)(((a1 >> 16) & 0x1FFu) << 7) >> 7;
        const int cy = y - ypos;
        const int prio = ((int)((a2 >> 10) & 3u)) * 128 + (int)n;
        int pa = 0x100, pb = 0, pc = 0, pd = 0x100;
        int cx;

        if (shape == 3u || (a0 & 0x0200u) != 0u || cy < 0 || cy >= h) {
            continue;
        }
        if (affine) {
            obj_affine(v->bus, v->engine, (a1 >> 9) & 0x1Fu, &pa, &pb, &pc,
                       &pd);
        }
        for (cx = xpos; cx < xpos + w; ++cx) {
            int dx = cx - xpos;
            int sx;
            int sy;
            uint16_t color = 0u;
            int hit;

            if (cx < 0 || cx >= (int)NDS_SCREEN_WIDTH) {
                continue;
            }
            if (affine) {
                sx = ((pa * (dx - w / 2) + pb * (cy - h / 2)) >> 8) + bw / 2;
                sy = ((pc * (dx - w / 2) + pd * (cy - h / 2)) >> 8) + bh / 2;
            } else {
                sx = dx;
                sy = cy;
                if ((a1 & 0x1000u) != 0u) {
                    sx = bw - 1 - sx;
                }
                if ((a1 & 0x2000u) != 0u) {
                    sy = bh - 1 - sy;
                }
            }
            if (sx < 0 || sy < 0 || sx >= bw || sy >= bh) {
                continue;
            }
            if ((a0 & 0x1000u) != 0u) {
                const unsigned mh = ((mosaic >> 8) & 0xFu) + 1u;
                const unsigned mv = ((mosaic >> 12) & 0xFu) + 1u;
                sx -= sx % (int)mh;
                sy -= sy % (int)mv;
            }
            if (mode == 3u) {
                hit = obj_bitmap_pixel(v, obj_base, a2, sx, sy, &color);
            } else {
                hit = obj_tile_pixel(v, obj_base, a0, a2, (bw + 7) / 8, sx,
                                     sy, &color);
            }
            if (hit == 0) {
                continue;
            }
            if (mode == 2u) {
                window[cx] = 1u;
                continue;
            }
            if (prio < (int)best[cx]) {
                best[cx] = (uint16_t)prio;
                colors[cx] = color;
                semi[cx] = mode == 1u ? 1u : 0u;
                prio_out[cx] = (uint8_t)((a2 >> 10) & 3u);
            }
        }
    }
}
