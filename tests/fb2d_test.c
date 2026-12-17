#include <stdint.h>

#include "test_util.h"

#define IO_A 0x04000000u
#define VRAM9 0x06000000u
#define RED NDS_RGBA8888(255u, 0u, 0u, 255u)
#define BLUE NDS_RGBA8888(0u, 0u, 255u, 255u)

static uint32_t fnv1a(const uint32_t *data, unsigned n)
{
    uint32_t h = 2166136261u;
    unsigned i;

    for (i = 0u; i < n; ++i) {
        h ^= data[i];
        h *= 16777619u;
    }
    return h;
}

static void vram16(uint32_t addr, uint16_t v)
{
    const unsigned off = (addr - VRAM9) % NDS_VRAM_SIZE;
    g_nds->bus.vram[off] = (uint8_t)v;
    g_nds->bus.vram[off + 1u] = (uint8_t)(v >> 8);
}

static void pal16(unsigned index, uint16_t v)
{
    g_nds->bus.palette[index * 2u] = (uint8_t)v;
    g_nds->bus.palette[index * 2u + 1u] = (uint8_t)(v >> 8);
}

/*
 * Deterministic 2D scene: a 256x192 text BG0 whose left half is palette entry
 * 1 and right half entry 2, plus a 16x16 sprite at the centre. The pixel hash
 * below is the CI anchor that catches accidental 2D compositor regressions.
 */
static void build_scene(void)
{
    unsigned i;

    nds_bus_reset(&g_nds->bus);
    nds_gpu_reset(&g_nds->gpu);
    /* Mode 0, BG0 and OBJ enabled, OBJ 1D mapping. */
    nds_bus_write32(g_nds, 1, IO_A, (1u << 16) | (1u << 8) | (1u << 12));
    nds_bus_write16(g_nds, 1, IO_A + 0x08u, 0x0004u); /* char base 1 */
    for (i = 0u; i < 32u * 24u; ++i) {
        vram16(VRAM9 + i * 2u, (uint16_t)((i % 32u) < 16u ? 0u : 1u));
    }
    /* Char base 1: tile 0 is all palette index 1, tile 1 all index 2. */
    for (i = 0u; i < 32u; i += 2u) {
        vram16(VRAM9 + 0x4000u + i, 0x1111u);
        vram16(VRAM9 + 0x4020u + i, 0x2222u);
    }
    pal16(0u, 0x0000u);
    pal16(1u, 0x001Fu);
    pal16(2u, 0x7C00u);
    pal16(0x101u, 0x03E0u);

    /* OAM entry 0: 16x16 sprite at (120, 88), tile 0, palette 0. */
    g_nds->bus.oam[0] = 88u;
    g_nds->bus.oam[1] = 120u;
    g_nds->bus.oam[2] = 0u;
    g_nds->bus.oam[3] = 0u;
    g_nds->bus.oam[4] = 0u;
    g_nds->bus.oam[5] = 0x00u;
}

static void case_2d_framebuffer_hash(void)
{
    uint32_t h1;
    uint32_t h2;
    unsigned i;
    int blank = 1;

    build_scene();
    nds_gpu_render_frame(&g_nds->gpu, &g_nds->bus);
    for (i = 0u; i < NDS_FRAMEBUFFER_PIXELS; ++i) {
        if (g_nds->gpu.framebuffer[i] != NDS_OPAQUE_BLACK) {
            blank = 0;
            break;
        }
    }
    CHECK(blank == 0);
    CHECK(g_nds->gpu.framebuffer[0] == RED);
    CHECK(g_nds->gpu.framebuffer[200] == BLUE);
    CHECK(g_nds->gpu.framebuffer[96 * 256 + 0] == RED);
    CHECK(g_nds->gpu.framebuffer[96 * 256 + 255] == BLUE);
    /* The bottom screen has no enabled layers and stays black. */
    CHECK(g_nds->gpu.framebuffer[192 * 256 + 128] == NDS_OPAQUE_BLACK);
    h1 = fnv1a(g_nds->gpu.framebuffer, NDS_FRAMEBUFFER_PIXELS);
    build_scene();
    nds_gpu_render_frame(&g_nds->gpu, &g_nds->bus);
    h2 = fnv1a(g_nds->gpu.framebuffer, NDS_FRAMEBUFFER_PIXELS);
    CHECK(h1 == h2);
    printf("fb2d: scene hash=%08lx\n", (unsigned long)h1);
}

void run_fb2d_tests(void)
{
    SYS_CASE(case_2d_framebuffer_hash);
}
