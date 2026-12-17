#include "cart/cart.h"

#include <stdlib.h>
#include <string.h>

static uint32_t read_le32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) |
           ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

static int range_valid(uint32_t offset, uint32_t size, size_t total)
{
    const uint64_t end = (uint64_t)offset + (uint64_t)size;
    return size != 0u && offset >= NDS_HEADER_SIZE && end <= (uint64_t)total;
}

int nds_cart_parse_header(const uint8_t *data, size_t size,
                          nds_cart_header_t *header)
{
    int i;

    if (data == NULL || header == NULL || size < NDS_HEADER_SIZE ||
        size > (size_t)NDS_MAX_ROM_SIZE) {
        return -1;
    }
    for (i = 0; i < 4; ++i) {
        if (data[0x0C + i] < 0x20u || data[0x0C + i] > 0x7Eu) {
            return -1;
        }
    }
    memset(header, 0, sizeof(*header));
    memcpy(header->title, data, 12u);
    memcpy(header->gamecode, data + 0x0Cu, 4u);
    header->makercode = (uint16_t)(data[0x10] | ((uint16_t)data[0x11] << 8));
    header->unitcode = data[0x12];
    header->encryption_seed = data[0x13];
    header->device_capacity = data[0x14];
    header->arm9_rom_offset = read_le32(data + 0x20u);
    header->arm9_entry = read_le32(data + 0x24u);
    header->arm9_ram_addr = read_le32(data + 0x28u);
    header->arm9_size = read_le32(data + 0x2Cu);
    header->arm7_rom_offset = read_le32(data + 0x30u);
    header->arm7_entry = read_le32(data + 0x34u);
    header->arm7_ram_addr = read_le32(data + 0x38u);
    header->arm7_size = read_le32(data + 0x3Cu);

    if ((header->arm9_rom_offset & 3u) != 0u ||
        (header->arm7_rom_offset & 3u) != 0u ||
        (header->arm9_size & 3u) != 0u ||
        (header->arm7_size & 3u) != 0u ||
        !range_valid(header->arm9_rom_offset, header->arm9_size, size) ||
        !range_valid(header->arm7_rom_offset, header->arm7_size, size)) {
        return -1;
    }
    return 0;
}

void nds_cart_reset(nds_cart_t *cart)
{
    if (cart == NULL || cart->rom != NULL) {
        return; /* reset preserves an inserted cartridge */
    }
    cart->loaded = 0u;
    memset(&cart->header, 0, sizeof(cart->header));
}

void nds_cart_unload(nds_cart_t *cart)
{
    if (cart == NULL) {
        return;
    }
    free(cart->rom);
    memset(cart, 0, sizeof(*cart));
}
