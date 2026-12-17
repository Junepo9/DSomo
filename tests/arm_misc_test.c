#include <stdint.h>

#include "test_util.h"

static void run16(nds_cpu_t *cpu, uint32_t insn)
{
    t_put32(cpu->r[15], insn);
    (void)t_step();
}

static void case_arm_mul(void)
{
    t_reset_cpu(1, 0, 0u);
    g_cpu->r[1] = 7u;
    g_cpu->r[2] = 6u;
    run16(g_cpu, 0xE0000291u); /* MUL r0,r1,r2 */
    CHECK(g_cpu->r[0] == 42u);
    g_cpu->r[3] = 100u;
    g_cpu->r[15] = 0x10u;
    run16(g_cpu, 0xE0203291u); /* MLA r0,r1,r2,r3 */
    CHECK(g_cpu->r[0] == 142u);
    g_cpu->r[1] = 0u;
    g_cpu->r[2] = 0u;
    g_cpu->r[15] = 0x20u;
    run16(g_cpu, 0xE0100291u); /* MULS with zero result */
    CHECK((g_cpu->cpsr & NDS_PSR_Z) != 0u);
}

static void case_arm_long_mul(void)
{
    t_reset_cpu(1, 0, 0u);
    g_cpu->r[2] = 0xFFFFFFFFu;
    g_cpu->r[3] = 0xFFFFFFFFu;
    run16(g_cpu, 0xE0810392u); /* UMULL r0,r1,r2,r3 */
    CHECK(g_cpu->r[0] == 1u && g_cpu->r[1] == 0xFFFFFFFEu);
    g_cpu->r[0] = 5u;
    g_cpu->r[1] = 0u;
    g_cpu->r[2] = 4u;
    g_cpu->r[3] = 3u;
    g_cpu->r[15] = 0x10u;
    run16(g_cpu, 0xE0A10392u); /* UMLAL r0,r1,r2,r3 */
    CHECK(g_cpu->r[0] == 17u && g_cpu->r[1] == 0u);
    g_cpu->r[2] = 0xFFFFFFFFu;
    g_cpu->r[3] = 2u;
    g_cpu->r[15] = 0x20u;
    run16(g_cpu, 0xE0C10392u); /* SMULL r0,r1,r2,r3 */
    CHECK(g_cpu->r[0] == 0xFFFFFFFEu && g_cpu->r[1] == 0xFFFFFFFFu);
    g_cpu->r[0] = 0u;
    g_cpu->r[1] = 1u;
    g_cpu->r[2] = 0xFFFFFFFFu;
    g_cpu->r[3] = 5u;
    g_cpu->r[15] = 0x30u;
    run16(g_cpu, 0xE0E10392u); /* SMLAL */
    CHECK(g_cpu->r[0] == 0xFFFFFFFBu && g_cpu->r[1] == 0u);
}

static void case_arm_v5_clz_qadd(void)
{
    t_reset_cpu(1, 0, 0u);
    g_cpu->r[1] = 0x00010000u;
    run16(g_cpu, 0xE16F0F11u); /* CLZ r0,r1 */
    CHECK(g_cpu->r[0] == 15u);
    g_cpu->r[1] = 0x7FFFFFFFu;
    g_cpu->r[2] = 1u;
    g_cpu->r[15] = 0x10u;
    run16(g_cpu, 0xE1020051u); /* QADD r0,r1,r2 */
    CHECK(g_cpu->r[0] == 0x7FFFFFFFu && (g_cpu->cpsr & NDS_PSR_Q) != 0u);
    g_cpu->cpsr &= ~NDS_PSR_Q;
    g_cpu->r[1] = 10u;
    g_cpu->r[2] = 3u;
    g_cpu->r[15] = 0x20u;
    run16(g_cpu, 0xE1220051u); /* QSUB r0,r1,r2 = r1-r2 */
    CHECK(g_cpu->r[0] == 7u && (g_cpu->cpsr & NDS_PSR_Q) == 0u);
    g_cpu->r[1] = 1u;
    g_cpu->r[2] = 0x40000000u;
    g_cpu->r[15] = 0x30u;
    run16(g_cpu, 0xE1420051u); /* QDADD: Rn doubled */
    CHECK(g_cpu->r[0] == 0x7FFFFFFFu && (g_cpu->cpsr & NDS_PSR_Q) != 0u);
}

static void case_arm_halfword_mul(void)
{
    t_reset_cpu(1, 0, 0u);
    g_cpu->r[1] = 0x00030004u;
    g_cpu->r[2] = 0x00050006u;
    g_cpu->r[3] = 5u;
    run16(g_cpu, 0xE1003281u); /* SMLAxy r0,r1,r2,r3 low*low */
    CHECK(g_cpu->r[0] == 29u);
    g_cpu->r[1] = 0x00030004u;
    g_cpu->r[2] = 0x00050006u;
    g_cpu->r[15] = 0x10u;
    run16(g_cpu, 0xE16002E1u); /* SMULxy x=1,y=1 high*high */
    CHECK(g_cpu->r[0] == 15u);
    g_cpu->r[1] = 0x00020000u;
    g_cpu->r[2] = 3u;
    g_cpu->r[3] = 10u;
    g_cpu->r[15] = 0x20u;
    run16(g_cpu, 0xE1203281u); /* SMLAWy */
    CHECK(g_cpu->r[0] == 16u);
    g_cpu->r[0] = 1u;
    g_cpu->r[1] = 0u;
    g_cpu->r[2] = 3u;
    g_cpu->r[3] = 4u;
    g_cpu->r[15] = 0x30u;
    run16(g_cpu, 0xE1410382u); /* SMLALxy r0,r1,r2,r3 */
    CHECK(g_cpu->r[0] == 13u && g_cpu->r[1] == 0u);
}

static void case_arm_v5_absent_on_arm7(void)
{
    t_reset_cpu(0, 0, 0u);
    g_cpu->r[1] = 1u;
    t_put32(0u, 0xE16F0F11u); /* CLZ */
    (void)t_step();
    CHECK((g_cpu->cpsr & NDS_PSR_MODE_MASK) == NDS_MODE_UND);
    CHECK(g_cpu->r[15] == 4u);
}

static void case_arm_mrs_msr(void)
{
    t_reset_cpu(1, 0, 0u);
    g_cpu->cpsr = NDS_MODE_SVC | NDS_PSR_I | NDS_PSR_F | NDS_PSR_Z;
    run16(g_cpu, 0xE10F0000u); /* MRS r0,CPSR */
    CHECK((g_cpu->r[0] & NDS_PSR_Z) != 0u);
    g_cpu->r[1] = NDS_MODE_SVC | NDS_PSR_I | NDS_PSR_F | NDS_PSR_C;
    run16(g_cpu, 0xE129F001u); /* MSR CPSR_fc,r1 */
    CHECK((g_cpu->cpsr & NDS_PSR_C) != 0u);
    g_cpu->cpsr = NDS_MODE_SVC | NDS_PSR_I | NDS_PSR_F;
    run16(g_cpu, 0xE3A00480u); /* MOV r0,#0x80000000 */
    run16(g_cpu, 0xE128F000u); /* MSR CPSR_f,r0 */
    CHECK((g_cpu->cpsr & NDS_PSR_N) != 0u);
}

void run_arm_misc_tests(void)
{
    INSN_CASE(case_arm_mul);
    INSN_CASE(case_arm_long_mul);
    INSN_CASE(case_arm_v5_clz_qadd);
    INSN_CASE(case_arm_halfword_mul);
    INSN_CASE(case_arm_v5_absent_on_arm7);
    INSN_CASE(case_arm_mrs_msr);
}
