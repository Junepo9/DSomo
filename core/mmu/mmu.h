#ifndef DSOMO_MMU_H
#define DSOMO_MMU_H

#include <stdint.h>

/*
 * CP15 / protection-unit state for the ARM946E-S. Instruction and data TCM
 * backing storage is owned by the bus; this structure holds only control
 * state and configuration registers.
 */
typedef struct nds_mmu_t {
    uint32_t cp15[16];
    uint32_t itcm_size;
    uint32_t dtcm_size;
    uint32_t dtcm_base;
    uint8_t enabled;
} nds_mmu_t;

void nds_mmu_reset(nds_mmu_t *mmu);

#endif
