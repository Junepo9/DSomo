#ifndef DSOMO_BUS_H
#define DSOMO_BUS_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stddef.h>
#include <stdint.h>

#include "dma/dma.h"
#include "input/input.h"
#include "ipc/ipc.h"
#include "irq/irq.h"
#include "timer/timer.h"

#define NDS_MAIN_RAM_SIZE    (4u * 1024u * 1024u)
#define NDS_SHARED_WRAM_SIZE (32u * 1024u)
#define NDS_ARM7_WRAM_SIZE   (64u * 1024u)
#define NDS_ITCM_SIZE        (32u * 1024u)
#define NDS_DTCM_SIZE        (16u * 1024u)
#define NDS_VRAM_SIZE        (656u * 1024u)
#define NDS_PALETTE_SIZE     (2u * 1024u)
#define NDS_OAM_SIZE         (2u * 1024u)
#define NDS_BIOS9_SIZE       (32u * 1024u)
#define NDS_BIOS7_SIZE       (16u * 1024u)
#define NDS_SRAM_SIZE        (64u * 1024u)

#define NDS_IO_BASE UINT32_C(0x04000000)

struct nds_t;

typedef struct nds_bus_t {
    uint8_t *main_ram;
    uint8_t *shared_wram;
    uint8_t *arm7_wram;
    uint8_t *itcm;
    uint8_t *dtcm;
    uint8_t *vram;
    uint8_t *palette;
    uint8_t *oam;
    uint8_t *bios9;
    uint8_t *bios7;
    uint8_t *sram;
    uint32_t wram_config;
    nds_irq_t irq[2];
    nds_timer_unit_t timers[2];
    nds_dma_unit_t dma[2];
    nds_ipc_t ipc;
    uint32_t dma_fill[4];
    uint16_t dispstat[2];
    uint16_t vcount;
    uint16_t keycnt[2];
    nds_touch_spi_t touch_spi;
    uint16_t powcnt1;
    uint16_t powcnt2;
    uint32_t math[16];
    uint8_t postflg;
} nds_bus_t;

int nds_bus_init(nds_bus_t *bus);
void nds_bus_destroy(nds_bus_t *bus);
void nds_bus_reset(nds_bus_t *bus);

/*
 * Resolve a shared-WRAM access to an offset in shared_wram[32768].
 * Returns 1 when mapped, 0 when the CPU has no access at that address.
 * When the ARM7 has no shared WRAM allocated it can access arm7_wram
 * instead (mirrored throughout the ARM7 WRAM window); callers handle that.
 */
int nds_bus_wram_access(const nds_bus_t *bus, int is_arm9, uint32_t addr,
                        uint32_t *offset);

uint8_t nds_bus_read8(struct nds_t *nds, int is_arm9, uint32_t addr);
uint16_t nds_bus_read16(struct nds_t *nds, int is_arm9, uint32_t addr);
uint32_t nds_bus_read32(struct nds_t *nds, int is_arm9, uint32_t addr);
void nds_bus_write8(struct nds_t *nds, int is_arm9, uint32_t addr,
                    uint8_t value);
void nds_bus_write16(struct nds_t *nds, int is_arm9, uint32_t addr,
                     uint16_t value);
void nds_bus_write32(struct nds_t *nds, int is_arm9, uint32_t addr,
                     uint32_t value);

/* I/O dispatch used by bus.c; implemented in bus_io.c. */
uint32_t nds_bus_io_read(struct nds_t *nds, int is_arm9, uint32_t off,
                         unsigned size);
void nds_bus_io_write(struct nds_t *nds, int is_arm9, uint32_t off,
                      uint32_t value, unsigned size);

/* Physical (DMA) accesses bypass TCM. */
uint16_t nds_bus_phys_read16(struct nds_t *nds, int is_arm9, uint32_t addr);
uint32_t nds_bus_phys_read32(struct nds_t *nds, int is_arm9, uint32_t addr);
void nds_bus_phys_write16(struct nds_t *nds, int is_arm9, uint32_t addr,
                          uint16_t value);
void nds_bus_phys_write32(struct nds_t *nds, int is_arm9, uint32_t addr,
                          uint32_t value);


#ifdef __cplusplus
}
#endif
#endif
