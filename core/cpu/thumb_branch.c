#include "cpu/arm_internal.h"

#include "cpu/alu.h"
#include "nds/nds.h"

static int branch_arm9(const nds_cpu_t *cpu)
{
    return cpu->cpu_id == NDS_CPU_ARM9;
}

static void thumb_high(struct nds_t *nds, nds_cpu_t *cpu, uint16_t insn,
                       uint32_t pc, uint32_t *next_pc, int *handled)
{
    const unsigned op = (insn >> 8) & 3u;
    const unsigned h1 = (insn >> 7) & 1u;
    const unsigned h2 = (insn >> 6) & 1u;
    const unsigned rs = ((insn >> 3) & 7u) | (h2 << 3);
    const unsigned rd = (insn & 7u) | (h1 << 3);
    uint32_t carry = 0u;
    uint32_t overflow = 0u;
    uint32_t result;

    (void)nds;
    (void)pc;
    *handled = 1;
    if (op == 0u) {
        result = cpu->r[rd] + cpu->r[rs];
        if (rd == 15u) {
            nds_cpu_branch(cpu, result & ~1u);
            cpu->last_cycles = 2u;
        } else {
            cpu->r[rd] = result;
        }
    } else if (op == 1u) {
        result = nds_sub_flags(cpu->r[rd], cpu->r[rs], 1u, &carry, &overflow);
        nds_set_nzcv(cpu, result, carry, overflow);
    } else if (op == 2u) {
        if (rd == 15u) {
            nds_cpu_branch(cpu, cpu->r[rs] & ~1u);
            cpu->last_cycles = 2u;
        } else {
            cpu->r[rd] = cpu->r[rs];
        }
    } else {
        const uint32_t target = cpu->r[rs];
        if (h1 != 0u) { /* BLX(2), ARMv5T only */
            if (cpu->is_v5te == 0u || (insn & 7u) != 0u) {
                nds_cpu_undefined(cpu, *next_pc);
                return;
            }
            cpu->r[14] = *next_pc | 1u;
        }
        nds_cpu_set_cpsr(cpu, (cpu->cpsr & ~NDS_PSR_T) |
                              ((target & 1u) != 0u ? NDS_PSR_T : 0u));
        nds_cpu_branch(cpu, target);
        cpu->last_cycles = 3u;
    }
}

static void thumb_push_pop(struct nds_t *nds, nds_cpu_t *cpu, uint16_t insn,
                           int *handled)
{
    const int arm9 = branch_arm9(cpu);
    const int is_pop = (insn & 0x0800u) != 0u;
    const int extra = (insn & 0x0100u) != 0u;
    const unsigned rlist = insn & 0xFFu;
    unsigned count = 0u;
    unsigned reg;
    uint32_t address;
    uint32_t pc_value = 0u;

    *handled = 1;
    for (reg = 0u; reg < 8u; ++reg) {
        if ((rlist & (1u << reg)) != 0u) {
            ++count;
        }
    }
    if (is_pop == 0) {
        const uint32_t new_sp = cpu->r[13] -
            (count + (extra != 0 ? 1u : 0u)) * 4u;
        address = new_sp;
        for (reg = 0u; reg < 8u; ++reg) {
            if ((rlist & (1u << reg)) != 0u) {
                nds_bus_write32(nds, arm9, address, cpu->r[reg]);
                address += 4u;
            }
        }
        if (extra != 0) {
            nds_bus_write32(nds, arm9, address, cpu->r[14]);
        }
        cpu->r[13] = new_sp;
    } else {
        address = cpu->r[13];
        for (reg = 0u; reg < 8u; ++reg) {
            if ((rlist & (1u << reg)) != 0u) {
                cpu->r[reg] = nds_bus_read32(nds, arm9, address);
                address += 4u;
            }
        }
        if (extra != 0) {
            pc_value = nds_bus_read32(nds, arm9, address);
        }
        cpu->r[13] = address + (extra != 0 ? 4u : 0u);
        if (extra != 0) {
            if (arm9 != 0) {
                nds_cpu_set_cpsr(cpu, (cpu->cpsr & ~NDS_PSR_T) |
                                      ((pc_value & 1u) != 0u ? NDS_PSR_T : 0u));
            }
            nds_cpu_branch(cpu, pc_value);
        }
    }
    cpu->last_cycles = count + 3u;
}

void nds_thumb_branch(struct nds_t *nds, nds_cpu_t *cpu, uint16_t insn,
                      uint32_t pc, uint32_t *next_pc, int *handled)
{
    const unsigned top = insn >> 12;

    *handled = 1;
    if ((insn & 0xFC00u) == 0x4400u) {
        thumb_high(nds, cpu, insn, pc, next_pc, handled);
        return;
    }
    if ((insn & 0xFE00u) == 0xB400u || (insn & 0xFE00u) == 0xBC00u) {
        thumb_push_pop(nds, cpu, insn, handled);
        return;
    }
    if ((insn & 0xFF00u) == 0xBE00u) { /* BKPT */
        if (cpu->is_v5te != 0u) {
            nds_cpu_prefetch_abort(cpu, pc + 4u);
        } else {
            nds_cpu_undefined(cpu, *next_pc);
        }
        cpu->last_cycles = 2u;
        return;
    }
    if (top == 0xDu) {
        const unsigned cond = (insn >> 8) & 15u;
        if (cond == 0xFu) { /* SWI */
            nds_cpu_swi(cpu, *next_pc);
            cpu->last_cycles = 3u;
            return;
        }
        if (cond == 0xEu) {
            nds_cpu_undefined(cpu, *next_pc);
            return;
        }
        if (nds_cond_passed(cpu, cond) != 0) {
            const uint32_t offset =
                nds_sign_extend(insn & 0xFFu, 8) << 1;
            nds_cpu_branch(cpu, cpu->r[15] + offset);
            cpu->last_cycles = 3u;
        }
        return;
    }
    if ((insn & 0xF800u) == 0xE000u) { /* unconditional branch */
        const uint32_t offset = nds_sign_extend(insn & 0x7FFu, 11) << 1;
        nds_cpu_branch(cpu, cpu->r[15] + offset);
        cpu->last_cycles = 3u;
        return;
    }
    if ((insn & 0xF800u) == 0xF000u) { /* BL/BLX first half */
        const uint32_t offset = nds_sign_extend(insn & 0x7FFu, 11) << 12;
        cpu->r[14] = cpu->r[15] + offset;
        return;
    }
    if ((insn & 0xF800u) == 0xF800u) { /* BL second half */
        const uint32_t target = cpu->r[14] + ((uint32_t)(insn & 0x7FFu) << 1);
        cpu->r[14] = *next_pc | 1u;
        nds_cpu_branch(cpu, target);
        cpu->last_cycles = 3u;
        return;
    }
    if ((insn & 0xF800u) == 0xE800u) { /* BLX second half (ARMv5T) */
        if (cpu->is_v5te == 0u) {
            nds_cpu_undefined(cpu, *next_pc);
            return;
        }
        {
            const uint32_t target = cpu->r[14] +
                                    ((uint32_t)(insn & 0x7FFu) << 1);
            cpu->r[14] = *next_pc | 1u;
            nds_cpu_set_cpsr(cpu, cpu->cpsr & ~NDS_PSR_T);
            nds_cpu_branch(cpu, target);
        }
        cpu->last_cycles = 3u;
        return;
    }
    *handled = 0;
}
