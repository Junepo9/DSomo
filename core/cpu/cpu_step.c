#include "cpu/cpu.h"

#include "cpu/arm_internal.h"
#include "irq/irq.h"
#include "nds/nds.h"
#include "nds/scheduler.h"

int nds_cpu_step(struct nds_t *nds, nds_cpu_t *cpu)
{
    uint32_t pc;
    uint32_t next_pc = 0u;

    if (nds == NULL || cpu == NULL) {
        return 0;
    }
    nds_scheduler_before_instruction(nds, cpu);
    if (cpu->halted != 0u) {
        if (nds_irq_pending(&nds->bus.irq[cpu->cpu_id]) == 0) {
            return 0;
        }
        cpu->halted = 0u;
    }
    if (nds_irq_pending(&nds->bus.irq[cpu->cpu_id]) != 0 &&
        (cpu->cpsr & NDS_PSR_I) == 0u) {
        nds_cpu_irq(cpu, cpu->r[15]);
        cpu->last_cycles = 2u;
        ++cpu->instructions;
        cpu->cycles += cpu->last_cycles;
        nds_scheduler_after_instruction(nds, cpu);
        return 1;
    }
    cpu->branched = 0u;
    cpu->fault = 0u;
    cpu->last_cycles = 1u;
    pc = cpu->r[15];
    if (nds_cpu_thumb(cpu) != 0) {
        nds_thumb_exec(nds, cpu, pc, &next_pc);
    } else {
        nds_arm_exec(nds, cpu, pc, &next_pc);
    }
    if (cpu->branched == 0u) {
        cpu->r[15] = nds_cpu_thumb(cpu) != 0 ? (next_pc & ~1u)
                                             : (next_pc & ~3u);
    }
    if (cpu->last_cycles == 0u) {
        cpu->last_cycles = 1u;
    }
    ++cpu->instructions;
    cpu->cycles += cpu->last_cycles;
    nds_scheduler_after_instruction(nds, cpu);
    return 1;
}
