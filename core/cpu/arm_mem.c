#include "cpu/arm_internal.h"

#include "bus/bus.h"
#include "cpu/alu.h"
#include "nds/nds.h"

static int arm9_cpu(const nds_cpu_t *cpu)
{
    return cpu->cpu_id == NDS_CPU_ARM9;
}

static void arm_store_pc(nds_cpu_t *cpu, uint32_t value)
{
    if (cpu->is_v5te != 0u) {
        nds_cpu_set_cpsr(cpu, (cpu->cpsr & ~NDS_PSR_T) |
                              ((value & 1u) != 0u ? NDS_PSR_T : 0u));
    }
    nds_cpu_branch(cpu, value);
}

static void arm_single(struct nds_t *nds, nds_cpu_t *cpu, uint32_t insn,
                       uint32_t pc)
{
    const unsigned rn = (insn >> 16) & 15u;
    const unsigned rd = (insn >> 12) & 15u;
    const int is_byte = (insn & 0x00400000u) != 0u;
    const int is_load = (insn & 0x00100000u) != 0u;
    const int wb = (insn & 0x00200000u) != 0u;
    const int pre = (insn & 0x01000000u) != 0u;
    const int up = (insn & 0x00800000u) != 0u;
    const int arm9 = arm9_cpu(cpu);
    uint32_t offset;
    uint32_t base;
    uint32_t addressed;
    uint32_t address;
    uint32_t store_value;
    uint32_t value;

    if ((insn & 0x02000000u) != 0u) {
        const unsigned type = (insn >> 5) & 3u;
        const unsigned amount = (insn >> 7) & 31u;
        uint32_t ignored;
        offset = nds_shift_imm(cpu->r[insn & 15u], type, amount,
                               (cpu->cpsr & NDS_PSR_C) != 0u ? 1u : 0u,
                               &ignored);
    } else {
        offset = insn & 0xFFFu;
    }
    base = cpu->r[rn];
    addressed = up != 0 ? base + offset : base - offset;
    address = pre != 0 ? addressed : base;
    store_value = cpu->r[rd];
    if ((pre == 0 || wb != 0) && rn != 15u) {
        cpu->r[rn] = addressed;
    }
    if (is_load != 0) {
        if (is_byte != 0) {
            value = nds_bus_read8(nds, arm9, address);
        } else {
            value = nds_ror(nds_bus_read32(nds, arm9, address & ~3u),
                            (address & 3u) * 8u);
        }
        if (rd == 15u) {
            arm_store_pc(cpu, value);
        } else {
            cpu->r[rd] = value;
        }
    } else if (is_byte != 0) {
        nds_bus_write8(nds, arm9, address, (uint8_t)store_value);
    } else {
        nds_bus_write32(nds, arm9, address & ~3u, store_value);
    }
    cpu->last_cycles = 3u;
    if (cpu->fault != 0u) {
        nds_cpu_data_abort(cpu, pc + 8u);
    }
}

int nds_arm_exec_mem(struct nds_t *nds, nds_cpu_t *cpu, uint32_t insn,
                     uint32_t pc, uint32_t *next_pc)
{
    (void)next_pc;
    if ((insn & 0x0F000000u) == 0x0E000000u) {
        int handled = 0;
        nds_arm_cp15(nds, cpu, insn, &handled);
        return handled;
    }
    if ((insn & 0x0D70F000u) == 0x0550F000u) { /* PLD */
        cpu->last_cycles = 1u;
        return 1;
    }
    if ((insn & 0x0F8000F0u) == 0x01000090u &&
        (insn & 0x00000F00u) == 0u) { /* SWP / SWPB */
        nds_arm_exec_swap(nds, cpu, insn);
        if (cpu->fault != 0u) {
            nds_cpu_data_abort(cpu, pc + 8u);
        }
        return 1;
    }
    if ((insn & 0x0C000000u) == 0x04000000u) { /* single transfer */
        if ((insn & 0x02000010u) == 0x02000010u) {
            return 0; /* register offset with bit4=1 is undefined */
        }
        arm_single(nds, cpu, insn, pc);
        return 1;
    }
    if ((insn & 0x0E000000u) == 0x08000000u) { /* LDM / STM */
        nds_arm_exec_block(nds, cpu, insn);
        if (cpu->fault != 0u) {
            nds_cpu_data_abort(cpu, pc + 8u);
        }
        return 1;
    }
    if ((insn & 0x0E000090u) == 0x00000090u) { /* halfword / double */
        int handled = 0;
        nds_arm_exec_extra(nds, cpu, insn, &handled);
        if (handled != 0 && cpu->fault != 0u) {
            nds_cpu_data_abort(cpu, pc + 8u);
        }
        return handled;
    }
    return 0;
}
