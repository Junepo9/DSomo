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
#define NDS_GPU_REG_BYTES 0x70u

struct nds_bus_t;
struct gpu3d_t;

#define NDS_GPU3D_REG_BASE 0x320u
#define NDS_GPU3D_REG_BYTES 0xE0u
#define NDS_GPU3D_FIFO_BASE 0x400u
#define NDS_GPU3D_FIFO_BYTES 0x40u

typedef struct nds_gpu_t {
    uint32_t *framebuffer;
    uint32_t width;
    uint32_t height;
    uint32_t frames_presented;
    /* Raw display register file for engine A and engine B ports. */
    uint8_t regs[2][NDS_GPU_REG_BYTES];
    /* 3D engine A registers (0x320-0x3FF) and the extended state. */
    uint8_t regs3d[NDS_GPU3D_REG_BYTES];
    struct gpu3d_t *g3d;
    uint32_t *layer3d;
    uint16_t *zbuf3d;
    uint8_t has3d;
} nds_gpu_t;

int nds_gpu_init(nds_gpu_t *gpu);
void nds_gpu_destroy(nds_gpu_t *gpu);
void nds_gpu_reset(nds_gpu_t *gpu);
void nds_gpu_end_frame(nds_gpu_t *gpu);

/* Display register range dispatch used by the bus I/O layer. */
int nds_gpu_handles_io(uint32_t off);
uint32_t nds_gpu_io_read(const nds_gpu_t *gpu, uint32_t off, unsigned size);
void nds_gpu_io_write(nds_gpu_t *gpu, uint32_t off, uint32_t value,
                      unsigned size);

/* Render the 3D layer for engine A into layer3d/zbuf3d. */
void nds_gpu3d_render(nds_gpu_t *gpu, const struct nds_bus_t *bus);

/* Render both 2D engines into framebuffer[256x384]. */
void nds_gpu_render_frame(nds_gpu_t *gpu, const struct nds_bus_t *bus);


#ifdef __cplusplus
}
#endif
#endif
