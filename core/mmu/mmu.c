#include "mmu/mmu.h"

#include <string.h>

void nds_mmu_reset(nds_mmu_t *mmu)
{
    if (mmu == NULL) {
        return;
    }
    memset(mmu, 0, sizeof(*mmu));
}
