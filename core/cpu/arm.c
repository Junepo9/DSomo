#include "cpu/arm_internal.h"

#include "bus/bus.h"
#include "cpu/alu.h"
#include "nds/nds.h"

static int is_arm9(const nds_cpu_t *cpu)
{
    return cpu->cpu_id == NDS_CPU_ARM9;
}

void nds_arm_exec(struct nds_t *nds, nds_cpu_t *cpu, uint32_t pc,
                  uint32_t *next_pc)
{
    uint32_t insn;
    unsigned cond;
    int handled = 0;

    cpu->r[15] = pc + 8u;
    *next_pc = pc + 4u;
    cpu->last_cycles = 1u;
    insn = nds_bus_read32(nds, is_arm9(cpu), pc);
    if (cpu->fault != 0u) {
        cpu->last_cycles = 2u;
        nds_cpu_prefetch_abort(cpu, pc + 4u);
        return;
    }
    cond = insn >> 28;

    /* PLD is a hint with a 1111 condition field and must not fault. */
    if ((insn & 0xFD70F000u) == 0xF550F000u) {
        if (cpu->is_v5te != 0u) {
            return;
        }
        nds_cpu_undefined(cpu, *next_pc);
        cpu->last_cycles = 2u;
        return;
    }
    if (cond == 0xFu) {
        /* Unconditional ARMv5TE BLX(1) immediate. */
        if (cpu->is_v5te != 0u && (insn & 0xFE000000u) == 0xFA000000u) {
            const uint32_t offset =
                (nds_sign_extend(insn & 0x00FFFFFFu, 24) << 2) |
                (((insn >> 24) & 1u) << 1);
            const uint32_t target = cpu->r[15] + offset;
            cpu->r[14] = *next_pc;
            nds_cpu_set_cpsr(cpu, cpu->cpsr | NDS_PSR_T);
            nds_cpu_branch(cpu, target);
            cpu->last_cycles = 3u;
        } else {
            nds_cpu_undefined(cpu, *next_pc);
            cpu->last_cycles = 2u;
        }
        return;
    }
    if (nds_cond_passed(cpu, cond) == 0) {
        return;
    }

    /* BX / BLX register */
    if ((insn & 0x0FFFFFF0u) == 0x012FFF10u ||
        (insn & 0x0FFFFFF0u) == 0x012FFF30u) {
        const uint32_t target = cpu->r[insn & 0x0Fu];
        const int link = (insn & 0x20u) != 0u;
        if (link != 0 && cpu->is_v5te == 0u) {
            nds_cpu_undefined(cpu, *next_pc);
            cpu->last_cycles = 2u;
            return;
        }
        if (link != 0) {
            cpu->r[14] = *next_pc;
        }
        nds_cpu_set_cpsr(cpu, (cpu->cpsr & ~NDS_PSR_T) |
                              ((target & 1u) != 0u ? NDS_PSR_T : 0u));
        nds_cpu_branch(cpu, target);
        cpu->last_cycles = 3u;
        return;
    }

    /* B / BL */
    if ((insn & 0x0E000000u) == 0x0A000000u) {
        const uint32_t offset = nds_sign_extend(insn & 0x00FFFFFFu, 24) << 2;
        if ((insn & 0x01000000u) != 0u) {
            cpu->r[14] = *next_pc;
        }
        nds_cpu_branch(cpu, cpu->r[15] + offset);
        cpu->last_cycles = 3u;
        return;
    }

    /* SWI */
    if ((insn & 0x0F000000u) == 0x0F000000u) {
        nds_cpu_swi(cpu, *next_pc);
        cpu->last_cycles = 3u;
        return;
    }

    /* BKPT (ARMv5T and above) enters Prefetch Abort. */
    if ((insn & 0x0FF000F0u) == 0x01200070u) {
        if (cpu->is_v5te != 0u) {
            nds_cpu_prefetch_abort(cpu, *next_pc);
        } else {
            nds_cpu_undefined(cpu, *next_pc);
        }
        cpu->last_cycles = 2u;
        return;
    }

    nds_arm_exec_mul(nds, cpu, insn, pc, &handled);
    if (handled != 0) {
        return;
    }
    if (nds_arm_exec_alu(nds, cpu, insn, pc, next_pc) != 0) {
        return;
    }
    if (nds_arm_exec_mem(nds, cpu, insn, pc, next_pc) != 0) {
        return;
    }
    nds_cpu_undefined(cpu, *next_pc);
    cpu->last_cycles = 2u;
}
