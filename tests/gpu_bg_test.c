#include <stdint.h>

#include "test_util.h"

#define IO_A 0x04000000u
#define IO_B 0x04001000u
#define VRAM9 0x06000000u
#define VRAM9_OBJ 0x06400000u

static void gpu_setup(void)
{
    nds_bus_reset(&g_nds->bus);
    nds_gpu_reset(&g_nds->gpu);
}

static void gr16(uint32_t base, uint32_t off, uint16_t v)
{
    nds_bus_write16(g_nds, 1, base + off, v);
}

static void gr32(uint32_t base, uint32_t off, uint32_t v)
{
    nds_bus_write32(g_nds, 1, base + off, v);
}

static void vram8(uint32_t addr, uint8_t v)
{
    g_nds->bus.vram[(addr - VRAM9) % NDS_VRAM_SIZE] = v;
}

static void vram16(uint32_t addr, uint16_t v)
{
    vram8(addr, (uint8_t)v);
    vram8(addr + 1u, (uint8_t)(v >> 8));
}

static void bg_pal(unsigned index, uint16_t color)
{
    g_nds->bus.palette[index * 2u] = (uint8_t)color;
    g_nds->bus.palette[index * 2u + 1u] = (uint8_t)(color >> 8);
}

static void render(void)
{
    nds_gpu_render_frame(&g_nds->gpu, &g_nds->bus);
}

static uint32_t px(unsigned x, unsigned y)
{
    return g_nds->gpu.framebuffer[y * 256u + x];
}

static void case_text_scroll_and_palettes(void)
{
    gpu_setup();
    gr32(IO_A, 0x00u, (1u << 16) | (1u << 8));
    gr16(IO_A, 0x08u, 1u << 2);
    vram16(VRAM9, 0u);
    vram8(VRAM9 + 0x4000u, 0x01u);
    vram8(VRAM9 + 0x4001u, 0x22u);
    bg_pal(0u, 0x7C00u);
    bg_pal(1u, 0x001Fu);
    bg_pal(2u, 0x03E0u);
    render();
    CHECK(px(0u, 0u) == NDS_RGBA8888(255u, 0u, 0u, 255u));
    CHECK(px(1u, 0u) == NDS_RGBA8888(0u, 0u, 255u, 255u));
    CHECK(px(2u, 0u) == NDS_RGBA8888(0u, 255u, 0u, 255u));
    gr16(IO_A, 0x10u, 1u);
    render();
    CHECK(px(0u, 0u) == NDS_RGBA8888(0u, 0u, 255u, 255u));
    CHECK(px(1u, 0u) == NDS_RGBA8888(0u, 255u, 0u, 255u));

    /* 256-color BG with reduced palette then extended palette slot 0. */
    gpu_setup();
    gr32(IO_A, 0x00u, (1u << 16) | (1u << 8));
    gr16(IO_A, 0x08u, (1u << 2) | (1u << 7) | (1u << 8));
    vram16(VRAM9 + 0x800u, 0u);
    vram8(VRAM9 + 0x4000u, 5u);
    bg_pal(5u, 0x03FFu);
    render();
    CHECK(px(0u, 0u) == NDS_RGBA8888(255u, 255u, 0u, 255u));
    gr32(IO_A, 0x00u, (1u << 30) | (1u << 16) | (1u << 8));
    vram16(VRAM9 + 0x90000u + 5u * 2u, 0x7FE0u);
    render();
    CHECK(px(0u, 0u) == NDS_RGBA8888(0u, 255u, 255u, 255u));
}

static void case_affine_bg(void)
{
    gpu_setup();
    gr32(IO_A, 0x00u, (1u << 16) | 2u | (1u << 10));
    gr16(IO_A, 0x0Cu, (1u << 8) | (2u << 2));
    vram8(VRAM9 + 0x4000u, 0u);
    vram8(VRAM9 + 0x8000u, 1u);
    vram8(VRAM9 + 0x8001u, 2u);
    bg_pal(1u, 0x001Fu);
    bg_pal(2u, 0x03E0u);
    gr16(IO_A, 0x20u, 0x0100u);
    gr16(IO_A, 0x22u, 0u);
    gr16(IO_A, 0x24u, 0u);
    gr16(IO_A, 0x26u, 0x0100u);
    gr32(IO_A, 0x28u, 0u);
    gr32(IO_A, 0x2Cu, 0u);
    render();
    CHECK(px(0u, 0u) == NDS_RGBA8888(255u, 0u, 0u, 255u));
    gr32(IO_A, 0x28u, 256u);
    render();
    CHECK(px(0u, 0u) == NDS_RGBA8888(0u, 255u, 0u, 255u));
}

static void case_engine_b_and_brightness(void)
{
    gpu_setup();
    gr32(IO_A, 0x00u, (1u << 16) | (1u << 8));
    gr16(IO_A, 0x08u, 1u << 2);
    vram16(VRAM9, 0u);
    vram8(VRAM9 + 0x4000u, 0x01u);
    bg_pal(1u, 0x001Fu);
    gr32(IO_B, 0x00u, (1u << 16) | (1u << 8));
    gr16(IO_B, 0x08u, 1u << 2);
    {
        const uint32_t bv = 0x06200000u;
        const uint32_t boff = (bv - VRAM9) % NDS_VRAM_SIZE;
        g_nds->bus.vram[(boff + 0u) % NDS_VRAM_SIZE] = 0u;
        g_nds->bus.vram[(boff + 1u) % NDS_VRAM_SIZE] = 0u;
        g_nds->bus.vram[(boff + 0x4000u) % NDS_VRAM_SIZE] = 0x01u;
    }
    g_nds->bus.palette[0x400u + 2u] = 0xE0u;
    g_nds->bus.palette[0x400u + 3u] = 0x03u;
    render();
    CHECK(px(0u, 0u) == NDS_RGBA8888(255u, 0u, 0u, 255u));
    CHECK(g_nds->gpu.framebuffer[192u * 256u] ==
          NDS_RGBA8888(0u, 255u, 0u, 255u));
    gr16(IO_A, 0x6Cu, (2u << 14) | 16u);
    render();
    CHECK(px(0u, 0u) == NDS_RGBA8888(0u, 0u, 0u, 255u));
    CHECK(g_nds->gpu.framebuffer[192u * 256u] ==
          NDS_RGBA8888(0u, 0u, 0u, 255u));
}

void run_gpu_bg_tests(void)
{
    SYS_CASE(case_text_scroll_and_palettes);
    SYS_CASE(case_affine_bg);
    SYS_CASE(case_engine_b_and_brightness);
}
