#include "gpu/gpu3d.h"
#include "gpu/gpu_internal.h"

#define SCREEN_W 256
#define SCREEN_H 192

static uint32_t rgb555_to_rgba(uint32_t c, unsigned alpha)
{
    const unsigned r = c & 31u;
    const unsigned g = (c >> 5) & 31u;
    const unsigned b = (c >> 10) & 31u;
    return ((uint32_t)((r << 3) | (r >> 2))) |
           ((uint32_t)((g << 3) | (g >> 2)) << 8) |
           ((uint32_t)((b << 3) | (b >> 2)) << 16) |
           ((uint32_t)(alpha & 0xFFu) << 24);
}

static void sync_registers(nds_gpu_t *gpu, gpu3d_t *g3d)
{
    unsigned i;

    g3d->fog_color = rgb555_to_rgba(gpu_reg16(gpu, GPU_ENGINE_A, 0x58u),
                                    255u);
    g3d->fog_offset = gpu_reg16(gpu, GPU_ENGINE_A, 0x5Cu) & 0xFFFu;
    /* TOON_TABLE lives at 0x04000360, offset 0x40 in the 3D register block. */
    for (i = 0u; i < 32u; ++i) {
        const uint8_t *t = &gpu->regs3d[0x40u + i * 2u];
        g3d->toon_table[i] = (uint32_t)((unsigned)t[0] | ((unsigned)t[1] << 8));
    }
}

void nds_gpu3d_render(nds_gpu_t *gpu, const nds_bus_t *bus)
{
    gpu3d_t *g3d;
    unsigned i;

    if (gpu == NULL || bus == NULL || gpu->layer3d == NULL) {
        return;
    }
    g3d = gpu->g3d;
    gpu->has3d = 0u;
    if ((gpu_reg16(gpu, GPU_ENGINE_A, 0x00u) & 0x0008u) == 0u) {
        return; /* BG0 is not the 3D layer */
    }
    if ((gpu_reg16(gpu, GPU_ENGINE_A, 0x60u) & 0x0001u) == 0u) {
        return;
    }
    g3d->disp3dcnt = gpu_reg16(gpu, GPU_ENGINE_A, 0x60u);
    sync_registers(gpu, g3d);
    gpu3d_begin_frame(g3d);
    gpu3d_cache_clear(g3d);
    gpu3d_execute(g3d, bus);
    for (i = 0u; i < (unsigned)(SCREEN_W * SCREEN_H); ++i) {
        gpu->layer3d[i] = 0u;
    }
    for (i = 0u; i < (unsigned)(SCREEN_W * SCREEN_H); ++i) {
        gpu->zbuf3d[i] = 0x7FFFu;
    }
    for (i = 0u; i < g3d->poly_count; ++i) {
        gpu3d_raster_poly(g3d, bus, &g3d->polys[i], gpu->layer3d,
                          gpu->zbuf3d);
    }
    if ((g3d->disp3dcnt & 0x0020u) != 0u) {
        gpu3d_edge_mark(gpu->layer3d, gpu->zbuf3d);
    }
    gpu->has3d = g3d->poly_count > 0u ? 1u : 0u;
}
