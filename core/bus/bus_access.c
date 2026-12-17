#include "bus/bus.h"

#include "bus/bus_internal.h"
#include "mmu/mmu.h"
#include "nds/nds.h"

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
    return nds_bus_phys_ptr(nds, is_arm9, pa);
}

uint8_t *nds_bus_mem_ptr(struct nds_t *nds, int is_arm9, uint32_t addr,
                         int phys)
{
    uint32_t pa;

    if (nds == NULL) {
        return NULL;
    }
    if (phys != 0) {
        return nds_bus_phys_ptr(nds, is_arm9, addr);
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

