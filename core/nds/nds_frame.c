#include "nds/nds.h"

#include "dma/dma.h"
#include "nds/nds_internal.h"
#include "nds/scheduler.h"

#define NDS_LINES 263u
#define NDS_ARM9_LINE_CYCLES 4260u
#define NDS_ARM7_LINE_CYCLES 2130u
#define NDS_VBLANK_LINE 192u

static void set_dispstat_flags(nds_t *nds, uint16_t mask, uint16_t value)
{
    unsigned cpu;
    for (cpu = 0u; cpu < 2u; ++cpu) {
        nds->bus.dispstat[cpu] =
            (uint16_t)((nds->bus.dispstat[cpu] & ~mask) | (value & mask));
    }
}

static void line_events(nds_t *nds, uint32_t line, int start)
{
    unsigned cpu;

    if (start != 0) {
        nds->bus.vcount = (uint16_t)line;
        set_dispstat_flags(nds, 0x0003u, 0u);
        if (line >= NDS_VBLANK_LINE) {
            set_dispstat_flags(nds, 0x0001u, 0x0001u);
        }
        if (line == NDS_VBLANK_LINE) {
            for (cpu = 0u; cpu < 2u; ++cpu) {
                if ((nds->bus.dispstat[cpu] & 0x0008u) != 0u) {
                    nds_scheduler_raise_irq(nds, cpu == 0u, NDS_IRQ_VBLANK);
                }
                nds_dma_trigger(nds, (int)cpu, 1u);
            }
        }
        for (cpu = 0u; cpu < 2u; ++cpu) {
            const uint16_t lyc =
                (uint16_t)((nds->bus.dispstat[cpu] >> 8) & 0xFFu);
            if (line == lyc) {
                set_dispstat_flags(nds, 0x0004u, 0x0004u);
                if ((nds->bus.dispstat[cpu] & 0x0020u) != 0u) {
                    nds_scheduler_raise_irq(nds, cpu == 0u, NDS_IRQ_VCOUNT);
                }
            }
        }
    } else {
        set_dispstat_flags(nds, 0x0002u, 0x0002u);
        for (cpu = 0u; cpu < 2u; ++cpu) {
            if ((nds->bus.dispstat[cpu] & 0x0010u) != 0u) {
                nds_scheduler_raise_irq(nds, cpu == 0u, NDS_IRQ_HBLANK);
            }
        }
        nds_dma_trigger(nds, 0, 2u);
    }
}

static void run_cpu_until(nds_t *nds, nds_cpu_t *cpu, uint64_t target)
{
    while (cpu->cycles < target) {
        if (cpu->halted != 0u) {
            if (nds_irq_pending(&nds->bus.irq[cpu->cpu_id]) != 0) {
                cpu->halted = 0u;
                continue;
            }
            cpu->last_cycles = 1u;
            nds_scheduler_after_instruction(nds, cpu);
            ++cpu->cycles;
        } else {
            (void)nds_cpu_step(nds, cpu);
        }
    }
}

int nds_run_frame(nds_t *nds)
{
    uint64_t base9;
    uint64_t base7;
    uint32_t line;

    if (nds == NULL || nds->magic != NDS_CONTEXT_MAGIC) {
        return NDS_ERR_INVALID_ARG;
    }
    base9 = nds->arm9.cpu.cycles;
    base7 = nds->arm7.cpu.cycles;
    for (line = 0u; line < NDS_LINES; ++line) {
        uint64_t target9;
        uint64_t target7;

        line_events(nds, line, 1);
        target9 = base9 + (uint64_t)(line + 1u) * NDS_ARM9_LINE_CYCLES;
        target7 = base7 + (uint64_t)(line + 1u) * NDS_ARM7_LINE_CYCLES;
        run_cpu_until(nds, &nds->arm9.cpu, target9);
        run_cpu_until(nds, &nds->arm7.cpu, target7);
        line_events(nds, line, 0);
    }
    nds_gpu_render_frame(&nds->gpu, &nds->bus);
    nds_gpu_end_frame(&nds->gpu);
    ++nds->frame_count;
    return NDS_OK;
}
