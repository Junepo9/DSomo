#include "bus/bus.h"

#include "bus/bus_internal.h"

#include "audio/audio.h"
#include "cpu/cpu.h"
#include "gpu/gpu.h"
#include "input/input.h"
#include "nds/nds.h"
#include "nds/scheduler.h"

static uint32_t key_input(const nds_t *nds)
{
    uint32_t pressed = 0u;
    uint32_t i;
    for (i = 0u; i < 10u; ++i) {
        if ((nds->input.keys & (1u << i)) != 0u) {
            pressed |= 1u << i;
        }
    }
    return (~pressed) & 0x03FFu;
}

static uint32_t io_read_word(struct nds_t *nds, int arm9, uint32_t off)
{
    nds_bus_t *b = &nds->bus;
    const int cpu = arm9 != 0 ? 0 : 1;
    nds_irq_t *irq = &b->irq[cpu];

    if (off >= 0xB0u && off < 0xF0u) {
        if (off < 0xE0u) {
            const unsigned rel = off - 0xB0u;
            const unsigned ch = rel / 12u;
            const unsigned r = rel % 12u;
            return nds_dma_read(&b->dma[cpu], ch, r / 4u);
        }
        return b->dma_fill[(off - 0xE0u) >> 2];
    }
    switch (off) {
    case 0x004u:
        return (uint32_t)b->dispstat[cpu] | ((uint32_t)b->vcount << 16);
    case 0x130u:
        return key_input(nds) | ((uint32_t)b->keycnt[cpu] << 16);
    case 0x134u:
        return 0xFF7Fu |
               ((uint32_t)nds_input_extkeyin(&nds->input) << 16);
    case 0x180u:
        return nds_ipc_read_sync(&b->ipc, cpu);
    case 0x184u:
        return nds_ipc_read_cnt(&b->ipc, cpu);
    case 0x208u:
        return irq->ime & 1u;
    case 0x210u:
        return irq->ie;
    case 0x214u:
        return irq->iflag;
    case 0x240u:
        return (b->wram_config & 3u) << 8;
    case 0x244u:
        return (b->wram_config & 3u) << 24;
    case 0x300u:
        return b->postflg;
    case 0x304u:
        return b->powcnt1;
    case 0x308u:
        return b->powcnt2;
    case 0x100000u:
        return nds_ipc_read_recv(nds, cpu);
    default:
        break;
    }
    if (off >= 0x280u && off < 0x2C0u) {
        return b->math[(off - 0x280u) >> 2];
    }
    return 0u;
}

static void io_write_word(struct nds_t *nds, int arm9, uint32_t off,
                          uint32_t value)
{
    nds_bus_t *b = &nds->bus;
    const int cpu = arm9 != 0 ? 0 : 1;
    nds_irq_t *irq = &b->irq[cpu];

    if (off >= 0xB0u && off < 0xF0u) {
        if (off < 0xE0u) {
            const unsigned rel = off - 0xB0u;
            const unsigned ch = rel / 12u;
            const unsigned r = rel % 12u;
            nds_dma_write(nds, cpu, ch, r / 4u, value, 4u, 0u);
        } else if (arm9 != 0) {
            b->dma_fill[(off - 0xE0u) >> 2] = value;
        }
        return;
    }
    switch (off) {
    case 0x004u:
        b->dispstat[cpu] = (uint16_t)(value & 0xFFFFu);
        return;
    case 0x130u:
        b->keycnt[cpu] = (uint16_t)((value >> 16) & 0xFFFFu);
        return;
    case 0x180u:
        nds_ipc_write_sync(nds, cpu, (uint16_t)value);
        return;
    case 0x184u:
        nds_ipc_write_cnt(nds, cpu, (uint16_t)value);
        return;
    case 0x188u:
        nds_ipc_write_send(nds, cpu, value);
        return;
    case 0x208u:
        irq->ime = (uint16_t)(value & 1u);
        return;
    case 0x210u:
        irq->ie = value;
        return;
    case 0x214u:
        irq->iflag &= ~value;
        return;
    case 0x244u:
        b->wram_config = (value >> 24) & 3u;
        return;
    case 0x300u:
        if (arm9 != 0) {
            b->postflg = (uint8_t)(value & 1u);
        }
        return;
    case 0x304u:
        if (arm9 != 0) {
            b->powcnt1 = (uint16_t)(value & 0xFFFFu);
        }
        return;
    case 0x308u:
        if (arm9 == 0) {
            b->powcnt2 = (uint16_t)(value & 0xFFFFu);
        }
        return;
    default:
        break;
    }
    if (off >= 0x280u && off < 0x2C0u) {
        b->math[(off - 0x280u) >> 2] = value;
    }
}

uint32_t nds_bus_io_read(struct nds_t *nds, int is_arm9, uint32_t off,
                         unsigned size)
{
    uint32_t word;
    unsigned shift;

    if (nds_gpu_handles_io(off) != 0) {
        return nds_gpu_io_read(&nds->gpu, off, size);
    }
    if (nds_audio_handles_io(off) != 0) {
        return nds_audio_io_read(&nds->audio, off, size);
    }
    if (off >= 0x1C0u && off < 0x1C4u) {
        const uint32_t word =
            (uint32_t)nds_touch_spi_read_control(&nds->bus.touch_spi) |
            ((uint32_t)nds_touch_spi_read_data(&nds->bus.touch_spi) << 16);
        const uint32_t mask = size == 4u ? 0xFFFFFFFFu
                             : size == 2u ? 0xFFFFu : 0xFFu;
        return (word >> ((off & 3u) * 8u)) & mask;
    }
    if (off >= 0x100u && off < 0x110u) {
        return nds_bus_timer_read(nds, is_arm9, off, size);
    }
    if ((off & 3u) == 0u) {
        return io_read_word(nds, is_arm9, off) &
               (size == 4u ? 0xFFFFFFFFu : size == 2u ? 0xFFFFu : 0xFFu);
    }
    word = io_read_word(nds, is_arm9, off & ~3u);
    shift = (off & 3u) * 8u;
    return (word >> shift) &
           (size == 4u ? 0xFFFFFFFFu : size == 2u ? 0xFFFFu : 0xFFu);
}

void nds_bus_io_write(struct nds_t *nds, int is_arm9, uint32_t off,
                      uint32_t value, unsigned size)
{
    uint32_t mask;
    uint32_t shift;

    if (nds_gpu_handles_io(off) != 0) {
        nds_gpu_io_write(&nds->gpu, off, value, size);
        return;
    }
    if (nds_audio_handles_io(off) != 0) {
        nds_audio_io_write(&nds->audio, off, value, size);
        return;
    }
    if (off >= 0x1C0u && off < 0x1C4u) {
        nds_touch_spi_t *spi = &nds->bus.touch_spi;
        uint16_t cnt = nds_touch_spi_read_control(spi);
        unsigned i;
        int have_data = 0;
        uint8_t data = 0u;

        for (i = 0u; i < size; ++i) {
            const uint32_t addr = off + i;
            const uint8_t b = (uint8_t)(value >> (i * 8u));
            if (addr == 0x1C0u) {
                cnt = (uint16_t)((cnt & 0xFF00u) | b);
            } else if (addr == 0x1C1u) {
                cnt = (uint16_t)((cnt & 0x00FFu) | ((uint16_t)b << 8));
            } else if (addr == 0x1C2u) {
                have_data = 1;
                data = b;
            }
        }
        nds_touch_spi_write_control(spi, cnt);
        if (have_data != 0) {
            nds_touch_spi_write_data(spi, &nds->input, data);
        }
        return;
    }
    if (off >= 0x100u && off < 0x110u) {
        nds_bus_timer_write(nds, is_arm9, off, value, size);
        return;
    }
    if (off >= 0x214u && off < 0x218u) {
        const unsigned start = off - 0x214u;
        mask = size == 4u ? 0xFFFFFFFFu : ((1u << (size * 8u)) - 1u);
        nds->bus.irq[is_arm9 != 0 ? 0 : 1].iflag &=
            ~(value << (start * 8u) & mask << (start * 8u));
        return;
    }
    if ((off & 3u) == 0u && size == 4u) {
        io_write_word(nds, is_arm9, off, value);
        return;
    }
    shift = (off & 3u) * 8u;
    mask = (size == 4u ? 0xFFFFFFFFu : (1u << (size * 8u)) - 1u) << shift;
    {
        uint32_t old = io_read_word(nds, is_arm9, off & ~3u);
        old = (old & ~mask) | ((value << shift) & mask);
        io_write_word(nds, is_arm9, off & ~3u, old);
    }
}
