#include <stdint.h>
#include <string.h>

#include "test_util.h"
#include "irq/irq.h"
#include "nds/scheduler.h"

static void periph_setup(void)
{
    t_reset_cpu(1, 0, 0u);
    nds_bus_reset(&g_nds->bus);
    nds_mmu_reset(&g_nds->arm9.mmu);
}

static void case_irq_registers(void)
{
    periph_setup();
    nds_bus_write32(g_nds, 1, 0x04000210u, NDS_IRQ_VBLANK);
    CHECK(nds_bus_read32(g_nds, 1, 0x04000210u) == NDS_IRQ_VBLANK);
    nds_bus_write16(g_nds, 1, 0x04000208u, 1u);
    CHECK(nds_bus_read16(g_nds, 1, 0x04000208u) == 1u);
    nds_scheduler_raise_irq(g_nds, 1, NDS_IRQ_VBLANK | NDS_IRQ_TIMER(0));
    CHECK((g_nds->bus.irq[0].iflag & (NDS_IRQ_VBLANK | NDS_IRQ_TIMER(0))) ==
          (NDS_IRQ_VBLANK | NDS_IRQ_TIMER(0)));
    CHECK(nds_irq_pending(&g_nds->bus.irq[0]) != 0);
    nds_bus_write32(g_nds, 1, 0x04000214u, NDS_IRQ_VBLANK);
    CHECK((g_nds->bus.irq[0].iflag & NDS_IRQ_VBLANK) == 0u);
    CHECK(nds_irq_pending(&g_nds->bus.irq[0]) == 0);
    /* ARM7 has its own register block. */
    nds_bus_write32(g_nds, 0, 0x04000210u, NDS_IRQ_VBLANK);
    nds_bus_write32(g_nds, 0, 0x04000210u, NDS_IRQ_HBLANK);
    CHECK(g_nds->bus.irq[1].ie == NDS_IRQ_HBLANK);
    CHECK(g_nds->bus.irq[0].ie == NDS_IRQ_VBLANK);
}

static void case_dispstat_vcount_keyinput(void)
{
    periph_setup();
    nds_bus_write16(g_nds, 1, 0x04000004u, 0x0048u);
    CHECK((nds_bus_read16(g_nds, 1, 0x04000004u) & 0x0048u) == 0x0048u);
    nds_set_input(g_nds, NDS_KEY_A | NDS_KEY_START, 0u, 0u, 0u);
    CHECK((nds_bus_read16(g_nds, 1, 0x04000130u) & NDS_KEY_A) == 0u);
    CHECK((nds_bus_read16(g_nds, 1, 0x04000130u) & NDS_KEY_B) != 0u);
    nds_bus_write16(g_nds, 1, 0x04000132u, 0x0003u);
    CHECK(nds_bus_read16(g_nds, 1, 0x04000132u) == 0x0003u);
    CHECK(nds_bus_read16(g_nds, 1, 0x04000006u) == 0u);
}

static void case_timer_registers_and_tick(void)
{
    nds_timer_t *t;
    uint64_t base;
    periph_setup();
    g_nds->bus.wram_config = 0u;
    /* Timer 0 reload 0xFFFE, enable + prescaler 1 (bit0=0). */
    nds_bus_write16(g_nds, 1, 0x04000100u, 0xFFFEu);
    CHECK(g_nds->bus.timers[0].timer[0].reload == 0xFFFEu);
    /* Enable bit7, IRQ bit6. */
    nds_bus_write16(g_nds, 1, 0x04000102u, 0x00C0u);
    t = &g_nds->bus.timers[0].timer[0];
    CHECK(t->counter == 0xFFFEu);
    CHECK((t->control & 0x0080u) != 0u);
    nds_timer_tick(g_nds, 0, 2u);
    CHECK(t->counter == 0xFFFFu);
    nds_timer_tick(g_nds, 0, 2u);
    CHECK(t->counter == 0xFFFEu);
    CHECK((g_nds->bus.irq[0].iflag & NDS_IRQ_TIMER(0)) != 0u);
    /* Reload 0, prescaler 1: one timer tick per 2 ARM9 CPU cycles. */
    nds_bus_write16(g_nds, 1, 0x04000102u, 0x0000u);
    nds_bus_write16(g_nds, 1, 0x04000100u, 0x0000u);
    nds_bus_write16(g_nds, 1, 0x04000102u, 0x0080u);
    nds_bus_write32(g_nds, 1, 0x04000214u,
                    g_nds->bus.irq[0].iflag);
    nds_timer_tick(g_nds, 0, 2u);
    CHECK(t->counter == 1u);
    nds_timer_tick(g_nds, 0, 2u);
    CHECK(t->counter == 2u);
    /* Cascade: timer1 source=3 (cascade), on timer0 overflow timer1++ */
    nds_bus_reset(&g_nds->bus);
    nds_bus_write16(g_nds, 1, 0x04000100u, 0xFFFFu);
    nds_bus_write16(g_nds, 1, 0x04000102u, 0x0080u);
    nds_bus_write16(g_nds, 1, 0x04000104u, 0x0000u);
    nds_bus_write16(g_nds, 1, 0x04000106u, 0x0084u);
    t = &g_nds->bus.timers[0].timer[1];
    CHECK(t->counter == 0u);
    nds_timer_tick(g_nds, 0, 2u);
    CHECK(t->counter == 1u);
    (void)base;
}

static void case_dma_transfer_and_fill(void)
{
    periph_setup();
    nds_bus_write32(g_nds, 1, 0x02000100u, 0x11111111u);
    nds_bus_write32(g_nds, 1, 0x02000104u, 0x22222222u);
    /* Channel 0: SAD=0x02000100, DAD=0x02000200, count=2, enable,
       src ctrl=0 (inc), dst ctrl=0 (inc), size32=1, timing=0. */
    nds_bus_write32(g_nds, 1, 0x040000B0u, 0x02000100u);
    nds_bus_write32(g_nds, 1, 0x040000B4u, 0x02000200u);
    nds_bus_write32(g_nds, 1, 0x040000B8u, 0x84000002u);
    CHECK(nds_bus_read32(g_nds, 1, 0x02000200u) == 0x11111111u);
    CHECK(nds_bus_read32(g_nds, 1, 0x02000204u) == 0x22222222u);
    CHECK((nds_bus_read32(g_nds, 1, 0x040000B8u) & 0x80000000u) == 0u);
    /* Fill DMA: channel 3 (ARM9 only) fill 0x12345678 to 4 words. */
    nds_bus_write32(g_nds, 1, 0x040000E0u + 3u * 4u, 0x12345678u);
    nds_bus_write32(g_nds, 1, 0x040000B0u + 3u * 12u,
                    0x040000E0u + 3u * 4u);
    nds_bus_write32(g_nds, 1, 0x040000B4u + 3u * 12u, 0x02000400u);
    nds_bus_write32(g_nds, 1, 0x040000B8u + 3u * 12u, 0x85000004u);
    CHECK(nds_bus_read32(g_nds, 1, 0x02000400u) == 0x12345678u);
    CHECK(nds_bus_read32(g_nds, 1, 0x0200040Cu) == 0x12345678u);
    /* ARM7 cannot access fill register (write ignored/read 0). */
    nds_bus_write32(g_nds, 0, 0x040000E0u, 0xAAAAAAAAu);
    CHECK(nds_bus_read32(g_nds, 0, 0x040000E0u) == 0u);
}

static void case_ipc_fifo(void)
{
    periph_setup();
    nds_bus_write16(g_nds, 1, 0x04000184u, 0x8000u);
    nds_bus_write16(g_nds, 0, 0x04000184u, 0x8400u);
    nds_bus_write32(g_nds, 1, 0x04000188u, 0xDEADBEEFu);
    CHECK(g_nds->bus.ipc.count[0] == 1u);
    CHECK((g_nds->bus.irq[1].iflag & NDS_IRQ_IPC_RECV) != 0u);
    CHECK(nds_bus_read32(g_nds, 0, 0x04100000u) == 0xDEADBEEFu);
    CHECK(g_nds->bus.ipc.count[0] == 0u);
    CHECK(nds_bus_read32(g_nds, 0, 0x04100000u) == 0xDEADBEEFu);
    /* FIFO full: 16 entries then 17th sets error, IRQ send-empty clears. */
    {
        unsigned i;
        nds_bus_write16(g_nds, 0, 0x04000184u, 0x8000u);
        nds_bus_write16(g_nds, 1, 0x04000184u, 0x8400u);
        for (i = 0u; i < 16u; ++i) {
            nds_bus_write32(g_nds, 0, 0x04000188u, 0x100u + i);
        }
        CHECK(g_nds->bus.ipc.count[1] == 16u);
        CHECK((g_nds->bus.irq[0].iflag & NDS_IRQ_IPC_RECV) != 0u);
        nds_bus_write32(g_nds, 0, 0x04000188u, 0x999u);
        CHECK(g_nds->bus.ipc.error[1] != 0u);
        CHECK(g_nds->bus.ipc.count[1] == 16u);
        CHECK(nds_bus_read32(g_nds, 1, 0x04100000u) == 0x100u);
        CHECK(nds_bus_read32(g_nds, 1, 0x04100000u) == 0x101u);
    }
    /* Sync register round-trip and IRQ bits. */
    nds_bus_write16(g_nds, 1, 0x04000180u, 0x400Au); /* enable on ARM9 */
    nds_bus_write16(g_nds, 0, 0x04000180u, 0x2101u); /* trigger ARM9 */
    CHECK((g_nds->bus.irq[0].iflag & NDS_IRQ_IPC_SYNC) != 0u);
    nds_bus_write16(g_nds, 0, 0x04000180u, 0x4001u); /* enable on ARM7 */
    nds_bus_write16(g_nds, 1, 0x04000180u, 0x210Au); /* trigger ARM7 */
    CHECK((g_nds->bus.irq[1].iflag & NDS_IRQ_IPC_SYNC) != 0u);
}

void run_peripheral_tests(void)
{
    INSN_CASE(case_irq_registers);
    INSN_CASE(case_dispstat_vcount_keyinput);
    INSN_CASE(case_timer_registers_and_tick);
    INSN_CASE(case_dma_transfer_and_fill);
    INSN_CASE(case_ipc_fifo);
}
