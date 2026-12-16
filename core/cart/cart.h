#ifndef DSOMO_CART_H
#define DSOMO_CART_H

#include <stddef.h>
#include <stdint.h>

#define NDS_MAX_ROM_SIZE (512u * 1024u * 1024u)

/* Slot-1 cartridge context. Header parsing, save detection and DLDI: Phase 5. */
typedef struct nds_cart_t {
    const uint8_t *rom_data;
    size_t rom_size;
    uint8_t loaded;
} nds_cart_t;

void nds_cart_reset(nds_cart_t *cart);

#endif
