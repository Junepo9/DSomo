#ifndef DSOMO_BUS_INTERNAL_H
#define DSOMO_BUS_INTERNAL_H

#ifdef __cplusplus
extern "C" {
#endif

#include "bus/bus.h"

struct nds_t;

int nds_bus_is_io(uint32_t addr);
uint8_t *nds_bus_phys_ptr(struct nds_t *nds, int is_arm9, uint32_t addr);
uint32_t nds_bus_io_read_word(struct nds_t *nds, int is_arm9, uint32_t off);
void nds_bus_io_write_word(struct nds_t *nds, int is_arm9, uint32_t off,
                           uint32_t value);
uint8_t *nds_bus_mem_ptr(struct nds_t *nds, int is_arm9, uint32_t addr,
                         int phys);
uint32_t nds_bus_timer_read(struct nds_t *nds, int arm9, uint32_t off,
                            unsigned size);
void nds_bus_timer_write(struct nds_t *nds, int arm9, uint32_t off,
                         uint32_t value, unsigned size);


#ifdef __cplusplus
}
#endif
#endif
