#include "cpu/arm_internal.h"

#include "bus/bus.h"
#include "nds/nds.h"

static int arm9_cpu(const nds_cpu_t *cpu)
{
    return cpu->cpu_id == NDS_CPU_ARM9;
}

static void block_load_pc(nds_cpu_t *cpu, uint32_t value, int restore_psr)
{
    if (restore_psr != 0) {
        const uint32_t spsr = nds_cpu_get_spsr(cpu);
        nds_cpu_set_cpsr(cpu, spsr);
    } else if (cpu->is_v5te != 0u) {
        nds_cpu_set_cpsr(cpu, (cpu->cpsr & ~NDS_PSR_T) |
                              ((value & 1u) != 0u ? NDS_PSR_T : 0u));
    }
    nds_cpu_branch(cpu, value);
}

void nds_arm_exec_block(struct nds_t *nds, nds_cpu_t *cpu, uint32_t insn)
{
    const unsigned rn = (insn >> 16) & 15u;
    const uint32_t reglist = insn & 0xFFFFu;
    const int pre = (insn & 0x01000000u) != 0u;
    const int up = (insn & 0x00800000u) != 0u;
    const int force_user = (insn & 0x00400000u) != 0u;
    const int wb = (insn & 0x00200000u) != 0u;
    const int is_load = (insn & 0x00100000u) != 0u;
    const int arm9 = arm9_cpu(cpu);
    const uint32_t base = cpu->r[rn];
    uint32_t count = 0u;
    uint32_t start;
    uint32_t base_new;
    uint32_t pc_value = 0u;
    int restore_psr = 0;
    unsigned reg;

    for (reg = 0u; reg < 16u; ++reg) {
        if ((reglist & (UINT32_C(1) << reg)) != 0u) {
            ++count;
        }
    }
    if (count == 0u) {
        cpu->last_cycles = 2u;
        return;
    }
    if (up != 0) {
        start = pre != 0 ? base + 4u : base;
        base_new = base + count * 4u;
    } else {
        start = pre != 0 ? base - count * 4u : base - count * 4u + 4u;
        base_new = base - count * 4u;
    }

    if (is_load == 0) {
        uint32_t address = start;
        for (reg = 0u; reg < 16u; ++reg) {
            uint32_t value;
            if ((reglist & (UINT32_C(1) << reg)) == 0u) {
                continue;
            }
            value = force_user != 0 && reg >= 8u && reg <= 14u
                        ? nds_cpu_user_reg(cpu, reg) : cpu->r[reg];
            nds_bus_write32(nds, arm9, address, value);
            address += 4u;
        }
        if (wb != 0 && rn != 15u) {
            cpu->r[rn] = base_new;
        }
    } else {
        uint32_t address = start;
        const int base_in_list = (reglist & (UINT32_C(1) << rn)) != 0u;
        for (reg = 0u; reg < 16u; ++reg) {
            uint32_t value;
            if ((reglist & (UINT32_C(1) << reg)) == 0u) {
                continue;
            }
            value = nds_bus_read32(nds, arm9, address);
            address += 4u;
            if (reg == 15u) {
                pc_value = value;
                if (force_user != 0) {
                    restore_psr = 1;
                }
            } else if (force_user != 0 && reg >= 8u && reg <= 14u) {
                nds_cpu_set_user_reg(cpu, reg, value);
            } else {
                cpu->r[reg] = value;
            }
        }
        if (wb != 0 && rn != 15u && base_in_list == 0) {
            cpu->r[rn] = base_new;
        }
        if ((reglist & 0x8000u) != 0u) {
            block_load_pc(cpu, pc_value, restore_psr);
        }
    }
    cpu->last_cycles = count + 1u;
}

void nds_arm_exec_swap(struct nds_t *nds, nds_cpu_t *cpu, uint32_t insn)
{
    const unsigned rn = (insn >> 16) & 15u;
    const unsigned rd = (insn >> 12) & 15u;
    const unsigned rm = insn & 15u;
    const int is_byte = (insn & 0x00400000u) != 0u;
    const int arm9 = arm9_cpu(cpu);
    const uint32_t address = cpu->r[rn];
    const uint32_t source = cpu->r[rm];
    uint32_t old;

    if (is_byte != 0) {
        old = nds_bus_read8(nds, arm9, address);
        nds_bus_write8(nds, arm9, address, (uint8_t)source);
    } else {
        const uint32_t aligned = address & ~3u;
        old = nds_bus_read32(nds, arm9, aligned);
        nds_bus_write32(nds, arm9, aligned, source);
    }
    if (rd == 15u) {
        if (cpu->is_v5te != 0u) {
            nds_cpu_set_cpsr(cpu, (cpu->cpsr & ~NDS_PSR_T) |
                                  ((old & 1u) != 0u ? NDS_PSR_T : 0u));
        }
        nds_cpu_branch(cpu, old);
    } else {
        cpu->r[rd] = old;
    }
    cpu->last_cycles = 4u;
}
