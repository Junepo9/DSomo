#include "bus/bus.h"

#include <stdlib.h>
#include <string.h>

static void bus_free(nds_bus_t *bus)
{
    free(bus->main_ram);
    free(bus->shared_wram);
    free(bus->arm7_wram);
    free(bus->itcm);
    free(bus->dtcm);
    free(bus->vram);
    free(bus->palette);
    free(bus->oam);
    free(bus->bios9);
    free(bus->bios7);
    free(bus->sram);
    memset(bus, 0, sizeof(*bus));
}

int nds_bus_init(nds_bus_t *bus)
{
    if (bus == NULL) {
        return -1;
    }
    memset(bus, 0, sizeof(*bus));
    bus->main_ram = calloc(1, NDS_MAIN_RAM_SIZE);
    bus->shared_wram = calloc(1, NDS_SHARED_WRAM_SIZE);
    bus->arm7_wram = calloc(1, NDS_ARM7_WRAM_SIZE);
    bus->itcm = calloc(1, NDS_ITCM_SIZE);
    bus->dtcm = calloc(1, NDS_DTCM_SIZE);
    bus->vram = calloc(1, NDS_VRAM_SIZE);
    bus->palette = calloc(1, NDS_PALETTE_SIZE);
    bus->oam = calloc(1, NDS_OAM_SIZE);
    bus->bios9 = calloc(1, NDS_BIOS9_SIZE);
    bus->bios7 = calloc(1, NDS_BIOS7_SIZE);
    bus->sram = calloc(1, NDS_SRAM_SIZE);
    if (bus->main_ram == NULL || bus->shared_wram == NULL ||
        bus->arm7_wram == NULL || bus->itcm == NULL || bus->dtcm == NULL ||
        bus->vram == NULL || bus->palette == NULL || bus->oam == NULL ||
        bus->bios9 == NULL || bus->bios7 == NULL || bus->sram == NULL) {
        bus_free(bus);
        return -1;
    }
    nds_bus_reset(bus);
    return 0;
}

void nds_bus_destroy(nds_bus_t *bus)
{
    if (bus != NULL) {
        bus_free(bus);
    }
}

void nds_bus_reset(nds_bus_t *bus)
{
    if (bus == NULL) {
        return;
    }
    memset(bus->main_ram, 0, NDS_MAIN_RAM_SIZE);
    memset(bus->shared_wram, 0, NDS_SHARED_WRAM_SIZE);
    memset(bus->arm7_wram, 0, NDS_ARM7_WRAM_SIZE);
    memset(bus->itcm, 0, NDS_ITCM_SIZE);
    memset(bus->dtcm, 0, NDS_DTCM_SIZE);
    memset(bus->vram, 0, NDS_VRAM_SIZE);
    memset(bus->palette, 0, NDS_PALETTE_SIZE);
    memset(bus->oam, 0, NDS_OAM_SIZE);
    memset(bus->bios9, 0, NDS_BIOS9_SIZE);
    memset(bus->bios7, 0, NDS_BIOS7_SIZE);
    memset(bus->sram, 0, NDS_SRAM_SIZE);
    bus->wram_config = 0u;
    nds_irq_reset(&bus->irq[0]);
    nds_irq_reset(&bus->irq[1]);
    nds_timer_reset(&bus->timers[0]);
    nds_timer_reset(&bus->timers[1]);
    nds_dma_reset(&bus->dma[0]);
    nds_dma_reset(&bus->dma[1]);
    nds_ipc_reset(&bus->ipc);
    memset(bus->dma_fill, 0, sizeof(bus->dma_fill));
    memset(bus->dispstat, 0, sizeof(bus->dispstat));
    memset(bus->keycnt, 0, sizeof(bus->keycnt));
    nds_touch_spi_reset(&bus->touch_spi);
    memset(bus->math, 0, sizeof(bus->math));
    bus->vcount = 0u;
    bus->powcnt1 = 0u;
    bus->powcnt2 = 0u;
    bus->postflg = 0u;
}

int nds_bus_wram_access(const nds_bus_t *bus, int is_arm9, uint32_t addr,
                        uint32_t *offset)
{
    uint32_t off;
    const uint32_t cfg = bus->wram_config & 3u;

    if (bus == NULL || offset == NULL) {
        return 0;
    }
    if (is_arm9 != 0) {
        if (addr < UINT32_C(0x03000000) || addr >= UINT32_C(0x04000000)) {
            return 0;
        }
        off = addr - UINT32_C(0x03000000);
        if (cfg == 0u) {
            *offset = off & 0x7FFFu;
        } else if (cfg == 1u) {
            *offset = 0x4000u + (off & 0x3FFFu);
        } else if (cfg == 2u) {
            *offset = off & 0x3FFFu;
        } else {
            return 0;
        }
    } else {
        if (addr < UINT32_C(0x03000000) || addr >= UINT32_C(0x03800000)) {
            return 0;
        }
        off = addr - UINT32_C(0x03000000);
        if (cfg == 0u) {
            return 0;
        } else if (cfg == 1u) {
            *offset = off & 0x3FFFu;
        } else if (cfg == 2u) {
            *offset = 0x4000u + (off & 0x3FFFu);
        } else {
            *offset = off & 0x7FFFu;
        }
    }
    return 1;
}
