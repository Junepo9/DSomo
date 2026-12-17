#include "audio/audio.h"

#include <stddef.h>
#include <string.h>

void nds_audio_init(nds_audio_t *audio)
{
    if (audio == NULL) {
        return;
    }
    memset(audio, 0, sizeof(*audio));
    audio->sample_rate = NDS_SPU_SAMPLE_RATE;
    audio->channels = NDS_SPU_CHANNELS;
    audio->enabled = 1;
    audio->soundcnt = 0x807Fu; /* Master enable, master volume 127. */
    audio->soundbias = 0x0200u;
}

void nds_audio_reset(nds_audio_t *audio)
{
    nds_audio_init(audio);
}
