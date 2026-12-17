#ifndef DSOMO_AUDIO_H
#define DSOMO_AUDIO_H

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

#define NDS_SPU_CHANNELS      16u
#define NDS_SPU_SAMPLE_RATE   32768u
#define NDS_SPU_OUTPUT_RATE   48000u
#define NDS_AUDIO_FRAMES_PER_VIDEO_FRAME 800u
#define NDS_AUDIO_IO_BASE     0x400u
#define NDS_AUDIO_IO_END      0x540u

typedef struct nds_spu_channel_t {
    /* Software-visible channel registers. */
    uint32_t control;
    uint32_t source_addr;
    uint16_t timer;
    uint16_t loop_start;
    uint32_t length;
    /* Runtime mixer/decoder state. */
    uint8_t active;
    uint8_t format;
    uint8_t hold;
    uint8_t repeat_mode;
    uint8_t adpcm_header;
    uint8_t adpcm_high_nibble;
    uint8_t adpcm_index;
    uint16_t reserved;
    int16_t adpcm_pred;
    uint32_t pos;
    uint32_t loop_offset;
    uint32_t end_offset;
    int16_t last_sample;
} nds_spu_channel_t;

typedef struct nds_audio_t {
    uint32_t sample_rate;
    uint32_t channels;
    uint8_t enabled;
    uint32_t capture_pending;
    nds_spu_channel_t ch[NDS_SPU_CHANNELS];
    uint16_t soundcnt;
    uint16_t soundbias;
    uint32_t capture_regs[5];
    /* 32 kHz to 48 kHz exact rational phase: 256/375 per output frame. */
    uint32_t resample_phase;
    int16_t held_left;
    int16_t held_right;
    uint8_t held_valid;
} nds_audio_t;

void nds_audio_init(nds_audio_t *audio);
void nds_audio_reset(nds_audio_t *audio);

/* ARM7 sound register file dispatch (0x04000400..0x0400053F). */
int nds_audio_handles_io(uint32_t off);
uint32_t nds_audio_io_read(const nds_audio_t *audio, uint32_t off,
                           unsigned size);
void nds_audio_io_write(nds_audio_t *audio, uint32_t off, uint32_t value,
                        unsigned size);

/* Mix 16 channels at 32768 Hz into interleaved signed 16-bit stereo. */
void nds_audio_mix_32k(nds_audio_t *audio, const uint8_t *main_ram,
                       int16_t *out, unsigned frames);

/* Resample the 32768 Hz SPU stream to 48000 Hz for Android audio output. */
void nds_audio_mix_48k(nds_audio_t *audio, const uint8_t *main_ram,
                       int16_t *out, unsigned frames);

#ifdef __cplusplus
}
#endif
#endif
