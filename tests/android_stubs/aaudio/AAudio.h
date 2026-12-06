// Tiruan AAudio (hanya cek sintaks audio_android.cpp di host; tanda tangan mengikuti NDK asli)
#pragma once
#include <cstdint>
typedef int32_t aaudio_result_t; typedef int32_t aaudio_format_t; typedef int32_t aaudio_performance_mode_t; typedef int32_t aaudio_data_callback_result_t;
struct AAudioStreamStruct; typedef AAudioStreamStruct AAudioStream; struct AAudioStreamBuilderStruct; typedef AAudioStreamBuilderStruct AAudioStreamBuilder;
#define AAUDIO_OK 0
#define AAUDIO_FORMAT_PCM_I16 1
#define AAUDIO_PERFORMANCE_MODE_LOW_LATENCY 12
#define AAUDIO_CALLBACK_RESULT_CONTINUE 0
typedef aaudio_data_callback_result_t (*AAudioStream_dataCallback)(AAudioStream*, void*, void*, int32_t);
inline aaudio_result_t AAudio_createStreamBuilder(AAudioStreamBuilder**) { return 0; }
inline void AAudioStreamBuilder_setFormat(AAudioStreamBuilder*, aaudio_format_t) {}
inline void AAudioStreamBuilder_setChannelCount(AAudioStreamBuilder*, int32_t) {}
inline void AAudioStreamBuilder_setSampleRate(AAudioStreamBuilder*, int32_t) {}
inline void AAudioStreamBuilder_setPerformanceMode(AAudioStreamBuilder*, aaudio_performance_mode_t) {}
inline void AAudioStreamBuilder_setDataCallback(AAudioStreamBuilder*, AAudioStream_dataCallback, void*) {}
inline aaudio_result_t AAudioStreamBuilder_openStream(AAudioStreamBuilder*, AAudioStream**) { return 0; }
inline aaudio_result_t AAudioStreamBuilder_delete(AAudioStreamBuilder*) { return 0; }
inline aaudio_result_t AAudioStream_requestStart(AAudioStream*) { return 0; }
inline aaudio_result_t AAudioStream_requestStop(AAudioStream*) { return 0; }
inline aaudio_result_t AAudioStream_close(AAudioStream*) { return 0; }
