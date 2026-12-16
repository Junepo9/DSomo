#ifndef DSOMO_ARM9_H
#define DSOMO_ARM9_H

#include <stdint.h>

#include "mmu/mmu.h"

/* Architectural state of the ARM946E-S (ARM9). Execution lands in Phase 1. */
typedef struct nds_arm9_t {
    uint32_t r[16];
    uint32_t cpsr;
    uint32_t spsr;
    uint8_t thumb;
    uint8_t halted;
    nds_mmu_t mmu;
} nds_arm9_t;

void nds_arm9_reset(nds_arm9_t *cpu);

#endif
