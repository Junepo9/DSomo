#ifndef DSOMO_CART_H
#define DSOMO_CART_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stddef.h>
#include <stdint.h>

#define NDS_MAX_ROM_SIZE (512u * 1024u * 1024u)
#define NDS_HEADER_SIZE 0x200u
#define NDS_ROM_BASE UINT32_C(0x08000000)

typedef struct nds_cart_header_t {
    char title[13];
    char gamecode[5];
    uint16_t makercode;
    uint8_t unitcode;
    uint8_t encryption_seed;
    uint8_t device_capacity;
    uint32_t arm9_rom_offset;
    uint32_t arm9_entry;
    uint32_t arm9_ram_addr;
    uint32_t arm9_size;
    uint32_t arm7_rom_offset;
    uint32_t arm7_entry;
    uint32_t arm7_ram_addr;
    uint32_t arm7_size;
} nds_cart_header_t;

/* Slot-1 cartridge image and parsed header. The core owns its ROM copy. */
typedef struct nds_cart_t {
    uint8_t *rom;
    size_t rom_size;
    nds_cart_header_t header;
    uint8_t loaded;
} nds_cart_t;

void nds_cart_reset(nds_cart_t *cart);
void nds_cart_unload(nds_cart_t *cart);
int nds_cart_parse_header(const uint8_t *data, size_t size,
                          nds_cart_header_t *header);


#ifdef __cplusplus
}
#endif
#endif
