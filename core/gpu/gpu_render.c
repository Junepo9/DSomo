#include "gpu/gpu_internal.h"

#include "gpu/gpu3d.h"

#include <stddef.h>

static uint32_t to_rgba(uint16_t c)
{
    const uint32_t r = c & 31u;
    const uint32_t g = (c >> 5) & 31u;
    const uint32_t b = (c >> 10) & 31u;
    return NDS_RGBA8888((r << 3) | (r >> 2), (g << 3) | (g >> 2),
                        (b << 3) | (b >> 2), 255u);
}

static void fill_screen(uint32_t *out, uint32_t rgba)
{
    unsigned i;
    for (i = 0u; i < 256u * 192u; ++i) {
        out[i] = rgba;
    }
}

static void render_bitmap_display(nds_gpu_t *gpu, const nds_bus_t *bus,
                                  uint32_t disp, unsigned engine)
{
    uint32_t *out = gpu->framebuffer +
                    (engine == GPU_ENGINE_A ? 0u : 192u * 256u);
    const unsigned mode = (disp >> 16) & 3u;
    const uint32_t block =
        mode == 2u ? ((uint32_t)((disp >> 18) & 3u)) * 0x20000u : 0u;
    int y;

    for (y = 0; y < 192; ++y) {
        int x;
        for (x = 0; x < 256; ++x) {
            const uint32_t pixel = (uint32_t)(y * 256 + x);
            uint32_t off;
            uint16_t c;
            if (mode == 2u) {
                off = block + pixel * 2u;
                off %= NDS_VRAM_SIZE;
                c = (uint16_t)(bus->vram[off] |
                               ((uint16_t)bus->vram[off + 1u] << 8));
            } else {
                off = pixel * 2u;
                c = (uint16_t)(bus->main_ram[off] |
                               ((uint16_t)bus->main_ram[off + 1u] << 8));
            }
            out[pixel] = to_rgba(c & 0x7FFFu);
        }
    }
}

/* Composite the 3D layer over the 2D result, honouring its alpha. */
static uint32_t blend3d(uint32_t dst, uint32_t src)
{
    const unsigned a = (src >> 24) & 0xFFu;
    unsigned i;
    uint32_t out = 0xFF000000u;

    if (a == 0u) {
        return dst;
    }
    if (a == 255u) {
        return src;
    }
    for (i = 0u; i < 3u; ++i) {
        const unsigned d = (dst >> (i * 8u)) & 0xFFu;
        const unsigned s = (src >> (i * 8u)) & 0xFFu;
        out |= ((s * a + d * (255u - a)) / 255u) << (i * 8u);
    }
    return out;
}

static void render_engine(nds_gpu_t *gpu, const nds_bus_t *bus,
                          unsigned engine)
{
    gpu_view_t v;
    uint32_t *out = gpu->framebuffer +
                    (engine == GPU_ENGINE_A ? 0u : 192u * 256u);
    uint32_t disp;
    unsigned display_mode;
    int y;

    gpu_view_init(&v, gpu, bus, engine);
    disp = v.dispcnt;
    display_mode = (disp >> 16) & 3u;
    if (engine == GPU_ENGINE_B && display_mode > 1u) {
        display_mode = 1u;
    }
    if (display_mode == 2u || display_mode == 3u) {
        render_bitmap_display(gpu, bus, disp, engine);
        return;
    }
    if (display_mode != 1u || (disp & 0x0080u) != 0u) {
        fill_screen(out, NDS_OPAQUE_BLACK);
        return;
    }
    for (y = 0; y < 192; ++y) {
        uint16_t obj_color[NDS_SCREEN_WIDTH];
        uint8_t obj_semi[NDS_SCREEN_WIDTH];
        uint8_t obj_win[NDS_SCREEN_WIDTH];
        uint8_t obj_prio[NDS_SCREEN_WIDTH];
        const uint16_t mosaic = gpu_reg16(gpu, engine, 0x4Cu);
        int x;

        gpu_obj_line(&v, y, obj_color, obj_semi, obj_win, obj_prio);
        for (x = 0; x < (int)NDS_SCREEN_WIDTH; ++x) {
            uint16_t bg_color[4] = {0u, 0u, 0u, 0u};
            uint8_t bg_valid[4] = {0u, 0u, 0u, 0u};
            uint8_t wm;
            unsigned bg;

            for (bg = 0u; bg < 4u; ++bg) {
                uint16_t cnt;
                int sx = x;
                int sy = y;
                if ((disp & (1u << (8u + bg))) == 0u) {
                    continue;
                }
                if (bg == 0u && (disp & 0x0008u) != 0u) {
                    continue; /* BG0 drives the 3D layer on engine A */
                }
                cnt = gpu_reg16(gpu, engine, 0x08u + bg * 2u);
                if ((cnt & 0x0040u) != 0u) {
                    const unsigned mh = (mosaic & 0xFu) + 1u;
                    const unsigned mv = ((mosaic >> 4) & 0xFu) + 1u;
                    sx -= sx % (int)mh;
                    sy -= sy % (int)mv;
                }
                bg_valid[bg] = (uint8_t)gpu_bg_pixel(&v, bg, sx, sy,
                                                     &bg_color[bg]);
            }
            wm = gpu_window_mask(&v, x, y, obj_win[x]);
            {
                uint32_t px = to_rgba(gpu_compose_pixel(
                    &v, wm, bg_color, bg_valid, obj_color[x],
                    (disp & 0x1000u) != 0u && obj_prio[x] != 0xFFu,
                    obj_semi[x], obj_prio[x]));
                if (engine == GPU_ENGINE_A && gpu->has3d != 0u) {
                    px = blend3d(px, gpu->layer3d[y * 256 + x]);
                }
                out[y * 256 + x] = px;
            }
        }
    }
}

static uint16_t rgba_to_rgb555(uint32_t px)
{
    const unsigned r = (px & 0xFFu) >> 3;
    const unsigned g = ((px >> 8) & 0xFFu) >> 3;
    const unsigned b = ((px >> 16) & 0xFFu) >> 3;
    return (uint16_t)(r | (g << 5) | (b << 10));
}

void nds_gpu_render_frame(nds_gpu_t *gpu, const nds_bus_t *bus)
{
    const uint16_t bright =
        gpu == NULL ? 0u : gpu_reg16(gpu, GPU_ENGINE_A, 0x6Cu);
    const unsigned mode = (bright >> 14) & 3u;
    const unsigned evy = bright & 31u;
    unsigned i;

    if (gpu == NULL || gpu->framebuffer == NULL || bus == NULL) {
        return;
    }
    nds_gpu3d_render(gpu, bus);
    render_engine(gpu, bus, GPU_ENGINE_A);
    render_engine(gpu, bus, GPU_ENGINE_B);
    if (mode == 1u || mode == 2u) {
        for (i = 0u; i < NDS_FRAMEBUFFER_PIXELS; ++i) {
            const uint16_t c = rgba_to_rgb555(gpu->framebuffer[i]);
            gpu->framebuffer[i] = to_rgba(gpu_brightness(c, evy, mode == 1u));
        }
    }
}
