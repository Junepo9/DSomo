#include "gpu/gpu_internal.h"

#include <stddef.h>

static unsigned clamp16(unsigned value)
{
    return value > 16u ? 16u : value;
}

uint16_t gpu_blend(uint16_t first, uint16_t second, unsigned eva,
                   unsigned evb)
{
    unsigned r;
    unsigned g;
    unsigned b;
    unsigned out = 0u;

    eva = clamp16(eva);
    evb = clamp16(evb);
    r = ((first & 31u) * eva + (second & 31u) * evb) >> 4;
    g = (((first >> 5) & 31u) * eva + ((second >> 5) & 31u) * evb) >> 4;
    b = (((first >> 10) & 31u) * eva + ((second >> 10) & 31u) * evb) >> 4;
    if (r > 31u) {
        r = 31u;
    }
    if (g > 31u) {
        g = 31u;
    }
    if (b > 31u) {
        b = 31u;
    }
    out |= r;
    out |= g << 5;
    out |= b << 10;
    return (uint16_t)out;
}

uint16_t gpu_brightness(uint16_t color, unsigned evy, int up)
{
    unsigned r = color & 31u;
    unsigned g = (color >> 5) & 31u;
    unsigned b = (color >> 10) & 31u;
    unsigned out = 0u;

    evy = clamp16(evy);
    if (up != 0) {
        r += ((31u - r) * evy) >> 4;
        g += ((31u - g) * evy) >> 4;
        b += ((31u - b) * evy) >> 4;
    } else {
        r -= (r * evy) >> 4;
        g -= (g * evy) >> 4;
        b -= (b * evy) >> 4;
    }
    out |= r;
    out |= g << 5;
    out |= b << 10;
    return (uint16_t)out;
}

static int window_contains(uint16_t hreg, uint16_t vreg, int x, int y)
{
    const int x1 = hreg >> 8;
    int x2 = hreg & 0xFF;
    const int y1 = vreg >> 8;
    int y2 = vreg & 0xFF;

    if (x2 == 0) {
        x2 = 256;
    }
    if (y2 == 0) {
        y2 = 256;
    }
    return x >= x1 && x < x2 && y >= y1 && y < y2;
}

uint8_t gpu_window_mask(const gpu_view_t *v, int x, int y, int obj_window)
{
    const uint32_t disp = v->dispcnt;
    const int win0 = (disp & 0x2000u) != 0u;
    const int win1 = (disp & 0x4000u) != 0u;
    const int owin = (disp & 0x8000u) != 0u;
    const uint16_t winin = gpu_reg16(v->gpu, v->engine, 0x48u);
    const uint16_t winout = gpu_reg16(v->gpu, v->engine, 0x4Au);

    if (win0 == 0 && win1 == 0 && owin == 0) {
        return 0x3Fu;
    }
    if (win0 != 0 &&
        window_contains(gpu_reg16(v->gpu, v->engine, 0x40u),
                        gpu_reg16(v->gpu, v->engine, 0x44u), x, y) != 0) {
        return (uint8_t)(winin & 0x3Fu);
    }
    if (win1 != 0 &&
        window_contains(gpu_reg16(v->gpu, v->engine, 0x42u),
                        gpu_reg16(v->gpu, v->engine, 0x46u), x, y) != 0) {
        return (uint8_t)((winin >> 8) & 0x3Fu);
    }
    if (owin != 0 && obj_window != 0) {
        return (uint8_t)((winout >> 8) & 0x3Fu);
    }
    return (uint8_t)(winout & 0x3Fu);
}
