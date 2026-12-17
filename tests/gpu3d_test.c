#include <stdint.h>
#include <string.h>

#include "gpu/gpu3d.h"
#include "gpu/gpu.h"
#include "test_util.h"

#define VRAM9 0x06000000u

static void reset_state(void)
{
    nds_bus_reset(&g_nds->bus);
    nds_gpu_reset(&g_nds->gpu);
}

static void vram_bytes(uint32_t addr, const uint8_t *data, unsigned n)
{
    unsigned i;
    for (i = 0u; i < n; ++i) {
        g_nds->bus.vram[(addr - VRAM9 + i) % NDS_VRAM_SIZE] = data[i];
    }
}

static void pal_set(unsigned index, uint16_t color)
{
    g_nds->bus.palette[index * 2u] = (uint8_t)color;
    g_nds->bus.palette[index * 2u + 1u] = (uint8_t)(color >> 8);
}

static uint32_t tex_param(uint32_t addr, unsigned fmt, unsigned size)
{
    return (addr / 8u) | ((uint32_t)fmt << 16) | ((uint32_t)size << 19);
}

static void case_matrix_stack(void)
{
    gpu3d_t g;
    gpu3d_matrix_t m;

    gpu3d_init(&g);
    gpu3d_matrix_identity(&m);
    CHECK(m.m[0] == 4096 && m.m[5] == 4096 && m.m[15] == 4096);
    CHECK(m.m[1] == 0);
    g.matrix = m;
    gpu3d_matrix_push(&g);
    CHECK(g.stack_depth == 1u);
    m.m[3] = 4096; /* translate x by 1.0 */
    g.matrix = m;
    gpu3d_matrix_push(&g);
    gpu3d_matrix_pop(&g, 1u);
    CHECK(g.matrix.m[3] == 4096); /* restores the matrix pushed last */
    CHECK(g.stack_depth == 1u);
    gpu3d_matrix_pop(&g, 1u);
    CHECK(g.matrix.m[3] == 0);
    CHECK(g.stack_depth == 0u);
    {
        gpu3d_matrix_t a;
        gpu3d_matrix_t b;
        gpu3d_matrix_t r;
        gpu3d_matrix_identity(&a);
        gpu3d_matrix_identity(&b);
        a.m[3] = 2048;
        b.m[3] = 1024;
        gpu3d_matrix_multiply(&r, &a, &b);
        CHECK(r.m[3] == 3072);
        CHECK(r.m[0] == 4096);
    }
}

static void case_texture_formats(void)
{
    gpu3d_poly_t poly;
    const uint8_t two_bpp[4] = {0xE4u, 0x00u, 0x00u, 0x00u};
    const uint8_t four_bpp[4] = {0x21u, 0x00u, 0x00u, 0x00u};
    const uint8_t eight_bpp[2] = {0x02u, 0x00u};
    const uint8_t a3i5[1] = {0xC1u};
    const uint8_t a5i3[1] = {0xFD};


    reset_state();
    pal_set(0u, 0x001Fu); /* red */
    pal_set(1u, 0x03E0u); /* green */
    pal_set(2u, 0x7C00u); /* blue */
    pal_set(3u, 0x7FFFu); /* white */

    memset(&poly, 0, sizeof(poly));
    poly.tex_param = tex_param(VRAM9, 0u, 0u);
    vram_bytes(VRAM9, two_bpp, sizeof(two_bpp));
    CHECK(gpu3d_texel(&g_nds->bus, &poly, 0u, 0u) ==
          NDS_RGBA8888(255u, 0u, 0u, 255u));
    CHECK(gpu3d_texel(&g_nds->bus, &poly, 1u, 0u) ==
          NDS_RGBA8888(0u, 255u, 0u, 255u));
    CHECK(gpu3d_texel(&g_nds->bus, &poly, 2u, 0u) ==
          NDS_RGBA8888(0u, 0u, 255u, 255u));
    CHECK(gpu3d_texel(&g_nds->bus, &poly, 3u, 0u) ==
          NDS_RGBA8888(255u, 255u, 255u, 255u));

    reset_state();
    pal_set(1u, 0x03E0u);
    pal_set(2u, 0x7C00u);
    poly.tex_param = tex_param(VRAM9, 1u, 0u);
    vram_bytes(VRAM9, four_bpp, sizeof(four_bpp));
    CHECK(gpu3d_texel(&g_nds->bus, &poly, 0u, 0u) ==
          NDS_RGBA8888(0u, 255u, 0u, 255u));
    CHECK(gpu3d_texel(&g_nds->bus, &poly, 1u, 0u) ==
          NDS_RGBA8888(0u, 0u, 255u, 255u));

    reset_state();
    pal_set(2u, 0x7C00u);
    poly.tex_param = tex_param(VRAM9, 2u, 0u);
    vram_bytes(VRAM9, eight_bpp, sizeof(eight_bpp));
    CHECK(gpu3d_texel(&g_nds->bus, &poly, 0u, 0u) ==
          NDS_RGBA8888(0u, 0u, 255u, 255u));

    reset_state();
    pal_set(1u, 0x03E0u);
    poly.tex_param = tex_param(VRAM9, 5u, 0u);
    vram_bytes(VRAM9, a3i5, sizeof(a3i5));
    {
        const uint32_t px = gpu3d_texel(&g_nds->bus, &poly, 0u, 0u);
        CHECK((px >> 24) == 222u); /* A3I5 alpha 27 expanded to 8 bits */
    }

    reset_state();
    pal_set(5u, 0x7FFFu);
    poly.tex_param = tex_param(VRAM9, 6u, 0u);
    vram_bytes(VRAM9, a5i3, sizeof(a5i3));
    {
        const uint32_t px = gpu3d_texel(&g_nds->bus, &poly, 0u, 0u);
        CHECK((px >> 24) == 255u);
        CHECK(((px >> 0) & 0xFFu) == 255u);
    }

    reset_state();
    {
        const uint8_t direct[2] = {0xFFu, 0xFFu};
        poly.tex_param = tex_param(VRAM9, 7u, 0u);
        vram_bytes(VRAM9, direct, sizeof(direct));
        CHECK(gpu3d_texel(&g_nds->bus, &poly, 0u, 0u) != 0u);
    }
}

static void push_cmd(gpu3d_t *g, unsigned op, const uint8_t *params,
                     unsigned count)
{
    uint8_t buf[80];
    unsigned words = (1u + count + 3u) / 4u;
    unsigned i;

    memset(buf, 0, sizeof(buf));
    buf[0] = (uint8_t)op;
    for (i = 0u; i < count; ++i) {
        buf[1u + i] = params[i];
    }
    for (i = 0u; i < words; ++i) {
        (void)gpu3d_push_command(g, (uint32_t)buf[i * 4u] |
                                 ((uint32_t)buf[i * 4u + 1u] << 8) |
                                 ((uint32_t)buf[i * 4u + 2u] << 16) |
                                 ((uint32_t)buf[i * 4u + 3u] << 24));
    }
}

static void case_fifo_and_cache(void)
{
    gpu3d_t g;
    int32_t out[3];
    int32_t w = 0;
    uint8_t white[4] = {0xFFu, 0x1Fu, 0x00u, 0x00u};
    uint8_t quad[1] = {1u};
    uint8_t vtx[6] = {0u, 0u, 0u, 0u, 0u, 0u};
    unsigned i;

    reset_state();
    gpu3d_init(&g);
    gpu3d_begin_frame(&g);
    gpu3d_cache_clear(&g);
    push_cmd(&g, 0x15u, NULL, 0u);          /* MTX_IDENTITY */
    push_cmd(&g, 0x20u, white, sizeof(white));
    push_cmd(&g, 0x40u, quad, sizeof(quad)); /* BEGIN_VTXS(quads) */
    for (i = 0u; i < 4u; ++i) {
        push_cmd(&g, 0x22u, vtx, sizeof(vtx));
    }
    gpu3d_execute(&g, &g_nds->bus);
    CHECK(g.poly_count == 1u);
    CHECK(g.polys[0].verts == 4u);
    CHECK(g.fifo_count == 0u);
    CHECK(g.polys[0].v[0].color[0] == 255u);

    gpu3d_begin_frame(&g);
    gpu3d_cache_clear(&g);
    gpu3d_matrix_identity(&g.matrix);
    {
        const int32_t in[3] = {100, 200, 300};
        gpu3d_cache_transform(&g, &g.matrix, in, out, &w);
        gpu3d_cache_transform(&g, &g.matrix, in, out, &w);
        CHECK(g.cache_lookups == 2u);
        CHECK(g.cache_hits == 1u);
    }
}

void run_gpu3d_tests(void)
{
    SYS_CASE(case_matrix_stack);
    SYS_CASE(case_texture_formats);
    SYS_CASE(case_fifo_and_cache);
}
