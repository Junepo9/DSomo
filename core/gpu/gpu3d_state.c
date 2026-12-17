#include "gpu/gpu3d.h"

#include <string.h>

static void defaults(gpu3d_t *g3d)
{
    gpu3d_matrix_identity(&g3d->matrix);
    g3d->matrix_mode = 0u;
    g3d->viewport[0] = 0;
    g3d->viewport[1] = 0;
    g3d->viewport[2] = 0;
    g3d->color = 0x7FFFu;
    g3d->polygon_attr = 0u;
    g3d->tex_image_param = 0u;
    g3d->texture_pal_base = 0u;
    g3d->tex_palette = 0u;
    g3d->normal = 0u;
    g3d->dif_amb = 0x7FFFu;
    g3d->spe_emi = 0u;
    g3d->shininess = 0u;
    g3d->prim_type = 0u;
    g3d->pending_count = 0u;
    g3d->poly_count = 0u;
}

void gpu3d_init(gpu3d_t *g3d)
{
    if (g3d == NULL) {
        return;
    }
    memset(g3d, 0, sizeof(*g3d));
    defaults(g3d);
}

void gpu3d_reset(gpu3d_t *g3d)
{
    gpu3d_init(g3d);
}

void gpu3d_begin_frame(gpu3d_t *g3d)
{
    if (g3d == NULL) {
        return;
    }
    /* Queued GXFIFO commands survive until gpu3d_execute() drains them. */
    g3d->poly_count = 0u;
    g3d->pending_count = 0u;
    g3d->cache_hits = 0u;
    g3d->cache_lookups = 0u;
}

int gpu3d_push_command(gpu3d_t *g3d, uint32_t word)
{
    if (g3d == NULL) {
        return 0;
    }
    if (g3d->fifo_count >= GPU3D_MAX_FIFO) {
        return 0;
    }
    g3d->fifo[g3d->fifo_count++] = word;
    return 1;
}

void gpu3d_matrix_push(gpu3d_t *g3d)
{
    if (g3d->stack_depth >= GPU3D_MATRIX_STACK) {
        return;
    }
    g3d->stack[g3d->stack_depth++] = g3d->matrix;
}

void gpu3d_matrix_pop(gpu3d_t *g3d, unsigned count)
{
    if (count > g3d->stack_depth) {
        count = g3d->stack_depth;
    }
    if (count == 0u) {
        return;
    }
    g3d->matrix = g3d->stack[g3d->stack_depth - count];
    g3d->stack_depth -= count;
}
