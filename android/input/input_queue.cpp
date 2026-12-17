#include "input_queue.h"

namespace dsomo {

InputQueue::InputQueue() : head_(0), tail_(0) {}

bool InputQueue::push(uint32_t keys, uint16_t touch_x, uint16_t touch_y,
                      uint8_t touch_down) noexcept
{
    const uint32_t head = head_.load(std::memory_order_relaxed);
    const uint32_t next = nextIndex(head);
    if (next == tail_.load(std::memory_order_acquire)) {
        return false;
    }
    InputEvent &event = events_[head];
    event.keys = keys;
    event.touch_x = touch_x;
    event.touch_y = touch_y;
    event.touch_down = touch_down != 0u ? 1u : 0u;
    event.reserved[0] = 0;
    event.reserved[1] = 0;
    event.reserved[2] = 0;
    head_.store(next, std::memory_order_release);
    return true;
}

bool InputQueue::pop(InputEvent *event) noexcept
{
    if (event == nullptr) {
        return false;
    }
    const uint32_t tail = tail_.load(std::memory_order_relaxed);
    if (tail == head_.load(std::memory_order_acquire)) {
        return false;
    }
    *event = events_[tail];
    tail_.store(nextIndex(tail), std::memory_order_release);
    return true;
}

} // namespace dsomo
