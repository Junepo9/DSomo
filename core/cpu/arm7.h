#ifndef DSOMO_ARM7_H
#define DSOMO_ARM7_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

#include "cpu/cpu.h"

/* Architectural state of the ARM7TDMI (ARMv4T). */
typedef struct nds_arm7_t {
    nds_cpu_t cpu;
} nds_arm7_t;

void nds_arm7_reset(nds_arm7_t *arm);


#ifdef __cplusplus
}
#endif
#endif
