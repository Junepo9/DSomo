#include "gpu/gpu.h"
#include "gpu/gpu3d.h"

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
    if (gpu->layer3d == NULL) {
        gpu->layer3d = (uint32_t *)gpu_aligned_alloc(
            64, (size_t)NDS_SCREEN_WIDTH * NDS_SCREEN_HEIGHT * 4u);
        gpu->zbuf3d = (uint16_t *)gpu_aligned_alloc(
            64, (size_t)NDS_SCREEN_WIDTH * NDS_SCREEN_HEIGHT * 2u);
        gpu->g3d = (struct gpu3d_t *)gpu_aligned_alloc(64,
                                                      sizeof(gpu3d_t));
    }
    if (gpu->layer3d == NULL || gpu->zbuf3d == NULL || gpu->g3d == NULL) {
        gpu_aligned_free(gpu->layer3d);
        gpu_aligned_free(gpu->zbuf3d);
        gpu_aligned_free(gpu->g3d);
        gpu->layer3d = NULL;
        gpu->zbuf3d = NULL;
        gpu->g3d = NULL;
        gpu_aligned_free(gpu->framebuffer);
        gpu->framebuffer = NULL;
        gpu->width = 0;
        gpu->height = 0;
        return -1;
    }
    gpu3d_init(gpu->g3d);
    gpu->has3d = 0u;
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
    gpu_aligned_free(gpu->layer3d);
    gpu_aligned_free(gpu->zbuf3d);
    gpu_aligned_free(gpu->g3d);
    gpu->framebuffer = NULL;
    gpu->layer3d = NULL;
    gpu->zbuf3d = NULL;
    gpu->g3d = NULL;
    gpu->has3d = 0u;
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
    for (i = 0; i < 2u; ++i) {
        uint32_t j;
        for (j = 0; j < NDS_GPU_REG_BYTES; ++j) {
            gpu->regs[i][j] = 0u;
        }
        /* Display on, graphics mode, BG0 enabled: a usable text console. */
        gpu->regs[i][0] = 0x00u;
        gpu->regs[i][1] = 0x01u;
        gpu->regs[i][2] = 0x01u;
    }
    for (i = 0; i < NDS_GPU3D_REG_BYTES; ++i) {
        gpu->regs3d[i] = 0u;
    }
    if (gpu->g3d != NULL) {
        gpu3d_reset(gpu->g3d);
    }
    gpu->has3d = 0u;
    gpu->frames_presented = 0;
}

void nds_gpu_end_frame(nds_gpu_t *gpu)
{
    if (gpu == NULL || gpu->framebuffer == NULL) {
        return;
    }
    ++gpu->frames_presented;
}
