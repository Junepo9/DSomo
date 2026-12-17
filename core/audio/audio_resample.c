#include "audio/audio.h"

#include <stddef.h>

void nds_audio_mix_48k(nds_audio_t *audio, const uint8_t *main_ram,
                       int16_t *out, unsigned frames)
{
    unsigned i;

    if (audio == NULL || out == NULL) {
        return;
    }
    for (i = 0u; i < frames; ++i) {
        int16_t next[2];
        if (audio->held_valid == 0u) {
            nds_audio_mix_32k(audio, main_ram, next, 1u);
            audio->held_left = next[0];
            audio->held_right = next[1];
            audio->held_valid = 1u;
            audio->resample_phase = 0u;
        } else {
            audio->resample_phase += 256u;
            while (audio->resample_phase >= 375u) {
                audio->resample_phase -= 375u;
                nds_audio_mix_32k(audio, main_ram, next, 1u);
                audio->held_left = next[0];
                audio->held_right = next[1];
            }
        }
        out[i * 2u] = audio->held_left;
        out[i * 2u + 1u] = audio->held_right;
    }
}
