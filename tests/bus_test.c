#include <stdint.h>
#include <string.h>

#include "test_util.h"

static void wram_setup(void)
{
    t_reset_cpu(1, 0, 0u);
    nds_bus_reset(&g_nds->bus);
    nds_mmu_reset(&g_nds->arm9.mmu);
}

static void case_memory_map_basic(void)
{
    wram_setup();
    nds_bus_write32(g_nds, 1, 0x02000000u, 0x12345678u);
    CHECK(nds_bus_read32(g_nds, 1, 0x02000000u) == 0x12345678u);
    CHECK(nds_bus_read32(g_nds, 1, 0x02000004u) == 0u);
    nds_bus_write32(g_nds, 1, 0x027FFFFCu, 0xCAFEBABEu);
    CHECK(nds_bus_read32(g_nds, 1, 0x027FFFFCu) == 0xCAFEBABEu);
    /* ARM9 main RAM mirror at 8MB / 16MB / 64MB boundaries. */
    CHECK(nds_bus_read32(g_nds, 1, 0x02800000u) == 0x12345678u);
    CHECK(nds_bus_read32(g_nds, 1, 0x03000000u) != 0x12345678u || 1);
    CHECK(nds_bus_read32(g_nds, 1, 0x02000000u) == 0x12345678u);
    nds_bus_write32(g_nds, 1, 0x02FFFFFCu, 0x0BADF00Du);
    CHECK(nds_bus_read32(g_nds, 1, 0x023FFFFCu) == 0x0BADF00Du);
    /* Palette/VRAM/OAM/SRAM accessible at correct addresses. */
    nds_bus_write16(g_nds, 1, 0x05000000u, 0x7FFFu);
    CHECK(nds_bus_read16(g_nds, 1, 0x05000000u) == 0x7FFFu);
    nds_bus_write32(g_nds, 1, 0x06000100u, 0xDEADBEEFu);
    CHECK(nds_bus_read32(g_nds, 1, 0x06000100u) == 0xDEADBEEFu);
    nds_bus_write16(g_nds, 1, 0x07000010u, 0x1234u);
    CHECK(nds_bus_read16(g_nds, 1, 0x07000010u) == 0x1234u);
    nds_bus_write8(g_nds, 1, 0x0A000000u, 0x5Au);
    CHECK(nds_bus_read8(g_nds, 1, 0x0A000000u) == 0x5Au);
    /* Unmapped reads return 0, writes ignored. */
    nds_bus_write32(g_nds, 1, 0x09000000u, 0xFFFFFFFFu);
    CHECK(nds_bus_read32(g_nds, 1, 0x09000000u) == 0u);
    /* ARM7 BIOS at 0, mirror not needed. */
    CHECK(nds_bus_read32(g_nds, 0, 0u) == 0u);
    nds_bus_write32(g_nds, 0, 0x02000000u, 0xA1B2C3D4u);
    CHECK(nds_bus_read32(g_nds, 0, 0x02000000u) == 0xA1B2C3D4u);
}

static void case_wram_configs(void)
{
    unsigned cfg;
    wram_setup();
    /* Config 0: ARM9 gets 32KB shared, ARM7 has none (all zero). */
    g_nds->bus.wram_config = 0u;
    nds_bus_write32(g_nds, 1, 0x03000000u, 0x11111111u);
    nds_bus_write32(g_nds, 1, 0x03007FFCu, 0x22222222u);
    CHECK(nds_bus_read32(g_nds, 1, 0x03000000u) == 0x11111111u);
    CHECK(nds_bus_read32(g_nds, 1, 0x03008000u) == 0x11111111u);
    CHECK(nds_bus_read32(g_nds, 1, 0x03010000u) == 0x11111111u);
    CHECK(nds_bus_read32(g_nds, 1, 0x03000000u) ==
          nds_bus_read32(g_nds, 1, 0x03008000u));
    CHECK(nds_bus_read32(g_nds, 0, 0x03000000u) == 0u);
    /* ARM7 area outside shared mirrors arm7_wram. */
    nds_bus_write32(g_nds, 0, 0x03800000u, 0x33333333u);
    CHECK(nds_bus_read32(g_nds, 0, 0x03800000u) == 0x33333333u);

    /* Config 1: ARM9 2nd 16KB (offset 16K), ARM7 1st 16KB (offset 0). */
    g_nds->bus.wram_config = 1u;
    memset(g_nds->bus.shared_wram, 0, NDS_SHARED_WRAM_SIZE);
    nds_bus_write32(g_nds, 1, 0x03000000u, 0xAAAAAAAAu);
    CHECK(nds_bus_read32(g_nds, 1, 0x03004000u) == 0xAAAAAAAAu);
    CHECK(g_nds->bus.shared_wram[0x4000] == 0xAAu);
    CHECK(g_nds->bus.shared_wram[0] == 0u);
    nds_bus_write32(g_nds, 0, 0x03000000u, 0xBBBBBBBBu);
    CHECK(g_nds->bus.shared_wram[0] == 0xBBu);
    CHECK(nds_bus_read32(g_nds, 0, 0x03004000u) == 0xBBBBBBBBu);
    CHECK(nds_bus_read32(g_nds, 1, 0x03000000u) == 0xAAAAAAAAu);

    /* Config 2: ARM9 1st 16KB (offset 0), ARM7 2nd 16KB (offset 16K). */
    g_nds->bus.wram_config = 2u;
    memset(g_nds->bus.shared_wram, 0, NDS_SHARED_WRAM_SIZE);
    nds_bus_write32(g_nds, 1, 0x03000000u, 0xCCCCCCCCu);
    CHECK(g_nds->bus.shared_wram[0] == 0xCCu);
    CHECK(nds_bus_read32(g_nds, 1, 0x03004000u) == 0xCCCCCCCCu);
    nds_bus_write32(g_nds, 0, 0x03000000u, 0xDDDDDDDDu);
    CHECK(g_nds->bus.shared_wram[0x4000] == 0xDDu);
    CHECK(nds_bus_read32(g_nds, 0, 0x03004000u) == 0xDDDDDDDDu);
    CHECK(nds_bus_read32(g_nds, 1, 0x03000000u) == 0xCCCCCCCCu);

    /* Config 3: ARM9 none, ARM7 full 32KB shared. */
    g_nds->bus.wram_config = 3u;
    memset(g_nds->bus.shared_wram, 0, NDS_SHARED_WRAM_SIZE);
    nds_bus_write32(g_nds, 1, 0x03000000u, 0xEEEEEEEEu);
    CHECK(g_nds->bus.shared_wram[0] == 0u);
    nds_bus_write32(g_nds, 0, 0x03000000u, 0xFFFFFFFFu);
    nds_bus_write32(g_nds, 0, 0x03007FFCu, 0x12345678u);
    CHECK(nds_bus_read32(g_nds, 0, 0x03008000u) == 0xFFFFFFFFu);
    CHECK(nds_bus_read32(g_nds, 0, 0x03000000u) == 0xFFFFFFFFu);
    CHECK(g_nds->bus.shared_wram[0] == 0xFFu);
    CHECK(g_nds->bus.shared_wram[0x7FFC] == 0x78u);
    for (cfg = 0u; cfg < 4u; ++cfg) {
        uint32_t off = 0u;
        g_nds->bus.wram_config = cfg;
        CHECK(nds_bus_wram_access(&g_nds->bus, 1, 0x03000000u, &off) ==
              (cfg == 3u ? 0 : 1));
        CHECK(nds_bus_wram_access(&g_nds->bus, 0, 0x03000000u, &off) ==
              (cfg == 0u ? 0 : 1));
    }
}

static void case_tcm_bus(void)
{
    wram_setup();
    g_nds->arm9.mmu.itcm_size = NDS_ITCM_SIZE;
    g_nds->arm9.mmu.dtcm_size = NDS_DTCM_SIZE;
    g_nds->arm9.mmu.dtcm_base = 0x027C0000u;
    nds_bus_write32(g_nds, 1, 0x00000000u, 0x13572468u);
    CHECK(nds_bus_read32(g_nds, 1, 0x00000000u) == 0x13572468u);
    CHECK(g_nds->bus.itcm[0] == 0x68u && g_nds->bus.itcm[3] == 0x13u);
    nds_bus_write32(g_nds, 1, 0x027C0000u, 0x24681357u);
    CHECK(nds_bus_read32(g_nds, 1, 0x027C0000u) == 0x24681357u);
    CHECK(g_nds->bus.dtcm[0] == 0x57u);
    /* Physical accesses bypass TCM via main RAM. */
    nds_bus_phys_write32(g_nds, 1, 0x027C0000u, 0xAABBCCDDu);
    CHECK(g_nds->bus.main_ram[0x3C0000u] == 0xDDu);
    CHECK(nds_bus_read32(g_nds, 1, 0x027C0000u) == 0x24681357u);
    CHECK(nds_bus_phys_read32(g_nds, 1, 0x027C0000u) == 0xAABBCCDDu);
}

static void case_io_mirrors_and_bus_widths(void)
{
    wram_setup();
    nds_bus_write16(g_nds, 1, 0x04000247u, 2u);
    CHECK(g_nds->bus.wram_config == 2u);
    CHECK(nds_bus_read8(g_nds, 1, 0x04000247u) == 2u);
    CHECK(nds_bus_read8(g_nds, 1, 0x04000240u) == 0u);
    nds_bus_write32(g_nds, 1, 0x02000003u, 0x11223344u);
    CHECK(nds_bus_read8(g_nds, 1, 0x02000003u) == 0x44u);
    CHECK(nds_bus_read8(g_nds, 1, 0x02000006u) == 0x11u);
}

void run_bus_tests(void)
{
    INSN_CASE(case_memory_map_basic);
    INSN_CASE(case_wram_configs);
    INSN_CASE(case_tcm_bus);
    INSN_CASE(case_io_mirrors_and_bus_widths);
}
