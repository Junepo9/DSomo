#include "audio_output.h"

#include <cstring>

#include "nds_log.h"

namespace dsomo {

void AudioOutput::onOpenSlBufferQueue(SLAndroidSimpleBufferQueueItf queue,
                                      void *context) noexcept
{
    AudioOutput *output = static_cast<AudioOutput *>(context);
    if (output == nullptr || queue == nullptr) {
        return;
    }
    const uint32_t index = output->sl_next_buffer_;
    int16_t *buffer = output->sl_buffers_[index];
    output->fill(buffer, kSlFrames);
    output->sl_next_buffer_ = index ^ 1u;
    (void)(*queue)->Enqueue(queue, buffer,
                            kSlFrames * 2u * sizeof(int16_t));
}

bool AudioOutput::startOpenSL() noexcept
{
    SLObjectItf engine_object = nullptr;
    SLEngineItf engine = nullptr;
    SLObjectItf output_mix_object = nullptr;
    SLObjectItf player_object = nullptr;
    SLPlayItf play = nullptr;
    SLAndroidSimpleBufferQueueItf queue = nullptr;
    SLresult rc;

    rc = slCreateEngine(&engine_object, 0, nullptr, 0, nullptr, nullptr);
    if (rc != SL_RESULT_SUCCESS || engine_object == nullptr) {
        return false;
    }
    sl_engine_ = engine_object;
    rc = (*engine_object)->Realize(engine_object, SL_BOOLEAN_FALSE);
    if (rc != SL_RESULT_SUCCESS ||
        (*engine_object)->GetInterface(engine_object, SL_IID_ENGINE,
                                       &engine) != SL_RESULT_SUCCESS) {
        stopOpenSL();
        return false;
    }
    rc = (*engine)->CreateOutputMix(engine, &output_mix_object, 0, nullptr,
                                    nullptr);
    if (rc != SL_RESULT_SUCCESS || output_mix_object == nullptr) {
        stopOpenSL();
        return false;
    }
    sl_output_mix_ = output_mix_object;
    if ((*output_mix_object)->Realize(output_mix_object, SL_BOOLEAN_FALSE) !=
        SL_RESULT_SUCCESS) {
        stopOpenSL();
        return false;
    }

    SLDataLocator_AndroidSimpleBufferQueue loc_bq = {
        SL_DATALOCATOR_ANDROIDSIMPLEBUFFERQUEUE, 2
    };
    SLDataFormat_PCM format;
    std::memset(&format, 0, sizeof(format));
    format.formatType = SL_DATAFORMAT_PCM;
    format.numChannels = 2;
    format.samplesPerSec = SL_SAMPLINGRATE_48;
    format.bitsPerSample = SL_PCMSAMPLEFORMAT_FIXED_16;
    format.containerSize = SL_PCMSAMPLEFORMAT_FIXED_16;
    format.channelMask = SL_SPEAKER_FRONT_LEFT | SL_SPEAKER_FRONT_RIGHT;
    format.endianness = SL_BYTEORDER_LITTLEENDIAN;
    SLDataSource source = {&loc_bq, &format};
    SLDataLocator_OutputMix loc_outmix = {
        SL_DATALOCATOR_OUTPUTMIX, output_mix_object
    };
    SLDataSink sink = {&loc_outmix, nullptr};
    const SLInterfaceID ids[1] = {SL_IID_ANDROIDSIMPLEBUFFERQUEUE};
    const SLboolean required[1] = {SL_BOOLEAN_TRUE};

    rc = (*engine)->CreateAudioPlayer(engine, &player_object, &source, &sink,
                                      1, ids, required);
    if (rc != SL_RESULT_SUCCESS || player_object == nullptr) {
        stopOpenSL();
        return false;
    }
    sl_player_ = player_object;
    if ((*player_object)->Realize(player_object, SL_BOOLEAN_FALSE) !=
            SL_RESULT_SUCCESS ||
        (*player_object)->GetInterface(player_object, SL_IID_PLAY, &play) !=
            SL_RESULT_SUCCESS ||
        (*player_object)->GetInterface(
            player_object, SL_IID_ANDROIDSIMPLEBUFFERQUEUE, &queue) !=
            SL_RESULT_SUCCESS) {
        stopOpenSL();
        return false;
    }
    sl_play_ = play;
    sl_queue_ = queue;
    if ((*queue)->RegisterCallback(queue, onOpenSlBufferQueue, this) !=
        SL_RESULT_SUCCESS) {
        stopOpenSL();
        return false;
    }

    sl_next_buffer_ = 0u;
    fill(sl_buffers_[0], kSlFrames);
    fill(sl_buffers_[1], kSlFrames);
    if ((*queue)->Enqueue(queue, sl_buffers_[0],
                          kSlFrames * 2u * sizeof(int16_t)) !=
            SL_RESULT_SUCCESS ||
        (*queue)->Enqueue(queue, sl_buffers_[1],
                          kSlFrames * 2u * sizeof(int16_t)) !=
            SL_RESULT_SUCCESS) {
        stopOpenSL();
        return false;
    }
    if ((*play)->SetPlayState(play, SL_PLAYSTATE_PLAYING) != SL_RESULT_SUCCESS) {
        stopOpenSL();
        return false;
    }
    backend_ = kBackendOpenSL;
    NDS_LOGI("Audio backend: OpenSL ES (buffers=%u frames)", kSlFrames);
    return true;
}

void AudioOutput::stopOpenSL() noexcept
{
    if (sl_play_ != nullptr) {
        (void)(*sl_play_)->SetPlayState(sl_play_, SL_PLAYSTATE_STOPPED);
        sl_play_ = nullptr;
    }
    if (sl_queue_ != nullptr) {
        (void)(*sl_queue_)->Clear(sl_queue_);
        sl_queue_ = nullptr;
    }
    if (sl_player_ != nullptr) {
        (*sl_player_)->Destroy(sl_player_);
        sl_player_ = nullptr;
    }
    if (sl_output_mix_ != nullptr) {
        (*sl_output_mix_)->Destroy(sl_output_mix_);
        sl_output_mix_ = nullptr;
    }
    if (sl_engine_ != nullptr) {
        (*sl_engine_)->Destroy(sl_engine_);
        sl_engine_ = nullptr;
    }
}

} // namespace dsomo
