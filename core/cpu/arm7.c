#include "cpu/arm7.h"

#include <string.h>

void nds_arm7_reset(nds_arm7_t *cpu)
{
    if (cpu == NULL) {
        return;
    }
    memset(cpu, 0, sizeof(*cpu));
}
