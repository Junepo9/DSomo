#include <stdint.h>

#include "test_util.h"

#define PT_BASE   0x02010000u
#define L2_BASE   0x02020000u
#define FAULT_SECTION_TRANSLATION 0x5u
#define FAULT_PAGE_TRANSLATION    0x7u
#define FAULT_SECTION_DOMAIN      0x9u
#define FAULT_SECTION_PERMISSION  0xDu
#define FAULT_PAGE_PERMISSION     0xFu

static void mmu_setup(void)
{
    t_reset_cpu(1, 0, 0u);
    g_nds->arm9.mmu.cp15[1] = 0u; /* MMU off while building tables */
    g_nds->arm9.mmu.cp15[2] = 0u;
    g_nds->arm9.mmu.cp15[3] = UINT32_C(0xFFFFFFFF); /* manager domains */
}

static void put_desc(uint32_t index, uint32_t value)
{
    nds_bus_write32(g_nds, 1, PT_BASE + index * 4u, value);
}

static void enable_mmu(void)
{
    g_nds->arm9.mmu.cp15[2] = PT_BASE;
    g_nds->arm9.mmu.cp15[1] = 1u;
}

static void case_cp15_control(void)
{
    mmu_setup();
    nds_mmu_cp15_write(&g_nds->arm9.mmu, 0u, 2u, 0u, 0u, 0x02010FFF);
    CHECK(g_nds->arm9.mmu.cp15[2] == PT_BASE);
    nds_mmu_cp15_write(&g_nds->arm9.mmu, 0u, 3u, 0u, 0u, 0x12345678u);
    CHECK(nds_mmu_cp15_read(&g_nds->arm9.mmu, 0u, 3u, 0u, 0u) ==
          0x12345678u);
    nds_mmu_cp15_write(&g_nds->arm9.mmu, 0u, 5u, 0u, 0u, 0xFFu);
    CHECK(nds_mmu_cp15_read(&g_nds->arm9.mmu, 0u, 5u, 0u, 0u) == 0xFu);
    nds_mmu_cp15_write(&g_nds->arm9.mmu, 0u, 6u, 0u, 0u, 0xCAFEBABEu);
    CHECK(nds_mmu_cp15_read(&g_nds->arm9.mmu, 0u, 6u, 0u, 0u) == 0u);
    CHECK(nds_mmu_translation_active(&g_nds->arm9.mmu) == 0);
}

static void case_section_translation(void)
{
    mmu_setup();
    put_desc(0u, 0x02000000u | (3u << 10) | 2u);
    enable_mmu();
    CHECK(g_nds->arm9.mmu.cp15[1] == 1u);
    nds_bus_write32(g_nds, 1, 0x00000010u, 0x11223344u);
    CHECK(g_nds->bus.main_ram[0x10] == 0x44u);
    CHECK(nds_bus_read32(g_nds, 1, 0x00000010u) == 0x11223344u);
    CHECK(g_nds->arm9.cpu.fault == 0u);
}

static void case_section_tcm_after_translation(void)
{
    mmu_setup();
    g_nds->arm9.mmu.dtcm_base = 0x02700000u;
    put_desc(0u, 0x02700000u | (3u << 10) | 2u);
    enable_mmu();
    nds_bus_write32(g_nds, 1, 0x00000010u, 0xAABBCCDDu);
    CHECK(g_nds->bus.dtcm[0x10] == 0xDDu);
    CHECK(g_nds->bus.main_ram[0x10] == 0u);
}

static void case_coarse_pages(void)
{
    mmu_setup();
    put_desc(0u, L2_BASE | 1u);
    nds_bus_write32(g_nds, 1, L2_BASE + 0x00u,
                    0x02000000u | (3u << 10) | 1u); /* 64 KB */
    nds_bus_write32(g_nds, 1, L2_BASE + 0x04u,
                    0x02040000u | (3u << 10) | 2u); /* 4 KB */
    enable_mmu();
    nds_bus_write32(g_nds, 1, 0x00000ABCu, 0x55667788u);
    CHECK(g_nds->bus.main_ram[0xABC] == 0x88u);
    nds_bus_write32(g_nds, 1, 0x00001010u, 0x99AABBCCu);
    CHECK(g_nds->bus.main_ram[0x40010u] == 0xCCu);
}

static void case_fine_pages(void)
{
    mmu_setup();
    put_desc(0u, L2_BASE | 3u);
    nds_bus_write32(g_nds, 1, L2_BASE + 0x04u,
                    0x02000000u | (3u << 8) | 1u);
    enable_mmu();
    nds_bus_write32(g_nds, 1, 0x00000400u, 0xDEADBEEFu);
    CHECK(g_nds->bus.main_ram[0] == 0xEFu);
    CHECK(nds_bus_read32(g_nds, 1, 0x00000400u) == 0xDEADBEEFu);
}

static void case_supersection(void)
{
    mmu_setup();
    put_desc(0u, 0x02000000u | (3u << 10) | (1u << 18) | 2u);
    enable_mmu();
    nds_bus_write32(g_nds, 1, 0x00023450u, 0x13579BDFu);
    CHECK(g_nds->bus.main_ram[0x23450] == 0xDFu);
}

static void case_fault_status(void)
{
    uint32_t pa = 0u;
    mmu_setup();
    put_desc(0u, 0u);
    enable_mmu();
    CHECK(nds_mmu_translate(g_nds, 0x00000000u, 0u, &pa) == 0);
    CHECK(g_nds->arm9.mmu.cp15[5] == FAULT_SECTION_TRANSLATION);
    CHECK(g_nds->arm9.mmu.cp15[6] == 0u);
    CHECK(nds_bus_read32(g_nds, 1, 0x00000000u) == 0u);
    CHECK(g_nds->arm9.cpu.fault == 1u);

    mmu_setup();
    put_desc(0u, L2_BASE | 1u);
    nds_bus_write32(g_nds, 1, L2_BASE, 0u);
    enable_mmu();
    CHECK(nds_mmu_translate(g_nds, 0x00000100u, 0u, &pa) == 0);
    CHECK(g_nds->arm9.mmu.cp15[5] == FAULT_PAGE_TRANSLATION);

    mmu_setup();
    put_desc(0u, 0x02000000u | 2u); /* AP=0 */
    g_nds->arm9.mmu.cp15[3] = 1u; /* client domain */
    enable_mmu();
    CHECK(nds_mmu_translate(g_nds, 0x00000000u, 0u, &pa) == 0);
    CHECK(g_nds->arm9.mmu.cp15[5] == FAULT_SECTION_PERMISSION);
}

static void case_domains_and_user_permissions(void)
{
    uint32_t pa = 0u;
    mmu_setup();
    put_desc(0u, 0x02000000u | (3u << 10) | 2u);
    g_nds->arm9.mmu.cp15[3] = 0u; /* domain 0: no access */
    enable_mmu();
    CHECK(nds_mmu_translate(g_nds, 0u, 0u, &pa) == 0);
    CHECK(g_nds->arm9.mmu.cp15[5] == FAULT_SECTION_DOMAIN);

    mmu_setup();
    put_desc(0u, 0x02000000u | (3u << 10) | 2u);
    g_nds->arm9.mmu.cp15[3] = 1u; /* domain 0: client */
    enable_mmu();
    CHECK(nds_mmu_translate(g_nds, 0u, NDS_MMU_USER, &pa) == 1);
    CHECK(nds_mmu_translate(g_nds, 0u, NDS_MMU_USER | NDS_MMU_WRITE,
                            &pa) == 1);

    mmu_setup();
    put_desc(0u, 0x02000000u | (2u << 10) | 2u); /* privileged RW */
    g_nds->arm9.mmu.cp15[3] = 1u;
    enable_mmu();
    CHECK(nds_mmu_translate(g_nds, 0u, NDS_MMU_USER, &pa) == 1);
    CHECK(nds_mmu_translate(g_nds, 0u, NDS_MMU_USER | NDS_MMU_WRITE,
                            &pa) == 0);
    CHECK(g_nds->arm9.mmu.cp15[5] == FAULT_SECTION_PERMISSION);
    (void)FAULT_PAGE_PERMISSION;
}

static void case_disabled_and_arm7(void)
{
    mmu_setup();
    g_nds->arm9.mmu.cp15[1] = 1u;
    g_nds->arm9.mmu.cp15[2] = 0u; /* no table: direct map fallback */
    nds_bus_write32(g_nds, 1, 0x02000020u, 0x01020304u);
    CHECK(g_nds->bus.main_ram[0x20] == 0x04u);
    put_desc(0u, 0u);
    g_nds->arm9.mmu.cp15[2] = PT_BASE;
    nds_bus_write32(g_nds, 0, 0x02000024u, 0x05060708u);
    CHECK(g_nds->bus.main_ram[0x24] == 0x08u);
}

void run_mmu_tests(void)
{
    SYS_CASE(case_cp15_control);
    SYS_CASE(case_section_translation);
    SYS_CASE(case_section_tcm_after_translation);
    SYS_CASE(case_coarse_pages);
    SYS_CASE(case_fine_pages);
    SYS_CASE(case_supersection);
    SYS_CASE(case_fault_status);
    SYS_CASE(case_domains_and_user_permissions);
    SYS_CASE(case_disabled_and_arm7);
}
