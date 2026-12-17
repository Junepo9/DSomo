#include <stdint.h>

#include "test_util.h"

#define IO_A 0x04000000u
#define IO_B 0x04001000u
#define VRAM9 0x06000000u
#define RED NDS_RGBA8888(255u, 0u, 0u, 255u)
#define GREEN NDS_RGBA8888(0u, 255u, 0u, 255u)
#define BLACK NDS_RGBA8888(0u, 0u, 0u, 255u)

static void setup(void)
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

static void v8(uint32_t addr, uint8_t v)
{
    g_nds->bus.vram[(addr - VRAM9) % NDS_VRAM_SIZE] = v;
}

static void v16(uint32_t addr, uint16_t v)
{
    v8(addr, (uint8_t)v);
    v8(addr + 1u, (uint8_t)(v >> 8));
}

static void pal(unsigned index, uint16_t color)
{
    g_nds->bus.palette[index * 2u] = (uint8_t)color;
    g_nds->bus.palette[index * 2u + 1u] = (uint8_t)(color >> 8);
}

static void oam16(unsigned engine, unsigned off, uint16_t v)
{
    const unsigned base = engine == 0u ? 0u : 0x400u;
    g_nds->bus.oam[base + (off & 0x3FFu)] = (uint8_t)v;
    g_nds->bus.oam[base + ((off + 1u) & 0x3FFu)] = (uint8_t)(v >> 8);
}

static void hide_oam(unsigned engine)
{
    unsigned n;
    for (n = 0u; n < 128u; ++n) {
        oam16(engine, n * 8u, 1u << 9);
    }
}

static void render(void)
{
    nds_gpu_render_frame(&g_nds->gpu, &g_nds->bus);
}

static uint32_t px(unsigned x, unsigned y)
{
    return g_nds->gpu.framebuffer[y * 256u + x];
}

static void ext_bitmap_bg(unsigned mode, unsigned bg, uint16_t color)
{
    const uint32_t enable = 1u << (8u + bg);
    const unsigned off = 3u * 128u * 2u + 2u * 2u;
    uint16_t cnt = (1u << 7) | (1u << 2);

    setup();
    gr32(IO_A, 0x00u, (1u << 16) | mode | enable);
    if (bg == 2u) {
        cnt |= 1u << 8;
    }
    gr16(IO_A, 0x08u + bg * 2u, cnt);
    if (bg >= 2u) {
        const uint32_t base = 0x20u + (bg - 2u) * 0x10u;
        gr16(IO_A, base + 0u, 0x0100u);
        gr16(IO_A, base + 2u, 0u);
        gr16(IO_A, base + 4u, 0u);
        gr16(IO_A, base + 6u, 0x0100u);
    }
    v16(VRAM9 + (bg == 2u ? 0x4000u : 0u) + off, (uint16_t)(0x8000u | color));
    render();
    CHECK(px(2u, 3u) == NDS_RGBA8888(
        (color & 31u) * 255u / 31u, ((color >> 5) & 31u) * 255u / 31u,
        ((color >> 10) & 31u) * 255u / 31u, 255u));
}

static void case_bg_modes_3_4_5_extended_bitmap(void)
{
    ext_bitmap_bg(3u, 3u, 0x001Fu);
    ext_bitmap_bg(4u, 3u, 0x001Fu);
    ext_bitmap_bg(5u, 2u, 0x001Fu);
    ext_bitmap_bg(5u, 3u, 0x03E0u);
}

static void case_bitmap_display_modes(void)
{
    setup();
    gr32(IO_A, 0x00u, 2u << 16);
    v16(VRAM9 + 2u, 0x001Fu);
    render();
    CHECK(px(1u, 0u) == RED);
    CHECK(g_nds->gpu.framebuffer[192u * 256u] == BLACK);

    setup();
    gr32(IO_A, 0x00u, 3u << 16);
    g_nds->bus.main_ram[4] = 0xE0u;
    g_nds->bus.main_ram[5] = 0x03u;
    render();
    CHECK(px(2u, 0u) == GREEN);
}

static void case_extended_bg_palette_slot(void)
{
    setup();
    gr32(IO_A, 0x00u, (1u << 16) | (1u << 9) | (1u << 30));
    gr16(IO_A, 0x0Au, (1u << 2) | (1u << 7) | (1u << 8) | (1u << 13));
    v16(VRAM9 + 0x800u, 0u);
    v8(VRAM9 + 0x4000u, 5u);
    v16(VRAM9 + 0x90000u + 3u * 0x2000u + 5u * 2u, 0x001Fu);
    render();
    CHECK(px(0u, 0u) == RED);
}

static void case_extended_obj_palette(void)
{
    setup();
    hide_oam(0u);
    gr32(IO_A, 0x00u, (1u << 16) | (1u << 12) | (1u << 31));
    oam16(0u, 0u, 1u << 13);
    oam16(0u, 2u, 0u);
    oam16(0u, 4u, 1u << 12);
    v8(VRAM9 + 0x28000u, 0x02u);
    v8(VRAM9 + 0x28001u, 0x02u);
    v16(VRAM9 + 0x98000u + 0x200u + 2u * 2u, 0x001Fu);
    render();
    CHECK(px(0u, 0u) == RED);
    CHECK(px(1u, 0u) == RED);

    gr32(IO_A, 0x00u, (1u << 16) | (1u << 12));
    pal(0x100u + 2u, 0x03E0u);
    render();
    CHECK(px(0u, 0u) == GREEN);

    setup();
    hide_oam(1u);
    gr32(IO_B, 0x00u, (1u << 16) | (1u << 12) | (1u << 31));
    oam16(1u, 0u, 1u << 13);
    v8(VRAM9 + 0x3C000u, 0x05u);
    v16(VRAM9 + 0xA2000u + 5u * 2u, 0x001Fu);
    render();
    CHECK(g_nds->gpu.framebuffer[192u * 256u] == RED);
}

static void case_affine_sprite(void)
{
    unsigned i;

    setup();
    hide_oam(0u);
    gr32(IO_A, 0x00u, (1u << 16) | (1u << 12));
    for (i = 0u; i < 32u; ++i) {
        v8(VRAM9 + 0x28000u + i, 0x11u);
    }
    pal(0x100u + 1u, 0x001Fu);
    oam16(0u, 0u, 1u << 8);
    oam16(0u, 2u, 0u);
    oam16(0u, 4u, 0u);
    oam16(0u, 0x06u, 0x0100u);
    oam16(0u, 0x0Eu, 0x0000u);
    oam16(0u, 0x16u, 0x0000u);
    oam16(0u, 0x1Eu, 0x0100u);
    render();
    CHECK(px(0u, 0u) == BLACK);
    CHECK(px(4u, 4u) == RED);
    CHECK(px(11u, 11u) == RED);
    CHECK(px(12u, 11u) == BLACK);
}

void run_gpu_mode_tests(void)
{
    SYS_CASE(case_bg_modes_3_4_5_extended_bitmap);
    SYS_CASE(case_bitmap_display_modes);
    SYS_CASE(case_extended_bg_palette_slot);
    SYS_CASE(case_extended_obj_palette);
    SYS_CASE(case_affine_sprite);
}
