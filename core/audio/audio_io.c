#include "audio/audio.h"

#include <stddef.h>

int nds_audio_handles_io(uint32_t off)
{
    return off >= NDS_AUDIO_IO_BASE && off < NDS_AUDIO_IO_END;
}

static uint32_t word_read(const nds_audio_t *audio, uint32_t off)
{
    if (audio == NULL) {
        return 0u;
    }
    if (off >= NDS_AUDIO_IO_BASE && off < 0x500u) {
        const unsigned ch = (off - NDS_AUDIO_IO_BASE) >> 4;
        const unsigned rel = (off - NDS_AUDIO_IO_BASE) & 0xFu;
        const nds_spu_channel_t *c = &audio->ch[ch];
        switch (rel) {
        case 0u:
            return (c->control & 0x7FFFFFFFu) |
                   (c->active != 0u ? 0x80000000u : 0u);
        case 4u:
            return c->source_addr;
        case 8u:
            return (uint32_t)c->timer | ((uint32_t)c->loop_start << 16);
        case 12u:
            return c->length;
        default:
            return 0u;
        }
    }
    switch (off) {
    case 0x500u:
        return audio->soundcnt;
    case 0x504u:
        return audio->soundbias;
    default:
        break;
    }
    if (off >= 0x508u && off < 0x520u) {
        return audio->capture_regs[(off - 0x508u) >> 2];
    }
    return 0u;
}

static void trigger_channel(nds_audio_t *audio, nds_spu_channel_t *c)
{
    c->active = 0u;
    c->pos = 0u;
    c->loop_start = c->loop_start != 0u ? c->loop_start : 0u;
    c->loop_offset = (uint32_t)c->loop_start * 4u;
    c->end_offset = ((uint32_t)c->loop_start + c->length) * 4u;
    c->format = (uint8_t)((c->control >> 29) & 3u);
    c->repeat_mode = (uint8_t)((c->control >> 27) & 3u);
    c->hold = (uint8_t)((c->control >> 15) & 1u);
    c->adpcm_header = 0u;
    c->adpcm_high_nibble = 0u;
    c->last_sample = 0;
    if (c->end_offset > c->loop_offset && c->format != 3u) {
        c->active = 1u;
    }
    (void)audio;
}

static void word_write(nds_audio_t *audio, uint32_t off, uint32_t value)
{
    if (audio == NULL) {
        return;
    }
    if (off >= NDS_AUDIO_IO_BASE && off < 0x500u) {
        const unsigned ch = (off - NDS_AUDIO_IO_BASE) >> 4;
        const unsigned rel = (off - NDS_AUDIO_IO_BASE) & 0xFu;
        nds_spu_channel_t *c = &audio->ch[ch];
        switch (rel) {
        case 0u: {
            const uint32_t old_start = c->control & 0x80000000u;
            c->control = value;
            if ((value & 0x80000000u) != 0u && old_start == 0u) {
                trigger_channel(audio, c);
            } else if ((value & 0x80000000u) == 0u) {
                c->active = 0u;
            }
            break;
        }
        case 4u:
            c->source_addr = value & 0x07FFFFFCu;
            break;
        case 8u:
            c->timer = (uint16_t)(value & 0xFFFFu);
            c->loop_start = (uint16_t)((value >> 16) & 0xFFFFu);
            break;
        case 12u:
            c->length = value & 0x003FFFFFu;
            break;
        default:
            break;
        }
        return;
    }
    switch (off) {
    case 0x500u:
        audio->soundcnt = (uint16_t)(value & 0xFFFFu);
        break;
    case 0x504u:
        audio->soundbias = (uint16_t)(value & 0x03FFu);
        break;
    default:
        if (off >= 0x508u && off < 0x520u) {
            audio->capture_regs[(off - 0x508u) >> 2] = value;
        }
        break;
    }
}

uint32_t nds_audio_io_read(const nds_audio_t *audio, uint32_t off,
                           unsigned size)
{
    uint32_t value = word_read(audio, off & ~3u);
    const unsigned shift = (off & 3u) * 8u;
    unsigned mask;

    if (size >= 4u) {
        return value;
    }
    mask = (1u << (size * 8u)) - 1u;
    return (value >> shift) & mask;
}

void nds_audio_io_write(nds_audio_t *audio, uint32_t off, uint32_t value,
                        unsigned size)
{
    const uint32_t base = off & ~3u;
    if (size >= 4u && (off & 3u) == 0u) {
        word_write(audio, base, value);
        return;
    }
    {
        const unsigned shift = (off & 3u) * 8u;
        const unsigned bits = size >= 4u ? 32u : size * 8u;
        const uint32_t mask = bits == 32u ? 0xFFFFFFFFu
                                          : ((1u << bits) - 1u) << shift;
        uint32_t word = word_read(audio, base);
        word = (word & ~mask) | ((value << shift) & mask);
        word_write(audio, base, word);
    }
}
