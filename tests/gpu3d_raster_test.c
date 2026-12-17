#include <stdint.h>
#include <string.h>

#include "gpu/gpu.h"
#include "gpu/gpu3d.h"
#include "test_util.h"

#define LAYER_PIXELS (NDS_SCREEN_WIDTH * NDS_SCREEN_HEIGHT)

static uint32_t layer[LAYER_PIXELS];
static uint16_t zbuf[LAYER_PIXELS];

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

static void clear_target(void)
{
    unsigned i;
    for (i = 0u; i < LAYER_PIXELS; ++i) {
        layer[i] = 0u;
        zbuf[i] = 0x7FFFu;
    }
}

static void quad_poly(gpu3d_poly_t *poly, int32_t x0, int32_t y0, int32_t x1,
                      int32_t y1, int32_t z, unsigned alpha)
{
    memset(poly, 0, sizeof(*poly));
    poly->verts = 4u;
    poly->poly_attr = (uint32_t)alpha << 16;
    poly->v[0].x = x0; poly->v[0].y = y0;
    poly->v[1].x = x1; poly->v[1].y = y0;
    poly->v[2].x = x1; poly->v[2].y = y1;
    poly->v[3].x = x0; poly->v[3].y = y1;
    {
        unsigned i;
        for (i = 0u; i < 4u; ++i) {
            poly->v[i].z = z;
            poly->v[i].w = 4096;
            poly->v[i].color[0] = 255u;
            poly->v[i].color[1] = 255u;
            poly->v[i].color[2] = 255u;
        }
    }
}

static void case_raster_covers(void)
{
    gpu3d_t g;
    gpu3d_poly_t poly;
    uint32_t h1;
    uint32_t h2;

    gpu3d_init(&g);
    g.dif_amb = 0x7FFFu;
    clear_target();
    quad_poly(&poly, -2048, -2048, 2048, 2048, 0, 31u);
    gpu3d_raster_poly(&g, &g_nds->bus, &poly, layer, zbuf);
    CHECK(layer[96 * NDS_SCREEN_WIDTH + 128] != 0u);
    CHECK(layer[0] == 0u);
    CHECK(zbuf[96 * NDS_SCREEN_WIDTH + 128] != 0x7FFFu);
    h1 = fnv1a(layer, LAYER_PIXELS);
    clear_target();
    gpu3d_raster_poly(&g, &g_nds->bus, &poly, layer, zbuf);
    h2 = fnv1a(layer, LAYER_PIXELS);
    CHECK(h1 == h2);

    clear_target();
    quad_poly(&poly, -4096, -4096, 0, 0, 0, 31u);
    gpu3d_raster_poly(&g, &g_nds->bus, &poly, layer, zbuf);
    CHECK(layer[48 * NDS_SCREEN_WIDTH + 64] != 0u);
    CHECK(zbuf[48 * NDS_SCREEN_WIDTH + 64] < 0x7FFFu);
    CHECK(layer[150 * NDS_SCREEN_WIDTH + 200] == 0u);
}

static void case_depth_and_alpha(void)
{
    gpu3d_t g;
    gpu3d_poly_t near_poly;
    gpu3d_poly_t far_poly;

    gpu3d_init(&g);
    g.dif_amb = 0x7FFFu;
    clear_target();
    quad_poly(&far_poly, -2048, -2048, 2048, 2048, 4096 * 8, 31u);
    quad_poly(&near_poly, -1024, -1024, 1024, 1024, 4096, 31u);
    gpu3d_raster_poly(&g, &g_nds->bus, &far_poly, layer, zbuf);
    gpu3d_raster_poly(&g, &g_nds->bus, &near_poly, layer, zbuf);
    CHECK(zbuf[96 * NDS_SCREEN_WIDTH + 128] < 0x7FFFu);
    CHECK(layer[96 * NDS_SCREEN_WIDTH + 128] != 0u);

    clear_target();
    quad_poly(&near_poly, -2048, -2048, 2048, 2048, 0, 15u);
    gpu3d_raster_poly(&g, &g_nds->bus, &near_poly, layer, zbuf);
    {
        const uint32_t px = layer[96 * NDS_SCREEN_WIDTH + 128];
        CHECK((px >> 24) != 0u);
        CHECK(((px >> 0) & 0xFFu) < 255u);
    }
}

static void case_fog_and_edges(void)
{
    gpu3d_t g;
    gpu3d_poly_t poly;
    const uint32_t before = 0u;

    gpu3d_init(&g);
    g.dif_amb = 0x7FFFu;
    clear_target();
    quad_poly(&poly, -2048, -2048, 2048, 2048, 0, 31u);
    g.disp3dcnt = 0x8000u;
    g.fog_color = NDS_RGBA8888(255u, 0u, 0u, 255u);
    g.fog_offset = 0u;
    poly.poly_attr |= 0x7Fu << 8;
    gpu3d_raster_poly(&g, &g_nds->bus, &poly, layer, zbuf);
    CHECK(layer[96 * NDS_SCREEN_WIDTH + 128] != before);

    clear_target();
    quad_poly(&poly, -2048, -2048, 2048, 2048, 0, 31u);
    gpu3d_raster_poly(&g, &g_nds->bus, &poly, layer, zbuf);
    quad_poly(&poly, 0, 0, 4096, 4096, -4096 * 4, 31u);
    gpu3d_raster_poly(&g, &g_nds->bus, &poly, layer, zbuf);
    gpu3d_edge_mark(layer, zbuf);
    CHECK(layer[96 * NDS_SCREEN_WIDTH + 126] == 0xFF000000u ||
          layer[96 * NDS_SCREEN_WIDTH + 127] == 0xFF000000u ||
          layer[96 * NDS_SCREEN_WIDTH + 128] == 0xFF000000u ||
          layer[96 * NDS_SCREEN_WIDTH + 129] == 0xFF000000u);
}

static void bus_cmd(unsigned op, const uint8_t *params, unsigned count)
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
        nds_bus_write32(g_nds, 1, 0x04000400u,
                        (uint32_t)buf[i * 4u] |
                        ((uint32_t)buf[i * 4u + 1u] << 8) |
                        ((uint32_t)buf[i * 4u + 2u] << 16) |
                        ((uint32_t)buf[i * 4u + 3u] << 24));
    }
}

static void scene_3d(void)
{
    uint8_t white[4] = {0xFFu, 0x1Fu, 0u, 0u};
    uint8_t quads[1] = {1u};
    uint8_t end[1] = {0u};
    unsigned i;

    nds_bus_reset(&g_nds->bus);
    nds_gpu_reset(&g_nds->gpu);
    nds_bus_write32(g_nds, 1, 0x04000000u,
                    (1u << 16) | (1u << 8) | (1u << 3));
    nds_bus_write16(g_nds, 1, 0x04000060u, 0x0001u);
    bus_cmd(0x15u, NULL, 0u);
    bus_cmd(0x20u, white, sizeof(white));
    bus_cmd(0x40u, quads, sizeof(quads));
    for (i = 0u; i < 4u; ++i) {
        uint8_t vtx[6];
        const int32_t x = (i == 1u || i == 2u) ? 2048 : -2048;
        const int32_t y = (i >= 2u) ? 2048 : -2048;
        vtx[0] = (uint8_t)x;
        vtx[1] = (uint8_t)(x >> 8);
        vtx[2] = (uint8_t)y;
        vtx[3] = (uint8_t)(y >> 8);
        vtx[4] = 0u;
        vtx[5] = 0u;
        bus_cmd(0x22u, vtx, sizeof(vtx));
    }
    bus_cmd(0x41u, end, 0u);
    nds_gpu_render_frame(&g_nds->gpu, &g_nds->bus);
}

static void case_frame_hash(void)
{
    uint32_t h1;
    uint32_t h2;
    unsigned i;
    int found = 0;

    scene_3d();
    for (i = 0u; i < LAYER_PIXELS; ++i) {
        if (g_nds->gpu.framebuffer[i] != NDS_OPAQUE_BLACK) {
            found = 1;
            break;
        }
    }
    CHECK(found);
    CHECK(g_nds->gpu.framebuffer[96 * NDS_SCREEN_WIDTH + 128] !=
          NDS_OPAQUE_BLACK);
    h1 = fnv1a(g_nds->gpu.framebuffer, LAYER_PIXELS);
    scene_3d();
    h2 = fnv1a(g_nds->gpu.framebuffer, LAYER_PIXELS);
    CHECK(h1 == h2);
    printf("gpu3d: scene hash=%08lx\n", (unsigned long)h1);
}

void run_gpu3d_raster_tests(void)
{
    SYS_CASE(case_raster_covers);
    SYS_CASE(case_depth_and_alpha);
    SYS_CASE(case_fog_and_edges);
    SYS_CASE(case_frame_hash);
}
