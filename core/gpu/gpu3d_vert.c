#include "gpu/gpu3d_ops.h"

#include <string.h>

static uint32_t p16(const uint8_t *p, unsigned n)
{
    return (uint32_t)p[0] | ((uint32_t)(n > 1u ? p[1] : 0u) << 8);
}

static int32_t ps16(const uint8_t *p, unsigned n)
{
    return (int32_t)(int16_t)p16(p, n);
}

static int32_t ps10(const uint8_t *p, unsigned n, unsigned shift,
                    unsigned bits)
{
    uint32_t raw = p16(p, n);
    unsigned got = 16u < bits ? 16u : bits;
    uint32_t mask = (uint32_t)((1u << got) - 1u);

    raw >>= shift;
    raw &= mask;
    if ((raw & (mask >> 1)) != 0u) {
        raw |= ~mask;
    }
    return (int32_t)raw;
}

static void add_pending(gpu3d_t *g3d, const gpu3d_vertex_t *v)
{
    if (g3d->pending_count >= GPU3D_MAX_VERTS) {
        return;
    }
    g3d->pending[g3d->pending_count++] = *v;
}

static void emit_polygon(gpu3d_t *g3d, const gpu3d_vertex_t *src,
                         unsigned count)
{
    gpu3d_poly_t *poly;
    unsigned i;

    if (g3d->poly_count >= GPU3D_MAX_POLYS) {
        return;
    }
    poly = &g3d->polys[g3d->poly_count++];
    memset(poly, 0, sizeof(*poly));
    poly->verts = count;
    poly->poly_attr = g3d->polygon_attr;
    poly->tex_param = g3d->tex_image_param;
    poly->tex_pal_base = g3d->texture_pal_base;
    poly->tex_pal = g3d->tex_palette;
    for (i = 0u; i < count; ++i) {
        int32_t in[3];
        int32_t out[3];
        int32_t w = 0;

        in[0] = src[i].x;
        in[1] = src[i].y;
        in[2] = src[i].z;
        gpu3d_cache_transform(g3d, &g3d->matrix, in, out, &w);
        poly->v[i] = src[i];
        poly->v[i].x = out[0];
        poly->v[i].y = out[1];
        poly->v[i].z = out[2];
        poly->v[i].w = w;
    }
}

static void vertex_done(gpu3d_t *g3d)
{
    const unsigned n = g3d->pending_count;

    switch (g3d->prim_type) {
    case 1u: /* independent triangles */
        if (n == 3u) {
            emit_polygon(g3d, g3d->pending, 3u);
            g3d->pending_count = 0u;
        }
        break;
    case 2u: /* quads */
        if (n == 4u) {
            emit_polygon(g3d, g3d->pending, 4u);
            g3d->pending_count = 0u;
        }
        break;
    case 3u: /* triangle strip */
        if (n >= 3u) {
            emit_polygon(g3d, &g3d->pending[n - 3u], 3u);
            g3d->pending[n - 3u] = g3d->pending[n - 1u];
            g3d->pending_count = n - 2u;
        }
        break;
    case 4u: /* triangle fan */
        if (n >= 3u) {
            gpu3d_vertex_t tri[3];
            tri[0] = g3d->pending[0];
            tri[1] = g3d->pending[n - 2u];
            tri[2] = g3d->pending[n - 1u];
            emit_polygon(g3d, tri, 3u);
            g3d->pending[n - 2u] = g3d->pending[n - 1u];
            g3d->pending_count = n - 1u;
        }
        break;
    default:
        g3d->pending_count = 0u;
        break;
    }
}

void gpu3d_end_primitive(gpu3d_t *g3d)
{
    g3d->prim_type = 0u;
    g3d->pending_count = 0u;
}

void gpu3d_vertex_command(gpu3d_t *g3d, const nds_bus_t *bus, unsigned op,
                          const uint8_t *params, unsigned count)
{
    gpu3d_vertex_t v;
    (void)bus;

    switch (op) {
    case 0x20u: g3d->color = p16(params, count) & 0x7FFFu; return;
    case 0x21u: g3d->normal = (uint32_t)ps10(params, count, 0u, 10u); return;
    case 0x30u: g3d->dif_amb = p16(params, count); return;
    case 0x31u: g3d->spe_emi = p16(params, count); return;
    case 0x32u: g3d->light_vector[0] = p16(params, count); return;
    case 0x33u: g3d->light_color[0] = p16(params, count); return;
    case 0x34u: g3d->shininess = p16(params, count) & 0x1Fu; return;
    case 0x40u:
        /* 0=triangles, 1=quads, 2=strip, 3=fan map to internal 1..4. */
        g3d->prim_type = 1u + (params[0] & 3u);
        g3d->pending_count = 0u;
        return;
    case 0x41u:
        gpu3d_end_primitive(g3d);
        return;
    default:
        break;
    }
    memset(&v, 0, sizeof(v));
    {
        const unsigned c = g3d->color;
        const unsigned r = c & 0x1Fu;
        const unsigned g = (c >> 5) & 0x1Fu;
        const unsigned b = (c >> 10) & 0x1Fu;
        v.color[0] = (uint8_t)((r << 3) | (r >> 2));
        v.color[1] = (uint8_t)((g << 3) | (g >> 2));
        v.color[2] = (uint8_t)((b << 3) | (b >> 2));
    }
    switch (op) {
    case 0x22u:
        v.x = ps16(params, count);
        v.y = ps16(&params[2], count > 2u ? count - 2u : 0u);
        v.z = ps16(&params[4], count > 4u ? count - 4u : 0u);
        break;
    case 0x23u:
        v.x = ps10(params, count, 0u, 10u);
        v.y = ps10(&params[1], count > 1u ? count - 1u : 0u, 2u, 10u);
        v.z = ps10(&params[2], count > 2u ? count - 2u : 0u, 4u, 10u);
        break;
    case 0x24u: case 0x25u: case 0x26u:
        v.x = ps16(params, count);
        v.y = ps16(&params[2], count > 2u ? count - 2u : 0u);
        break;
    case 0x27u:
        v.x = ps16(params, count);
        v.y = ps16(&params[2], count > 2u ? count - 2u : 0u);
        v.z = ps16(&params[4], count > 4u ? count - 4u : 0u);
        break;
    case 0x28u:
        return;
    default:
        return;
    }
    add_pending(g3d, &v);
    vertex_done(g3d);
}
