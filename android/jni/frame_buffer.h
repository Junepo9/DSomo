#ifndef DSOMO_FRAME_BUFFER_H
#define DSOMO_FRAME_BUFFER_H

#include <atomic>
#include <cstdint>

namespace dsomo {

/*
 * Two presentation buffers with per-buffer ownership:
 *   0 = free, 1 = writer (emulation thread), 2 = reader (GL thread).
 * The writer publishes a buffer only after filling it and never reuses the
 * buffer the reader currently owns. If the GL thread is still reading, the
 * producer skips that presentation instead of blocking either thread.
 */
class FrameDoubleBuffer {
public:
    FrameDoubleBuffer() noexcept;
    ~FrameDoubleBuffer() noexcept;

    bool initialize() noexcept;
    bool publish(const uint32_t *source) noexcept;
    uint32_t *acquire() noexcept;
    void release() noexcept;

    FrameDoubleBuffer(const FrameDoubleBuffer &) = delete;
    FrameDoubleBuffer &operator=(const FrameDoubleBuffer &) = delete;

private:
    uint32_t *buffers_[2];
    std::atomic<int> lock_[2];
    std::atomic<int> latest_;
    int last_published_;
    int held_;
};

} // namespace dsomo

#endif
