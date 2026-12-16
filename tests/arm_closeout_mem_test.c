#include <stdint.h>

#include "test_util.h"

static void run0(uint32_t insn)
{
    g_cpu->r[15] = 0u;
    t_put32(0u, insn);
    (void)t_step();
}

static void case_arm_extra_halfword_modes(void)
{
    t_reset_cpu(1, 0, 0u);
    g_cpu->r[0] = 0xABCD1234u;
    g_cpu->r[1] = 0x02000100u;
    g_cpu->r[2] = 2u;
    run0(0xE18100B2u); /* STRH r0,[r1,r2] */
    CHECK(nds_bus_read16(g_nds, 1, 0x02000102u) == 0x1234u);
    g_cpu->r[2] = 0u;
    g_cpu->r[3] = 2u;
    g_cpu->r[15] = 0u;
    run0(0xE19120B3u); /* LDRH r2,[r1,r3] */
    CHECK(g_cpu->r[2] == 0x1234u);
    nds_bus_write8(g_nds, 1, 0x02000100u, 0x80u);
    g_cpu->r[1] = 0x02000100u;
    g_cpu->r[15] = 0u;
    run0(0xE0D120D1u); /* LDRSB r2,[r1],#1 */
    CHECK(g_cpu->r[2] == 0xFFFFFF80u && g_cpu->r[1] == 0x02000101u);
    nds_bus_write16(g_nds, 1, 0x02000100u, 0x8001u);
    g_cpu->r[1] = 0x02000100u;
    g_cpu->r[2] = 0u;
    g_cpu->r[3] = 2u;
    g_cpu->r[15] = 0u;
    run0(0xE01120F3u); /* LDRSH r2,[r1],-r3 */
    CHECK(g_cpu->r[2] == 0xFFFF8001u && g_cpu->r[1] == 0x020000FEu);
    nds_bus_write16(g_nds, 1, 0x02000102u, 0x8001u);
    g_cpu->r[1] = 0x02000100u;
    g_cpu->r[2] = 0u;
    g_cpu->r[15] = 0u;
    run0(0xE1F120B2u); /* LDRH r2,[r1,#2]! */
    CHECK(g_cpu->r[2] == 0x8001u && g_cpu->r[1] == 0x02000102u);
    nds_bus_write8(g_nds, 1, 0x02000104u, 0xFFu);
    g_cpu->r[1] = 0x02000100u;
    g_cpu->r[2] = 0u;
    g_cpu->r[3] = 4u;
    g_cpu->r[15] = 0u;
    run0(0xE1B120D3u); /* LDRSB r2,[r1,r3]! */
    CHECK(g_cpu->r[2] == 0xFFFFFFFFu && g_cpu->r[1] == 0x02000104u);
    g_cpu->r[0] = 0x0000BEEFu;
    g_cpu->r[1] = 0x02000100u;
    g_cpu->r[15] = 0u;
    run0(0xE04100B2u); /* STRH r0,[r1],#-2 */
    CHECK(nds_bus_read16(g_nds, 1, 0x02000100u) == 0xBEEFu);
    CHECK(g_cpu->r[1] == 0x020000FEu);
}

static void case_arm_extra_doubleword_modes(void)
{
    t_reset_cpu(1, 0, 0u);
    g_cpu->r[1] = 0x02000100u;
    g_cpu->r[2] = 0x11112222u;
    g_cpu->r[3] = 0x33334444u;
    run0(0xE1C121F0u); /* STRD r2,[r1,#16] */
    CHECK(t_get32(0x02000110u) == 0x11112222u);
    CHECK(t_get32(0x02000114u) == 0x33334444u);
    g_cpu->r[2] = 0u;
    g_cpu->r[3] = 0u;
    g_cpu->r[1] = 0x02000110u;
    g_cpu->r[15] = 0u;
    run0(0xE04120D8u); /* LDRD r2,[r1],#-8 */
    CHECK(g_cpu->r[2] == 0x11112222u && g_cpu->r[3] == 0x33334444u);
    CHECK(g_cpu->r[1] == 0x02000108u);
    g_cpu->r[2] = 0xAAAABBBBu;
    g_cpu->r[3] = 0xCCCCDDDDu;
    g_cpu->r[1] = 0x02000110u;
    g_cpu->r[15] = 0u;
    run0(0xE16120F8u); /* STRD r2,[r1,#-8]! */
    CHECK(t_get32(0x02000108u) == 0xAAAABBBBu);
    CHECK(t_get32(0x0200010Cu) == 0xCCCCDDDDu);
    CHECK(g_cpu->r[1] == 0x02000108u);
    g_cpu->r[2] = 0u;
    g_cpu->r[3] = 0u;
    g_cpu->r[1] = 0x02000110u;
    g_cpu->r[3] = 8u;
    g_cpu->r[15] = 0u;
    run0(0xE12120D3u); /* LDRD r2,[r1,-r3]! */
    CHECK(g_cpu->r[2] == 0xAAAABBBBu && g_cpu->r[3] == 0xCCCCDDDDu);
    CHECK(g_cpu->r[1] == 0x02000108u);
}

static void case_arm_single_modes_edges(void)
{
    t_reset_cpu(1, 0, 0u);
    t_put32(0x02000100u, 0x12345678u);
    g_cpu->r[1] = 0x02000100u;
    run0(0xE4912004u); /* LDR r2,[r1],#4 */
    CHECK(g_cpu->r[2] == 0x12345678u && g_cpu->r[1] == 0x02000104u);
    g_cpu->r[0] = 0xA5A5A5A5u;
    g_cpu->r[15] = 0u;
    run0(0xE5210004u); /* STR r0,[r1,#-4]! */
    CHECK(t_get32(0x02000100u) == 0xA5A5A5A5u);
    CHECK(g_cpu->r[1] == 0x02000100u);
    nds_bus_write8(g_nds, 1, 0x020000FEu, 0x7Fu);
    g_cpu->r[1] = 0x02000100u;
    g_cpu->r[2] = 0u;
    g_cpu->r[3] = 4u;
    g_cpu->r[15] = 0u;
    run0(0xE75120A3u); /* LDRB r2,[r1,-r3,LSR #1] */
    CHECK(g_cpu->r[2] == 0x7Fu);
    g_cpu->r[0] = 0x5Au;
    g_cpu->r[1] = 0x02000100u;
    g_cpu->r[3] = 0x100u;
    g_cpu->r[15] = 0u;
    run0(0xE7C10463u); /* STRB r0,[r1,r3,ROR #8] */
    CHECK(nds_bus_read8(g_nds, 1, 0x02000101u) == 0x5Au);
    t_put32(0x02000104u, 0xCAFEBABEu);
    g_cpu->r[2] = 0u;
    g_cpu->r[1] = 0x02000100u;
    g_cpu->r[15] = 0u;
    run0(0xE5B12004u); /* LDR r2,[r1,#4]! */
    CHECK(g_cpu->r[2] == 0xCAFEBABEu && g_cpu->r[1] == 0x02000104u);
    g_cpu->r[0] = 0x0BADF00Du;
    g_cpu->r[15] = 0u;
    run0(0xE4010004u); /* STR r0,[r1],#-4 */
    CHECK(t_get32(0x02000104u) == 0x0BADF00Du);
    CHECK(g_cpu->r[1] == 0x02000100u);
}

void run_arm_closeout_mem_tests(void)
{
    INSN_CASE(case_arm_extra_halfword_modes);
    INSN_CASE(case_arm_extra_doubleword_modes);
    INSN_CASE(case_arm_single_modes_edges);
}
