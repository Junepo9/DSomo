#include "cpu/arm_internal.h"

#include "bus/bus.h"
#include "nds/nds.h"

void nds_thumb_exec(struct nds_t *nds, nds_cpu_t *cpu, uint32_t pc,
                    uint32_t *next_pc)
{
    const uint16_t insn =
        nds_bus_read16(nds, cpu->cpu_id == NDS_CPU_ARM9, pc);
    const unsigned top = insn >> 12;
    int handled = 0;

    cpu->r[15] = pc + 4u;
    *next_pc = pc + 2u;
    cpu->last_cycles = 1u;
    if (cpu->fault != 0u) {
        cpu->last_cycles = 2u;
        nds_cpu_prefetch_abort(cpu, pc + 4u);
        return;
    }

    if (top <= 0x3u || (top == 0x4u && (insn & 0x0C00u) == 0u)) {
        nds_thumb_alu(nds, cpu, insn, pc, next_pc, &handled);
    } else if (top == 0x4u && (insn & 0x0400u) != 0u) {
        nds_thumb_branch(nds, cpu, insn, pc, next_pc, &handled);
    } else if (top == 0x4u || (top >= 0x5u && top <= 0xAu)) {
        nds_thumb_mem(nds, cpu, insn, pc, next_pc, &handled);
    } else if (top == 0xBu) {
        if ((insn & 0xFF00u) == 0xB000u) {
            nds_thumb_mem(nds, cpu, insn, pc, next_pc, &handled);
        } else {
            nds_thumb_branch(nds, cpu, insn, pc, next_pc, &handled);
        }
    } else if (top == 0xCu) {
        nds_thumb_mem(nds, cpu, insn, pc, next_pc, &handled);
    } else {
        nds_thumb_branch(nds, cpu, insn, pc, next_pc, &handled);
    }
    if (handled != 0) {
        if (cpu->fault != 0u) {
            cpu->last_cycles = 3u;
            nds_cpu_data_abort(cpu, pc + 8u);
        }
        return;
    }
    nds_cpu_undefined(cpu, *next_pc);
    cpu->last_cycles = 2u;
}
