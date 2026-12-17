#include <stdint.h>

#include "audio/audio.h"
#include "test_util.h"

static void audio_setup(void)
{
    nds_bus_reset(&g_nds->bus);
    nds_audio_reset(&g_nds->audio);
}

static void aw32(uint32_t off, uint32_t v)
{
    nds_bus_write32(g_nds, 0, 0x04000000u + off, v);
}

static uint32_t ar32(uint32_t off)
{
    return nds_bus_read32(g_nds, 0, 0x04000000u + off);
}

static uint32_t channel_cnt(unsigned ch, unsigned format, unsigned repeat,
                            unsigned pan)
{
    (void)ch;
    return (1u << 31) | (format << 29) | (repeat << 27) |
           (pan << 16) | 127u;
}

static void case_pcm8_registers_and_one_shot(void)
{
    int16_t out[8];
    audio_setup();
    g_nds->bus.main_ram[0x100u] = 0x40u;
    g_nds->bus.main_ram[0x101u] = 0xC0u;
    g_nds->bus.main_ram[0x102u] = 0x7Fu;
    g_nds->bus.main_ram[0x103u] = 0x00u;
    aw32(0x500u, 0x807Fu);
    aw32(0x404u, 0x02000100u);
    aw32(0x408u, 0xFE01u);
    aw32(0x40Cu, 1u);
    CHECK(ar32(0x404u) == 0x02000100u);
    CHECK((ar32(0x408u) & 0xFFFFu) == 0xFE01u);
    aw32(0x400u, channel_cnt(0u, 0u, 2u, 64u));
    CHECK((ar32(0x400u) & 0x80000000u) != 0u);
    nds_audio_mix_32k(&g_nds->audio, g_nds->bus.main_ram, out, 4u);
    CHECK(out[0] > 0 && out[0] < 16384);
    CHECK(out[1] > out[0] && out[1] < 16384);
    CHECK(out[2] < 0 && out[4] > 0);
    nds_audio_mix_32k(&g_nds->audio, g_nds->bus.main_ram, out, 1u);
    CHECK(out[0] == 0 && out[1] == 0);
    CHECK((ar32(0x400u) & 0x80000000u) == 0u);
}

static void case_pcm16_loop_and_mute(void)
{
    int16_t out[8];
    audio_setup();
    g_nds->bus.main_ram[0x200u] = 0x00u;
    g_nds->bus.main_ram[0x201u] = 0x40u;
    g_nds->bus.main_ram[0x202u] = 0x00u;
    g_nds->bus.main_ram[0x203u] = 0xC0u;
    aw32(0x404u, 0x02000200u);
    aw32(0x408u, 0u);
    aw32(0x40Cu, 1u);
    aw32(0x400u, channel_cnt(0u, 1u, 1u, 0u));
    nds_audio_mix_32k(&g_nds->audio, g_nds->bus.main_ram, out, 4u);
    CHECK(out[0] == 16384 && out[1] == 0);
    CHECK(out[2] == -16384 && out[3] == 0);
    CHECK(out[4] == 16384 && out[6] == -16384);
    aw32(0x500u, 0x007Fu);
    nds_audio_mix_32k(&g_nds->audio, g_nds->bus.main_ram, out, 2u);
    CHECK(out[0] == 0 && out[1] == 0);
    aw32(0x400u, 0u);
    CHECK(g_nds->audio.ch[0].active == 0u);
}

static void case_adpcm_and_resample(void)
{
    int16_t out[20];
    unsigned i;
    audio_setup();
    g_nds->bus.main_ram[0x300u] = 0xE8u;
    g_nds->bus.main_ram[0x301u] = 0x03u;
    g_nds->bus.main_ram[0x302u] = 0x00u;
    g_nds->bus.main_ram[0x303u] = 0x00u;
    for (i = 0u; i < 4u; ++i) {
        g_nds->bus.main_ram[0x304u + i] = 0x11u;
    }
    aw32(0x404u, 0x02000300u);
    aw32(0x408u, 0u);
    aw32(0x40Cu, 2u);
    aw32(0x400u, channel_cnt(0u, 2u, 2u, 0u));
    nds_audio_mix_32k(&g_nds->audio, g_nds->bus.main_ram, out, 9u);
    for (i = 0u; i < 8u; ++i) {
        CHECK(out[i * 2u] == (int16_t)(1002 + (int)i * 2));
        CHECK(out[i * 2u + 1u] == 0);
    }
    CHECK(out[16] == 0);
    CHECK(g_nds->audio.ch[0].active == 0u);

    /* 256/375 sample advance: 48 kHz from a 32768 Hz PCM8 ramp. */
    audio_setup();
    for (i = 0u; i < 16u; ++i) {
        g_nds->bus.main_ram[0x400u + i] = (uint8_t)(i * 16u);
    }
    aw32(0x404u, 0x02000400u);
    aw32(0x408u, 0u);
    aw32(0x40Cu, 4u);
    aw32(0x400u, channel_cnt(0u, 0u, 1u, 0u));
    nds_audio_mix_48k(&g_nds->audio, g_nds->bus.main_ram, out, 6u);
    CHECK(out[0] == 0 && out[1] == 0);
    CHECK(out[2] == 0);
    CHECK(out[4] == (int16_t)(16 * 256));
    CHECK(out[6] == (int16_t)(32 * 256));
    CHECK(out[8] == (int16_t)(32 * 256));
    CHECK(out[10] == (int16_t)(48 * 256));
}

void run_audio_tests(void)
{
    SYS_CASE(case_pcm8_registers_and_one_shot);
    SYS_CASE(case_pcm16_loop_and_mute);
    SYS_CASE(case_adpcm_and_resample);
}
