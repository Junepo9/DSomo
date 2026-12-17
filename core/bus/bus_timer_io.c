#include "bus/bus_internal.h"

#include "nds/nds.h"

uint32_t nds_bus_timer_read(struct nds_t *nds, int arm9, uint32_t off,
                            unsigned size)
{
    const unsigned cpu = arm9 != 0 ? 0u : 1u;
    const unsigned idx = (off - 0x100u) >> 2;
    const unsigned pos = off & 3u;
    const nds_timer_t *t = &nds->bus.timers[cpu].timer[idx];
    uint32_t word;

    if (idx >= 4u) {
        return 0u;
    }
    word = (uint32_t)t->counter | ((uint32_t)t->control << 16);
    if (size == 4u) {
        return word;
    }
    if (size == 2u) {
        return (word >> ((pos & 2u) * 8u)) & 0xFFFFu;
    }
    return (word >> (pos * 8u)) & 0xFFu;
}

void nds_bus_timer_write(struct nds_t *nds, int arm9, uint32_t off,
                         uint32_t value, unsigned size)
{
    const unsigned cpu = arm9 != 0 ? 0u : 1u;
    const unsigned idx = (off - 0x100u) >> 2;
    const unsigned pos = off & 3u;
    nds_timer_t *t = &nds->bus.timers[cpu].timer[idx];
    const uint16_t old_ctl = t->control;

    if (idx >= 4u) {
        return;
    }
    if (size == 4u) {
        t->reload = (uint16_t)value;
        t->control = (uint16_t)((value >> 16) & 0xFFu);
    } else if (pos < 2u) {
        if (size == 2u) {
            t->reload = (uint16_t)value;
        } else if (pos == 0u) {
            t->reload = (uint16_t)((t->reload & 0xFF00u) | (value & 0xFFu));
        } else {
            t->reload = (uint16_t)((t->reload & 0x00FFu) |
                                   ((value & 0xFFu) << 8));
        }
    } else if (pos == 2u) {
        t->control = (uint16_t)(value & 0xFFu);
    }
    t->control &= 0x00FFu;
    if ((old_ctl & 0x0080u) == 0u && (t->control & 0x0080u) != 0u) {
        t->counter = t->reload;
        t->prescale_acc = 0u;
    }
}
