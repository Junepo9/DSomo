#ifndef DSOMO_AUDIO_OUTPUT_H
#define DSOMO_AUDIO_OUTPUT_H

#include <cstdint>

#include <SLES/OpenSLES.h>
#include <SLES/OpenSLES_Android.h>

#include "audio_ring.h"

namespace dsomo {

/*
 * Android audio sink: AAudio in exclusive low-latency mode (target <30 ms),
 * with shared AAudio and OpenSL ES buffer-queue fallbacks. The real-time
 * callback only pulls from AudioRing; the JNI emulation thread is the sole
 * producer.
 */
class AudioOutput {
public:
    enum Backend {
        kBackendNone = 0,
        kBackendAAudioExclusive = 1,
        kBackendAAudioShared = 2,
        kBackendOpenSL = 3
    };

    AudioOutput() noexcept;
    ~AudioOutput() noexcept;

    bool start(AudioRing *ring) noexcept;
    void stop() noexcept;
    Backend backend() const noexcept { return backend_; }
    const char *backendName() const noexcept;
    bool running() const noexcept { return backend_ != kBackendNone; }

    /* Called from the real-time callback thread. */
    void fill(int16_t *dst, uint32_t frames) noexcept;

    AudioOutput(const AudioOutput &) = delete;
    AudioOutput &operator=(const AudioOutput &) = delete;

private:
    static constexpr uint32_t kSlFrames = 256u;
    static void onOpenSlBufferQueue(SLAndroidSimpleBufferQueueItf queue,
                                    void *context) noexcept;

    bool startAAudio(bool exclusive) noexcept;
    void stopAAudio() noexcept;
    bool startOpenSL() noexcept;
    void stopOpenSL() noexcept;

    void *aaudio_stream_;
    SLObjectItf sl_engine_;
    SLObjectItf sl_output_mix_;
    SLObjectItf sl_player_;
    SLPlayItf sl_play_;
    SLAndroidSimpleBufferQueueItf sl_queue_;
    int16_t sl_buffers_[2][kSlFrames * 2u];
    uint32_t sl_next_buffer_;
    AudioRing *ring_;
    Backend backend_;
};

} // namespace dsomo

#endif
