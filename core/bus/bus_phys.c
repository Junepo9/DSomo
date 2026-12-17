#include "bus/bus.h"

#include "bus/bus_internal.h"
#include "nds/nds.h"

static uint8_t phys_read8(struct nds_t *nds, int is_arm9, uint32_t addr)
{
    uint8_t *p = nds_bus_mem_ptr(nds, is_arm9, addr, 1);
    if (p != NULL) {
        return *p;
    }
    if (nds_bus_is_io(addr)) {
        return (uint8_t)nds_bus_io_read(nds, is_arm9,
                                        addr - NDS_IO_BASE, 1u);
    }
    return 0u;
}

static void phys_write8(struct nds_t *nds, int is_arm9, uint32_t addr,
                        uint8_t value)
{
    uint8_t *p;
    if (nds_bus_is_io(addr)) {
        nds_bus_io_write(nds, is_arm9, addr - NDS_IO_BASE, value, 1u);
        return;
    }
    p = nds_bus_mem_ptr(nds, is_arm9, addr, 1);
    if (p != NULL) {
        *p = value;
    }
}

uint16_t nds_bus_phys_read16(struct nds_t *nds, int is_arm9, uint32_t addr)
{
    if (nds == NULL) {
        return 0u;
    }
    if (nds_bus_is_io(addr)) {
        return (uint16_t)nds_bus_io_read(nds, is_arm9,
                                         addr - NDS_IO_BASE, 2u);
    }
    return (uint16_t)phys_read8(nds, is_arm9, addr) |
           ((uint16_t)phys_read8(nds, is_arm9, addr + 1u) << 8);
}

uint32_t nds_bus_phys_read32(struct nds_t *nds, int is_arm9, uint32_t addr)
{
    if (nds == NULL) {
        return 0u;
    }
    if (nds_bus_is_io(addr)) {
        return nds_bus_io_read(nds, is_arm9, addr - NDS_IO_BASE, 4u);
    }
    return (uint32_t)nds_bus_phys_read16(nds, is_arm9, addr) |
           ((uint32_t)nds_bus_phys_read16(nds, is_arm9, addr + 2u) << 16);
}

void nds_bus_phys_write16(struct nds_t *nds, int is_arm9, uint32_t addr,
                          uint16_t value)
{
    if (nds == NULL) {
        return;
    }
    if (nds_bus_is_io(addr)) {
        nds_bus_io_write(nds, is_arm9, addr - NDS_IO_BASE, value, 2u);
        return;
    }
    phys_write8(nds, is_arm9, addr, (uint8_t)value);
    phys_write8(nds, is_arm9, addr + 1u, (uint8_t)(value >> 8));
}

void nds_bus_phys_write32(struct nds_t *nds, int is_arm9, uint32_t addr,
                          uint32_t value)
{
    if (nds == NULL) {
        return;
    }
    if (nds_bus_is_io(addr)) {
        nds_bus_io_write(nds, is_arm9, addr - NDS_IO_BASE, value, 4u);
        return;
    }
    nds_bus_phys_write16(nds, is_arm9, addr, (uint16_t)value);
    nds_bus_phys_write16(nds, is_arm9, addr + 2u, (uint16_t)(value >> 16));
}
