#include "frame_buffer.h"

#include <cstdlib>
#include <cstring>
#include <new>

#include "gpu/gpu.h"
#include "nds_log.h"

namespace dsomo {

namespace {

void *alignedAlloc(size_t alignment, size_t size) noexcept
{
    if (alignment < sizeof(void *)) {
        alignment = sizeof(void *);
    }
    void *raw = std::malloc(size + alignment + sizeof(void *));
    if (raw == nullptr) {
        return nullptr;
    }
    const uintptr_t base = reinterpret_cast<uintptr_t>(raw) + sizeof(void *);
    const uintptr_t aligned =
        (base + (alignment - 1u)) & ~static_cast<uintptr_t>(alignment - 1u);
    *reinterpret_cast<void **>(aligned - sizeof(void *)) = raw;
    return reinterpret_cast<void *>(aligned);
}

void alignedFree(void *ptr) noexcept
{
    if (ptr == nullptr) {
        return;
    }
    std::free(*(reinterpret_cast<void **>(ptr) - 1));
}

} // namespace

FrameDoubleBuffer::FrameDoubleBuffer() noexcept
    : buffers_{nullptr, nullptr}, last_published_(1), held_(-1)
{
    std::atomic_init(&lock_[0], 0);
    std::atomic_init(&lock_[1], 0);
    std::atomic_init(&latest_, -1);
}

FrameDoubleBuffer::~FrameDoubleBuffer() noexcept
{
    alignedFree(buffers_[0]);
    alignedFree(buffers_[1]);
}

bool FrameDoubleBuffer::initialize() noexcept
{
    buffers_[0] =
        static_cast<uint32_t *>(alignedAlloc(64, NDS_FRAMEBUFFER_BYTES));
    buffers_[1] =
        static_cast<uint32_t *>(alignedAlloc(64, NDS_FRAMEBUFFER_BYTES));
    return buffers_[0] != nullptr && buffers_[1] != nullptr;
}

bool FrameDoubleBuffer::publish(const uint32_t *source) noexcept
{
    if (source == nullptr) {
        return false;
    }
    for (int attempt = 0; attempt < 2; ++attempt) {
        const int index = (last_published_ + 1 + attempt) & 1;
        int expected = 0;
        if (!lock_[index].compare_exchange_strong(
                expected, 1, std::memory_order_acquire,
                std::memory_order_relaxed)) {
            continue;
        }
        std::memcpy(buffers_[index], source, NDS_FRAMEBUFFER_BYTES);
        latest_.store(index, std::memory_order_release);
        lock_[index].store(0, std::memory_order_release);
        last_published_ = index;
        return true;
    }
    NDS_LOGW("presentation skipped: GL thread still owns both buffers");
    return false;
}

uint32_t *FrameDoubleBuffer::acquire() noexcept
{
    for (int attempt = 0; attempt < 4; ++attempt) {
        const int index = latest_.load(std::memory_order_acquire);
        if (index < 0) {
            return nullptr;
        }
        int expected = 0;
        if (lock_[index].compare_exchange_strong(
                expected, 2, std::memory_order_acquire,
                std::memory_order_relaxed)) {
            held_ = index;
            return buffers_[index];
        }
    }
    return nullptr;
}

void FrameDoubleBuffer::release() noexcept
{
    if (held_ >= 0) {
        lock_[held_].store(0, std::memory_order_release);
        held_ = -1;
    }
}

} // namespace dsomo
