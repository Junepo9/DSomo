#include <stdint.h>

#include "test_util.h"

static void dp_run(uint32_t insn, uint32_t r0, uint32_t r1, uint32_t flags)
{
    t_reset_cpu(1, 0, 0u);
    t_put32(0u, insn);
    g_cpu->r[0] = r0;
    g_cpu->r[1] = r1;
    g_cpu->cpsr = NDS_MODE_SVC | NDS_PSR_I | NDS_PSR_F |
                  (flags & (NDS_PSR_N | NDS_PSR_Z | NDS_PSR_C | NDS_PSR_V));
    (void)t_step();
}

static void case_arm_dp_arith_edges(void)
{
    dp_run(0xE0B00001u, 0xFFFFFFFFu, 0u, NDS_PSR_C); /* ADCS max+0+C */
    CHECK(g_cpu->r[0] == 0u);
    CHECK((g_cpu->cpsr & (NDS_PSR_Z | NDS_PSR_C | NDS_PSR_V)) ==
          (NDS_PSR_Z | NDS_PSR_C));
    dp_run(0xE0900001u, 0x80000000u, 0x80000000u, 0u); /* ADDS overflow */
    CHECK(g_cpu->r[0] == 0u && (g_cpu->cpsr & NDS_PSR_V) != 0u);
    dp_run(0xE0D00001u, 0u, 1u, 0u); /* SBCS 0-1-1 underflow */
    CHECK(g_cpu->r[0] == 0xFFFFFFFEu && (g_cpu->cpsr & NDS_PSR_C) == 0u);
    CHECK((g_cpu->cpsr & NDS_PSR_N) != 0u);
    dp_run(0xE0500001u, 0x80000000u, 1u, 0u); /* SUBS signed overflow */
    CHECK(g_cpu->r[0] == 0x7FFFFFFFu && (g_cpu->cpsr & NDS_PSR_V) != 0u);
    CHECK((g_cpu->cpsr & NDS_PSR_C) != 0u && (g_cpu->cpsr & NDS_PSR_N) == 0u);
    dp_run(0xE0700001u, 5u, 3u, 0u); /* RSBS 3-5 borrows */
    CHECK(g_cpu->r[0] == 0xFFFFFFFEu && (g_cpu->cpsr & NDS_PSR_C) == 0u);
    dp_run(0xE0F00001u, 3u, 5u, 0u); /* RSCS 5-3-1 */
    CHECK(g_cpu->r[0] == 1u && (g_cpu->cpsr & NDS_PSR_C) != 0u);
}

static void case_arm_shift_edges(void)
{
    dp_run(0xE1B00211u, 0u, 0x80000001u, 0u); /* MOVS LSL #0 */
    CHECK(g_cpu->r[0] == 0x80000001u);
    g_cpu->r[2] = 0u;
    dp_run(0xE1B00211u, 0u, 0x80000001u, NDS_PSR_C);
    CHECK(g_cpu->r[0] == 0x80000001u && (g_cpu->cpsr & NDS_PSR_C) != 0u);
    t_reset_cpu(1, 0, 0u);
    t_put32(0u, 0xE1B00211u);
    g_cpu->r[1] = 0x80000001u;
    g_cpu->r[2] = 32u;
    (void)t_step();
    CHECK(g_cpu->r[0] == 0u); /* LSL by 32 -> zero */
    t_reset_cpu(1, 0, 0u);
    t_put32(0u, 0xE1B00231u); /* MOVS LSR by r2 */
    g_cpu->r[1] = 0x80000000u;
    g_cpu->r[2] = 32u;
    (void)t_step();
    CHECK(g_cpu->r[0] == 0u && (g_cpu->cpsr & NDS_PSR_C) != 0u);
    t_reset_cpu(1, 0, 0u);
    t_put32(0u, 0xE1B00251u); /* MOVS ASR by r2 */
    g_cpu->r[1] = 0x80000000u;
    g_cpu->r[2] = 32u;
    (void)t_step();
    CHECK(g_cpu->r[0] == 0xFFFFFFFFu && (g_cpu->cpsr & NDS_PSR_C) != 0u);
    t_reset_cpu(1, 0, 0u);
    t_put32(0u, 0xE1B00251u);
    g_cpu->r[1] = 0x80000000u;
    g_cpu->r[2] = 33u;
    (void)t_step();
    CHECK(g_cpu->r[0] == 0xFFFFFFFFu);
    t_reset_cpu(1, 0, 0u);
    t_put32(0u, 0xE1B00271u); /* MOVS ROR by r2 */
    g_cpu->r[1] = 0x80000001u;
    g_cpu->r[2] = 32u;
    (void)t_step();
    CHECK(g_cpu->r[0] == 0x80000001u);
    t_reset_cpu(1, 0, 0u);
    t_put32(0u, 0xE1B00271u);
    g_cpu->r[1] = 0x80000001u;
    g_cpu->r[2] = 33u;
    (void)t_step();
    CHECK(g_cpu->r[0] == 0xC0000000u);
    dp_run(0xE1B00061u, 0u, 0x80000001u, 0u); /* RRX with C=0 */
    CHECK(g_cpu->r[0] == 0x40000000u && (g_cpu->cpsr & NDS_PSR_C) != 0u);
    dp_run(0xE1B00061u, 0u, 0u, NDS_PSR_C); /* RRX with C=1 */
    CHECK(g_cpu->r[0] == 0x80000000u && (g_cpu->cpsr & NDS_PSR_C) == 0u);
}

static void case_arm_conditions_matrix(void)
{
    static const uint32_t insns[15] = {
        0x03A00001u, 0x13A00002u, 0x23A00003u, 0x33A00004u,
        0x43A00005u, 0x53A00006u, 0x63A00007u, 0x73A00008u,
        0x83A00009u, 0x93A0000Au, 0xA3A0000Bu, 0xB3A0000Cu,
        0xC3A0000Du, 0xD3A0000Eu, 0xE3A0000Fu
    };
    static const uint32_t pass_flags[15] = {
        NDS_PSR_Z, 0u, NDS_PSR_C, 0u,
        NDS_PSR_N, 0u, NDS_PSR_V, 0u,
        NDS_PSR_C, NDS_PSR_Z, 0u, NDS_PSR_N,
        0u, NDS_PSR_Z, 0u
    };
    static const uint32_t fail_flags[15] = {
        0u, NDS_PSR_Z, 0u, NDS_PSR_C,
        0u, NDS_PSR_N, 0u, NDS_PSR_V,
        NDS_PSR_C | NDS_PSR_Z, NDS_PSR_C, NDS_PSR_N, 0u,
        NDS_PSR_Z, 0u, 0u
    };
    unsigned i;
    for (i = 0u; i < 15u; ++i) {
        dp_run(insns[i], 0xDEADu, 0u, pass_flags[i]);
        CHECK(g_cpu->r[0] == (uint32_t)(i + 1u));
        if (i < 14u) {
            dp_run(insns[i], 0xDEADu, 0u, fail_flags[i]);
            CHECK(g_cpu->r[0] == 0xDEADu);
        }
    }
}

void run_arm_closeout_dp_tests(void)
{
    INSN_CASE(case_arm_dp_arith_edges);
    INSN_CASE(case_arm_shift_edges);
    INSN_CASE(case_arm_conditions_matrix);
}
