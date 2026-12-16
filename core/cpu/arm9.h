#ifndef DSOMO_ARM9_H
#define DSOMO_ARM9_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

#include "cpu/cpu.h"
#include "mmu/mmu.h"

/* Architectural state of the ARM946E-S (ARMv5TE + CP15/TCM). */
typedef struct nds_arm9_t {
    nds_cpu_t cpu;
    nds_mmu_t mmu;
} nds_arm9_t;

void nds_arm9_reset(nds_arm9_t *arm);


#ifdef __cplusplus
}
#endif
#endif
