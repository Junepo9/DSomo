#include <stdint.h>

#include "test_util.h"

static void mul_run(uint32_t insn)
{
    g_cpu->r[15] = 0u;
    t_put32(0u, insn);
    (void)t_step();
}

static void case_arm_umaal_undefined(void)
{
    t_reset_cpu(1, 0, 0u);
    t_put32(0u, 0xE0410392u); /* UMAAL is ARMv6-only, undefined on ARM9 */
    (void)t_step();
    CHECK((g_cpu->cpsr & NDS_PSR_MODE_MASK) == NDS_MODE_UND);
    CHECK(g_cpu->r[15] == 4u && g_cpu->r[14] == 4u);
    t_reset_cpu(0, 0, 0u);
    t_put32(0u, 0xE0410392u); /* undefined on ARM7 too */
    (void)t_step();
    CHECK((g_cpu->cpsr & NDS_PSR_MODE_MASK) == NDS_MODE_UND);
    CHECK(g_cpu->r[15] == 4u);
}

static void case_arm_dsp_saturation_edges(void)
{
    t_reset_cpu(1, 0, 0u);
    g_cpu->r[1] = 0x80000000u;
    g_cpu->r[2] = 0x80000000u;
    mul_run(0xE1020051u); /* QADD: negative saturation */
    CHECK(g_cpu->r[0] == 0x80000000u && (g_cpu->cpsr & NDS_PSR_Q) != 0u);
    t_reset_cpu(1, 0, 0u);
    g_cpu->r[1] = 0x7FFFFFFFu;
    g_cpu->r[2] = 0x80000000u;
    mul_run(0xE1220051u); /* QSUB: positive saturation */
    CHECK(g_cpu->r[0] == 0x7FFFFFFFu && (g_cpu->cpsr & NDS_PSR_Q) != 0u);
    t_reset_cpu(1, 0, 0u);
    g_cpu->r[1] = 0x7FFFFFFFu;
    g_cpu->r[2] = 1u;
    mul_run(0xE1420051u); /* QDADD: doubled operand saturates */
    CHECK(g_cpu->r[0] == 0x7FFFFFFFu && (g_cpu->cpsr & NDS_PSR_Q) != 0u);
    t_reset_cpu(1, 0, 0u);
    g_cpu->r[1] = 10u;
    g_cpu->r[2] = 2u;
    mul_run(0xE1620051u); /* QDSUB: no saturation, Q clear */
    CHECK(g_cpu->r[0] == 6u && (g_cpu->cpsr & NDS_PSR_Q) == 0u);
    t_reset_cpu(1, 0, 0u);
    g_cpu->r[1] = 0x00020000u;
    g_cpu->r[2] = 3u;
    mul_run(0xE12002A1u); /* SMULWB r0,r1,r2 */
    CHECK(g_cpu->r[0] == 6u);
    t_reset_cpu(1, 0, 0u);
    g_cpu->r[1] = 2u;
    g_cpu->r[2] = 0x0003FFFFu;
    g_cpu->r[3] = 5u;
    mul_run(0xE1003281u); /* SMLABB with negative low half */
    CHECK(g_cpu->r[0] == 3u);
    CHECK((g_cpu->cpsr & NDS_PSR_Q) == 0u);
    t_reset_cpu(1, 0, 0u);
    g_cpu->r[1] = 0x00007FFFu;
    g_cpu->r[2] = 0x00007FFFu;
    g_cpu->r[3] = 0x7FFFFFFFu;
    mul_run(0xE1003281u); /* SMLABB low*low + acc -> Q saturation */
    CHECK((g_cpu->cpsr & NDS_PSR_Q) != 0u);
}

static void case_arm_mul_flags_edges(void)
{
    t_reset_cpu(1, 0, 0u);
    g_cpu->r[1] = 0xFFFFFFFFu;
    g_cpu->r[2] = 2u;
    mul_run(0xE0100291u); /* MULS negative result */
    CHECK(g_cpu->r[0] == 0xFFFFFFFEu && (g_cpu->cpsr & NDS_PSR_N) != 0u);
    CHECK((g_cpu->cpsr & NDS_PSR_Z) == 0u);
    t_reset_cpu(1, 0, 0u);
    g_cpu->r[1] = 3u;
    g_cpu->r[2] = 4u;
    g_cpu->r[3] = 0xFFFFFFF0u;
    mul_run(0xE0303291u); /* MLAS negative result */
    CHECK(g_cpu->r[0] == 0xFFFFFFFCu && (g_cpu->cpsr & NDS_PSR_N) != 0u);
    t_reset_cpu(1, 0, 0u);
    g_cpu->r[0] = 0xFFFFFFFFu;
    g_cpu->r[1] = 0xFFFFFFFFu;
    g_cpu->r[2] = 2u;
    g_cpu->r[3] = 3u;
    mul_run(0xE0A10392u); /* UMLAL wraps 64-bit accumulator */
    CHECK(g_cpu->r[0] == 5u && g_cpu->r[1] == 0u);
    t_reset_cpu(1, 0, 0u);
    g_cpu->r[0] = 0xFFFFFFFFu;
    g_cpu->r[1] = 0u;
    g_cpu->r[2] = 0xFFFFFFFFu;
    g_cpu->r[3] = 3u;
    mul_run(0xE0E10392u); /* SMLAL negative product */
    CHECK(g_cpu->r[0] == 0xFFFFFFFCu && g_cpu->r[1] == 0u);
}

void run_arm_closeout_mul_tests(void)
{
    INSN_CASE(case_arm_umaal_undefined);
    INSN_CASE(case_arm_dsp_saturation_edges);
    INSN_CASE(case_arm_mul_flags_edges);
}
