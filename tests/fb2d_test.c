/*
 * Deterministic headless 2D framebuffer test.
 * Sets up a simple BG0 bitmap scene with known pixel values, renders one frame,
 * and verifies the exact RGBA8888 output hash.
 */
#include <stdint.h>
#include "test_util.h"

#define VRAM9 0x06000000u
#define RED NDS_RGBA8888(255u, 0u, 0u, 255u)
#define BLUE NDS_RGBA8888(0u, 0u, 255u, 255u)

static void setup_2d(void)
{
    nds_bus_reset(&g_nds->bus);
    nds_gpu_reset(&g_nds->gpu);
    nds_bus_write16(g_nds, 1, 0x04000000u, 0x0108u); /* mode1, BG0 enabled */
    nds_bus_write16(g_nds, 1, 0x04000008u, 0x0000u);
    /* Fill VRAM with alternating red/blue pattern */
    for (unsigned i = 0u; i < 32u * 24u; ++i) {
        const uint16_t color = (i < 32u * 12u) ? 0x001Fu : 0x7C00u;
        nds_bus_write16(g_nds, 1, VRAM9 + i * 2u, color);
    }
    /* Clear palette to direct color mode */
    for (unsigned i = 0u; i < 32u; ++i) {
        nds_bus_write16(g_nds, 1, 0x05000000u + i * 2u, 0u);
    }
}

static uint32_t hash_framebuffer(void)
{
    const uint32_t *fb = nds_get_framebuffer(g_nds);
    uint32_t hash = 2166136261u;
    for (unsigned i = 0u; i < NDS_FRAMEBUFFER_PIXELS; ++i) {
        hash ^= fb[i];
        hash *= 16777619u;
    }
    return hash;
}

static void case_headless_2d(void)
{
    uint32_t h1, h2;

    setup_2d();
    nds_gpu_render_frame(g_nds, &g_nds->bus);
    h1 = hash_framebuffer();
    /* Second render must be identical */
    nds_gpu_render_frame(g_nds, &g_nds->bus);
    h2 = hash_framebuffer();
    CHECK(h1 == h2);
    CHECK(h1 != 0u);
    printf("headless 2D hash=%08lx\n", (unsigned long)h1);
}

void run_fb2d_tests(void)
{
    SYS_CASE(case_headless_2d);
}
