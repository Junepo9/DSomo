#include "cpu/arm9.h"

#include <string.h>

void nds_arm9_reset(nds_arm9_t *cpu)
{
    if (cpu == NULL) {
        return;
    }
    memset(cpu, 0, sizeof(*cpu));
    nds_mmu_reset(&cpu->mmu);
}
