#include <stdint.h>

#include "test_util.h"

static void thumb_run(uint16_t insn)
{
    g_cpu->r[15] = 0u;
    t_put16(0u, insn);
    (void)t_step();
}

static void case_thumb_interworking_edges(void)
{
    t_reset_cpu(1, 1, 0u);
    g_cpu->r[1] = 0x02000100u;
    thumb_run(0x4788u); /* BLX r1 -> ARM target */
    CHECK(g_cpu->r[15] == 0x02000100u);
    CHECK(g_cpu->r[14] == 3u);
    CHECK((g_cpu->cpsr & NDS_PSR_T) == 0u);
    t_reset_cpu(1, 1, 0u);
    g_cpu->r[1] = 0x02000101u;
    thumb_run(0x4708u); /* BX r1 -> Thumb target (bit0=1) */
    CHECK(g_cpu->r[15] == 0x02000100u);
    CHECK((g_cpu->cpsr & NDS_PSR_T) != 0u);
    t_reset_cpu(1, 1, 0u);
    g_cpu->r[13] = 0x02001000u;
    t_put32(0x02001000u, 0x02000405u);
    thumb_run(0xBD00u); /* POP {pc} with bit0=1 stays Thumb */
    CHECK(g_cpu->r[15] == 0x02000404u && g_cpu->r[13] == 0x02001004u);
    CHECK((g_cpu->cpsr & NDS_PSR_T) != 0u);
    t_reset_cpu(1, 1, 0u);
    g_cpu->cpsr |= NDS_PSR_Z;
    thumb_run(0xD001u); /* BEQ taken: pc+4+2 = 6 */
    CHECK(g_cpu->r[15] == 6u);
    t_reset_cpu(1, 1, 0u);
    thumb_run(0xD001u); /* BEQ not taken: next = 2 */
    CHECK(g_cpu->r[15] == 2u);
    t_reset_cpu(1, 1, 0u);
    g_cpu->r[1] = 0u;
    thumb_run(0xD103u); /* BNE taken when Z=0 */
    CHECK(g_cpu->r[15] == 0xAu);
    t_reset_cpu(1, 1, 0u);
    g_cpu->r[1] = 0x80000000u;
    thumb_run(0x0808u); /* LSR #32 */
    CHECK(g_cpu->r[0] == 0u);
    g_cpu->r[15] = 0u;
    thumb_run(0x1008u); /* ASR #32 */
    CHECK(g_cpu->r[0] == 0xFFFFFFFFu);
    t_reset_cpu(1, 1, 0u);
    g_cpu->r[1] = 0x02000000u;
    g_cpu->r[0] = 0xDEADBEEFu;
    g_cpu->r[13] = 0x02001000u;
    thumb_run(0x90FFu); /* STR r0,[sp,#1020] */
    CHECK(t_get32(0x020013FCu) == 0xDEADBEEFu);
    g_cpu->r[0] = 0u;
    g_cpu->r[15] = 0u;
    thumb_run(0x98FFu); /* LDR r0,[sp,#1020] */
    CHECK(g_cpu->r[0] == 0xDEADBEEFu);
}

void run_thumb_closeout_tests(void)
{
    INSN_CASE(case_thumb_interworking_edges);
}
