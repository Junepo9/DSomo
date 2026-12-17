#include "gpu/gpu_internal.h"
#include "gpu/gpu3d.h"

#include <stddef.h>
#include <string.h>

static int map_reg(uint32_t off, unsigned *engine, unsigned *rel)
{
    if (off < 0x70u) {
        *engine = GPU_ENGINE_A;
        *rel = off;
        return 1;
    }
    if (off >= 0x1000u && off < 0x1070u) {
        *engine = GPU_ENGINE_B;
        *rel = off - 0x1000u;
        return 1;
    }
    return 0;
}

/* 3D register window (0x320-0x3FF) and the GXFIFO port (0x400-0x43F). */
static int map3d(uint32_t off, unsigned *rel)
{
    if (off >= NDS_GPU3D_REG_BASE && off < NDS_GPU3D_FIFO_BASE) {
        *rel = off - NDS_GPU3D_REG_BASE;
        return 1;
    }
    if (off >= NDS_GPU3D_FIFO_BASE &&
        off < NDS_GPU3D_FIFO_BASE + NDS_GPU3D_FIFO_BYTES) {
        *rel = NDS_GPU3D_REG_BYTES + (off - NDS_GPU3D_FIFO_BASE);
        return 1;
    }
    return 0;
}

int nds_gpu_handles_io(uint32_t off)
{
    unsigned engine;
    unsigned rel;

    if (map3d(off, &rel) != 0) {
        return 1;
    }
    if (map_reg(off, &engine, &rel) == 0 || rel >= NDS_GPU_REG_BYTES) {
        return 0;
    }
    /* 0x004 DISPSTAT and 0x1004 belong to the LCD status block. */
    return (rel < 0x04u) || (rel >= 0x08u);
}

uint32_t nds_gpu_io_read(const nds_gpu_t *gpu, uint32_t off, unsigned size)
{
    unsigned engine;
    unsigned rel;
    uint32_t value = 0u;
    unsigned i;

    if (gpu == NULL) {
        return 0u;
    }
    if (map3d(off, &rel) != 0) {
        for (i = 0u; i < size && rel + i < NDS_GPU3D_REG_BYTES; ++i) {
            value |= (uint32_t)gpu->regs3d[rel + i] << (i * 8u);
        }
        return value;
    }
    if (map_reg(off, &engine, &rel) == 0) {
        return 0u;
    }
    for (i = 0u; i < size && rel + i < NDS_GPU_REG_BYTES; ++i) {
        value |= (uint32_t)gpu->regs[engine][rel + i] << (i * 8u);
    }
    return value;
}

void nds_gpu_io_write(nds_gpu_t *gpu, uint32_t off, uint32_t value,
                      unsigned size)
{
    unsigned engine;
    unsigned rel;
    unsigned i;

    if (gpu == NULL) {
        return;
    }
    if (map3d(off, &rel) != 0) {
        if (rel >= NDS_GPU3D_REG_BYTES) {
            if (gpu->g3d != NULL && size == 4u) {
                (void)gpu3d_push_command(gpu->g3d, value);
            }
            return;
        }
        for (i = 0u; i < size && rel + i < NDS_GPU3D_REG_BYTES; ++i) {
            gpu->regs3d[rel + i] = (uint8_t)(value >> (i * 8u));
        }
        return;
    }
    if (map_reg(off, &engine, &rel) == 0) {
        return;
    }
    for (i = 0u; i < size && rel + i < NDS_GPU_REG_BYTES; ++i) {
        gpu->regs[engine][rel + i] = (uint8_t)(value >> (i * 8u));
    }
}

uint32_t gpu_reg32(const nds_gpu_t *gpu, unsigned engine, unsigned off)
{
    if (gpu == NULL || engine > 1u || off + 3u >= NDS_GPU_REG_BYTES) {
        return 0u;
    }
    return (uint32_t)gpu->regs[engine][off] |
           ((uint32_t)gpu->regs[engine][off + 1u] << 8) |
           ((uint32_t)gpu->regs[engine][off + 2u] << 16) |
           ((uint32_t)gpu->regs[engine][off + 3u] << 24);
}

uint16_t gpu_reg16(const nds_gpu_t *gpu, unsigned engine, unsigned off)
{
    if (gpu == NULL || engine > 1u || off + 1u >= NDS_GPU_REG_BYTES) {
        return 0u;
    }
    return (uint16_t)(gpu->regs[engine][off] |
                      ((uint16_t)gpu->regs[engine][off + 1u] << 8));
}

uint8_t gpu_reg8(const nds_gpu_t *gpu, unsigned engine, unsigned off)
{
    if (gpu == NULL || engine > 1u || off >= NDS_GPU_REG_BYTES) {
        return 0u;
    }
    return gpu->regs[engine][off];
}

void gpu_view_init(gpu_view_t *v, const nds_gpu_t *gpu,
                   const nds_bus_t *bus, unsigned engine)
{
    if (v == NULL) {
        return;
    }
    memset(v, 0, sizeof(*v));
    v->gpu = gpu;
    v->bus = bus;
    v->engine = engine;
    v->dispcnt = gpu_reg32(gpu, engine, 0x00u);
}

static uint32_t vram_offset(uint32_t addr)
{
    uint32_t off = addr - UINT32_C(0x06000000);
    if (off >= UINT32_C(0x80000)) {
        off %= NDS_VRAM_SIZE;
    }
    return off;
}

uint8_t gpu_vram8(const gpu_view_t *v, uint32_t addr)
{
    if (v == NULL || v->bus == NULL) {
        return 0u;
    }
    return v->bus->vram[vram_offset(addr)];
}

uint16_t gpu_vram16(const gpu_view_t *v, uint32_t addr)
{
    return (uint16_t)gpu_vram8(v, addr) |
           ((uint16_t)gpu_vram8(v, addr + 1u) << 8);
}

uint16_t gpu_pal(const gpu_view_t *v, int obj, unsigned index)
{
    const uint32_t base = (v->engine == GPU_ENGINE_B ? 0x400u : 0u) +
                          (obj != 0 ? 0x200u : 0u) +
                          ((index & 0x1FFu) * 2u);
    return (uint16_t)(v->bus->palette[base] |
                      ((uint16_t)v->bus->palette[base + 1u] << 8));
}

uint16_t gpu_ext_bg(const gpu_view_t *v, unsigned slot, unsigned index)
{
    const uint32_t base = GPU_EXT_BG_BASE +
                          (v->engine == GPU_ENGINE_B ? 0x0A000u : 0u);
    const uint32_t off = base + (slot & 3u) * 0x2000u +
                         ((index & 0xFFu) * 2u);
    return (uint16_t)(v->bus->vram[off] |
                      ((uint16_t)v->bus->vram[off + 1u] << 8));
}

uint16_t gpu_ext_obj(const gpu_view_t *v, unsigned pal, unsigned index)
{
    const uint32_t base = GPU_EXT_OBJ_BASE +
                          (v->engine == GPU_ENGINE_B ? 0x0A000u : 0u);
    const uint32_t off = base + (pal & 15u) * 0x200u +
                         ((index & 0xFFu) * 2u);
    return (uint16_t)(v->bus->vram[off] |
                      ((uint16_t)v->bus->vram[off + 1u] << 8));
}
