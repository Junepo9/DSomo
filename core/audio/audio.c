#include "audio/audio.h"

#include <stddef.h>

void nds_audio_init(nds_audio_t *audio)
{
    if (audio == NULL) {
        return;
    }
    audio->sample_rate = NDS_SPU_SAMPLE_RATE;
    audio->channels = NDS_SPU_CHANNELS;
    audio->enabled = 1;
    audio->capture_pending = 0;
}

void nds_audio_reset(nds_audio_t *audio)
{
    nds_audio_init(audio);
}
