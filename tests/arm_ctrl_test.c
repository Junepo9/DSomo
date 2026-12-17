#include <stdint.h>

#include "test_util.h"

static void case_arm_branch_bl(void)
{
    t_reset_cpu(1, 0, 0u);
    t_put32(0u, 0xEA000006u); /* B 0x20 */
    (void)t_step();
    CHECK(g_cpu->r[15] == 0x20u);
    t_reset_cpu(1, 0, 0u);
    t_put32(0u, 0xEB000002u); /* BL 0x10 */
    (void)t_step();
    CHECK(g_cpu->r[15] == 0x10u && g_cpu->r[14] == 4u);
}

static void case_arm_bx_blx_reg(void)
{
    t_reset_cpu(1, 0, 0u);
    g_cpu->r[1] = 0x02000101u;
    t_put32(0u, 0xE12FFF11u); /* BX r1 */
    (void)t_step();
    CHECK(g_cpu->r[15] == 0x02000100u && (g_cpu->cpsr & NDS_PSR_T) != 0u);
    t_reset_cpu(1, 0, 0u);
    g_cpu->r[1] = 0x02000100u;
    t_put32(0u, 0xE12FFF31u); /* BLX r1 */
    (void)t_step();
    CHECK(g_cpu->r[15] == 0x02000100u && g_cpu->r[14] == 4u);
    CHECK((g_cpu->cpsr & NDS_PSR_T) == 0u);
    t_reset_cpu(0, 0, 0u);
    g_cpu->r[1] = 0x02000100u;
    t_put32(0u, 0xE12FFF31u);
    (void)t_step();
    CHECK((g_cpu->cpsr & NDS_PSR_MODE_MASK) == NDS_MODE_UND);
}

static void case_arm_blx_imm(void)
{
    t_reset_cpu(1, 0, 0u);
    t_put32(0u, 0xFA00003Eu); /* BLX 0x100 */
    (void)t_step();
    CHECK(g_cpu->r[15] == 0x100u && g_cpu->r[14] == 4u);
    CHECK((g_cpu->cpsr & NDS_PSR_T) != 0u);
    t_reset_cpu(0, 0, 0u);
    t_put32(0u, 0xFA00003Eu);
    (void)t_step();
    CHECK((g_cpu->cpsr & NDS_PSR_MODE_MASK) == NDS_MODE_UND);
}

static void case_arm_swi_undefined_bkpt(void)
{
    t_reset_cpu(1, 0, 0u);
    g_cpu->cpsr = NDS_MODE_SYS | NDS_PSR_I | NDS_PSR_F;
    t_put32(0u, 0xEF000011u);
    (void)t_step();
    CHECK(g_cpu->r[15] == 8u && g_cpu->r[14] == 4u);
    CHECK((g_cpu->cpsr & NDS_PSR_MODE_MASK) == NDS_MODE_SVC);
    CHECK(g_cpu->spsr_bank[3] == (NDS_MODE_SYS | NDS_PSR_I | NDS_PSR_F));
    t_reset_cpu(1, 0, 0u);
    t_put32(0u, 0xFFFFFFFFu);
    (void)t_step();
    CHECK(g_cpu->r[15] == 4u && g_cpu->r[14] == 4u);
    CHECK((g_cpu->cpsr & NDS_PSR_MODE_MASK) == NDS_MODE_UND);
    t_reset_cpu(1, 0, 0u);
    t_put32(0u, 0xE1200070u); /* BKPT on ARM9 -> prefetch abort */
    (void)t_step();
    CHECK(g_cpu->r[15] == 0x0Cu);
    CHECK((g_cpu->cpsr & NDS_PSR_MODE_MASK) == NDS_MODE_ABT);
    t_reset_cpu(0, 0, 0u);
    t_put32(0u, 0xE1200070u); /* ARM7: undefined */
    (void)t_step();
    CHECK(g_cpu->r[15] == 4u);
}

static void case_arm_ldm_psr_restore(void)
{
    t_reset_cpu(1, 0, 0u);
    g_cpu->r[0] = 0x02000000u;
    t_put32(0x02000000u, 0x02000200u);
    g_cpu->cpsr = NDS_MODE_SVC | NDS_PSR_I | NDS_PSR_F;
    g_cpu->spsr_bank[3] = NDS_MODE_USR | NDS_PSR_Z;
    t_put32(0u, 0xE8D08000u); /* LDMIA r0,{pc}^ */
    (void)t_step();
    CHECK(g_cpu->r[15] == 0x02000200u);
    CHECK((g_cpu->cpsr & NDS_PSR_MODE_MASK) == NDS_MODE_USR);
    CHECK((g_cpu->cpsr & NDS_PSR_Z) != 0u);
}

static void case_arm_cp15(void)
{
    t_reset_cpu(1, 0, 0u);
    t_put32(0u, 0xEE100F10u); /* MRC p15,0,r0,c0,c0,0 */
    (void)t_step();
    CHECK(g_cpu->r[0] == 0x41059461u);
    g_cpu->r[1] = 0x0005207Du;
    t_put32(4u, 0xEE011F10u); /* MCR p15,0,r1,c1,c0,0 */
    g_cpu->r[15] = 4u;
    (void)t_step();
    CHECK(g_nds->arm9.mmu.cp15[1] == 0x0005207Du);
    t_put32(8u, 0xEE111F10u); /* MRC p15,0,r1,c1,c0,0 */
    g_cpu->r[15] = 8u;
    (void)t_step();
    CHECK(g_cpu->r[1] == 0x0005207Du);
    t_reset_cpu(0, 0, 0u);
    t_put32(0u, 0xEE100F10u); /* ARM7 lacks CP15 */
    (void)t_step();
    CHECK((g_cpu->cpsr & NDS_PSR_MODE_MASK) == NDS_MODE_UND);
}

static void case_arm_dsp_absent_and_pld(void)
{
    t_reset_cpu(1, 0, 0u);
    t_put32(0u, 0xF550F000u); /* PLD on ARM9 is a no-op */
    (void)t_step();
    CHECK(g_cpu->r[15] == 4u);
    t_reset_cpu(0, 0, 0u);
    t_put32(0u, 0xF550F000u); /* PLD on ARM7 undefined */
    (void)t_step();
    CHECK((g_cpu->cpsr & NDS_PSR_MODE_MASK) == NDS_MODE_UND);
}

void run_arm_ctrl_tests(void);
void run_arm_ctrl_tests(void)
{
    INSN_CASE(case_arm_branch_bl);
    INSN_CASE(case_arm_bx_blx_reg);
    INSN_CASE(case_arm_blx_imm);
    INSN_CASE(case_arm_swi_undefined_bkpt);
    INSN_CASE(case_arm_ldm_psr_restore);
    INSN_CASE(case_arm_cp15);
    INSN_CASE(case_arm_dsp_absent_and_pld);
}
