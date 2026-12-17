#include "bus/bus.h"

#include "bus/bus_internal.h"
#include "mmu/mmu.h"
#include "nds/nds.h"

#include "bus/bus.h"

#include "bus/bus_internal.h"
#include "mmu/mmu.h"
#include "nds/nds.h"

int nds_bus_is_io(uint32_t addr)
{
    return addr >= UINT32_C(0x04000000) && addr < UINT32_C(0x05000000);
}

/* Physical map used by DMA and by the ARM9 after MMU translation. */
uint8_t *nds_bus_phys_ptr(struct nds_t *nds, int is_arm9, uint32_t addr)
{
    nds_bus_t *bus = &nds->bus;

    if (is_arm9 != 0 && addr >= UINT32_C(0xFFFF0000) &&
        addr < UINT32_C(0xFFFF0000) + NDS_BIOS9_SIZE) {
        return bus->bios9 + (addr - UINT32_C(0xFFFF0000));
    }
    if (is_arm9 == 0 && addr < NDS_BIOS7_SIZE) {
        return bus->bios7 + addr;
    }
    if (addr >= UINT32_C(0x02000000) && addr < UINT32_C(0x03000000)) {
        return bus->main_ram +
               ((addr - UINT32_C(0x02000000)) & (NDS_MAIN_RAM_SIZE - 1u));
    }
    if (addr >= UINT32_C(0x03000000) &&
        addr < (is_arm9 != 0 ? UINT32_C(0x04000000)
                             : UINT32_C(0x03800000))) {
        uint32_t off;
        if (nds_bus_wram_access(bus, is_arm9, addr, &off) != 0) {
            return bus->shared_wram + off;
        }
        if (is_arm9 == 0) {
            return bus->arm7_wram +
                   ((addr - UINT32_C(0x03000000)) & 0xFFFFu);
        }
        return NULL;
    }
    if (is_arm9 == 0 && addr >= UINT32_C(0x03800000) &&
        addr < UINT32_C(0x04000000)) {
        return bus->arm7_wram +
               ((addr - UINT32_C(0x03800000)) & 0xFFFFu);
    }
    if (addr >= UINT32_C(0x05000000) && addr < UINT32_C(0x05000800)) {
        return bus->palette + (addr - UINT32_C(0x05000000));
    }
    if (addr >= UINT32_C(0x06000000) && addr < UINT32_C(0x07000000)) {
        /* Linear bank A-D window, then wrap the remaining VRAM banks. */
        const uint32_t off = addr - UINT32_C(0x06000000);
        if (off < UINT32_C(0x80000)) {
            return bus->vram + off;
        }
        return bus->vram + (off % NDS_VRAM_SIZE);
    }
    if (addr >= UINT32_C(0x07000000) && addr < UINT32_C(0x07000800)) {
        return bus->oam + (addr - UINT32_C(0x07000000));
    }
    if (addr >= UINT32_C(0x08000000) && addr < UINT32_C(0x0A000000)) {
        const uint32_t off = addr - UINT32_C(0x08000000);
        if (off < nds->cart.rom_size) {
            return nds->cart.rom + off;
        }
        return NULL;
    }
    if (addr >= UINT32_C(0x0A000000) && addr < UINT32_C(0x0A010000)) {
        return bus->sram + (addr - UINT32_C(0x0A000000));
    }
    return NULL;
}
