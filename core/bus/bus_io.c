#include "bus/bus.h"

#include "bus/bus_internal.h"

#include "audio/audio.h"
#include "gpu/gpu.h"
#include "input/input.h"
#include "nds/nds.h"

/*
 * The 3D register window (0x320-0x43F) is ARM9-only; the ARM7 sees the sound
 * registers at the same offsets, so the CPU decides which block answers.
 */
static int io_is_gpu(int is_arm9, uint32_t off)
{
    if (nds_gpu_handles_io(off) == 0) {
        return 0;
    }
    if (off >= NDS_GPU3D_REG_BASE && is_arm9 == 0) {
        return 0;
    }
    return 1;
}

uint32_t nds_bus_io_read(struct nds_t *nds, int is_arm9, uint32_t off,
                         unsigned size)
{
    uint32_t word;
    unsigned shift;

    if (io_is_gpu(is_arm9, off) != 0) {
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
        return nds_bus_io_read_word(nds, is_arm9, off) &
               (size == 4u ? 0xFFFFFFFFu : size == 2u ? 0xFFFFu : 0xFFu);
    }
    word = nds_bus_io_read_word(nds, is_arm9, off & ~3u);
    shift = (off & 3u) * 8u;
    return (word >> shift) &
           (size == 4u ? 0xFFFFFFFFu : size == 2u ? 0xFFFFu : 0xFFu);
}

void nds_bus_io_write(struct nds_t *nds, int is_arm9, uint32_t off,
                      uint32_t value, unsigned size)
{
    uint32_t mask;
    uint32_t shift;

    if (io_is_gpu(is_arm9, off) != 0) {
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
        nds_bus_io_write_word(nds, is_arm9, off, value);
        return;
    }
    shift = (off & 3u) * 8u;
    mask = (size == 4u ? 0xFFFFFFFFu : (1u << (size * 8u)) - 1u) << shift;
    {
        uint32_t old = nds_bus_io_read_word(nds, is_arm9, off & ~3u);
        old = (old & ~mask) | ((value << shift) & mask);
        nds_bus_io_write_word(nds, is_arm9, off & ~3u, old);
    }
}
