#ifndef DSOMO_AUDIO_H
#define DSOMO_AUDIO_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

#define NDS_SPU_CHANNELS      16u
#define NDS_SPU_SAMPLE_RATE   32768u

/* 16-channel SPU context. Channel registers and mixing land in Phase 2. */
typedef struct nds_audio_t {
    uint32_t sample_rate;
    uint32_t channels;
    uint8_t enabled;
    uint32_t capture_pending;
} nds_audio_t;

void nds_audio_init(nds_audio_t *audio);
void nds_audio_reset(nds_audio_t *audio);


#ifdef __cplusplus
}
#endif
#endif
