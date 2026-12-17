#include "gpu/gpu3d.h"

#include <string.h>

void gpu3d_matrix_identity(gpu3d_matrix_t *m)
{
    unsigned i;

    memset(m, 0, sizeof(*m));
    for (i = 0u; i < 4u; ++i) {
        m->m[i * 4u + i] = 4096;
    }
}

void gpu3d_matrix_multiply(gpu3d_matrix_t *out, const gpu3d_matrix_t *a,
                           const gpu3d_matrix_t *b)
{
    gpu3d_matrix_t tmp;
    unsigned r;
    unsigned c;
    unsigned k;

    for (r = 0u; r < 4u; ++r) {
        for (c = 0u; c < 4u; ++c) {
            int64_t acc = 0;
            for (k = 0u; k < 4u; ++k) {
                acc += (int64_t)a->m[r * 4u + k] * (int64_t)b->m[k * 4u + c];
            }
            tmp.m[r * 4u + c] = (int32_t)(acc >> 12);
        }
    }
    *out = tmp;
}

/* Transform a position with a w component; result stays in 1.19.12 fixed. */
void gpu3d_matrix_transform(const gpu3d_matrix_t *m, const int32_t in[3],
                            int32_t out[3], int32_t *out_w)
{
    unsigned r;

    for (r = 0u; r < 3u; ++r) {
        int64_t acc = (int64_t)m->m[r * 4u + 3u] * 4096;
        unsigned k;
        for (k = 0u; k < 3u; ++k) {
            acc += (int64_t)m->m[r * 4u + k] * (int64_t)in[k];
        }
        out[r] = (int32_t)(acc >> 12);
    }
    if (out_w != NULL) {
        int64_t w = (int64_t)m->m[15] * 4096;
        unsigned k;
        for (k = 0u; k < 3u; ++k) {
            w += (int64_t)m->m[12u + k] * (int64_t)in[k];
        }
        *out_w = (int32_t)(w >> 12);
    }
}

/* Rotate a vector (direction only): ignores the translation column. */
void gpu3d_matrix_rotate(const gpu3d_matrix_t *m, const int32_t in[3],
                         int32_t out[3])
{
    unsigned r;

    for (r = 0u; r < 3u; ++r) {
        int64_t acc = 0;
        unsigned k;
        for (k = 0u; k < 3u; ++k) {
            acc += (int64_t)m->m[r * 4u + k] * (int64_t)in[k];
        }
        out[r] = (int32_t)(acc >> 12);
    }
}
