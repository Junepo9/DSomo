#ifndef DSOMO_GPU_H
#define DSOMO_GPU_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

#define NDS_SCREEN_WIDTH      256u
#define NDS_SCREEN_HEIGHT     192u
#define NDS_FRAMEBUFFER_WIDTH NDS_SCREEN_WIDTH
#define NDS_FRAMEBUFFER_HEIGHT (NDS_SCREEN_HEIGHT * 2u)
#define NDS_FRAMEBUFFER_PIXELS \
    (NDS_FRAMEBUFFER_WIDTH * NDS_FRAMEBUFFER_HEIGHT)
#define NDS_FRAMEBUFFER_BYTES (NDS_FRAMEBUFFER_PIXELS * 4u)

/* Packed RGBA8888, little-endian byte order R,G,B,A in memory. */
#define NDS_RGBA8888(r, g, b, a) \
    ((uint32_t)(r) | ((uint32_t)(g) << 8) | ((uint32_t)(b) << 16) | \
     ((uint32_t)(a) << 24))
#define NDS_OPAQUE_BLACK NDS_RGBA8888(0u, 0u, 0u, 255u)

/*
 * Top-level display output of the two 2D engines and the 3D renderer.
 * The framebuffer holds the 256x192 top screen followed by the 256x192
 * bottom screen, row-major, 32 bits per pixel.
 */
typedef struct nds_gpu_t {
    uint32_t *framebuffer;
    uint32_t width;
    uint32_t height;
    uint32_t frames_presented;
} nds_gpu_t;

int nds_gpu_init(nds_gpu_t *gpu);
void nds_gpu_destroy(nds_gpu_t *gpu);
void nds_gpu_reset(nds_gpu_t *gpu);
void nds_gpu_end_frame(nds_gpu_t *gpu);


#ifdef __cplusplus
}
#endif
#endif
