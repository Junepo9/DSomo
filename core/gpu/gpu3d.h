#ifndef DSOMO_GPU3D_H
#define DSOMO_GPU3D_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

#include "bus/bus.h"
#include "gpu/gpu.h"

#define GPU3D_MAX_FIFO     512u
#define GPU3D_MAX_VERTS     64u
#define GPU3D_MAX_POLYS    128u
#define GPU3D_MATRIX_STACK  32u
#define GPU3D_CACHE_SLOTS   32u

/* One 1.19.12 fixed-point 4x4 matrix, row-major. */
typedef struct gpu3d_matrix_t {
    int32_t m[16];
} gpu3d_matrix_t;

typedef struct gpu3d_vertex_t {
    int32_t x;
    int32_t y;
    int32_t z;
    int32_t w;
    int16_t u;
    int16_t v;
    uint8_t color[3];
} gpu3d_vertex_t;

typedef struct gpu3d_poly_t {
    gpu3d_vertex_t v[4];
    unsigned verts;      /* 3 or 4 */
    uint32_t poly_attr;
    uint32_t tex_param;
    uint32_t tex_pal_base;
    uint32_t tex_pal;
    uint8_t cull;
    uint8_t translucent;
    uint16_t tex_width;
    uint16_t tex_height;
} gpu3d_poly_t;

typedef struct gpu3d_cache_slot_t {
    uint32_t hash;
    int32_t in[3];
    int32_t out[3];
    int32_t w;
    uint8_t valid;
} gpu3d_cache_slot_t;

typedef struct gpu3d_light_t {
    int32_t dir[3];
    uint32_t color;
} gpu3d_light_t;

typedef struct gpu3d_t {
    gpu3d_matrix_t stack[GPU3D_MATRIX_STACK];
    unsigned stack_depth;
    gpu3d_matrix_t matrix;
    unsigned matrix_mode;      /* 0 = projection, 1 = position, 2 = vector */
    int32_t viewport[3];       /* x1, y1, x2, y2 packed */
    uint32_t color;
    uint32_t polygon_attr;
    uint32_t tex_image_param;
    uint32_t texture_pal_base;
    uint32_t tex_palette;
    uint32_t normal;
    uint32_t dif_amb;
    uint32_t spe_emi;
    uint32_t light_vector[4];
    uint32_t light_color[4];
    uint32_t shininess;
    uint32_t toon_table[32];
    gpu3d_vertex_t pending[GPU3D_MAX_VERTS];
    unsigned pending_count;
    unsigned prim_type;        /* 0 none, 1 tris, 2 quad, 3 strip, 4 fan */
    gpu3d_poly_t polys[GPU3D_MAX_POLYS];
    unsigned poly_count;
    uint32_t fifo[GPU3D_MAX_FIFO];
    unsigned fifo_count;
    uint32_t fog_color;
    uint32_t fog_offset;
    uint32_t fog_table[32];
    uint16_t disp3dcnt;
    gpu3d_cache_slot_t cache[GPU3D_CACHE_SLOTS];
    uint32_t cache_hits;
    uint32_t cache_lookups;
} gpu3d_t;

void gpu3d_matrix_identity(gpu3d_matrix_t *m);
void gpu3d_matrix_multiply(gpu3d_matrix_t *out, const gpu3d_matrix_t *a,
                           const gpu3d_matrix_t *b);
void gpu3d_matrix_transform(const gpu3d_matrix_t *m, const int32_t in[3],
                            int32_t out[3], int32_t *out_w);
void gpu3d_matrix_rotate(const gpu3d_matrix_t *m, const int32_t in[3],
                         int32_t out[3]);
void gpu3d_init(gpu3d_t *g3d);
void gpu3d_reset(gpu3d_t *g3d);
void gpu3d_begin_frame(gpu3d_t *g3d);
void gpu3d_matrix_push(gpu3d_t *g3d);
void gpu3d_matrix_pop(gpu3d_t *g3d, unsigned count);
int gpu3d_push_command(gpu3d_t *g3d, uint32_t word);
void gpu3d_execute(gpu3d_t *g3d, const nds_bus_t *bus);
void gpu3d_end_primitive(gpu3d_t *g3d);
void gpu3d_shade_poly(const gpu3d_t *g3d, uint8_t rgb[3], int32_t ndotl);
uint32_t gpu3d_texel(const nds_bus_t *bus, const gpu3d_poly_t *poly,
                     unsigned x, unsigned y);
void gpu3d_raster_poly(const gpu3d_t *g3d, const nds_bus_t *bus,
                       const gpu3d_poly_t *poly, uint32_t *layer,
                       uint16_t *zbuf);
void gpu3d_edge_mark(uint32_t *layer, const uint16_t *zbuf);
void gpu3d_cache_clear(gpu3d_t *g3d);
void gpu3d_cache_transform(gpu3d_t *g3d, const gpu3d_matrix_t *m,
                           const int32_t in[3], int32_t out[3],
                           int32_t *out_w);

#ifdef __cplusplus
}
#endif
#endif
