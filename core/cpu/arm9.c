#include "cpu/arm9.h"

#include <stddef.h>

void nds_arm9_reset(nds_arm9_t *arm)
{
    if (arm == NULL) {
        return;
    }
    nds_mmu_reset(&arm->mmu);
    arm->cpu.mmu = &arm->mmu;
    nds_cpu_reset(&arm->cpu, NDS_CPU_ARM9, 1u, 0xFFFF0000u);
}
