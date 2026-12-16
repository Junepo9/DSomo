#include <stdint.h>

#include "test_util.h"

static void run_at(uint32_t insn)
{
    g_cpu->r[15] = 0u;
    t_put32(0u, insn);
    (void)t_step();
}

static void case_arm_register_shifted_offset(void)
{
    t_reset_cpu(1, 0, 0u);
    g_cpu->r[1] = 0x02000000u;
    g_cpu->r[2] = 1u;
    g_cpu->r[3] = 2u;
    t_put32(0x02000004u, 0x12345678u);
    run_at(0xE7910102u); /* LDR r0,[r1,r2,LSL #2] */
    CHECK(g_cpu->r[0] == 0x12345678u);
    g_cpu->r[2] = 0x100u;
    run_at(0xE7A10242u); /* STR r0,[r1,r2,ASR #4]! */
    CHECK(g_cpu->r[1] == 0x02000010u);
    CHECK(t_get32(0x02000010u) == 0x12345678u);
}

static void case_arm_dsp_qdsub_and_high_regs(void)
{
    t_reset_cpu(1, 0, 0u);
    g_cpu->r[1] = 10u;
    g_cpu->r[2] = 0x40000000u;
    run_at(0xE1620051u); /* QDSUB r0,r1,r2 */
    CHECK(g_cpu->r[0] == 0x8000000Bu && (g_cpu->cpsr & NDS_PSR_Q) != 0u);
    t_reset_cpu(1, 0, 0u);
    g_cpu->r[8] = 0x55u;
    run_at(0xE1A00008u); /* MOV r0,r8 */
    CHECK(g_cpu->r[0] == 0x55u);
    run_at(0xE1B00008u); /* MOVS r0,r8 */
    CHECK(g_cpu->r[0] == 0x55u);
}

void run_arm_misc_extra_tests(void)
{
    INSN_CASE(case_arm_register_shifted_offset);
    INSN_CASE(case_arm_dsp_qdsub_and_high_regs);
}
