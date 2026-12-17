#include <stdint.h>

#include "input/input.h"
#include "test_util.h"

static void input_setup(void)
{
    nds_reset(g_nds);
}

static void case_key_and_extkey_registers(void)
{
    uint32_t keys;

    input_setup();
    CHECK(nds_bus_read32(g_nds, 1, 0x04000130u) == 0x03FFu);
    CHECK(nds_bus_read16(g_nds, 1, 0x04000136u) == 0x007Fu);
    CHECK(nds_set_input(g_nds, NDS_KEY_A | NDS_KEY_LEFT, 0u, 0u, 0u) ==
          NDS_OK);
    keys = nds_bus_read32(g_nds, 1, 0x04000130u);
    CHECK((keys & 0x03FFu) == (0x03FFu & ~((1u << 0) | (1u << 5))));
    CHECK(nds_set_input(g_nds, NDS_KEY_X | NDS_KEY_Y, 10u, 20u, 1u) ==
          NDS_OK);
    CHECK(nds_bus_read16(g_nds, 1, 0x04000136u) == 0x3Cu);
    CHECK(nds_bus_read16(g_nds, 0, 0x04000136u) == 0x3Cu);
    CHECK(nds_set_input(g_nds, NDS_KEY_LID, 0u, 0u, 1u) == NDS_OK);
    CHECK(nds_bus_read16(g_nds, 1, 0x04000136u) == 0xBFu);
    CHECK(nds_set_input(g_nds, 0u, 0u, 0u, 0u) == NDS_OK);
    CHECK(nds_bus_read16(g_nds, 1, 0x04000136u) == 0x7Fu);
}

static uint8_t spi_byte(uint8_t value)
{
    nds_bus_write8(g_nds, 1, 0x040001C2u, value);
    return nds_bus_read8(g_nds, 1, 0x040001C2u);
}

static unsigned touch_read(unsigned command)
{
    const unsigned b0 = spi_byte((uint8_t)command);
    const unsigned b1 = spi_byte(0u);
    const unsigned b2 = spi_byte(0u);
    const unsigned bits = (command & 0x08u) != 0u ? 8u : 12u;

    CHECK(b0 == 0u);
    CHECK(spi_byte(0u) == 0u);
    return (((b1 << 8) | b2) >> (bits == 8u ? 7u : 3u)) &
           ((1u << bits) - 1u);
}

static void case_touch_spi_and_penirq(void)
{
    unsigned x;
    unsigned y;

    input_setup();
    nds_bus_write16(g_nds, 1, 0x040001C0u, 0x8200u); /* Touchscreen, 2MHz */
    CHECK(nds_bus_read16(g_nds, 1, 0x040001C0u) == 0x8200u);
    CHECK(touch_read(0xD0u) == 0u); /* Released X reports 000h. */
    CHECK(touch_read(0x90u) == 0xFFFu); /* Released Y reports FFFh. */
    CHECK(nds_set_input(g_nds, 0u, 128u, 96u, 1u) == NDS_OK);
    CHECK(nds_bus_read16(g_nds, 1, 0x04000136u) == 0x3Fu);
    x = touch_read(0xD0u);
    y = touch_read(0x90u);
    CHECK(x == 0x7EEu);
    CHECK(y == 0x7F1u);
    CHECK(touch_read(0xB0u) == 0x600u); /* Z1 pressure. */
    CHECK(touch_read(0xC0u) == 0x700u); /* Z2 pressure. */
    CHECK(touch_read(0xD8u) == 0x7Eu); /* 8-bit X conversion. */
    CHECK(touch_read(0x98u) == 0x7Fu); /* 8-bit Y conversion. */

    /* Word access to SPICNT/SPIDATA dispatches one data transfer. */
    nds_bus_write32(g_nds, 1, 0x040001C0u, (0xD0u << 16) | 0x8200u);
    CHECK(nds_bus_read8(g_nds, 1, 0x040001C2u) == 0u);
    CHECK(spi_byte(0u) != 0u);

    /* Disabled bus returns zero data. */
    nds_bus_write16(g_nds, 1, 0x040001C0u, 0x0000u);
    CHECK(spi_byte(0xD0u) == 0u);
    CHECK(nds_bus_read8(g_nds, 1, 0x040001C2u) == 0u);
}

void run_input_tests(void)
{
    SYS_CASE(case_key_and_extkey_registers);
    SYS_CASE(case_touch_spi_and_penirq);
}
