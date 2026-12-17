#include <cstdint>
#include <cstdio>
#include <cstring>

#include "audio_ring.h"
#include "input_queue.h"

namespace {

int g_failures = 0;

void check(bool condition, const char *text, int line)
{
    if (!condition) {
        ++g_failures;
        std::fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, line, text);
    }
}

#define CHECK(cond) check((cond), #cond, __LINE__)

void testAudioRing()
{
    dsomo::AudioRing ring;
    int16_t input[4];
    int16_t output[8];
    int16_t ramp[2048 * 2];
    uint32_t i;

    CHECK(ring.available() == 0u);
    input[0] = 100;
    input[1] = -100;
    input[2] = 200;
    input[3] = -200;
    CHECK(ring.write(input, 2u) == 2u);
    CHECK(ring.available() == 2u);
    ring.read(output, 4u);
    CHECK(output[0] == 100 && output[1] == -100);
    CHECK(output[2] == 200 && output[3] == -200);
    CHECK(output[4] == 0 && output[5] == 0);
    CHECK(output[6] == 0 && output[7] == 0);
    CHECK(ring.available() == 0u);

    for (i = 0u; i < dsomo::AudioRing::kCapacity; ++i) {
        ramp[i * 2u] = static_cast<int16_t>(i);
        ramp[i * 2u + 1u] = static_cast<int16_t>(-static_cast<int32_t>(i));
    }
    CHECK(ring.write(ramp, dsomo::AudioRing::kCapacity) ==
          dsomo::AudioRing::kCapacity);
    CHECK(ring.write(ramp, 1u) == 0u);
    {
        int16_t first[256 * 2];
        ring.read(first, 256u);
        CHECK(first[0] == 0 && first[1] == 0);
        CHECK(first[255 * 2] == 255 && first[255 * 2 + 1] == -255);
    }
    CHECK(ring.write(ramp, 256u) == 256u);
    CHECK(ring.available() == dsomo::AudioRing::kCapacity);
    ring.read(output, 1u);
    CHECK(output[0] == 256 && output[1] == -256);
}

void testInputQueue()
{
    dsomo::InputQueue queue;
    dsomo::InputEvent event;
    uint32_t i;

    CHECK(!queue.pop(&event));
    CHECK(queue.push(0x123u, 10u, 20u, 1u));
    CHECK(queue.pop(&event));
    CHECK(event.keys == 0x123u);
    CHECK(event.touch_x == 10u && event.touch_y == 20u);
    CHECK(event.touch_down == 1u);
    CHECK(!queue.pop(&event));
    for (i = 0u; i < dsomo::InputQueue::kCapacity - 1u; ++i) {
        CHECK(queue.push(i, static_cast<uint16_t>(i),
                         static_cast<uint16_t>(i + 1u), 0u));
    }
    CHECK(!queue.push(999u, 0u, 0u, 1u));
    for (i = 0u; i < dsomo::InputQueue::kCapacity - 1u; ++i) {
        CHECK(queue.pop(&event));
        CHECK(event.keys == i);
        CHECK(event.touch_x == i);
        CHECK(event.touch_y == i + 1u);
        CHECK(event.touch_down == 0u);
    }
    CHECK(!queue.pop(&event));
}

} // namespace

int main()
{
    testAudioRing();
    testInputQueue();
    if (g_failures != 0) {
        std::fprintf(stderr, "dsomo_queue_test: %d checks failed\n", g_failures);
        return 1;
    }
    std::printf("dsomo_queue_test: all checks passed\n");
    return 0;
}
