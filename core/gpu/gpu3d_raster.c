#include "gpu/gpu3d.h"

#define SCREEN_W 256
#define SCREEN_H 192

typedef struct rv_t {
    int32_t x;
    int32_t y;   /* screen position in 24.8 */
    int32_t invw;
    int32_t uiw;
    int32_t viw;
    int32_t ziw;
    uint16_t depth;
} rv_t;

static int32_t project(int32_t v, int32_t w, int32_t center, int32_t scale)
{
    const int64_t n = ((int64_t)v * 4096) / (w != 0 ? w : 1);
    return center + (int32_t)((n * scale) >> 12);
}

static uint16_t depth_of(int32_t z, int32_t w)
{
    int64_t d = ((int64_t)z * 4096) / (w != 0 ? w : 1);

    d = (d >> 12) + 0x4000;
    if (d < 0) {
        d = 0;
    }
    if (d > 0x7FFF) {
        d = 0x7FFF;
    }
    return (uint16_t)d;
}

static void prepare(const gpu3d_poly_t *poly, unsigned i, rv_t *out)
{
    const gpu3d_vertex_t *v = &poly->v[i];
    const int32_t w = v->w != 0 ? v->w : 1;

    out->x = project(v->x, w, SCREEN_W / 2 * 256, SCREEN_W / 2 * 256);
    out->y = project(v->y, w, SCREEN_H / 2 * 256, SCREEN_H / 2 * 256);
    out->invw = (int32_t)((UINT32_C(1) << 20) / (uint32_t)w);
    out->uiw = (int32_t)((int64_t)v->u * out->invw >> 12);
    out->viw = (int32_t)((int64_t)v->v * out->invw >> 12);
    out->ziw = (int32_t)((int64_t)v->z * out->invw >> 12);
    out->depth = depth_of(v->z, w);
}

static int32_t edge(const rv_t *a, const rv_t *b, int32_t px, int32_t py)
{
    return (int32_t)(((int64_t)(px - a->x) * (b->y - a->y) -
                      (int64_t)(py - a->y) * (b->x - a->x)) >> 8);
}

static uint32_t blend_pixel(uint32_t dst, uint32_t src, unsigned alpha)
{
    const unsigned inv = 31u - alpha;
    unsigned i;
    uint32_t out = 0u;

    for (i = 0u; i < 4u; ++i) {
        const unsigned d = (dst >> (i * 8u)) & 0xFFu;
        const unsigned s = (src >> (i * 8u)) & 0xFFu;
        out |= ((s * alpha + d * inv) / 31u) << (i * 8u);
    }
    return out;
}

static uint32_t fog_mix(uint32_t color, uint32_t fog, unsigned factor)
{
    unsigned i;
    uint32_t out = 0u;

    for (i = 0u; i < 3u; ++i) {
        const unsigned c = (color >> (i * 8u)) & 0xFFu;
        const unsigned f = (fog >> (i * 8u)) & 0xFFu;
        out |= ((c * (31u - factor) + f * factor) / 31u) << (i * 8u);
    }
    return out | 0xFF000000u;
}

static uint32_t sample_texture(const gpu3d_t *g3d, const nds_bus_t *bus,
                               const gpu3d_poly_t *poly, int32_t u, int32_t v)
{
    const unsigned dim = 1u << (((poly->tex_param >> 19) & 7u) + 3u);
    const unsigned tx = (unsigned)(u >> 4) & (dim - 1u);
    const unsigned ty = (unsigned)(v >> 4) & (dim - 1u);

    (void)g3d;
    return gpu3d_texel(bus, poly, tx, ty);
}

static void raster_tri(const gpu3d_t *g3d, const nds_bus_t *bus,
                       const gpu3d_poly_t *poly, const rv_t *a,
                       const rv_t *b, const rv_t *c, uint32_t *layer,
                       uint16_t *zbuf)
{
    /* Polygon alpha 0 means "no blending": the surface is opaque. */
    const unsigned attr_alpha = (unsigned)((poly->poly_attr >> 16) & 0x1Fu);
    const unsigned alpha = attr_alpha == 0u ? 31u : attr_alpha;
    const unsigned test = (unsigned)((poly->poly_attr >> 24) & 0x1Fu);
    const int textured = (poly->tex_param >> 16) != 0u;
    uint8_t rgb[3];
    int32_t minx = a->x < b->x ? (a->x < c->x ? a->x : c->x)
                               : (b->x < c->x ? b->x : c->x);
    int32_t maxx = a->x > b->x ? (a->x > c->x ? a->x : c->x)
                               : (b->x > c->x ? b->x : c->x);
    int32_t miny = a->y < b->y ? (a->y < c->y ? a->y : c->y)
                               : (b->y < c->y ? b->y : c->y);
    int32_t maxy = a->y > b->y ? (a->y > c->y ? a->y : c->y)
                               : (b->y > c->y ? b->y : c->y);
    const int64_t area = edge(a, b, c->x, c->y);
    int py;

    rgb[0] = poly->v[0].color[0];
    rgb[1] = poly->v[0].color[1];
    rgb[2] = poly->v[0].color[2];
    gpu3d_shade_poly(g3d, rgb, 4096);
    if (area == 0) {
        return;
    }
    minx = minx / 256;
    maxx = maxx / 256 + 1;
    miny = miny / 256;
    maxy = maxy / 256 + 1;
    if (minx < 0) { minx = 0; }
    if (miny < 0) { miny = 0; }
    if (maxx > SCREEN_W) { maxx = SCREEN_W; }
    if (maxy > SCREEN_H) { maxy = SCREEN_H; }
    for (py = (int)miny; py < (int)maxy; ++py) {
        int px;
        for (px = (int)minx; px < (int)maxx; ++px) {
            const int32_t sx = px * 256 + 128;
            const int32_t sy = py * 256 + 128;
            const int64_t w0 = edge(b, c, sx, sy);
            const int64_t w1 = edge(c, a, sx, sy);
            const int64_t w2 = edge(a, b, sx, sy);
            const int64_t wsum = w0 + w1 + w2;
            int64_t invw;
            int64_t u;
            int64_t v;
            const uint16_t depth = (uint16_t)((w0 * a->depth +
                w1 * b->depth + w2 * c->depth) / (wsum != 0 ? wsum : 1));
            uint32_t color;
            uint32_t texel = 0u;
            unsigned out_alpha = alpha;

            if ((w0 < 0 || w1 < 0 || w2 < 0) && (area > 0)) {
                continue;
            }
            if ((w0 > 0 || w1 > 0 || w2 > 0) && (area < 0)) {
                continue;
            }
            if (depth >= zbuf[py * SCREEN_W + px]) {
                continue;
            }
            invw = w0 * a->invw + w1 * b->invw + w2 * c->invw;
            if (invw == 0) {
                continue;
            }
            u = (w0 * a->uiw + w1 * b->uiw + w2 * c->uiw) * 4096 / invw;
            v = (w0 * a->viw + w1 * b->viw + w2 * c->viw) * 4096 / invw;
            color = (uint32_t)rgb[0] | ((uint32_t)rgb[1] << 8) |
                    ((uint32_t)rgb[2] << 16) | 0xFF000000u;
            if (textured != 0) {
                texel = sample_texture(g3d, bus, poly, (int32_t)u,
                                       (int32_t)v);
                if (test != 0u && ((texel >> 24) & 0xFFu) <= test * 8u) {
                    continue;
                }
                color = (uint32_t)((((color >> 0) & 0xFFu) *
                                    ((texel >> 16) & 0xFFu)) / 31u) |
                        ((uint32_t)((((color >> 8) & 0xFFu) *
                                     ((texel >> 8) & 0xFFu)) / 31u) << 8) |
                        ((uint32_t)((((color >> 16) & 0xFFu) *
                                     ((texel >> 0) & 0xFFu)) / 31u) << 16) |
                        0xFF000000u;
                out_alpha = alpha * ((texel >> 24) & 0xFFu) / 31u;
            }
            if ((g3d->disp3dcnt & 0x8000u) != 0u) {
                const unsigned f = (unsigned)((g3d->fog_offset +
                    depth) * ((poly->poly_attr >> 8) & 0x7Fu)) / 32u;
                color = fog_mix(color, g3d->fog_color, f > 31u ? 31u : f);
            }
            zbuf[py * SCREEN_W + px] = depth;
            layer[py * SCREEN_W + px] = out_alpha >= 31u
                ? color
                : blend_pixel(layer[py * SCREEN_W + px], color, out_alpha);
        }
    }
}

void gpu3d_raster_poly(const gpu3d_t *g3d, const nds_bus_t *bus,
                       const gpu3d_poly_t *poly, uint32_t *layer,
                       uint16_t *zbuf)
{
    rv_t v[4];
    unsigned i;

    if (g3d == NULL || poly == NULL || layer == NULL || zbuf == NULL) {
        return;
    }
    for (i = 0u; i < poly->verts; ++i) {
        prepare(poly, i, &v[i]);
    }
    raster_tri(g3d, bus, poly, &v[0], &v[1], &v[2], layer, zbuf);
    if (poly->verts == 4u) {
        raster_tri(g3d, bus, poly, &v[0], &v[2], &v[3], layer, zbuf);
    }
}

void gpu3d_edge_mark(uint32_t *layer, const uint16_t *zbuf)
{
    int y;

    for (y = 0; y < SCREEN_H - 1; ++y) {
        int x;
        for (x = 0; x < SCREEN_W - 1; ++x) {
            const unsigned i = (unsigned)(y * SCREEN_W + x);
            const unsigned dx = zbuf[i] ^ zbuf[i + 1u];
            const unsigned dy = zbuf[i] ^ zbuf[i + SCREEN_W];
            if (dx != 0u || dy != 0u) {
                layer[i] = 0xFF000000u;
            }
        }
    }
}
