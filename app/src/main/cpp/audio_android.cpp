// Backend suara Android: AAudio (API 26+), mono 16-bit, callback data
#include <aaudio/AAudio.h>
#include "audio.h"

static aaudio_data_callback_result_t cb(AAudioStream*, void* user, void* data, int32_t frames) {
    static_cast<Audio*>(user)->render(static_cast<int16_t*>(data), frames); return AAUDIO_CALLBACK_RESULT_CONTINUE;
}
bool Audio::start() {
    if (stream) return true; AAudioStreamBuilder* b = nullptr;
    if (AAudio_createStreamBuilder(&b) != AAUDIO_OK) return false;
    AAudioStreamBuilder_setFormat(b, AAUDIO_FORMAT_PCM_I16); AAudioStreamBuilder_setChannelCount(b, 1); AAudioStreamBuilder_setSampleRate(b, RATE);
    AAudioStreamBuilder_setPerformanceMode(b, AAUDIO_PERFORMANCE_MODE_LOW_LATENCY); AAudioStreamBuilder_setDataCallback(b, cb, this);
    AAudioStream* s = nullptr; aaudio_result_t r = AAudioStreamBuilder_openStream(b, &s); AAudioStreamBuilder_delete(b);
    if (r != AAUDIO_OK || !s) return false; stream = s; return AAudioStream_requestStart(s) == AAUDIO_OK;
}
void Audio::stop() {
    if (!stream) return; AAudioStream* s = static_cast<AAudioStream*>(stream); AAudioStream_requestStop(s); AAudioStream_close(s); stream = nullptr;
}
