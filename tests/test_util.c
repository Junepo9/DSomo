#include "test_util.h"

#include <stdio.h>
#include <string.h>

nds_t *g_nds;
nds_cpu_t *g_cpu;
int g_arm9;
int g_checks;
int g_failures;
int g_insn_total;
int g_insn_tested;

void t_reset_cpu(int arm9, int thumb, uint32_t pc)
{
    g_arm9 = arm9;
    if (arm9 != 0) {
        nds_arm9_reset(&g_nds->arm9);
        g_cpu = &g_nds->arm9.cpu;
    } else {
        nds_arm7_reset(&g_nds->arm7);
        g_cpu = &g_nds->arm7.cpu;
    }
    g_cpu->cpsr = NDS_MODE_SVC | NDS_PSR_I | NDS_PSR_F |
                  (thumb != 0 ? NDS_PSR_T : 0u);
    g_cpu->r[15] = pc;
    memset(g_nds->bus.main_ram, 0, NDS_MAIN_RAM_SIZE);
    memset(g_nds->bus.shared_wram, 0, NDS_SHARED_WRAM_SIZE);
    memset(g_nds->bus.arm7_wram, 0, NDS_ARM7_WRAM_SIZE);
    memset(g_nds->bus.itcm, 0, NDS_ITCM_SIZE);
    memset(g_nds->bus.dtcm, 0, NDS_DTCM_SIZE);
    nds_irq_reset(&g_nds->bus.irq[arm9 != 0 ? 0 : 1]);
    nds_timer_reset(&g_nds->bus.timers[arm9 != 0 ? 0 : 1]);
}

void t_put32(uint32_t addr, uint32_t value)
{
    nds_bus_write32(g_nds, g_arm9, addr, value);
}

void t_put16(uint32_t addr, uint16_t value)
{
    nds_bus_write16(g_nds, g_arm9, addr, value);
}

uint32_t t_get32(uint32_t addr)
{
    return nds_bus_read32(g_nds, g_arm9, addr);
}

int t_step(void)
{
    return nds_cpu_step(g_nds, g_cpu);
}

uint32_t t_arm_rd(uint32_t insn, uint32_t rm, uint32_t rn, uint32_t rs)
{
    t_reset_cpu(1, 0, 0x00000000u);
    t_put32(0x00000000u, insn);
    g_cpu->r[1] = rm;
    g_cpu->r[2] = rn;
    g_cpu->r[3] = rs;
    (void)t_step();
    return g_cpu->r[0];
}

uint32_t t_thumb_rd(uint16_t insn, uint32_t rd, uint32_t rs)
{
    t_reset_cpu(1, 1, 0x00000000u);
    t_put16(0x00000000u, insn);
    g_cpu->r[0] = rd;
    g_cpu->r[1] = rs;
    g_cpu->r[2] = 0u;
    g_cpu->r[3] = 0u;
    (void)t_step();
    return g_cpu->r[0];
}
