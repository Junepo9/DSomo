#include "gpu/gpu3d.h"

/*
 * 3D textures live in VRAM in 8x8 tiles. Formats follow GBATEK
 * TEXIMAGE_PARAM: 0=4-color, 1=16-color, 2=256-color, 3=4x4 compressed,
 * 4=16x16 compressed, 5=A3I5, 6=A5I3, 7=direct color.
 */

static uint16_t pal_entry(const nds_bus_t *bus, unsigned index)
{
    const unsigned max = NDS_PALETTE_SIZE / 2u;
    const uint32_t off = (index % max) * 2u;
    return (uint16_t)(bus->palette[off] | (bus->palette[off + 1u] << 8));
}

static uint32_t rgba_of(uint16_t c, unsigned alpha)
{
    const unsigned r = c & 31u;
    const unsigned g = (c >> 5) & 31u;
    const unsigned b = (c >> 10) & 31u;
    const unsigned a = alpha > 31u ? 31u : alpha;

    return (uint32_t)((r << 3) | (r >> 2)) |
           ((uint32_t)((g << 3) | (g >> 2)) << 8) |
           ((uint32_t)((b << 3) | (b >> 2)) << 16) |
           ((uint32_t)((a << 3) | (a >> 2)) << 24);
}

static uint32_t vram_u32(const nds_bus_t *bus, uint32_t addr)
{
    uint32_t v = 0u;
    unsigned i;

    for (i = 0u; i < 4u; ++i) {
        v |= (uint32_t)bus->vram[(addr + i) % NDS_VRAM_SIZE] << (i * 8u);
    }
    return v;
}

/* 8x8 tiles, sized by bits per texel: 2bpp=16, 4bpp=32, 8bpp=64 bytes. */
static uint32_t texel_offset(const gpu3d_poly_t *poly, unsigned x, unsigned y,
                             unsigned bpp)
{
    const unsigned dim = 1u << (((poly->tex_param >> 19) & 7u) + 3u);
    const unsigned tiles_x = dim / 8u;
    const uint32_t base = (poly->tex_param & 0xFFFFu) * 8u;
    const uint32_t tile_bytes = 8u * bpp;
    const uint32_t tile = ((y / 8u) * tiles_x + (x / 8u)) * tile_bytes;
    const unsigned row = (y % 8u) * bpp;

    return base + tile + row + (x % 8u) * bpp / 8u;
}

static uint32_t decode_texel(const nds_bus_t *bus, const gpu3d_poly_t *poly,
                             unsigned fmt, unsigned x, unsigned y)
{
    const unsigned pal = (unsigned)(poly->tex_pal & 0x1Fu);
    const unsigned bpp = fmt <= 0u ? 2u : fmt == 1u ? 4u : 8u;
    const uint32_t off = texel_offset(poly, x, y, bpp);
    const unsigned dim = 1u << (((poly->tex_param >> 19) & 7u) + 3u);
    unsigned index;
    uint16_t c;

    switch (fmt) {
    case 0u: /* 4 colors, 2bpp */
        index = ((unsigned)bus->vram[off % NDS_VRAM_SIZE] >>
                 ((unsigned)(x % 4u) * 2u)) & 3u;
        return rgba_of(pal_entry(bus, pal * 4u + index), 31u);
    case 1u: /* 16 colors, 4bpp */
        index = ((unsigned)bus->vram[off % NDS_VRAM_SIZE] >>
                 ((unsigned)(x % 2u) * 4u)) & 0xFu;
        return rgba_of(pal_entry(bus, pal * 16u + index), 31u);
    case 2u: /* 256 colors, 8bpp */
        index = bus->vram[off % NDS_VRAM_SIZE];
        return rgba_of(pal_entry(bus, index), 31u);
    case 3u: { /* 4x4 blocks, 2bpp */
        const unsigned bpr = (dim + 3u) / 4u;
        const uint32_t block = ((poly->tex_param & 0xFFFFu) * 8u) +
            ((y / 4u) * bpr + (x / 4u)) * 4u;
        index = ((unsigned)bus->vram[(block + (y % 4u)) % NDS_VRAM_SIZE] >>
                 ((unsigned)(x % 4u) * 2u)) & 3u;
        return rgba_of(pal_entry(bus, pal * 4u + index), 31u);
    }
    case 4u: { /* 16x16 blocks, 4bpp */
        const unsigned bpr = (dim + 15u) / 16u;
        const uint32_t block = ((poly->tex_param & 0xFFFFu) * 8u) +
            ((y / 16u) * bpr + (x / 16u)) * 64u;
        index = ((unsigned)bus->vram[(block + (y % 16u) * 8u + (x % 16u) / 2u)
                                     % NDS_VRAM_SIZE] >>
                 ((unsigned)(x % 2u) * 4u)) & 0xFu;
        return rgba_of(pal_entry(bus, pal * 16u + index), 31u);
    }
    case 5u: { /* A3I5 */
        const unsigned b = bus->vram[off % NDS_VRAM_SIZE];
        return rgba_of(pal_entry(bus, pal * 32u + (b & 0x1Fu)),
                       ((b >> 5) & 7u) * 4u + 3u);
    }
    case 6u: { /* A5I3 */
        const unsigned b = bus->vram[off % NDS_VRAM_SIZE];
        return rgba_of(pal_entry(bus, pal * 8u + (b & 7u)), (b >> 3) & 0x1Fu);
    }
    default: { /* 7 = direct color, 1-bit alpha + RGB555 */
        const uint16_t raw = (uint16_t)vram_u32(bus, off & ~3u);
        c = (uint16_t)((raw >> ((x % 2u) * 16u)) & 0xFFFFu);
        return ((c & 0x8000u) != 0u) ? rgba_of(c & 0x7FFFu, 31u) : 0u;
    }
    }
}

uint32_t gpu3d_texel(const nds_bus_t *bus, const gpu3d_poly_t *poly,
                     unsigned x, unsigned y)
{
    const unsigned dim = 1u << (((poly->tex_param >> 19) & 7u) + 3u);
    const unsigned fmt = (poly->tex_param >> 16) & 7u;

    if (bus == NULL || poly == NULL || x >= dim || y >= dim) {
        return 0u;
    }
    return decode_texel(bus, poly, fmt, x, y);
}
