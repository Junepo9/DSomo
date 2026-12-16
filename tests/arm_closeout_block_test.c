#include <stdint.h>

#include "test_util.h"

static void block_run(uint32_t insn)
{
    g_cpu->r[15] = 0u;
    t_put32(0u, insn);
    (void)t_step();
}

static void case_arm_block_modes_load(void)
{
    t_reset_cpu(1, 0, 0u);
    t_put32(0x02000100u, 0x11111111u);
    t_put32(0x02000104u, 0x22222222u);
    t_put32(0x02000108u, 0x33333333u);
    g_cpu->r[0] = 0x02000100u;
    block_run(0xE8B00006u); /* LDMIA r0!,{r1,r2} */
    CHECK(g_cpu->r[1] == 0x11111111u && g_cpu->r[0] == 0x02000108u);
    g_cpu->r[0] = 0x02000100u;
    g_cpu->r[15] = 0u;
    block_run(0xE9B00006u); /* LDMIB r0!,{r1,r2} */
    CHECK(g_cpu->r[1] == 0x22222222u && g_cpu->r[2] == 0x33333333u);
    CHECK(g_cpu->r[0] == 0x02000108u);
    g_cpu->r[0] = 0x02000108u;
    g_cpu->r[15] = 0u;
    block_run(0xE8300006u); /* LDMDA r0!,{r1,r2} */
    CHECK(g_cpu->r[1] == 0x22222222u && g_cpu->r[2] == 0x33333333u);
    CHECK(g_cpu->r[0] == 0x02000100u);
    g_cpu->r[0] = 0x02000108u;
    g_cpu->r[15] = 0u;
    block_run(0xE9300006u); /* LDMDB r0!,{r1,r2} */
    CHECK(g_cpu->r[1] == 0x11111111u && g_cpu->r[2] == 0x22222222u);
    CHECK(g_cpu->r[0] == 0x02000100u);
    g_cpu->r[0] = 0x02000100u;
    g_cpu->r[15] = 0u;
    block_run(0xE8900006u); /* LDMIA without writeback */
    CHECK(g_cpu->r[1] == 0x11111111u && g_cpu->r[0] == 0x02000100u);
    t_put32(0x02000100u, 0x44444444u);
    t_put32(0x02000104u, 0x55555555u);
    g_cpu->r[0] = 0x02000100u;
    g_cpu->r[15] = 0u;
    block_run(0xE8B00003u); /* LDMIA r0!,{r0,r1}: base in list */
    CHECK(g_cpu->r[0] == 0x44444444u && g_cpu->r[1] == 0x55555555u);
}

static void case_arm_block_modes_store(void)
{
    t_reset_cpu(1, 0, 0u);
    g_cpu->r[0] = 0x02000100u;
    g_cpu->r[1] = 0xA1A1A1A1u;
    g_cpu->r[2] = 0xB2B2B2B2u;
    block_run(0xE8A00006u); /* STMIA r0!,{r1,r2} */
    CHECK(t_get32(0x02000100u) == 0xA1A1A1A1u);
    CHECK(t_get32(0x02000104u) == 0xB2B2B2B2u);
    CHECK(g_cpu->r[0] == 0x02000108u);
    g_cpu->r[0] = 0x02000100u;
    g_cpu->r[15] = 0u;
    block_run(0xE9A00006u); /* STMIB r0!,{r1,r2} */
    CHECK(t_get32(0x02000104u) == 0xA1A1A1A1u);
    CHECK(t_get32(0x02000108u) == 0xB2B2B2B2u);
    CHECK(g_cpu->r[0] == 0x02000108u);
    g_cpu->r[0] = 0x02000108u;
    g_cpu->r[15] = 0u;
    block_run(0xE8200006u); /* STMDA r0!,{r1,r2} */
    CHECK(t_get32(0x02000104u) == 0xA1A1A1A1u);
    CHECK(t_get32(0x02000108u) == 0xB2B2B2B2u);
    CHECK(g_cpu->r[0] == 0x02000100u);
    g_cpu->r[0] = 0x02000108u;
    g_cpu->r[15] = 0u;
    block_run(0xE9200006u); /* STMDB r0!,{r1,r2} */
    CHECK(t_get32(0x02000100u) == 0xA1A1A1A1u);
    CHECK(t_get32(0x02000104u) == 0xB2B2B2B2u);
    CHECK(g_cpu->r[0] == 0x02000100u);
    g_cpu->r[0] = 0x02000110u;
    g_cpu->r[15] = 0u;
    block_run(0xE8800006u); /* STMIA without writeback */
    CHECK(t_get32(0x02000110u) == 0xA1A1A1A1u && g_cpu->r[0] == 0x02000110u);
    g_cpu->r[0] = 0x02000120u;
    g_cpu->r[15] = 0u;
    block_run(0xE8A00003u); /* STMIA r0!,{r0,r1}: store old base */
    CHECK(t_get32(0x02000120u) == 0x02000120u);
    CHECK(t_get32(0x02000124u) == 0xA1A1A1A1u);
    CHECK(g_cpu->r[0] == 0x02000128u);
}

static void case_arm_block_sbit_edges(void)
{
    t_reset_cpu(1, 0, 0u);
    g_cpu->cpsr = NDS_MODE_SVC | NDS_PSR_I | NDS_PSR_F;
    g_cpu->r[0] = 0x02000100u;
    g_cpu->r[1] = 0x11u;
    g_cpu->r[8] = 0x88u;
    g_cpu->r[13] = 0xAAu;
    g_cpu->r[14] = 0xBBu;
    nds_cpu_set_user_reg(g_cpu, 13u, 0xCCCCu);
    nds_cpu_set_user_reg(g_cpu, 14u, 0xDDDDu);
    block_run(0xE8C06102u); /* STMIA r0,{r1,r8,sp,lr}^ */
    CHECK(t_get32(0x02000100u) == 0x11u);
    CHECK(t_get32(0x02000104u) == 0x88u);
    CHECK(t_get32(0x02000108u) == 0xCCCCu);
    CHECK(t_get32(0x0200010Cu) == 0xDDDDu);
    CHECK(g_cpu->r[13] == 0xAAu && g_cpu->r[14] == 0xBBu);
    g_cpu->r[1] = 0u;
    g_cpu->r[13] = 0xAAu;
    g_cpu->r[14] = 0xBBu;
    g_cpu->r[15] = 0u;
    block_run(0xE8D06102u); /* LDMIA r0,{r1,r8,sp,lr}^ */
    CHECK(g_cpu->r[1] == 0x11u && g_cpu->r[8] == 0x88u);
    CHECK(g_cpu->r[13] == 0xAAu && g_cpu->r[14] == 0xBBu);
    CHECK(nds_cpu_user_reg(g_cpu, 13u) == 0xCCCCu);
    CHECK(nds_cpu_user_reg(g_cpu, 14u) == 0xDDDDu);
    g_cpu->spsr_bank[3] = NDS_MODE_USR | NDS_PSR_Z;
    t_put32(0x02000110u, 0x02000200u);
    g_cpu->r[0] = 0x02000110u;
    g_cpu->r[15] = 0u;
    block_run(0xE8D08000u); /* LDMIA r0,{pc}^ restores CPSR */
    CHECK(g_cpu->r[15] == 0x02000200u);
    CHECK((g_cpu->cpsr & NDS_PSR_MODE_MASK) == NDS_MODE_USR);
    CHECK((g_cpu->cpsr & NDS_PSR_Z) != 0u);
}

static void case_arm_block_sbit_writeback(void)
{
    t_reset_cpu(1, 0, 0u);
    g_cpu->cpsr = NDS_MODE_SVC | NDS_PSR_I | NDS_PSR_F;
    g_cpu->r[0] = 0x02000100u;
    g_cpu->r[1] = 0x11u;
    nds_cpu_set_user_reg(g_cpu, 13u, 0xCCCCu);
    nds_cpu_set_user_reg(g_cpu, 14u, 0xDDDDu);
    block_run(0xE8E06002u); /* STMIA r0!,{r1,sp,lr}^ (S=1,W=1; unpredictable) */
    CHECK(t_get32(0x02000100u) == 0x11u);
    CHECK(t_get32(0x02000104u) == 0xCCCCu);
    CHECK(t_get32(0x02000108u) == 0xDDDDu);
    CHECK(g_cpu->r[0] == 0x0200010Cu);
    g_cpu->r[1] = 0u;
    g_cpu->r[0] = 0x02000100u;
    g_cpu->r[15] = 0u;
    block_run(0xE8F06002u); /* LDMIA r0!,{r1,sp,lr}^ (S=1,W=1; unpredictable) */
    CHECK(g_cpu->r[1] == 0x11u && g_cpu->r[0] == 0x0200010Cu);
    CHECK(nds_cpu_user_reg(g_cpu, 13u) == 0xCCCCu);
    CHECK(nds_cpu_user_reg(g_cpu, 14u) == 0xDDDDu);
}

void run_arm_closeout_block_tests(void)
{
    INSN_CASE(case_arm_block_modes_load);
    INSN_CASE(case_arm_block_modes_store);
    INSN_CASE(case_arm_block_sbit_edges);
    INSN_CASE(case_arm_block_sbit_writeback);
}
