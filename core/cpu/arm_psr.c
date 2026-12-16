#include "cpu/arm_internal.h"

#include "cpu/alu.h"
#include "nds/nds.h"

static uint32_t arm_clz(uint32_t value)
{
    uint32_t count = 0u;

    if (value == 0u) {
        return 32u;
    }
    while ((value & 0x80000000u) == 0u) {
        value <<= 1;
        ++count;
    }
    return count;
}

static void arm_psr_write_reg(nds_cpu_t *cpu, unsigned reg, uint32_t value)
{
    if (reg == 15u) {
        nds_cpu_branch(cpu, value);
    } else {
        cpu->r[reg] = value;
    }
}

static uint32_t arm_msr_mask(uint32_t insn, uint32_t old_value)
{
    const unsigned fields = (insn >> 16) & 15u;
    uint32_t mask = 0u;

    if ((fields & 8u) != 0u) {
        mask |= 0xFF000000u;
    }
    if ((fields & 4u) != 0u) {
        mask |= 0x00FF0000u;
    }
    if ((fields & 2u) != 0u) {
        mask |= 0x0000FF00u;
    }
    if ((fields & 1u) != 0u) {
        mask |= 0x000000FFu;
    }
    if ((old_value & NDS_PSR_MODE_MASK) == NDS_MODE_USR) {
        mask &= 0xFF000000u;
    }
    return mask;
}

static void arm_msr_apply(nds_cpu_t *cpu, uint32_t insn, uint32_t value)
{
    const int use_spsr = (insn & 0x00400000u) != 0u;

    if (use_spsr != 0) {
        const uint32_t old = nds_cpu_get_spsr(cpu);
        const uint32_t mask = arm_msr_mask(insn, old);
        const uint32_t next = (old & ~mask) | (value & mask);
        nds_cpu_set_spsr(cpu, next);
    } else {
        const uint32_t mask = arm_msr_mask(insn, cpu->cpsr) & ~NDS_PSR_T;
        const uint32_t next = (cpu->cpsr & ~mask) | (value & mask);
        nds_cpu_set_cpsr(cpu, next);
    }
}

int nds_arm_exec_psr(nds_cpu_t *cpu, uint32_t insn)
{
    if ((insn & 0x0FBF0FFFu) == 0x010F0000u) { /* MRS */
        const uint32_t value = (insn & 0x00400000u) != 0u
                                   ? nds_cpu_get_spsr(cpu) : cpu->cpsr;
        arm_psr_write_reg(cpu, (insn >> 12) & 15u, value);
        return 1;
    }
    if ((insn & 0x0FB0FFF0u) == 0x0120F000u) { /* MSR register */
        arm_msr_apply(cpu, insn, cpu->r[insn & 15u]);
        return 1;
    }
    if ((insn & 0x0FB0F000u) == 0x0320F000u) { /* MSR immediate */
        const unsigned rotate = ((insn >> 8) & 15u) * 2u;
        arm_msr_apply(cpu, insn, nds_ror(insn & 0xFFu, rotate));
        return 1;
    }
    if ((insn & 0x0FFF0FF0u) == 0x016F0F10u) { /* CLZ (ARMv5) */
        if (cpu->is_v5te != 0u) {
            arm_psr_write_reg(cpu, (insn >> 12) & 15u,
                              arm_clz(cpu->r[insn & 15u]));
            return 1;
        }
        return -1;
    }
    return 0;
}
