#include "audio_ring.h"

#include <cstring>

namespace dsomo {

AudioRing::AudioRing() noexcept : samples_{}, head_(0u), tail_(0u) {}

uint32_t AudioRing::available() const noexcept
{
    const uint32_t head = head_.load(std::memory_order_acquire);
    const uint32_t tail = tail_.load(std::memory_order_acquire);
    return head - tail;
}

uint32_t AudioRing::write(const int16_t *interleaved,
                          uint32_t frames) noexcept
{
    if (interleaved == nullptr || frames == 0u) {
        return 0u;
    }
    const uint32_t tail = tail_.load(std::memory_order_acquire);
    uint32_t head = head_.load(std::memory_order_relaxed);
    const uint32_t free_frames = kCapacity - (head - tail);
    if (frames > free_frames) {
        frames = free_frames;
    }
    for (uint32_t i = 0u; i < frames; ++i) {
        const uint32_t index = ((head + i) & (kCapacity - 1u)) * 2u;
        samples_[index] = interleaved[i * 2u];
        samples_[index + 1u] = interleaved[i * 2u + 1u];
    }
    head += frames;
    head_.store(head, std::memory_order_release);
    return frames;
}

void AudioRing::read(int16_t *interleaved, uint32_t frames) noexcept
{
    if (interleaved == nullptr || frames == 0u) {
        return;
    }
    uint32_t tail = tail_.load(std::memory_order_relaxed);
    const uint32_t head = head_.load(std::memory_order_acquire);
    const uint32_t avail = head - tail;
    const uint32_t take = frames < avail ? frames : avail;
    for (uint32_t i = 0u; i < take; ++i) {
        const uint32_t index = ((tail + i) & (kCapacity - 1u)) * 2u;
        interleaved[i * 2u] = samples_[index];
        interleaved[i * 2u + 1u] = samples_[index + 1u];
    }
    if (take < frames) {
        std::memset(interleaved + take * 2u, 0,
                    (frames - take) * 2u * sizeof(int16_t));
    }
    tail += take;
    tail_.store(tail, std::memory_order_release);
}

} // namespace dsomo
