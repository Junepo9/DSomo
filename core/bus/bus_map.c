#include "bus/bus.h"

#include "bus/bus_internal.h"
#include "mmu/mmu.h"
#include "nds/nds.h"

int nds_bus_is_io(uint32_t addr)
{
    return addr >= UINT32_C(0x04000000) && addr < UINT32_C(0x05000000);
}

/* Physical map used by DMA and by the ARM9 after MMU translation. */
static uint8_t *bus_phys_ptr(struct nds_t *nds, int is_arm9, uint32_t addr)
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

static int bus_translate(struct nds_t *nds, int is_arm9, uint32_t addr,
                         unsigned access, uint32_t *pa)
{
    if (is_arm9 == 0 ||
        nds_mmu_translation_active(&nds->arm9.mmu) == 0) {
        *pa = addr;
        return 1;
    }
    if (nds_mmu_translate(nds, addr, access, pa) == 0) {
        nds->arm9.cpu.fault = 1u;
        return 0;
    }
    return 1;
}

/* Resolve a physical address, applying ARM9 TCM redirection. */
static uint8_t *bus_pa_ptr(struct nds_t *nds, int is_arm9, uint32_t pa)
{
    nds_bus_t *bus = &nds->bus;

    if (is_arm9 != 0) {
        const nds_mmu_t *mmu = &nds->arm9.mmu;
        if (pa < mmu->itcm_size) {
            return bus->itcm + pa;
        }
        if (mmu->dtcm_size != 0u && pa >= mmu->dtcm_base &&
            pa < mmu->dtcm_base + mmu->dtcm_size) {
            return bus->dtcm + (pa - mmu->dtcm_base);
        }
    }
    return bus_phys_ptr(nds, is_arm9, pa);
}

uint8_t *nds_bus_mem_ptr(struct nds_t *nds, int is_arm9, uint32_t addr,
                         int phys)
{
    uint32_t pa;

    if (nds == NULL) {
        return NULL;
    }
    if (phys != 0) {
        return bus_phys_ptr(nds, is_arm9, addr);
    }
    if (bus_translate(nds, is_arm9, addr, 0u, &pa) == 0) {
        return NULL;
    }
    return bus_pa_ptr(nds, is_arm9, pa);
}

uint8_t nds_bus_read8(struct nds_t *nds, int is_arm9, uint32_t addr)
{
    uint32_t pa;
    uint8_t *p;

    if (nds == NULL ||
        bus_translate(nds, is_arm9, addr, 0u, &pa) == 0) {
        return 0u;
    }
    if (nds_bus_is_io(pa)) {
        return (uint8_t)nds_bus_io_read(nds, is_arm9, pa - NDS_IO_BASE, 1u);
    }
    p = bus_pa_ptr(nds, is_arm9, pa);
    return p != NULL ? *p : 0u;
}

uint16_t nds_bus_read16(struct nds_t *nds, int is_arm9, uint32_t addr)
{
    uint32_t pa;

    if (nds == NULL ||
        bus_translate(nds, is_arm9, addr, 0u, &pa) == 0) {
        return 0u;
    }
    if (nds_bus_is_io(pa)) {
        return (uint16_t)nds_bus_io_read(nds, is_arm9, pa - NDS_IO_BASE, 2u);
    }
    return (uint16_t)nds_bus_read8(nds, is_arm9, addr) |
           ((uint16_t)nds_bus_read8(nds, is_arm9, addr + 1u) << 8);
}

uint32_t nds_bus_read32(struct nds_t *nds, int is_arm9, uint32_t addr)
{
    uint32_t pa;

    if (nds == NULL ||
        bus_translate(nds, is_arm9, addr, 0u, &pa) == 0) {
        return 0u;
    }
    if (nds_bus_is_io(pa)) {
        return nds_bus_io_read(nds, is_arm9, pa - NDS_IO_BASE, 4u);
    }
    return (uint32_t)nds_bus_read8(nds, is_arm9, addr) |
           ((uint32_t)nds_bus_read8(nds, is_arm9, addr + 1u) << 8) |
           ((uint32_t)nds_bus_read8(nds, is_arm9, addr + 2u) << 16) |
           ((uint32_t)nds_bus_read8(nds, is_arm9, addr + 3u) << 24);
}

void nds_bus_write8(struct nds_t *nds, int is_arm9, uint32_t addr,
                    uint8_t value)
{
    uint32_t pa;
    uint8_t *p;

    if (nds == NULL ||
        bus_translate(nds, is_arm9, addr, NDS_MMU_WRITE, &pa) == 0) {
        return;
    }
    if (nds_bus_is_io(pa)) {
        nds_bus_io_write(nds, is_arm9, pa - NDS_IO_BASE, value, 1u);
        return;
    }
    p = bus_pa_ptr(nds, is_arm9, pa);
    if (p != NULL) {
        *p = value;
    }
}

void nds_bus_write16(struct nds_t *nds, int is_arm9, uint32_t addr,
                     uint16_t value)
{
    uint32_t pa;

    if (nds == NULL ||
        bus_translate(nds, is_arm9, addr, NDS_MMU_WRITE, &pa) == 0) {
        return;
    }
    if (nds_bus_is_io(pa)) {
        nds_bus_io_write(nds, is_arm9, pa - NDS_IO_BASE, value, 2u);
        return;
    }
    nds_bus_write8(nds, is_arm9, addr, (uint8_t)value);
    nds_bus_write8(nds, is_arm9, addr + 1u, (uint8_t)(value >> 8));
}

void nds_bus_write32(struct nds_t *nds, int is_arm9, uint32_t addr,
                     uint32_t value)
{
    uint32_t pa;

    if (nds == NULL ||
        bus_translate(nds, is_arm9, addr, NDS_MMU_WRITE, &pa) == 0) {
        return;
    }
    if (nds_bus_is_io(pa)) {
        nds_bus_io_write(nds, is_arm9, pa - NDS_IO_BASE, value, 4u);
        return;
    }
    nds_bus_write8(nds, is_arm9, addr, (uint8_t)value);
    nds_bus_write8(nds, is_arm9, addr + 1u, (uint8_t)(value >> 8));
    nds_bus_write8(nds, is_arm9, addr + 2u, (uint8_t)(value >> 16));
    nds_bus_write8(nds, is_arm9, addr + 3u, (uint8_t)(value >> 24));
}

