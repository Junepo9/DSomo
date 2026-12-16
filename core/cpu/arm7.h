#ifndef DSOMO_ARM7_H
#define DSOMO_ARM7_H

#include <stdint.h>

/* Architectural state of the ARM7TDMI (ARM7). Execution lands in Phase 1. */
typedef struct nds_arm7_t {
    uint32_t r[16];
    uint32_t cpsr;
    uint32_t spsr;
    uint8_t thumb;
    uint8_t halted;
} nds_arm7_t;

void nds_arm7_reset(nds_arm7_t *cpu);

#endif
