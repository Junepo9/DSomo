#include <stdint.h>

#include "test_util.h"

static void sys_run(uint32_t insn)
{
    g_cpu->r[15] = 0u;
    t_put32(0u, insn);
    (void)t_step();
}

static void case_arm_coproc_mrc_mcr_edges(void)
{
    t_reset_cpu(1, 0, 0u);
    sys_run(0xEE110E12u); /* MRC p14: only CP15 exists on ARM9 */
    CHECK((g_cpu->cpsr & NDS_PSR_MODE_MASK) == NDS_MODE_UND);
    CHECK(g_cpu->r[15] == 4u);
    t_reset_cpu(1, 0, 0u);
    sys_run(0xEE010E12u); /* MCR p14 */
    CHECK((g_cpu->cpsr & NDS_PSR_MODE_MASK) == NDS_MODE_UND);
    t_reset_cpu(0, 0, 0u);
    sys_run(0xEE110E12u); /* ARM7 has no coprocessors */
    CHECK((g_cpu->cpsr & NDS_PSR_MODE_MASK) == NDS_MODE_UND);
    t_reset_cpu(1, 0, 0u);
    g_cpu->r[1] = 0x027C000Au; /* 16KB DTCM at 0x027C0000 */
    sys_run(0xEE091F31u); /* MCR p15,c9,c1,1 */
    CHECK(g_nds->arm9.mmu.dtcm_base == 0x027C0000u);
    CHECK(g_nds->arm9.mmu.dtcm_size == 0x4000u);
    t_put32(4u, 0xEE192F31u); /* MRC p15,0,r2,c9,c1,1 */
    g_cpu->r[15] = 4u;
    (void)t_step();
    CHECK(g_cpu->r[2] == 0x027C000Au);
    t_reset_cpu(0, 0, 0u);
    sys_run(0xEE100F10u); /* CP15 on ARM7 */
    CHECK((g_cpu->cpsr & NDS_PSR_MODE_MASK) == NDS_MODE_UND);
}

static void case_arm_psr_edges(void)
{
    t_reset_cpu(1, 0, 0u);
    g_cpu->spsr_bank[3] = 0xA000001Fu;
    sys_run(0xE14F0000u); /* MRS r0,SPSR */
    CHECK(g_cpu->r[0] == 0xA000001Fu);
    t_reset_cpu(1, 0, 0u);
    g_cpu->spsr_bank[3] = NDS_MODE_SVC | NDS_PSR_I | NDS_PSR_F;
    g_cpu->r[0] = 0x600000DFu;
    sys_run(0xE16FF000u); /* MSR SPSR_fsxc,r0 */
    CHECK((g_cpu->spsr_bank[3] & (NDS_PSR_Z | NDS_PSR_C)) ==
          (NDS_PSR_Z | NDS_PSR_C));
    CHECK((g_cpu->spsr_bank[3] & NDS_PSR_MODE_MASK) == NDS_MODE_SYS);
    t_reset_cpu(1, 0, 0u);
    g_cpu->cpsr |= NDS_PSR_N;
    sys_run(0xE321F01Fu); /* MSR CPSR_c,#0x1F (SYS) */
    CHECK((g_cpu->cpsr & NDS_PSR_MODE_MASK) == NDS_MODE_SYS);
    CHECK((g_cpu->cpsr & NDS_PSR_N) != 0u);
    g_cpu->cpsr = NDS_MODE_USR | NDS_PSR_I | NDS_PSR_F;
    g_cpu->r[0] = 0x600000DFu;
    sys_run(0xE129F000u); /* USR: only flags field may be written */
    CHECK((g_cpu->cpsr & NDS_PSR_MODE_MASK) == NDS_MODE_USR);
    CHECK((g_cpu->cpsr & (NDS_PSR_I | NDS_PSR_F)) ==
          (NDS_PSR_I | NDS_PSR_F));
    CHECK((g_cpu->cpsr & (NDS_PSR_Z | NDS_PSR_C)) ==
          (NDS_PSR_Z | NDS_PSR_C));
}

static void case_arm_alu_pc_sbit(void)
{
    t_reset_cpu(1, 0, 0u);
    g_cpu->spsr_bank[3] = NDS_MODE_USR | NDS_PSR_Z;
    g_cpu->r[14] = 0x02000100u;
    sys_run(0xE1B0F00Eu); /* MOVS pc,lr */
    CHECK(g_cpu->r[15] == 0x02000100u);
    CHECK((g_cpu->cpsr & NDS_PSR_MODE_MASK) == NDS_MODE_USR);
    CHECK((g_cpu->cpsr & NDS_PSR_Z) != 0u);
    t_reset_cpu(1, 0, 0u);
    g_cpu->spsr_bank[3] = NDS_MODE_IRQ | NDS_PSR_C;
    g_cpu->r[14] = 0x02000200u;
    sys_run(0xE25EF004u); /* SUBS pc,lr,#4 */
    CHECK(g_cpu->r[15] == 0x020001FCu);
    CHECK((g_cpu->cpsr & NDS_PSR_MODE_MASK) == NDS_MODE_IRQ);
    CHECK((g_cpu->cpsr & NDS_PSR_C) != 0u);
}

static void case_arm_undefined_edges(void)
{
    t_reset_cpu(1, 0, 0u);
    sys_run(0xE7F000F0u); /* UDF: bit4=1 in register-offset transfer */
    CHECK((g_cpu->cpsr & NDS_PSR_MODE_MASK) == NDS_MODE_UND);
    CHECK(g_cpu->r[15] == 4u && g_cpu->r[14] == 4u);
    t_reset_cpu(1, 0, 0u);
    sys_run(0xEC000000u); /* unallocated coprocessor number */
    CHECK((g_cpu->cpsr & NDS_PSR_MODE_MASK) == NDS_MODE_UND);
    t_reset_cpu(0, 0, 0u);
    sys_run(0xEF000011u); /* ARM7 SWI still enters SVC */
    CHECK((g_cpu->cpsr & NDS_PSR_MODE_MASK) == NDS_MODE_SVC);
    CHECK(g_cpu->r[15] == 8u && g_cpu->r[14] == 4u);
    t_reset_cpu(0, 0, 0u);
    sys_run(0xE1020051u); /* QADD is ARMv5TE-only */
    CHECK((g_cpu->cpsr & NDS_PSR_MODE_MASK) == NDS_MODE_UND);
    t_reset_cpu(0, 0, 0u);
    sys_run(0xE1600281u); /* SMULBB is ARMv5TE-only */
    CHECK((g_cpu->cpsr & NDS_PSR_MODE_MASK) == NDS_MODE_UND);
    t_reset_cpu(0, 0, 0u);
    sys_run(0xEE100F10u); /* MRC p15 on ARM7 is undefined */
    CHECK((g_cpu->cpsr & NDS_PSR_MODE_MASK) == NDS_MODE_UND);
}

static void case_arm_branch_interwork_edges(void)
{
    t_reset_cpu(1, 0, 0u);
    g_cpu->r[1] = 0x02000105u;
    sys_run(0xE12FFF31u); /* BLX r1 -> Thumb */
    CHECK(g_cpu->r[15] == 0x02000104u && g_cpu->r[14] == 4u);
    CHECK((g_cpu->cpsr & NDS_PSR_T) != 0u);
    t_reset_cpu(1, 0, 0u);
    sys_run(0xEBFFFFFEu); /* BL back to 0x8? offset -8 from pc+8 -> 0 */
    CHECK(g_cpu->r[15] == 0u && g_cpu->r[14] == 4u);
    t_reset_cpu(0, 0, 0u);
    t_put32(0u, 0xFA000000u); /* ARM7 has no BLX immediate */
    (void)t_step();
    CHECK((g_cpu->cpsr & NDS_PSR_MODE_MASK) == NDS_MODE_UND);
}

void run_arm_closeout_sys_tests(void)
{
    INSN_CASE(case_arm_coproc_mrc_mcr_edges);
    INSN_CASE(case_arm_psr_edges);
    INSN_CASE(case_arm_alu_pc_sbit);
    INSN_CASE(case_arm_undefined_edges);
    INSN_CASE(case_arm_branch_interwork_edges);
}
