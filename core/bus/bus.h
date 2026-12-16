#ifndef DSOMO_BUS_H
#define DSOMO_BUS_H

#include <stdint.h>

#define NDS_MAIN_RAM_SIZE   (4u * 1024u * 1024u)
#define NDS_SHARED_WRAM_SIZE (32u * 1024u)
#define NDS_ARM7_WRAM_SIZE  (64u * 1024u)

/*
 * Portable memory and I/O bus context. Phase 0 owns the physical RAM blocks;
 * address decoding, VRAM banking and I/O registers are added in Phase 1/2.
 */
typedef struct nds_bus_t {
    uint8_t *main_ram;
    uint8_t *shared_wram;
    uint8_t *arm7_wram;
    uint32_t wram_config;
} nds_bus_t;

int nds_bus_init(nds_bus_t *bus);
void nds_bus_destroy(nds_bus_t *bus);
void nds_bus_reset(nds_bus_t *bus);

#endif
