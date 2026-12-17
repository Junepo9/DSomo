#ifndef DSOMO_AUDIO_RING_H
#define DSOMO_AUDIO_RING_H

#include <atomic>
#include <cstdint>

namespace dsomo {

/*
 * Lock-free single-producer/single-consumer ring of interleaved stereo PCM16
 * frames. The emulation thread writes one video frame of audio (800 frames at
 * 48 kHz); the real-time audio callback consumes small bursts and gets silence
 * on underrun. Capacity is a power of two frames and intentionally small
 * (2048 frames = ~43 ms) to bound buffering latency.
 */
class AudioRing {
public:
    static constexpr uint32_t kCapacity = 2048u;

    AudioRing() noexcept;
    ~AudioRing() noexcept = default;

    /* Returns the number of frames actually written (drops when full). */
    uint32_t write(const int16_t *interleaved, uint32_t frames) noexcept;
    /* Reads up to `frames`, filling any underrun with silence. */
    void read(int16_t *interleaved, uint32_t frames) noexcept;
    uint32_t available() const noexcept;

    AudioRing(const AudioRing &) = delete;
    AudioRing &operator=(const AudioRing &) = delete;

private:
    int16_t samples_[kCapacity * 2u];
    std::atomic<uint32_t> head_;
    std::atomic<uint32_t> tail_;
};

} // namespace dsomo

#endif
