#ifndef DSOMO_BIOS_H
#define DSOMO_BIOS_H

#include <stdint.h>

/* BIOS/firmware loading flags. HLE fallback is implemented in Phase 5. */
typedef struct nds_bios_t {
    uint8_t bios9_loaded;
    uint8_t bios7_loaded;
    uint8_t firmware_loaded;
} nds_bios_t;

void nds_bios_reset(nds_bios_t *bios);

#endif
