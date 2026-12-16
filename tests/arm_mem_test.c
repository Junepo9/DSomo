#include <stdint.h>

#include "test_util.h"

static void mem_setup(void)
{
    t_reset_cpu(1, 0, 0u);
    g_cpu->r[1] = 0x02000000u;
    g_cpu->r[0] = 0x11223344u;
    g_cpu->r[2] = 0u;
    g_cpu->r[3] = 0u;
}

static void put_insn(uint32_t insn)
{
    g_cpu->r[15] = 0u;
    t_put32(0u, insn);
    (void)t_step();
}

static void case_arm_single_transfer(void)
{
    mem_setup();
    put_insn(0xE5810004u); /* STR r0,[r1,#4] */
    CHECK(t_get32(0x02000004u) == 0x11223344u);
    put_insn(0xE5912004u); /* LDR r2,[r1,#4] */
    CHECK(g_cpu->r[2] == 0x11223344u);
    put_insn(0xE5C10009u); /* STRB r0,[r1,#9] */
    CHECK(nds_bus_read8(g_nds, 1, 0x02000009u) == 0x44u);
    put_insn(0xE5D12009u); /* LDRB r2,[r1,#9] */
    CHECK(g_cpu->r[2] == 0x44u);
}

static void case_arm_pre_post_writeback(void)
{
    mem_setup();
    put_insn(0xE4810004u); /* STR r0,[r1],#4 */
    CHECK(g_cpu->r[1] == 0x02000004u && t_get32(0x02000000u) == 0x11223344u);
    put_insn(0xE5B12004u); /* LDR r2,[r1,#4]! */
    CHECK(g_cpu->r[1] == 0x02000008u && g_cpu->r[2] == 0u);
    g_cpu->r[1] = 0x02000004u;
    put_insn(0xE5112004u); /* LDR r2,[r1,#-4] */
    CHECK(g_cpu->r[2] == 0x11223344u);
}

static void case_arm_register_offset_and_rotate(void)
{
    mem_setup();
    t_put32(0x02000000u, 0x11223344u);
    g_cpu->r[3] = 4u;
    t_put32(0x02000010u, 0xAABBCCDDu);
    put_insn(0xE7912103u); /* LDR r2,[r1,r3,LSL #2] */
    CHECK(g_cpu->r[2] == 0xAABBCCDDu);
    g_cpu->r[3] = 1u;
    put_insn(0xE7912003u); /* LDR r2,[r1,r3] unaligned */
    CHECK(g_cpu->r[2] == 0x44112233u);
}

static void case_arm_halfword_signed(void)
{
    mem_setup();
    g_cpu->r[0] = 0xABCD1234u;
    put_insn(0xE1C100B2u); /* STRH r0,[r1,#2] */
    CHECK(nds_bus_read16(g_nds, 1, 0x02000002u) == 0x1234u);
    g_cpu->r[2] = 0xFFFFFFFFu;
    put_insn(0xE1D120B2u); /* LDRH r2,[r1,#2] */
    CHECK(g_cpu->r[2] == 0x1234u);
    nds_bus_write8(g_nds, 1, 0x02000008u, 0x80u);
    put_insn(0xE1D120D8u); /* LDRSB r2,[r1,#8] */
    CHECK(g_cpu->r[2] == 0xFFFFFF80u);
    nds_bus_write16(g_nds, 1, 0x0200000Au, 0x8001u);
    put_insn(0xE1D120FAu); /* LDRSH r2,[r1,#10] */
    CHECK(g_cpu->r[2] == 0xFFFF8001u);
}

static void case_arm_doubleword(void)
{
    t_reset_cpu(1, 0, 0u);
    g_cpu->r[1] = 0x02000000u;
    g_cpu->r[2] = 0xCAFEBABEu;
    g_cpu->r[3] = 0xDEADBEEFu;
    t_put32(0u, 0xE1C120F0u); /* STRD r2,[r1] */
    (void)t_step();
    CHECK(t_get32(0x02000000u) == 0xCAFEBABEu);
    CHECK(t_get32(0x02000004u) == 0xDEADBEEFu);
    g_cpu->r[2] = 0u;
    g_cpu->r[3] = 0u;
    g_cpu->r[15] = 0u;
    t_put32(0u, 0xE1C120D0u); /* LDRD r2,[r1] */
    (void)t_step();
    CHECK(g_cpu->r[2] == 0xCAFEBABEu && g_cpu->r[3] == 0xDEADBEEFu);
}

static void case_arm_swap(void)
{
    mem_setup();
    t_put32(0x02000000u, 0x01020304u);
    g_cpu->r[1] = 0x55667788u;
    g_cpu->r[2] = 0x02000000u;
    put_insn(0xE1020091u); /* SWP r0,r1,[r2] */
    CHECK(g_cpu->r[0] == 0x01020304u && t_get32(0x02000000u) == 0x55667788u);
    g_cpu->r[1] = 0xAAu;
    put_insn(0xE1420091u); /* SWPB r0,r1,[r2] */
    CHECK(g_cpu->r[0] == 0x88u && nds_bus_read8(g_nds, 1, 0x02000000u) == 0xAAu);
}

static void case_arm_block(void)
{
    mem_setup();
    g_cpu->r[0] = 0x02000000u;
    g_cpu->r[1] = 0x11111111u;
    g_cpu->r[2] = 0x22222222u;
    g_cpu->r[3] = 0x33333333u;
    put_insn(0xE8A0000Eu); /* STMIA r0!,{r1-r3} */
    CHECK(g_cpu->r[0] == 0x0200000Cu && t_get32(0x02000004u) == 0x22222222u);
    g_cpu->r[0] = 0x02000000u;
    g_cpu->r[2] = 0u;
    g_cpu->r[3] = 0u;
    g_cpu->r[4] = 0u;
    put_insn(0xE8B0001Cu); /* LDMIA r0!,{r2-r4} */
    CHECK(g_cpu->r[2] == 0x11111111u && g_cpu->r[4] == 0x33333333u);
    CHECK(g_cpu->r[0] == 0x0200000Cu);
}

static void case_arm_block_stack(void)
{
    mem_setup();
    g_cpu->r[13] = 0x02000100u;
    g_cpu->r[0] = 0xA5A5A5A5u;
    g_cpu->r[1] = 0x5A5A5A5Au;
    put_insn(0xE92D0003u); /* STMDB sp!,{r0,r1} */
    CHECK(g_cpu->r[13] == 0x020000F8u);
    CHECK(t_get32(0x020000F8u) == 0xA5A5A5A5u);
    g_cpu->r[2] = 0u;
    g_cpu->r[3] = 0u;
    put_insn(0xE8BD000Cu); /* LDMIA sp!,{r2,r3} */
    CHECK(g_cpu->r[2] == 0xA5A5A5A5u && g_cpu->r[3] == 0x5A5A5A5Au);
    CHECK(g_cpu->r[13] == 0x02000100u);
}

static void case_arm_load_pc(void)
{
    t_reset_cpu(1, 0, 0u);
    g_cpu->r[1] = 0x02000040u;
    t_put32(0x02000040u, 0x02000101u);
    t_put32(0u, 0xE591F000u); /* LDR pc,[r1] */
    (void)t_step();
    CHECK(g_cpu->r[15] == 0x02000100u);
    CHECK((g_cpu->cpsr & NDS_PSR_T) != 0u);
    t_reset_cpu(0, 0, 0u);
    g_cpu->r[1] = 0x02000040u;
    t_put32(0x02000040u, 0x02000101u);
    t_put32(0u, 0xE591F000u);
    (void)t_step();
    CHECK(g_cpu->r[15] == 0x02000100u);
    CHECK((g_cpu->cpsr & NDS_PSR_T) == 0u);
}

void run_arm_mem_tests(void)
{
    INSN_CASE(case_arm_single_transfer);
    INSN_CASE(case_arm_pre_post_writeback);
    INSN_CASE(case_arm_register_offset_and_rotate);
    INSN_CASE(case_arm_halfword_signed);
    INSN_CASE(case_arm_doubleword);
    INSN_CASE(case_arm_swap);
    INSN_CASE(case_arm_block);
    INSN_CASE(case_arm_block_stack);
    INSN_CASE(case_arm_load_pc);
}
