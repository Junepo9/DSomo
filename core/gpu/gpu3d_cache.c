#include "gpu/gpu3d.h"

/*
 * Per-frame geometry cache. Identical (matrix, position) pairs recur while a
 * scene is static, so the transform result is reused instead of recomputed.
 * The cache is cleared every frame because the matrices are frame-local.
 */

static uint32_t matrix_hash(const gpu3d_matrix_t *m)
{
    uint32_t h = 2166136261u;
    unsigned i;

    for (i = 0u; i < 16u; ++i) {
        h ^= (uint32_t)m->m[i];
        h *= 16777619u;
    }
    return h;
}

void gpu3d_cache_clear(gpu3d_t *g3d)
{
    unsigned i;

    for (i = 0u; i < GPU3D_CACHE_SLOTS; ++i) {
        g3d->cache[i].valid = 0u;
    }
}

void gpu3d_cache_transform(gpu3d_t *g3d, const gpu3d_matrix_t *m,
                           const int32_t in[3], int32_t out[3], int32_t *out_w)
{
    gpu3d_cache_slot_t *slot;
    const uint32_t key = matrix_hash(m) ^ (uint32_t)in[0] ^
                         ((uint32_t)in[1] << 7) ^ ((uint32_t)in[2] << 13);

    ++g3d->cache_lookups;
    slot = &g3d->cache[key % GPU3D_CACHE_SLOTS];
    if (slot->valid != 0u && slot->hash == key && slot->in[0] == in[0] &&
        slot->in[1] == in[1] && slot->in[2] == in[2]) {
        ++g3d->cache_hits;
        out[0] = slot->out[0];
        out[1] = slot->out[1];
        out[2] = slot->out[2];
        if (out_w != NULL) {
            *out_w = slot->w;
        }
        return;
    }
    gpu3d_matrix_transform(m, in, out, out_w);
    slot->hash = key;
    slot->in[0] = in[0];
    slot->in[1] = in[1];
    slot->in[2] = in[2];
    slot->out[0] = out[0];
    slot->out[1] = out[1];
    slot->out[2] = out[2];
    slot->w = out_w != NULL ? *out_w : 0;
    slot->valid = 1u;
}
