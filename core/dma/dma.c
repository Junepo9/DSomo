#include "dma/dma.h"

#include <string.h>

#include "bus/bus_internal.h"
#include "nds/nds.h"
#include "nds/scheduler.h"

#define DMA_CNT_ENABLE  UINT32_C(0x80000000)
#define DMA_CNT_IRQ     UINT32_C(0x40000000)
#define DMA_CNT_SIZE32  UINT32_C(0x04000000)
#define DMA_CNT_COUNT   0x001FFFFFu

void nds_dma_reset(nds_dma_unit_t *unit)
{
    if (unit != NULL) {
        memset(unit, 0, sizeof(*unit));
    }
}

uint32_t nds_dma_read(const nds_dma_unit_t *unit, unsigned channel,
                      unsigned reg)
{
    const nds_dma_channel_t *ch;

    if (unit == NULL || channel >= 4u) {
        return 0u;
    }
    ch = &unit->channel[channel];
    if (reg == 0u) {
        return ch->sad;
    }
    if (reg == 1u) {
        return ch->dad;
    }
    if (reg == 2u) {
        return ch->cnt;
    }
    return 0u;
}

static uint32_t merge_bytes(uint32_t old_value, uint32_t value,
                            unsigned offset, unsigned size)
{
    uint32_t mask;

    if (offset >= 4u) {
        return old_value;
    }
    if (size > 4u - offset) {
        size = 4u - offset;
    }
    mask = size == 4u ? 0xFFFFFFFFu : ((UINT32_C(1) << (size * 8u)) - 1u);
    mask <<= offset * 8u;
    return (old_value & ~mask) | ((value << (offset * 8u)) & mask);
}

static unsigned dma_timing(const nds_cpu_t *cpu, uint32_t cnt)
{
    if (cpu->cpu_id == NDS_CPU_ARM9) {
        return (cnt >> 27) & 7u;
    }
    return (cnt >> 28) & 3u;
}

static void dma_perform(struct nds_t *nds, int cpu_id, unsigned channel)
{
    nds_dma_channel_t *ch = &nds->bus.dma[cpu_id].channel[channel];
    uint32_t words = ch->cnt & DMA_CNT_COUNT;
    const unsigned src_ctrl = (ch->cnt >> 23) & 3u;
    const unsigned dst_ctrl = (ch->cnt >> 21) & 3u;
    const int size32 = (ch->cnt & DMA_CNT_SIZE32) != 0u;
    const uint32_t step = size32 != 0u ? 4u : 2u;
    const uint32_t count_raw = ch->count_reload;
    const int repeat = (ch->cnt & (UINT32_C(1) << 25)) != 0u;
    const int irq = (ch->cnt & DMA_CNT_IRQ) != 0u;
    uint32_t i;

    if (words == 0u) {
        words = UINT32_C(0x200000);
    }
    for (i = 0u; i < words; ++i) {
        if (size32 != 0u) {
            const uint32_t value =
                nds_bus_phys_read32(nds, cpu_id == 0, ch->sad);
            nds_bus_phys_write32(nds, cpu_id == 0, ch->dad, value);
        } else {
            const uint16_t value =
                nds_bus_phys_read16(nds, cpu_id == 0, ch->sad);
            nds_bus_phys_write16(nds, cpu_id == 0, ch->dad, value);
        }
        if (src_ctrl == 0u) {
            ch->sad += step;
        } else if (src_ctrl == 1u) {
            ch->sad -= step;
        }
        if (dst_ctrl == 0u || dst_ctrl == 3u) {
            ch->dad += step;
        } else if (dst_ctrl == 1u) {
            ch->dad -= step;
        }
    }
    if (repeat != 0u) {
        ch->cnt = (ch->cnt & ~DMA_CNT_COUNT) | (count_raw & DMA_CNT_COUNT);
        if (dst_ctrl == 3u) {
            ch->dad = ch->dad_reload;
        }
    } else {
        ch->cnt &= ~(DMA_CNT_COUNT | DMA_CNT_ENABLE);
    }
    if (irq != 0u) {
        nds_scheduler_raise_irq(nds, cpu_id == 0, NDS_IRQ_DMA(channel));
    }
}

void nds_dma_trigger(struct nds_t *nds, int cpu_id, unsigned timing)
{
    unsigned channel;

    if (nds == NULL || cpu_id < 0 || cpu_id > 1) {
        return;
    }
    for (channel = 0u; channel < 4u; ++channel) {
        nds_dma_channel_t *ch = &nds->bus.dma[cpu_id].channel[channel];
        const nds_cpu_t *cpu = cpu_id == 0 ? &nds->arm9.cpu : &nds->arm7.cpu;
        if ((ch->cnt & DMA_CNT_ENABLE) != 0u &&
            dma_timing(cpu, ch->cnt) == timing && timing != 0u) {
            dma_perform(nds, cpu_id, channel);
        }
    }
}

void nds_dma_write(struct nds_t *nds, int cpu_id, unsigned channel,
                   unsigned reg, uint32_t value, unsigned size,
                   unsigned byte_offset)
{
    nds_dma_channel_t *ch;

    if (nds == NULL || channel >= 4u) {
        return;
    }
    ch = &nds->bus.dma[cpu_id].channel[channel];
    if (reg == 0u) {
        ch->sad = merge_bytes(ch->sad, value, byte_offset, size);
        ch->sad_reload = ch->sad;
        return;
    }
    if (reg == 1u) {
        ch->dad = merge_bytes(ch->dad, value, byte_offset, size);
        ch->dad_reload = ch->dad;
        return;
    }
    if (reg == 2u) {
        const uint32_t old = ch->cnt;
        const nds_cpu_t *cpu = cpu_id == 0 ? &nds->arm9.cpu : &nds->arm7.cpu;
        ch->cnt = merge_bytes(ch->cnt, value, byte_offset, size);
        ch->count_reload = ch->cnt & DMA_CNT_COUNT;
        if (((old ^ ch->cnt) & DMA_CNT_ENABLE) != 0u &&
            (ch->cnt & DMA_CNT_ENABLE) != 0u &&
            dma_timing(cpu, ch->cnt) == 0u) {
            dma_perform(nds, cpu_id, channel);
        }
    }
}
