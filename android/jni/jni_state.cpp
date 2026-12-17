#include "jni_state.h"

#include <atomic>
#include <cstdlib>
#include <new>

#include "audio/audio.h"
#include "audio_output.h"
#include "frame_buffer.h"
#include "input_queue.h"
#include "nds/nds.h"
#include "nds_log.h"

namespace {

struct JniState {
    nds_t *core;
    dsomo::FrameDoubleBuffer framebuffer;
    dsomo::InputQueue input_queue;
    dsomo::AudioRing audio_ring;
    dsomo::AudioOutput audio_output;

    JniState() noexcept
        : core(nullptr), framebuffer(), input_queue(), audio_ring(),
          audio_output()
    {
    }

    ~JniState() noexcept
    {
        audio_output.stop();
        nds_destroy(core);
        core = nullptr;
    }

    JniState(const JniState &) = delete;
    JniState &operator=(const JniState &) = delete;
};

JniState *createState() noexcept
{
    void *memory = std::malloc(sizeof(JniState));
    if (memory == nullptr) {
        return nullptr;
    }
    /* Placement new avoids libc++'s operator new dependency. */
    return new (memory) JniState();
}

void destroyState(JniState *state) noexcept
{
    if (state == nullptr) {
        return;
    }
    state->~JniState();
    std::free(state);
}

std::atomic<JniState *> g_state{nullptr};

JniState *loadState() noexcept
{
    return g_state.load(std::memory_order_acquire);
}

} // namespace

int nds_jni_init() noexcept
{
    if (loadState() != nullptr) {
        return NDS_OK;
    }
    JniState *state = createState();
    if (state == nullptr) {
        return NDS_ERR_OUT_OF_MEMORY;
    }
    state->core = nds_create();
    if (state->core == nullptr) {
        destroyState(state);
        return NDS_ERR_OUT_OF_MEMORY;
    }
    if (!state->framebuffer.initialize() ||
        !state->framebuffer.publish(nds_get_framebuffer(state->core))) {
        destroyState(state);
        return NDS_ERR_OUT_OF_MEMORY;
    }
    if (!state->audio_output.start(&state->audio_ring)) {
        NDS_LOGW("no Android audio backend available; running silent");
    }
    JniState *expected = nullptr;
    if (!g_state.compare_exchange_strong(expected, state,
                                         std::memory_order_release,
                                         std::memory_order_acquire)) {
        destroyState(state);
        return NDS_OK;
    }
    return NDS_OK;
}

int nds_jni_destroy() noexcept
{
    JniState *state = g_state.exchange(nullptr, std::memory_order_acq_rel);
    destroyState(state);
    return NDS_OK;
}

int nds_jni_load_rom(const uint8_t *rom_data, size_t rom_size) noexcept
{
    JniState *state = loadState();
    if (state == nullptr) {
        return NDS_ERR_INVALID_STATE;
    }
    return nds_load_rom(state->core, rom_data, rom_size);
}

int nds_jni_run_frame() noexcept
{
    JniState *state = loadState();
    if (state == nullptr) {
        return NDS_ERR_INVALID_STATE;
    }

    dsomo::InputEvent event;
    while (state->input_queue.pop(&event)) {
        const int rc = nds_set_input(state->core, event.keys, event.touch_x,
                                     event.touch_y, event.touch_down);
        if (rc != NDS_OK) {
            NDS_LOGW("input event rejected by core: %d", rc);
        }
    }

    const int rc = nds_run_frame(state->core);
    if (rc != NDS_OK) {
        return rc;
    }
    {
        int16_t pcm[NDS_AUDIO_FRAMES_PER_VIDEO_FRAME * 2u];
        nds_audio_mix_48k(&state->core->audio, state->core->bus.main_ram, pcm,
                          NDS_AUDIO_FRAMES_PER_VIDEO_FRAME);
        (void)state->audio_ring.write(pcm,
                                      NDS_AUDIO_FRAMES_PER_VIDEO_FRAME);
    }
    const uint32_t *frame = nds_get_framebuffer(state->core);
    if (!state->framebuffer.publish(frame)) {
        NDS_LOGW("frame %llu was not presented",
                 static_cast<unsigned long long>(state->core->frame_count));
    }
    return NDS_OK;
}

int nds_jni_set_input(uint32_t keys, uint16_t touch_x, uint16_t touch_y,
                      uint8_t touch_down) noexcept
{
    JniState *state = loadState();
    if (state == nullptr) {
        return NDS_ERR_INVALID_STATE;
    }
    if (touch_down != 0u &&
        (touch_x >= NDS_TOUCH_WIDTH || touch_y >= NDS_TOUCH_HEIGHT)) {
        return NDS_ERR_INVALID_ARG;
    }
    if (!state->input_queue.push(keys, touch_x, touch_y, touch_down)) {
        return NDS_ERR_QUEUE_FULL;
    }
    return NDS_OK;
}

uint32_t *nds_jni_acquire_framebuffer() noexcept
{
    JniState *state = loadState();
    if (state == nullptr) {
        return nullptr;
    }
    return state->framebuffer.acquire();
}

void nds_jni_release_framebuffer() noexcept
{
    JniState *state = loadState();
    if (state != nullptr) {
        state->framebuffer.release();
    }
}
