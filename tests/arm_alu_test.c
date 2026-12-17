#include <stdint.h>

#include "test_util.h"

#define F_N NDS_PSR_N
#define F_Z NDS_PSR_Z
#define F_C NDS_PSR_C
#define F_V NDS_PSR_V
#define F_NZCV (F_N | F_Z | F_C | F_V)

static void dp(uint32_t insn, uint32_t a, uint32_t b, uint32_t flags_in)
{
    t_reset_cpu(1, 0, 0u);
    t_put32(0u, insn);
    g_cpu->r[0] = a;
    g_cpu->r[1] = b;
    g_cpu->cpsr |= flags_in & F_NZCV;
    (void)t_step();
}

static void case_arm_logical_ops(void)
{
    dp(0xE0000001u, 0xF0F0F0F0u, 0x0FF00FF0u, 0u); /* AND */
    CHECK(g_cpu->r[0] == 0x00F000F0u);
    dp(0xE0200001u, 0xF0F0F0F0u, 0x0FF00FF0u, 0u); /* EOR */
    CHECK(g_cpu->r[0] == 0xFF00FF00u);
    dp(0xE1800001u, 0xF0F0F0F0u, 0x0FF00FF0u, 0u); /* ORR */
    CHECK(g_cpu->r[0] == 0xFFF0FFF0u);
    dp(0xE1C00001u, 0xF0F0F0F0u, 0x0FF00FF0u, 0u); /* BIC */
    CHECK(g_cpu->r[0] == 0xF000F000u);
    dp(0xE1E00000u, 0x12345678u, 0x0u, 0u);        /* MVN r0,r0 */
    CHECK(g_cpu->r[0] == ~0x12345678u);
    dp(0xE1A00001u, 0x12345678u, 0xABCDEF01u, 0u); /* MOV */
    CHECK(g_cpu->r[0] == 0xABCDEF01u && g_cpu->r[1] == 0xABCDEF01u);
    g_cpu->cpsr &= ~F_NZCV;
    dp(0xE3B00000u, 0u, 0u, 0u); /* MOVS r0,#0 -> Z */
    CHECK(g_cpu->r[0] == 0u && (g_cpu->cpsr & F_Z) != 0u);
    dp(0xE3B00001u, 0u, 0u, 0u); /* MOVS r0,#1 -> no Z */
    CHECK((g_cpu->cpsr & F_Z) == 0u);
}

static void case_arm_dp_arith_flags(void)
{
    dp(0xE0900001u, 5u, 3u, 0u); /* ADD r0,r0,r1 */
    CHECK(g_cpu->r[0] == 8u);
    dp(0xE0900001u, 5u, 3u, 0u); /* ADDS */
    CHECK(g_cpu->r[0] == 8u && (g_cpu->cpsr & F_NZCV) == 0u);
    dp(0xE0B00001u, 0xFFFFFFFFu, 1u, 0u); /* ADCS C=0: max+1=C */
    CHECK(g_cpu->r[0] == 0u && (g_cpu->cpsr & F_C) != 0u &&
          (g_cpu->cpsr & F_Z) != 0u && (g_cpu->cpsr & F_V) == 0u);
    dp(0xE0B00001u, 0x7FFFFFFFu, 1u, 0u); /* ADCS overflow */
    CHECK(g_cpu->r[0] == 0x80000000u && (g_cpu->cpsr & F_V) != 0u &&
          (g_cpu->cpsr & F_N) != 0u);
    dp(0xE0500001u, 5u, 3u, 0u); /* SUBS */
    CHECK(g_cpu->r[0] == 2u && (g_cpu->cpsr & F_C) != 0u &&
          (g_cpu->cpsr & F_NZCV) == F_C);
    dp(0xE0D00001u, 5u, 3u, 0u); /* SBCS C=0 => 1 */
    CHECK(g_cpu->r[0] == 1u && (g_cpu->cpsr & F_C) != 0u);
    dp(0xE0D00001u, 5u, 3u, F_C); /* SBCS C=1 => 2 */
    CHECK(g_cpu->r[0] == 2u);
    dp(0xE0700001u, 3u, 5u, 0u); /* RSBS: 5-3 */
    CHECK(g_cpu->r[0] == 2u && (g_cpu->cpsr & F_C) != 0u);
    dp(0xE0F00001u, 3u, 5u, F_C); /* RSCS: 5-3-0 */
    CHECK(g_cpu->r[0] == 2u);
}

static void case_arm_compare_ops(void)
{
    dp(0xE1100001u, 0xF0u, 0x0Fu, 0u); /* TST: 0 */
    CHECK((g_cpu->cpsr & F_Z) != 0u && g_cpu->r[0] == 0xF0u);
    dp(0xE1300001u, 0xF0u, 0xF0u, 0u); /* TEQ: 0 */
    CHECK((g_cpu->cpsr & F_Z) != 0u);
    dp(0xE1500001u, 5u, 5u, 0u); /* CMP equal: Z,C */
    CHECK((g_cpu->cpsr & (F_Z | F_C)) == (F_Z | F_C));
    dp(0xE1700001u, 0xFFFFFFFFu, 1u, 0u); /* CMN -> C */
    CHECK((g_cpu->cpsr & F_Z) != 0u && (g_cpu->cpsr & F_C) != 0u);
}

static void case_arm_shifts_immediate(void)
{
    dp(0xE1A00201u, 0u, 0x00000001u, 0u); /* MOV r0,r1,LSL #4 */
    CHECK(g_cpu->r[0] == 0x10u);
    dp(0xE1A00221u, 0u, 0x00000010u, 0u); /* LSR #4 */
    CHECK(g_cpu->r[0] == 1u);
    dp(0xE1A00021u, 0u, 0x80000000u, 0u); /* LSR #32 via #0 */
    CHECK(g_cpu->r[0] == 0u);
    dp(0xE1A00241u, 0u, 0x80000000u, 0u); /* ASR #4 */
    CHECK(g_cpu->r[0] == 0xF8000000u);
    dp(0xE1A00041u, 0u, 0x80000000u, 0u); /* ASR #32 */
    CHECK(g_cpu->r[0] == 0xFFFFFFFFu);
    dp(0xE1A00261u, 0u, 0x00000001u, 0u); /* ROR #4 */
    CHECK(g_cpu->r[0] == 0x10000000u);
    dp(0xE1A00061u, 0u, 0x00000001u, F_C); /* RRX with C=1 */
    CHECK(g_cpu->r[0] == 0x80000000u);
}

static void case_arm_shifts_register(void)
{
    dp(0xE1A00211u, 0u, 1u, 0u); /* MOV r0,r1,LSL r2? r2=0 */
    CHECK(g_cpu->r[0] == 1u);
    t_reset_cpu(1, 0, 0u);
    t_put32(0u, 0xE1A00211u); /* MOV r0,r1,LSL r2 */
    g_cpu->r[1] = 1u;
    g_cpu->r[2] = 4u;
    (void)t_step();
    CHECK(g_cpu->r[0] == 0x10u);
    dp(0xE1A00231u, 0u, 0x80000000u, 0u); /* LSR by r2=0 in dp helper */
    (void)dp;
}

static void case_arm_shift_regs_matrix(void)
{
    static const uint32_t insns[4] = {
        0xE1A00211u, 0xE1A00231u, 0xE1A00251u, 0xE1A00271u
    };
    uint32_t i;
    for (i = 0u; i < 4u; ++i) {
        t_reset_cpu(1, 0, 0u);
        t_put32(0u, insns[i]);
        g_cpu->r[1] = 0x80000001u;
        g_cpu->r[2] = 4u;
        (void)t_step();
    }
    CHECK(g_cpu->r[0] == 0x18000000u); /* ROR by 4 */
}

static void case_arm_rotate_immediate(void)
{
    dp(0xE3A00480u, 0u, 0u, 0u); /* MOV r0,#0x80000000 */
    CHECK(g_cpu->r[0] == 0x80000000u);
    dp(0xE3B00480u, 0u, 0u, F_C); /* MOVS sets C from rotated value */
    CHECK((g_cpu->cpsr & F_C) != 0u);
}

static void case_arm_conditions(void)
{
    t_reset_cpu(1, 0, 0u);
    t_put32(0u, 0x03A00001u); /* MOVEQ r0,#1 with Z=0 */
    t_put32(4u, 0x03A00002u); /* MOVEQ r0,#2 with Z=1 */
    g_cpu->cpsr &= ~NDS_PSR_Z;
    (void)t_step();
    CHECK(g_cpu->r[0] == 0u);
    g_cpu->cpsr |= NDS_PSR_Z;
    (void)t_step();
    CHECK(g_cpu->r[0] == 2u);
}

void run_arm_alu_tests(void)
{
    INSN_CASE(case_arm_logical_ops);
    INSN_CASE(case_arm_dp_arith_flags);
    INSN_CASE(case_arm_compare_ops);
    INSN_CASE(case_arm_shifts_immediate);
    INSN_CASE(case_arm_shifts_register);
    INSN_CASE(case_arm_shift_regs_matrix);
    INSN_CASE(case_arm_rotate_immediate);
    INSN_CASE(case_arm_conditions);
}
