#include "audio/audio.h"

#include <stddef.h>
#include <string.h>

int16_t nds_spu_adpcm_decode(uint8_t nibble, int16_t *pred, uint8_t *index);

static int ram_byte(const uint8_t *ram, uint32_t addr, uint8_t *out)
{
    if (ram == NULL || addr < 0x02000000u || addr >= 0x02400000u) {
        return 0;
    }
    {
        const uint32_t off = addr - 0x02000000u;
        *out = ram[off];
    }
    return 1;
}

static int16_t pcm8_sample(const uint8_t *ram, uint32_t addr)
{
    uint8_t b = 0u;
    if (ram_byte(ram, addr, &b) == 0) {
        return 0;
    }
    return (int16_t)((int8_t)b * 256);
}

static int16_t pcm16_sample(const uint8_t *ram, uint32_t addr)
{
    uint8_t lo = 0u;
    uint8_t hi = 0u;
    if (ram_byte(ram, addr, &lo) == 0 ||
        ram_byte(ram, addr + 1u, &hi) == 0) {
        return 0;
    }
    return (int16_t)(uint16_t)((uint16_t)lo | ((uint16_t)hi << 8));
}

static int restart_loop(nds_spu_channel_t *ch)
{
    if (ch->repeat_mode == 1u && ch->loop_offset < ch->end_offset) {
        ch->pos = ch->loop_offset;
        ch->adpcm_header = 0u;
        ch->adpcm_high_nibble = 0u;
        return 1;
    }
    ch->active = 0u;
    ch->control &= ~0x80000000u;
    return 0;
}

static int16_t adpcm_sample(nds_spu_channel_t *ch, const uint8_t *ram)
{
    if (ch->adpcm_header == 0u) {
        uint8_t b;
        uint32_t header = 0u;
        unsigned i;
        for (i = 0u; i < 4u; ++i) {
            if (ram_byte(ram, ch->source_addr + ch->pos + i, &b) == 0) {
                b = 0u;
            }
            header |= (uint32_t)b << (i * 8u);
        }
        ch->adpcm_pred = (int16_t)(header & 0xFFFFu);
        ch->adpcm_index = (uint8_t)((header >> 16) & 0x7Fu);
        ch->pos += 4u;
        ch->adpcm_header = 1u;
        ch->adpcm_high_nibble = 0u;
    }
    if (ch->pos >= ch->end_offset) {
        if (restart_loop(ch) == 0) {
            return ch->hold != 0u ? ch->last_sample : 0;
        }
        return adpcm_sample(ch, ram);
    }
    {
        uint8_t b = 0u;
        unsigned nib;
        if (ram_byte(ram, ch->source_addr + ch->pos, &b) == 0) {
            b = 0u;
        }
        nib = ch->adpcm_high_nibble != 0u ? (b >> 4) : (b & 0x0Fu);
        if (ch->adpcm_high_nibble != 0u) {
            ++ch->pos;
            ch->adpcm_high_nibble = 0u;
        } else {
            ch->adpcm_high_nibble = 1u;
        }
        ch->last_sample =
            nds_spu_adpcm_decode((uint8_t)nib, &ch->adpcm_pred,
                                 &ch->adpcm_index);
        return ch->last_sample;
    }
}

static int16_t channel_next(nds_spu_channel_t *ch, const uint8_t *ram)
{
    int16_t sample;

    if (ch->format == 0u) {
        if (ch->pos + 1u > ch->end_offset) {
            if (restart_loop(ch) == 0) {
                return ch->hold != 0u ? ch->last_sample : 0;
            }
        }
        sample = pcm8_sample(ram, ch->source_addr + ch->pos);
        ch->pos += 1u;
    } else if (ch->format == 1u) {
        if (ch->pos + 2u > ch->end_offset) {
            if (restart_loop(ch) == 0) {
                return ch->hold != 0u ? ch->last_sample : 0;
            }
        }
        sample = pcm16_sample(ram, ch->source_addr + ch->pos);
        ch->pos += 2u;
    } else if (ch->format == 2u) {
        sample = adpcm_sample(ch, ram);
    } else {
        sample = 0;
    }
    ch->last_sample = sample;
    return sample;
}

static void channel_mix(nds_spu_channel_t *ch, const uint8_t *ram,
                        int32_t *left, int32_t *right)
{
    int16_t sample;
    int32_t scaled;
    unsigned vol;
    unsigned div_shift;
    unsigned pan;

    if (ch->active == 0u) {
        return;
    }
    sample = channel_next(ch, ram);
    vol = ch->control & 0x7Fu;
    div_shift = ((ch->control >> 8) & 3u);
    div_shift = div_shift == 0u ? 0u : div_shift == 1u ? 1u
              : div_shift == 2u ? 2u : 4u;
    pan = (ch->control >> 16) & 0x7Fu;
    scaled = ((int32_t)sample * (int32_t)vol) / 127;
    scaled >>= (int)div_shift;
    *left += (scaled * (int32_t)(127u - pan)) / 127;
    *right += (scaled * (int32_t)pan) / 127;
}

void nds_audio_mix_32k(nds_audio_t *audio, const uint8_t *main_ram,
                       int16_t *out, unsigned frames)
{
    unsigned i;
    unsigned ch;

    if (audio == NULL || out == NULL) {
        return;
    }
    for (i = 0u; i < frames; ++i) {
        int32_t left = 0;
        int32_t right = 0;
        int32_t master = (int32_t)(audio->soundcnt & 0x7Fu);

        for (ch = 0u; ch < NDS_SPU_CHANNELS; ++ch) {
            channel_mix(&audio->ch[ch], main_ram, &left, &right);
        }
        if (audio->enabled == 0u || (audio->soundcnt & 0x8000u) == 0u) {
            master = 0;
        }
        left = (left * master) / 127;
        right = (right * master) / 127;
        if (left > 32767) {
            left = 32767;
        } else if (left < -32768) {
            left = -32768;
        }
        if (right > 32767) {
            right = 32767;
        } else if (right < -32768) {
            right = -32768;
        }
        out[i * 2u] = (int16_t)left;
        out[i * 2u + 1u] = (int16_t)right;
    }
}
