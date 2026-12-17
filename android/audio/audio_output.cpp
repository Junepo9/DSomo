#include "audio_output.h"

#include <cstring>

#include "nds_log.h"

namespace dsomo {

AudioOutput::AudioOutput() noexcept
    : aaudio_stream_(nullptr), sl_engine_(nullptr), sl_output_mix_(nullptr),
      sl_player_(nullptr), sl_play_(nullptr), sl_queue_(nullptr),
      sl_buffers_{}, sl_next_buffer_(0u), ring_(nullptr),
      backend_(kBackendNone)
{
}

AudioOutput::~AudioOutput() noexcept
{
    stop();
}

const char *AudioOutput::backendName() const noexcept
{
    switch (backend_) {
    case kBackendAAudioExclusive:
        return "AAudio low-latency (exclusive)";
    case kBackendAAudioShared:
        return "AAudio (shared)";
    case kBackendOpenSL:
        return "OpenSL ES";
    default:
        return "none";
    }
}

bool AudioOutput::start(AudioRing *ring) noexcept
{
    if (ring == nullptr) {
        return false;
    }
    stop();
    ring_ = ring;
    if (startAAudio(true)) {
        return true;
    }
    if (startAAudio(false)) {
        return true;
    }
    if (startOpenSL()) {
        return true;
    }
    ring_ = nullptr;
    return false;
}

void AudioOutput::stop() noexcept
{
    stopAAudio();
    stopOpenSL();
    backend_ = kBackendNone;
    ring_ = nullptr;
}

void AudioOutput::fill(int16_t *dst, uint32_t frames) noexcept
{
    if (dst == nullptr || frames == 0u) {
        return;
    }
    if (ring_ == nullptr) {
        std::memset(dst, 0, frames * 2u * sizeof(int16_t));
        return;
    }
    ring_->read(dst, frames);
}

} // namespace dsomo
