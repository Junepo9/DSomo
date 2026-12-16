#ifndef DSOMO_INPUT_QUEUE_H
#define DSOMO_INPUT_QUEUE_H

#include <atomic>
#include <cstdint>

namespace dsomo {

struct InputEvent {
    uint32_t keys;
    uint16_t touch_x;
    uint16_t touch_y;
    uint8_t touch_down;
    uint8_t reserved[3];
};

/*
 * Bounded single-producer/single-consumer queue between the Android UI thread
 * and the emulation thread. Full queues drop the newest event instead of
 * blocking the UI.
 */
class InputQueue {
public:
    static constexpr uint32_t kCapacity = 64;

    InputQueue();
    bool push(uint32_t keys, uint16_t touch_x, uint16_t touch_y,
              uint8_t touch_down) noexcept;
    bool pop(InputEvent *event) noexcept;

    InputQueue(const InputQueue &) = delete;
    InputQueue &operator=(const InputQueue &) = delete;

private:
    static uint32_t nextIndex(uint32_t index) noexcept
    {
        return (index + 1u) % kCapacity;
    }

    InputEvent events_[kCapacity];
    std::atomic<uint32_t> head_;
    std::atomic<uint32_t> tail_;
};

} // namespace dsomo

#endif
