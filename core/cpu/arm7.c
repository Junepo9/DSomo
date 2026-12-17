#include "cpu/arm7.h"

#include <stddef.h>

void nds_arm7_reset(nds_arm7_t *arm)
{
    if (arm == NULL) {
        return;
    }
    arm->cpu.mmu = NULL;
    nds_cpu_reset(&arm->cpu, NDS_CPU_ARM7, 0u, 0u);
}
