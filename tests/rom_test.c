#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "test_util.h"

#define ROM_TOTAL 0x400u

static void put_le32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16);
    p[3] = (uint8_t)(v >> 24);
}

static void make_rom(uint8_t *rom, size_t size)
{
    memset(rom, 0xEE, size);
    memcpy(rom, "TEST TITLE", 10u);
    memcpy(rom + 0x0Cu, "ABCD", 4u);
    memcpy(rom + 0x10u, "01", 2u);
    rom[0x12u] = 0x00u;
    rom[0x13u] = 0x00u;
    rom[0x14u] = 0x00u;
    put_le32(rom + 0x20u, 0x200u);
    put_le32(rom + 0x24u, 0x02000000u);
    put_le32(rom + 0x28u, 0x02000000u);
    put_le32(rom + 0x2Cu, 0x100u);
    put_le32(rom + 0x30u, 0x300u);
    put_le32(rom + 0x34u, 0x03800000u);
    put_le32(rom + 0x38u, 0x03800000u);
    put_le32(rom + 0x3Cu, 0x100u);
    /* Payload at 0x200 / 0x300 distinguishable. */
    memset(rom + 0x200u, 0x5Au, 0x100u);
    memset(rom + 0x300u, 0xA5u, 0x100u);
}

static void case_rom_load_access_reset(void)
{
    uint8_t *rom = (uint8_t *)calloc(1u, ROM_TOTAL);
    nds_t *nds;
    CHECK(rom != NULL);
    if (rom == NULL) {
        return;
    }
    make_rom(rom, ROM_TOTAL);
    nds = nds_create();
    CHECK(nds != NULL);
    if (nds == NULL) {
        free(rom);
        return;
    }
    CHECK(nds_load_rom(nds, rom, ROM_TOTAL) == NDS_OK);
    CHECK(nds->cart.loaded != 0u);
    CHECK(nds->cart.rom_size == ROM_TOTAL);
    CHECK(nds->cart.rom != NULL && nds->cart.rom != rom);
    CHECK(strcmp(nds->cart.header.gamecode, "ABCD") == 0);
    CHECK(nds->cart.header.arm9_rom_offset == 0x200u);
    CHECK(nds->cart.header.arm9_entry == 0x02000000u);
    CHECK(nds->cart.header.arm9_size == 0x100u);
    CHECK(nds->cart.header.arm7_rom_offset == 0x300u);
    /* Cart data accessible and independent of caller buffer. */
    CHECK(nds_bus_read8(nds, 1, 0x0800000Cu) == 'A');
    CHECK(nds_bus_read8(nds, 1, 0x08000200u) == 0x5Au);
    CHECK(nds_bus_read8(nds, 1, 0x08000300u) == 0xA5u);
    rom[0x0Cu] = 'X';
    rom[0x200u] = 0x11u;
    CHECK(nds_bus_read8(nds, 1, 0x0800000Cu) == 'A');
    CHECK(nds_bus_read8(nds, 1, 0x08000200u) == 0x5Au);
    /* ARM7 sees the same ROM. */
    CHECK(nds_bus_read8(nds, 0, 0x08000200u) == 0x5Au);
    /* Reading beyond ROM returns 0. */
    CHECK(nds_bus_read32(nds, 1, 0x08000000u + ROM_TOTAL) == 0u);
    /* Reset preserves the loaded ROM. */
    nds_reset(nds);
    CHECK(nds->cart.loaded != 0u && nds->cart.rom_size == ROM_TOTAL);
    CHECK(nds_bus_read8(nds, 1, 0x08000200u) == 0x5Au);
    /* Loading another ROM replaces the previous buffer. */
    make_rom(rom, ROM_TOTAL);
    rom[0x200u] = 0x77u;
    CHECK(nds_load_rom(nds, rom, ROM_TOTAL) == NDS_OK);
    CHECK(nds_bus_read8(nds, 1, 0x08000200u) == 0x77u);
    nds_destroy(nds);
    free(rom);
}

static void case_rom_corrupt_rejected(void)
{
    uint8_t *rom = (uint8_t *)calloc(1u, ROM_TOTAL);
    nds_t *nds;
    static const uint8_t tiny[16] = {0};
    CHECK(rom != NULL);
    if (rom == NULL) {
        return;
    }
    nds = nds_create();
    CHECK(nds != NULL);
    if (nds == NULL) {
        free(rom);
        return;
    }
    make_rom(rom, ROM_TOTAL);
    CHECK(nds_load_rom(nds, tiny, sizeof(tiny)) == NDS_ERR_BAD_ROM);
    CHECK(nds->cart.loaded == 0u);
    CHECK(nds_load_rom(nds, rom, 0x100u) == NDS_ERR_BAD_ROM);
    /* Corrupt game code (non-printable). */
    rom[0x0Cu] = 0x01u;
    CHECK(nds_load_rom(nds, rom, ROM_TOTAL) == NDS_ERR_BAD_ROM);
    CHECK(nds->cart.loaded == 0u);
    make_rom(rom, ROM_TOTAL);
    /* ARM9 range out of bounds. */
    put_le32(rom + 0x2Cu, 0x100000u);
    CHECK(nds_load_rom(nds, rom, ROM_TOTAL) == NDS_ERR_BAD_ROM);
    make_rom(rom, ROM_TOTAL);
    /* Misaligned ARM7 offset. */
    put_le32(rom + 0x30u, 0x301u);
    CHECK(nds_load_rom(nds, rom, ROM_TOTAL) == NDS_ERR_BAD_ROM);
    make_rom(rom, ROM_TOTAL);
    /* Zero ROM size rule. */
    CHECK(nds_load_rom(nds, rom, 0u) == NDS_ERR_INVALID_ARG);
    CHECK(nds_load_rom(nds, NULL, ROM_TOTAL) == NDS_ERR_INVALID_ARG);
    nds_destroy(nds);
    free(rom);
}

void run_rom_tests(void)
{
    INSN_CASE(case_rom_load_access_reset);
    INSN_CASE(case_rom_corrupt_rejected);
}
