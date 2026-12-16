#include "bus/bus.h"

#include <stdlib.h>
#include <string.h>

static void bus_free(nds_bus_t *bus)
{
    free(bus->main_ram);
    free(bus->shared_wram);
    free(bus->arm7_wram);
    bus->main_ram = NULL;
    bus->shared_wram = NULL;
    bus->arm7_wram = NULL;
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
    if (bus->main_ram == NULL || bus->shared_wram == NULL ||
        bus->arm7_wram == NULL) {
        bus_free(bus);
        return -1;
    }
    return 0;
}

void nds_bus_destroy(nds_bus_t *bus)
{
    if (bus == NULL) {
        return;
    }
    bus_free(bus);
    bus->wram_config = 0;
}

void nds_bus_reset(nds_bus_t *bus)
{
    if (bus == NULL) {
        return;
    }
    if (bus->main_ram != NULL) {
        memset(bus->main_ram, 0, NDS_MAIN_RAM_SIZE);
    }
    if (bus->shared_wram != NULL) {
        memset(bus->shared_wram, 0, NDS_SHARED_WRAM_SIZE);
    }
    if (bus->arm7_wram != NULL) {
        memset(bus->arm7_wram, 0, NDS_ARM7_WRAM_SIZE);
    }
    bus->wram_config = 0;
}
