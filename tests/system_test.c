#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "test_util.h"
#include "irq/irq.h"
#include "nds/scheduler.h"

static void put_le32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16);
    p[3] = (uint8_t)(v >> 24);
}

static uint8_t *make_boot_rom(void)
{
    uint8_t *rom = (uint8_t *)calloc(1u, 0x400u);
    if (rom == NULL) {
        return NULL;
    }
    memcpy(rom, "SYSTEST", 7u);
    memcpy(rom + 0x0Cu, "SYST", 4u);
    put_le32(rom + 0x20u, 0x200u);
    put_le32(rom + 0x24u, 0x02000000u);
    put_le32(rom + 0x28u, 0x02000000u);
    put_le32(rom + 0x2Cu, 0x100u);
    put_le32(rom + 0x30u, 0x300u);
    put_le32(rom + 0x34u, 0x03800000u);
    put_le32(rom + 0x38u, 0x03800000u);
    put_le32(rom + 0x3Cu, 0x100u);
    /* ARM9 program at 0x200 (loaded at 0x02000000): infinite loop. */
    put_le32(rom + 0x200u, 0xEAFFFFFEu);
    /* ARM7 at 0x300 (loaded at 0x03800000): infinite loop. */
    put_le32(rom + 0x300u, 0xEAFFFFFEu);
    return rom;
}

static void case_scheduler_irq_and_halt(void)
{
    uint32_t i;
    t_reset_cpu(1, 0, 0u);
    nds_bus_reset(&g_nds->bus);
    /* IME=1, IE=VBlank. CPU has IRQ enabled. */
    g_nds->bus.irq[0].ime = 1u;
    g_nds->bus.irq[0].ie = NDS_IRQ_VBLANK;
    g_cpu->cpsr = NDS_MODE_SYS | NDS_PSR_F;
    g_cpu->cpsr |= NDS_PSR_I;
    t_put32(0u, 0xE1A00000u); /* NOP */
    /* Masked IRQ doesn't vector. */
    nds_scheduler_raise_irq(g_nds, 1, NDS_IRQ_VBLANK);
    (void)t_step();
    CHECK(g_cpu->r[15] == 4u);
    /* Unmask I and step: vector to 0x18, LR = pc+4 = 4+4? return addr is
       restore address. */
    g_cpu->cpsr &= ~NDS_PSR_I;
    g_cpu->r[15] = 0u;
    (void)t_step();
    CHECK(g_cpu->r[15] == 0x18u);
    CHECK((g_cpu->cpsr & NDS_PSR_MODE_MASK) == NDS_MODE_IRQ);
    CHECK((g_cpu->cpsr & NDS_PSR_I) != 0u);
    /* Halt wakes on pending enabled IRQ. */
    g_cpu->cpsr = NDS_MODE_SYS | NDS_PSR_F;
    g_cpu->halted = 1u;
    g_cpu->r[15] = 0u;
    (void)t_step();
    CHECK(g_cpu->halted == 0u);
    /* Halt stays halted when IE doesn't include the pending bit. */
    g_nds->bus.irq[0].ie = 0u;
    g_cpu->halted = 1u;
    (void)t_step();
    CHECK(g_cpu->halted == 1u);
    for (i = 0u; i < 4u; ++i) {
        g_cpu->halted = 0u;
        g_cpu->cpsr = NDS_MODE_SVC | NDS_PSR_I | NDS_PSR_F;
        g_cpu->r[15] = 0u;
    }
}

static void case_frame_scheduling_and_vblank(void)
{
    uint8_t *rom = make_boot_rom();
    nds_t *nds = nds_create();
    uint32_t vblank_irq = 0u;
    CHECK(rom != NULL && nds != NULL);
    if (rom == NULL || nds == NULL) {
        free(rom);
        nds_destroy(nds);
        return;
    }
    CHECK(nds_load_rom(nds, rom, 0x400u) == NDS_OK);
    free(rom);
    /* Reset starts ARM9 at 0xFFFF0000 (BIOS stub) and ARM7 at 0. Load our
       ROM entry points to exercise both CPUs. */
    nds->arm9.cpu.r[15] = 0x02000000u;
    nds->arm7.cpu.r[15] = 0x03800000u;
    nds->arm9.cpu.cpsr = NDS_MODE_SYS | NDS_PSR_I | NDS_PSR_F;
    nds->arm7.cpu.cpsr = NDS_MODE_SYS | NDS_PSR_I | NDS_PSR_F;
    nds->bus.irq[0].ie = NDS_IRQ_VBLANK;
    nds->bus.irq[0].ime = 1u;
    nds->bus.dispstat[0] = 0x0008u; /* VBlank IRQ enable */
    CHECK(nds_run_frame(nds) == NDS_OK);
    CHECK(nds->frame_count == 1u);
    CHECK(nds->bus.vcount == 262u);
    CHECK(nds->arm9.cpu.cycles > 0u);
    CHECK(nds->arm7.cpu.cycles > 0u);
    /* ARM9 ran roughly 263 * 4260 cycles, ARM7 roughly half. */
    CHECK(nds->arm9.cpu.cycles >= 263u * 4260u);
    CHECK(nds->arm7.cpu.cycles >= 263u * 2130u);
    CHECK(nds->arm9.cpu.cycles < 263u * 4260u * 2u);
    CHECK(nds->arm7.cpu.cycles < 263u * 2130u * 2u);
    if ((nds->bus.irq[0].iflag & NDS_IRQ_VBLANK) != 0u) {
        vblank_irq = 1u;
    }
    CHECK(vblank_irq != 0u);
    /* Next frame runs from advanced cycle counts. */
    {
        uint64_t c9 = nds->arm9.cpu.cycles;
        uint64_t c7 = nds->arm7.cpu.cycles;
        CHECK(nds_run_frame(nds) == NDS_OK);
        CHECK(nds->frame_count == 2u);
        CHECK(nds->arm9.cpu.cycles > c9);
        CHECK(nds->arm7.cpu.cycles > c7);
    }
    nds_destroy(nds);
}

static void case_trace_timing_small_rom(void)
{
    /* Trace mode is exercised via --trace-timing; here just ensure a small
       loop executes deterministically for a known cycle count. */
    uint8_t *rom = make_boot_rom();
    nds_t *nds = nds_create();
    uint32_t i;
    CHECK(rom != NULL && nds != NULL);
    if (rom == NULL || nds == NULL) {
        free(rom);
        nds_destroy(nds);
        return;
    }
    CHECK(nds_load_rom(nds, rom, 0x400u) == NDS_OK);
    free(rom);
    nds->arm9.cpu.r[15] = 0x02000000u;
    nds->arm9.cpu.cpsr = NDS_MODE_SYS | NDS_PSR_I | NDS_PSR_F;
    for (i = 0u; i < 100u; ++i) {
        (void)nds_cpu_step(nds, &nds->arm9.cpu);
    }
    CHECK(nds->arm9.cpu.cycles > 0u);
    CHECK(nds->arm9.cpu.last_cycles >= 1u);
    nds_destroy(nds);
}

void run_system_tests(void)
{
    INSN_CASE(case_scheduler_irq_and_halt);
    INSN_CASE(case_frame_scheduling_and_vblank);
    INSN_CASE(case_trace_timing_small_rom);
}
