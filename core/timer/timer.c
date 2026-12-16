#include "timer/timer.h"

#include <string.h>

#include "nds/nds.h"
#include "nds/scheduler.h"

static const uint32_t g_prescale[4] = {1u, 64u, 256u, 1024u};

void nds_timer_reset(nds_timer_unit_t *unit)
{
    if (unit != NULL) {
        memset(unit, 0, sizeof(*unit));
    }
}

static uint32_t timer_advance(struct nds_t *nds, int cpu_id, unsigned index,
                              uint32_t ticks)
{
    nds_timer_t *t = &nds->bus.timers[cpu_id].timer[index];
    uint32_t overflows = 0u;

    while (ticks-- > 0u) {
        if (t->counter == 0xFFFFu) {
            t->counter = t->reload;
            ++overflows;
            if ((t->control & 0x0040u) != 0u) {
                nds_scheduler_raise_irq(nds, cpu_id == 0,
                                        NDS_IRQ_TIMER(index));
            }
        } else {
            ++t->counter;
        }
    }
    return overflows;
}

void nds_timer_tick(struct nds_t *nds, int cpu_id, uint32_t cycles)
{
    nds_timer_unit_t *unit;
    uint32_t effective = cycles;
    uint32_t overflows = 0u;
    unsigned i;

    if (nds == NULL || cpu_id < 0 || cpu_id > 1) {
        return;
    }
    unit = &nds->bus.timers[cpu_id];
    if (cpu_id == 0) { /* ARM9 timers still run at 33.51 MHz */
        const uint32_t total = unit->clock_acc + cycles;
        effective = total / 2u;
        unit->clock_acc = total % 2u;
    }
    for (i = 0u; i < 4u; ++i) {
        nds_timer_t *t = &unit->timer[i];
        uint32_t ticks;
        const uint32_t cascaded = overflows;

        overflows = 0u;
        if ((t->control & 0x0080u) == 0u) {
            continue;
        }
        if (i != 0u && (t->control & 0x0004u) != 0u) {
            ticks = cascaded;
        } else {
            const uint32_t prescale = g_prescale[t->control & 3u];
            t->prescale_acc += effective;
            ticks = t->prescale_acc / prescale;
            t->prescale_acc %= prescale;
        }
        overflows = timer_advance(nds, cpu_id, i, ticks);
    }
}
