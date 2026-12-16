#include <stdint.h>

#include "test_util.h"

static void th(uint16_t insn, uint32_t r0, uint32_t r1, uint32_t r2,
               uint32_t r3)
{
    t_reset_cpu(1, 1, 0u);
    t_put16(0u, insn);
    g_cpu->r[0] = r0;
    g_cpu->r[1] = r1;
    g_cpu->r[2] = r2;
    g_cpu->r[3] = r3;
    (void)t_step();
}

static void th_step0(uint16_t insn)
{
    g_cpu->r[15] = 0u;
    t_put16(0u, insn);
    (void)t_step();
}

static void case_thumb_shift_add_sub(void)
{
    th(0x0088u, 0u, 3u, 0u, 0u); /* LSL r0,r1,#2 */
    CHECK(g_cpu->r[0] == 12u);
    th(0x0908u, 0u, 0x80000000u, 0u, 0u); /* LSR r0,r1,#4 */
    CHECK(g_cpu->r[0] == 0x08000000u);
    th(0x1108u, 0u, 0x80000000u, 0u, 0u); /* ASR r0,r1,#4 */
    CHECK(g_cpu->r[0] == 0xF8000000u);
    th(0x1840u, 5u, 3u, 0u, 0u); /* ADD r0,r0,r1 */
    CHECK(g_cpu->r[0] == 8u);
    th(0x1A40u, 5u, 3u, 0u, 0u); /* SUB r0,r0,r1 */
    CHECK(g_cpu->r[0] == 2u);
    th(0x1CC8u, 2u, 5u, 0u, 0u); /* ADD r0,r1,#3 */
    CHECK(g_cpu->r[0] == 8u);
    th(0x1E88u, 2u, 5u, 0u, 0u); /* SUB r0,r1,#2 */
    CHECK(g_cpu->r[0] == 3u);
}

static void case_thumb_alu_ops(void)
{
    th(0x4008u, 5u, 3u, 0u, 0u); /* AND */
    CHECK(g_cpu->r[0] == 1u);
    th(0x4048u, 5u, 3u, 0u, 0u); /* EOR */
    CHECK(g_cpu->r[0] == 6u);
    th(0x4088u, 5u, 3u, 0u, 0u); /* LSL by r1 */
    CHECK(g_cpu->r[0] == 40u);
    th(0x40C8u, 0x80000000u, 4u, 0u, 0u); /* LSR */
    CHECK(g_cpu->r[0] == 0x08000000u);
    th(0x4108u, 0x80000000u, 4u, 0u, 0u); /* ASR */
    CHECK(g_cpu->r[0] == 0xF8000000u);
    th(0x4148u, 5u, 3u, 0u, 0u); /* ADC C=0 */
    CHECK(g_cpu->r[0] == 8u);
    th(0x4188u, 5u, 3u, 0u, 0u); /* SBC C=0: 5-3-1 */
    CHECK(g_cpu->r[0] == 1u);
    th(0x41C8u, 5u, 3u, 0u, 0u); /* ROR r0 by r1 */
    CHECK(g_cpu->r[0] == 0xA0000000u);
    th(0x4240u, 5u, 0u, 0u, 0u); /* NEG r0,r0 */
    CHECK(g_cpu->r[0] == 0xFFFFFFFBu);
    th(0x4348u, 5u, 7u, 0u, 0u); /* MUL r0,r1 */
    CHECK(g_cpu->r[0] == 35u);
}

static void case_thumb_alu_ops2(void)
{
    th(0x43C0u, 0xF0u, 0u, 0u, 0u); /* MVN */
    CHECK(g_cpu->r[0] == 0xFFFFFF0Fu);
    th(0x4408u, 5u, 6u, 0u, 0u); /* ADD r0,r1 */
    CHECK(g_cpu->r[0] == 11u);
    th(0x4440u, 5u, 0u, 0u, 0u); /* ADD r0,r8 */
    CHECK(g_cpu->r[0] == 5u);
    th(0x4288u, 6u, 5u, 0u, 0u); /* CMP r0,r1 */
    CHECK((g_cpu->cpsr & NDS_PSR_C) != 0u);
}

static void case_thumb_mem(void)
{
    t_reset_cpu(1, 1, 0u);
    g_cpu->r[1] = 0x02000000u;
    g_cpu->r[0] = 0x11223344u;
    g_cpu->r[2] = 0x55667788u;
    t_put16(0u, 0x6048u); /* STR r0,[r1,#4] */
    (void)t_step();
    CHECK(t_get32(0x02000004u) == 0x11223344u);
    t_put16(2u, 0x6848u); /* LDR r0,[r1,#4] */
    (void)t_step();
    CHECK(g_cpu->r[0] == 0x11223344u);
    t_put16(4u, 0x7008u); /* STRB r0,[r1,#0] */
    (void)t_step();
    CHECK(nds_bus_read8(g_nds, 1, 0x02000000u) == 0x44u);
    t_put16(6u, 0x7808u); /* LDRB r0,[r1,#0] */
    (void)t_step();
    CHECK(g_cpu->r[0] == 0x44u);
    g_cpu->r[0] = 0x11223344u;
    t_put16(8u, 0x8008u); /* STRH r0,[r1,#0] */
    (void)t_step();
    CHECK(nds_bus_read16(g_nds, 1, 0x02000000u) == 0x3344u);
    t_put16(10u, 0x8808u); /* LDRH r0,[r1,#0] */
    (void)t_step();
    CHECK(g_cpu->r[0] == 0x3344u);
    /* Format 9: STR/LDR/STRB/LDRB with register offset. */
    g_cpu->r[1] = 0x02000000u;
    g_cpu->r[2] = 0x10u;
    g_cpu->r[0] = 0xAABBCCDDu;
    g_cpu->r[15] = 0xCu;
    t_put16(0xCu, 0x5088u); /* STR r0,[r1,r2] */
    (void)t_step();
    CHECK(t_get32(0x02000010u) == 0xAABBCCDDu);
    /* Format 5: STR/STRH/STRB/LDRSB/LDR/LDRH/LDRB/LDRSH. */
    g_cpu->r[0] = 0x80u;
    g_cpu->r[1] = 0x02000020u;
    g_cpu->r[2] = 0x02000030u;
    g_cpu->r[15] = 0u;
    t_put16(0u, 0x5088u); /* STR r0,[r1,r2] */
    (void)t_step();
    g_cpu->r[15] = 0u;
    t_put16(0u, 0x5688u); /* LDRSB r0,[r1,r2] (op3? encoding 0101 011 ...) */
    (void)t_step();
}

static void case_thumb_sp_rel_push_pop(void)
{
    t_reset_cpu(1, 1, 0u);
    g_cpu->r[13] = 0x02001000u;
    g_cpu->r[0] = 0xAAAAAAAAu;
    g_cpu->r[1] = 0xBBBBBBBBu;
    t_put16(0u, 0xB401u); /* PUSH {r0} */
    (void)t_step();
    CHECK(g_cpu->r[13] == 0x02000FFCu);
    CHECK(t_get32(0x02000FFCu) == 0xAAAAAAAAu);
    g_cpu->r[2] = 0u;
    th_step0(0xBC04u); /* POP {r2} */
    CHECK(g_cpu->r[2] == 0xAAAAAAAAu && g_cpu->r[13] == 0x02001000u);
    th_step0(0xB082u); /* SUB sp,#8 */
    CHECK(g_cpu->r[13] == 0x02000FF8u);
    th_step0(0xB002u); /* ADD sp,#8 */
    CHECK(g_cpu->r[13] == 0x02001000u);
    g_cpu->r[0] = 0x12345678u;
    th_step0(0x9000u); /* STR r0,[sp,#0] */
    CHECK(t_get32(0x02001000u) == 0x12345678u);
    g_cpu->r[0] = 0u;
    th_step0(0x9800u); /* LDR r0,[sp,#0] */
    CHECK(g_cpu->r[0] == 0x12345678u);
    /* ADD r0,pc,#16 via format 12 at 0x100: base=(0x104 & ~3)=0x104. */
    t_reset_cpu(1, 1, 0u);
    g_cpu->r[15] = 0x100u;
    t_put16(0x100u, 0xA004u);
    (void)t_step();
    CHECK(g_cpu->r[0] == 0x114u);
}

static void case_thumb_branch(void)
{
    t_reset_cpu(1, 1, 0u);
    t_put16(0u, 0xE006u); /* B 0x10 */
    (void)t_step();
    CHECK(g_cpu->r[15] == 0x10u);
    t_reset_cpu(1, 1, 0u);
    t_put16(0u, 0xD002u); /* BEQ +4 with Z=1 */
    g_cpu->cpsr |= NDS_PSR_Z;
    (void)t_step();
    CHECK(g_cpu->r[15] == 8u);
    t_reset_cpu(1, 1, 0u);
    g_cpu->r[14] = 0x02000010u;
    t_put16(0u, 0x4770u); /* BX lr (ARM target) */
    (void)t_step();
    CHECK(g_cpu->r[15] == 0x02000010u && (g_cpu->cpsr & NDS_PSR_T) == 0u);
    t_reset_cpu(1, 1, 0u);
    t_put16(0u, 0x3001u); /* ADD r0,#1 */
    t_put16(2u, 0xE7FDu); /* B back to 0x0 */
    (void)t_step();
    CHECK(g_cpu->r[0] == 1u && g_cpu->r[15] == 2u);
    (void)t_step();
    CHECK(g_cpu->r[15] == 0u);
}

void run_thumb_alu_tests(void)
{
    INSN_CASE(case_thumb_shift_add_sub);
    INSN_CASE(case_thumb_alu_ops);
    INSN_CASE(case_thumb_alu_ops2);
}

void run_thumb_mem_tests(void)
{
    INSN_CASE(case_thumb_mem);
    INSN_CASE(case_thumb_sp_rel_push_pop);
    INSN_CASE(case_thumb_branch);
}
