#include <stdint.h>

#include "test_util.h"

#define IO_A 0x04000000u
#define VRAM0 0x06000000u

static void setup(void)
{
    nds_bus_reset(&g_nds->bus);
    nds_gpu_reset(&g_nds->gpu);
}

static void gr16(uint32_t off, uint16_t v)
{
    nds_bus_write16(g_nds, 1, IO_A + off, v);
}

static void gr32(uint32_t off, uint32_t v)
{
    nds_bus_write32(g_nds, 1, IO_A + off, v);
}

static void v8(uint32_t off, uint8_t v)
{
    g_nds->bus.vram[off % NDS_VRAM_SIZE] = v;
}

static void pal(unsigned index, uint16_t color)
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

static void oam16(unsigned off, uint16_t v)
{
    g_nds->bus.oam[off] = (uint8_t)v;
    g_nds->bus.oam[off + 1u] = (uint8_t)(v >> 8);
}

static void make_bg0_bg1(void)
{
    setup();
    gr32(0x00u, (1u << 16) | (1u << 8) | (1u << 9) | (1u << 12));
    gr16(0x08u, 2u | (1u << 2));
    gr16(0x0Au, 1u | (1u << 2) | (1u << 8));
    v8(0u, 0u);
    v8(0x800u, 1u);
    v8(0x4000u, 0x01u);
    v8(0x4020u, 0x02u);
    pal(1u, 0x001Fu);
    pal(2u, 0x03E0u);
    /* 8x8 4bpp OBJ tile 0 at engine A OBJ VRAM (offset 0x28000). */
    v8(0x28000u, 0x01u);
    pal(0x100u + 1u, 0x001Fu);
    {
        unsigned n;
        for (n = 0u; n < 128u; ++n) {
            oam16(n * 8u, 1u << 9); /* Hide all reset/default OAM entries. */
        }
    }
}

static void case_priority_and_obj(void)
{
    make_bg0_bg1();
    render();
    CHECK(px(0u, 0u) == NDS_RGBA8888(0u, 255u, 0u, 255u));
    oam16(0u, 0u);
    oam16(2u, 0u);
    oam16(4u, 1u << 10);
    render();
    CHECK(px(0u, 0u) == NDS_RGBA8888(255u, 0u, 0u, 255u));
    oam16(4u, 2u << 10);
    render();
    CHECK(px(0u, 0u) == NDS_RGBA8888(0u, 255u, 0u, 255u));
}

static void case_semi_blend_and_window(void)
{
    make_bg0_bg1();
    oam16(0u, 1u << 10);
    oam16(2u, 0u);
    oam16(4u, 1u << 10);
    gr16(0x50u, (1u << 6) | (1u << 4) | (1u << 9));
    gr16(0x52u, 8u | (8u << 8));
    render();
    CHECK(px(0u, 0u) == NDS_RGBA8888(123u, 123u, 0u, 255u));

    setup();
    gr32(0x00u, (1u << 16) | (1u << 8) | (1u << 9) | (1u << 13));
    gr16(0x08u, 0u | (1u << 2));
    gr16(0x0Au, 1u | (1u << 2) | (1u << 8));
    v8(0u, 0u);
    v8(0x800u, 1u);
    v8(0x4000u, 0x01u);
    v8(0x4020u, 0x02u);
    v8(0x4022u, 0x22u);
    pal(1u, 0x001Fu);
    pal(2u, 0x03E0u);
    gr16(0x40u, 4u);
    gr16(0x44u, 0u);
    gr16(0x48u, 0x01u);
    gr16(0x4Au, 0x02u);
    render();
    CHECK(px(0u, 0u) == NDS_RGBA8888(255u, 0u, 0u, 255u));
    CHECK(px(5u, 0u) == NDS_RGBA8888(0u, 255u, 0u, 255u));
}

static void case_mosaic_and_sprite_sizes(void)
{
    unsigned shape;
    unsigned size;

    setup();
    gr32(0x00u, (1u << 16) | (1u << 8));
    gr16(0x08u, (1u << 2) | (1u << 6));
    v8(0u, 0u);
    v8(0x4000u, 0x21u);
    pal(1u, 0x001Fu);
    pal(2u, 0x03E0u);
    gr16(0x4Cu, 1u);
    render();
    CHECK(px(0u, 0u) == NDS_RGBA8888(255u, 0u, 0u, 255u));
    CHECK(px(1u, 0u) == NDS_RGBA8888(255u, 0u, 0u, 255u));

    setup();
    gr32(0x00u, (1u << 16) | (1u << 12));
    v8(0x28000u, 0x01u);
    pal(0x100u + 1u, 0x001Fu);
    for (shape = 0u; shape < 3u; ++shape) {
        for (size = 0u; size < 4u; ++size) {
            oam16(0u, (uint16_t)((shape << 14) | (size << 12)));
            oam16(2u, 0u);
            oam16(4u, 0u);
            render();
            CHECK(px(0u, 0u) == NDS_RGBA8888(255u, 0u, 0u, 255u));
        }
    }
}

void run_gpu_obj_tests(void)
{
    SYS_CASE(case_priority_and_obj);
    SYS_CASE(case_semi_blend_and_window);
    SYS_CASE(case_mosaic_and_sprite_sizes);
}
