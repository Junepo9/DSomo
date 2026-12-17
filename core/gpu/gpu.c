#include "gpu/gpu.h"

#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

/* Portable 64-byte alignment helper (works on glibc and old Bionic alike). */
static void *gpu_aligned_alloc(size_t alignment, size_t size)
{
    void *raw;
    uintptr_t base;
    uintptr_t aligned;
    void **slot;

    if (alignment < sizeof(void *)) {
        alignment = sizeof(void *);
    }
    raw = malloc(size + alignment + sizeof(void *));
    if (raw == NULL) {
        return NULL;
    }
    base = (uintptr_t)raw + sizeof(void *);
    aligned = (base + (alignment - 1u)) & ~(uintptr_t)(alignment - 1u);
    slot = (void **)(aligned - sizeof(void *));
    *slot = raw;
    return (void *)aligned;
}

static void gpu_aligned_free(void *ptr)
{
    void *raw;

    if (ptr == NULL) {
        return;
    }
    raw = *((void **)ptr - 1);
    free(raw);
}

int nds_gpu_init(nds_gpu_t *gpu)
{
    if (gpu == NULL) {
        return -1;
    }
    gpu->framebuffer =
        (uint32_t *)gpu_aligned_alloc(64, NDS_FRAMEBUFFER_BYTES);
    if (gpu->framebuffer == NULL) {
        gpu->width = 0;
        gpu->height = 0;
        gpu->frames_presented = 0;
        return -1;
    }
    gpu->width = NDS_FRAMEBUFFER_WIDTH;
    gpu->height = NDS_FRAMEBUFFER_HEIGHT;
    gpu->frames_presented = 0;
    nds_gpu_reset(gpu);
    return 0;
}

void nds_gpu_destroy(nds_gpu_t *gpu)
{
    if (gpu == NULL) {
        return;
    }
    gpu_aligned_free(gpu->framebuffer);
    gpu->framebuffer = NULL;
    gpu->width = 0;
    gpu->height = 0;
    gpu->frames_presented = 0;
}

void nds_gpu_reset(nds_gpu_t *gpu)
{
    uint32_t i;

    if (gpu == NULL || gpu->framebuffer == NULL) {
        return;
    }
    for (i = 0; i < NDS_FRAMEBUFFER_PIXELS; ++i) {
        gpu->framebuffer[i] = NDS_OPAQUE_BLACK;
    }
    gpu->frames_presented = 0;
}

void nds_gpu_end_frame(nds_gpu_t *gpu)
{
    if (gpu == NULL || gpu->framebuffer == NULL) {
        return;
    }
    ++gpu->frames_presented;
}
