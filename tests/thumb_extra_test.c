#include <stdint.h>

#include "test_util.h"

static void tx(uint16_t insn, uint32_t r0, uint32_t r1, uint32_t r2)
{
    t_reset_cpu(1, 1, 0u);
    t_put16(0u, insn);
    g_cpu->r[0] = r0;
    g_cpu->r[1] = r1;
    g_cpu->r[2] = r2;
    (void)t_step();
}

static void case_thumb_alu_compare_logic(void)
{
    tx(0x4208u, 0xF0u, 0x0Fu, 0u); /* TST r0,r1: zero result */
    CHECK((g_cpu->cpsr & NDS_PSR_Z) != 0u && g_cpu->r[0] == 0xF0u);
    tx(0x4288u, 5u, 5u, 0u); /* CMP r0,r1 */
    CHECK((g_cpu->cpsr & (NDS_PSR_Z | NDS_PSR_C)) ==
          (NDS_PSR_Z | NDS_PSR_C));
    tx(0x42C8u, 0xFFFFFFFFu, 1u, 0u); /* CMN r0,r1 */
    CHECK((g_cpu->cpsr & (NDS_PSR_Z | NDS_PSR_C)) ==
          (NDS_PSR_Z | NDS_PSR_C));
    tx(0x4308u, 0xF0u, 0x0Fu, 0u); /* ORR */
    CHECK(g_cpu->r[0] == 0xFFu);
    tx(0x4388u, 0xFFu, 0x0Fu, 0u); /* BIC */
    CHECK(g_cpu->r[0] == 0xF0u);
}

static void case_thumb_mem_reg_modes(void)
{
    t_reset_cpu(1, 1, 0u);
    g_cpu->r[1] = 0x02000000u;
    g_cpu->r[2] = 0x10u;
    g_cpu->r[0] = 0x80u;
    g_cpu->r[15] = 0u;
    t_put16(0u, 0x5288u); /* STRH r0,[r1,r2] */
    (void)t_step();
    CHECK(nds_bus_read16(g_nds, 1, 0x02000010u) == 0x80u);
    g_cpu->r[15] = 0u;
    t_put16(0u, 0x5A88u); /* LDRH r0,[r1,r2] */
    (void)t_step();
    CHECK(g_cpu->r[0] == 0x80u);
    g_cpu->r[15] = 0u;
    t_put16(0u, 0x5688u); /* LDRSB r0,[r1,r2] */
    (void)t_step();
    CHECK(g_cpu->r[0] == 0xFFFFFF80u);
    nds_bus_write16(g_nds, 1, 0x02000010u, 0x8001u);
    g_cpu->r[15] = 0u;
    t_put16(0u, 0x5E88u); /* LDRSH r0,[r1,r2] */
    (void)t_step();
    CHECK(g_cpu->r[0] == 0xFFFF8001u);
    g_cpu->r[0] = 0x55u;
    g_cpu->r[2] = 0x20u;
    g_cpu->r[15] = 0u;
    t_put16(0u, 0x5488u); /* STRB r0,[r1,r2] */
    (void)t_step();
    CHECK(nds_bus_read8(g_nds, 1, 0x02000020u) == 0x55u);
    g_cpu->r[0] = 0u;
    g_cpu->r[15] = 0u;
    t_put16(0u, 0x5C88u); /* LDRB r0,[r1,r2] */
    (void)t_step();
    CHECK(g_cpu->r[0] == 0x55u);
    g_cpu->r[0] = 0xDEADBEEFu;
    g_cpu->r[2] = 0x30u;
    g_cpu->r[15] = 0u;
    t_put16(0u, 0x5088u); /* STR r0,[r1,r2] */
    (void)t_step();
    CHECK(t_get32(0x02000030u) == 0xDEADBEEFu);
    g_cpu->r[0] = 0u;
    g_cpu->r[15] = 0u;
    t_put16(0u, 0x5888u); /* LDR r0,[r1,r2] */
    (void)t_step();
    CHECK(g_cpu->r[0] == 0xDEADBEEFu);
}

static void case_thumb_imm_mem_and_literal(void)
{
    t_reset_cpu(1, 1, 0u);
    g_cpu->r[1] = 0x02000000u;
    g_cpu->r[0] = 0x89ABCDEFu;
    t_put16(0u, 0x8048u); /* STRH r0,[r1,#2] */
    g_cpu->r[15] = 0u;
    (void)t_step();
    CHECK(nds_bus_read16(g_nds, 1, 0x02000002u) == 0xCDEFu);
    g_cpu->r[0] = 0u;
    t_put16(2u, 0x8848u); /* LDRH r0,[r1,#2] */
    (void)t_step();
    CHECK(g_cpu->r[0] == 0xCDEFu);
    t_reset_cpu(1, 1, 0u);
    g_cpu->r[13] = 0x02000200u;
    g_cpu->r[0] = 0x12345678u;
    g_cpu->r[15] = 0u;
    t_put16(0u, 0x9004u); /* STR r0,[sp,#16] */
    (void)t_step();
    CHECK(t_get32(0x02000210u) == 0x12345678u);
    g_cpu->r[15] = 0u;
    t_put16(0u, 0x9804u); /* LDR r0,[sp,#16] */
    (void)t_step();
    CHECK(g_cpu->r[0] == 0x12345678u);
    t_reset_cpu(1, 1, 0u);
    g_cpu->r[15] = 0x100u;
    t_put16(0x100u, 0xA804u); /* ADD r0,sp,#16 */
    g_cpu->r[13] = 0x02000300u;
    (void)t_step();
    CHECK(g_cpu->r[0] == 0x02000310u);
    t_reset_cpu(1, 1, 0u);
    g_cpu->r[15] = 0x100u;
    t_put32(0x114u, 0xCAFEBABEu);
    t_put16(0x100u, 0x4804u); /* LDR r0,[pc,#16] */
    (void)t_step();
    CHECK(g_cpu->r[0] == 0xCAFEBABEu);
}

static void case_thumb_block_and_push_pop(void)
{
    t_reset_cpu(1, 1, 0u);
    g_cpu->r[0] = 0x02000000u;
    g_cpu->r[1] = 0x11111111u;
    g_cpu->r[2] = 0x22222222u;
    g_cpu->r[15] = 0u;
    t_put16(0u, 0xC006u); /* STMIA r0!,{r1,r2} */
    (void)t_step();
    CHECK(g_cpu->r[0] == 0x02000008u);
    CHECK(t_get32(0x02000000u) == 0x11111111u);
    t_reset_cpu(1, 1, 0u);
    g_cpu->r[0] = 0x02000000u;
    t_put32(0x02000000u, 0xAAAA5555u);
    t_put16(0u, 0xC802u); /* LDMIA r0!,{r1} */
    (void)t_step();
    CHECK(g_cpu->r[1] == 0xAAAA5555u && g_cpu->r[0] == 0x02000004u);
    t_reset_cpu(1, 1, 0u);
    g_cpu->r[13] = 0x02000100u;
    g_cpu->r[14] = 0x02000404u;
    t_put16(0u, 0xB500u); /* PUSH {lr} */
    (void)t_step();
    CHECK(g_cpu->r[13] == 0x020000FCu);
    CHECK(t_get32(0x020000FCu) == 0x02000404u);
    g_cpu->r[14] = 0u;
    g_cpu->r[15] = 0u;
    t_put16(0u, 0xBD00u); /* POP {pc} */
    (void)t_step();
    CHECK(g_cpu->r[15] == 0x02000404u);
    CHECK((g_cpu->cpsr & NDS_PSR_T) == 0u);
    CHECK(g_cpu->r[13] == 0x02000100u);
}

static void case_thumb_swi_bl_blx(void)
{
    t_reset_cpu(1, 1, 0u);
    t_put16(0u, 0xDF05u); /* SWI 5 */
    (void)t_step();
    CHECK(g_cpu->r[15] == 8u && g_cpu->r[14] == 2u);
    CHECK((g_cpu->cpsr & NDS_PSR_MODE_MASK) == NDS_MODE_SVC);
    t_reset_cpu(1, 1, 0u);
    t_put16(0u, 0xF000u); /* BL first half */
    t_put16(2u, 0xF806u); /* BL second half -> 0x10 */
    (void)t_step();
    (void)t_step();
    CHECK(g_cpu->r[15] == 0x10u && g_cpu->r[14] == 5u &&
          (g_cpu->cpsr & NDS_PSR_T) != 0u);
    t_reset_cpu(1, 1, 0u);
    t_put16(0u, 0xF000u);
    t_put16(2u, 0xE800u); /* BLX second half (ARMv5T) -> 0x4, ARM */
    (void)t_step();
    (void)t_step();
    CHECK(g_cpu->r[15] == 4u && g_cpu->r[14] == 5u &&
          (g_cpu->cpsr & NDS_PSR_T) == 0u);
    t_reset_cpu(0, 1, 0u);
    t_put16(0u, 0xF000u);
    t_put16(2u, 0xE800u); /* ARM7: BLX half is undefined */
    (void)t_step();
    (void)t_step();
    CHECK((g_cpu->cpsr & NDS_PSR_MODE_MASK) == NDS_MODE_UND);
    t_reset_cpu(1, 1, 0u);
    g_cpu->r[1] = 0x02000100u;
    t_put16(0u, 0x4708u); /* BX r1 */
    (void)t_step();
    CHECK(g_cpu->r[15] == 0x02000100u && (g_cpu->cpsr & NDS_PSR_T) == 0u);
    t_reset_cpu(1, 1, 0u);
    t_put16(0u, 0x4709u); /* BX with non-zero low bits -> undefined */
    (void)t_step();
    CHECK((g_cpu->cpsr & NDS_PSR_MODE_MASK) == NDS_MODE_UND);
    t_reset_cpu(1, 1, 0u);
    g_cpu->r[8] = 0x1234u;
    t_put16(0u, 0x4640u); /* MOV r0,r8 */
    (void)t_step();
    CHECK(g_cpu->r[0] == 0x1234u);
}

void run_thumb_extra_tests(void)
{
    INSN_CASE(case_thumb_alu_compare_logic);
    INSN_CASE(case_thumb_mem_reg_modes);
    INSN_CASE(case_thumb_imm_mem_and_literal);
    INSN_CASE(case_thumb_block_and_push_pop);
    INSN_CASE(case_thumb_swi_bl_blx);
}
