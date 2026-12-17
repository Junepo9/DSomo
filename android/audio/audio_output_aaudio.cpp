#include "audio_output.h"

#include <aaudio/AAudio.h>

#include "nds_log.h"

namespace dsomo {

namespace {

aaudio_data_callback_result_t onAudioData(AAudioStream *stream,
                                          void *userData, void *audioData,
                                          int32_t numFrames) noexcept
{
    (void)stream;
    AudioOutput *output = static_cast<AudioOutput *>(userData);
    if (output != nullptr && audioData != nullptr && numFrames > 0) {
        output->fill(static_cast<int16_t *>(audioData),
                     static_cast<uint32_t>(numFrames));
    }
    return AAUDIO_CALLBACK_RESULT_CONTINUE;
}

void onAudioError(AAudioStream *stream, void *userData,
                  aaudio_result_t error) noexcept
{
    (void)stream;
    (void)userData;
    (void)error;
    NDS_LOGW("AAudio stream error: %d", static_cast<int>(error));
}

} // namespace

bool AudioOutput::startAAudio(bool exclusive) noexcept
{
    AAudioStreamBuilder *builder = nullptr;
    AAudioStream *stream = nullptr;

    if (AAudio_createStreamBuilder(&builder) != AAUDIO_OK ||
        builder == nullptr) {
        return false;
    }
    AAudioStreamBuilder_setDirection(builder, AAUDIO_DIRECTION_OUTPUT);
    AAudioStreamBuilder_setPerformanceMode(
        builder, AAUDIO_PERFORMANCE_MODE_LOW_LATENCY);
    AAudioStreamBuilder_setSharingMode(
        builder, exclusive ? AAUDIO_SHARING_MODE_EXCLUSIVE
                           : AAUDIO_SHARING_MODE_SHARED);
    AAudioStreamBuilder_setSampleRate(builder, 48000);
    AAudioStreamBuilder_setChannelCount(builder, 2);
    AAudioStreamBuilder_setFormat(builder, AAUDIO_FORMAT_PCM_I16);
    AAudioStreamBuilder_setUsage(builder, AAUDIO_USAGE_GAME);
    AAudioStreamBuilder_setContentType(builder, AAUDIO_CONTENT_TYPE_MUSIC);
    AAudioStreamBuilder_setDataCallback(builder, onAudioData, this);
    AAudioStreamBuilder_setErrorCallback(builder, onAudioError, this);
    AAudioStreamBuilder_setBufferCapacityInFrames(builder, 1024);

    const aaudio_result_t open_rc = AAudioStreamBuilder_openStream(
        builder, &stream);
    AAudioStreamBuilder_delete(builder);
    if (open_rc != AAUDIO_OK || stream == nullptr) {
        return false;
    }
    const int32_t burst = AAudioStream_getFramesPerBurst(stream);
    if (burst > 0) {
        (void)AAudioStream_setBufferSizeInFrames(stream, burst * 2);
    }
    if (AAudioStream_requestStart(stream) != AAUDIO_OK) {
        AAudioStream_close(stream);
        return false;
    }
    aaudio_stream_ = stream;
    backend_ = exclusive ? kBackendAAudioExclusive : kBackendAAudioShared;
    NDS_LOGI("Audio backend: %s (burst=%d, capacity=%d)", backendName(),
             static_cast<int>(burst),
             static_cast<int>(AAudioStream_getBufferCapacityInFrames(stream)));
    return true;
}

void AudioOutput::stopAAudio() noexcept
{
    if (aaudio_stream_ == nullptr) {
        return;
    }
    AAudioStream *stream = static_cast<AAudioStream *>(aaudio_stream_);
    (void)AAudioStream_requestStop(stream);
    (void)AAudioStream_close(stream);
    aaudio_stream_ = nullptr;
}

} // namespace dsomo
