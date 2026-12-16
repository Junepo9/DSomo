#include <stdint.h>

#include "test_util.h"
#include "dma/dma.h"
#include "irq/irq.h"

static void dma_setup(void)
{
    t_reset_cpu(1, 0, 0u);
    nds_bus_reset(&g_nds->bus);
}

static void case_dma_all_channels_and_modes(void)
{
    unsigned cpu;
    unsigned ch;
    dma_setup();
    nds_bus_write32(g_nds, 1, 0x02000100u, 0x11111111u);
    nds_bus_write32(g_nds, 1, 0x02000104u, 0x22222222u);
    /* All four channels transfer immediately (16-bit and 32-bit). */
    for (ch = 0u; ch < 4u; ++ch) {
        const uint32_t src = 0x02000100u;
        const uint32_t dst = 0x02000200u + ch * 0x10u;
        nds_bus_write32(g_nds, 1, 0x040000B0u + ch * 12u, src);
        nds_bus_write32(g_nds, 1, 0x040000B4u + ch * 12u, dst);
        nds_bus_write32(g_nds, 1, 0x040000B8u + ch * 12u,
                        (ch & 1u) != 0u ? 0x84000002u : 0x80000001u);
    }
    for (ch = 0u; ch < 4u; ++ch) {
        const uint32_t dst = 0x02000200u + ch * 0x10u;
        if ((ch & 1u) != 0u) {
            CHECK(nds_bus_read32(g_nds, 1, dst) == 0x11111111u);
            CHECK(nds_bus_read32(g_nds, 1, dst + 4u) == 0x22222222u);
        } else {
            CHECK(nds_bus_read16(g_nds, 1, dst) == 0x1111u);
            CHECK(nds_bus_read16(g_nds, 1, dst + 2u) == 0u);
        }
    }
    /* ARM7 channels 0-2 immediate 16-bit transfer. */
    dma_setup();
    t_put32(0x02000100u, 0xA1B2C3D4u);
    (void)cpu;
    for (ch = 0u; ch < 3u; ++ch) {
        const uint32_t dst = 0x02000300u + ch * 8u;
        nds_bus_write32(g_nds, 0, 0x040000B0u + ch * 12u, 0x02000100u);
        nds_bus_write32(g_nds, 0, 0x040000B4u + ch * 12u, dst);
        nds_bus_write32(g_nds, 0, 0x040000B8u + ch * 12u, 0x80000002u);
        CHECK(nds_bus_read32(g_nds, 0, dst) == 0xA1B2C3D4u);
    }
    /* Source decrement (channel 0), fixed destination (channel 1), repeat
       with destination reload (channel 2), and VBlank-timed trigger. */
    dma_setup();
    t_put32(0x02000100u, 0xAAAA0001u);
    t_put32(0x020000FCu, 0xBBBB0002u);
    nds_bus_write32(g_nds, 1, 0x040000B0u, 0x02000100u);
    nds_bus_write32(g_nds, 1, 0x040000B4u, 0x02000400u);
    nds_bus_write32(g_nds, 1, 0x040000B8u, 0x84800002u);
    CHECK(nds_bus_read32(g_nds, 1, 0x02000400u) == 0xAAAA0001u);
    CHECK(nds_bus_read32(g_nds, 1, 0x02000404u) == 0xBBBB0002u);
    nds_bus_write32(g_nds, 0, 0x040000B4u + 12u, 0x02000500u);
    nds_bus_write32(g_nds, 0, 0x040000B0u + 12u, 0x02000100u);
    nds_bus_write32(g_nds, 0, 0x040000B8u + 12u, 0x84400001u);
    CHECK(nds_bus_read32(g_nds, 0, 0x02000500u) == 0xAAAA0001u);
    CHECK(nds_bus_read32(g_nds, 0, 0x02000504u) == 0u);
    dma_setup();
    nds_bus_write32(g_nds, 1, 0x02000100u, 0x01020304u);
    nds_bus_write32(g_nds, 1, 0x040000B0u + 24u, 0x02000100u);
    nds_bus_write32(g_nds, 1, 0x040000B4u + 24u, 0x02000600u);
    nds_bus_write32(g_nds, 1, 0x040000B8u + 24u, 0x86600002u);
    CHECK(nds_bus_read32(g_nds, 1, 0x02000600u) == 0x01020304u);
    CHECK(nds_bus_read32(g_nds, 1, 0x02000604u) == 0u);
    CHECK((g_nds->bus.dma[0].channel[2].cnt & 0x001FFFFFu) == 2u);
    CHECK((g_nds->bus.dma[0].channel[2].dad) == 0x02000600u);
    dma_setup();
    nds_bus_write32(g_nds, 1, 0x02000100u, 0x55667788u);
    nds_bus_write32(g_nds, 1, 0x040000B0u, 0x02000100u);
    nds_bus_write32(g_nds, 1, 0x040000B4u, 0x02000700u);
    nds_bus_write32(g_nds, 1, 0x040000B8u, 0xCC000001u); /* VBlank timed */
    CHECK(nds_bus_read32(g_nds, 1, 0x02000700u) == 0u);
    nds_dma_trigger(g_nds, 0, 1u);
    CHECK(nds_bus_read32(g_nds, 1, 0x02000700u) == 0x55667788u);
    CHECK((g_nds->bus.irq[0].iflag & NDS_IRQ_DMA(0)) != 0u);
}

void run_peripheral_extra_tests(void)
{
    INSN_CASE(case_dma_all_channels_and_modes);
}
