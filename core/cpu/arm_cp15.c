#include "cpu/arm_internal.h"

#include "mmu/mmu.h"
#include "nds/nds.h"

void nds_arm_cp15(struct nds_t *nds, nds_cpu_t *cpu, uint32_t insn,
                  int *handled)
{
    const unsigned cp = (insn >> 8) & 15u;
    const unsigned crn = (insn >> 16) & 15u;
    const unsigned rt = (insn >> 12) & 15u;
    const unsigned op1 = (insn >> 21) & 7u;
    const unsigned op2 = (insn >> 5) & 7u;
    const unsigned crm = insn & 15u;
    const int is_load = (insn & 0x00100000u) != 0u;

    (void)nds;
    *handled = 0;
    if ((insn & 0x0F000010u) != 0x0E000010u || cp != 15u ||
        cpu->is_v5te == 0u || cpu->mmu == NULL) {
        return;
    }
    if (is_load != 0) {
        const uint32_t value = nds_mmu_cp15_read(cpu->mmu, op1, crn, crm, op2);
        if (rt == 15u) {
            cpu->cpsr = (cpu->cpsr & ~NDS_PSR_FLAGS_MASK) |
                        (value & NDS_PSR_FLAGS_MASK);
        } else {
            cpu->r[rt] = value;
        }
    } else {
        nds_mmu_cp15_write(cpu->mmu, op1, crn, crm, op2, cpu->r[rt]);
    }
    cpu->last_cycles = 2u;
    *handled = 1;
}
