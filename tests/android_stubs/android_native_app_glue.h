#pragma once
#include <cstdint>
#include <android/native_window.h>
struct ANativeActivity { const char* internalDataPath; };
struct AInputEvent;
struct android_app; struct android_poll_source { int32_t id; android_app* app; void (*process)(android_app*, android_poll_source*); };
struct android_app { void* userData; void (*onAppCmd)(android_app*, int32_t); int32_t (*onInputEvent)(android_app*, AInputEvent*); ANativeActivity* activity; ANativeWindow* window; int destroyRequested; };
enum { APP_CMD_INIT_WINDOW = 1, APP_CMD_TERM_WINDOW, APP_CMD_WINDOW_RESIZED, APP_CMD_LOST_FOCUS, APP_CMD_CONFIG_CHANGED, APP_CMD_PAUSE, APP_CMD_RESUME };
#define AINPUT_EVENT_TYPE_MOTION 2
#define AMOTION_EVENT_ACTION_MASK 0xff
#define AMOTION_EVENT_ACTION_POINTER_INDEX_MASK 0xff00
#define AMOTION_EVENT_ACTION_POINTER_INDEX_SHIFT 8
enum { AMOTION_EVENT_ACTION_DOWN = 0, AMOTION_EVENT_ACTION_UP = 1, AMOTION_EVENT_ACTION_MOVE = 2, AMOTION_EVENT_ACTION_CANCEL = 3, AMOTION_EVENT_ACTION_POINTER_DOWN = 5, AMOTION_EVENT_ACTION_POINTER_UP = 6 };
inline int32_t AInputEvent_getType(const AInputEvent*) { return 2; }
inline int32_t AMotionEvent_getAction(const AInputEvent*) { return 0; }
inline float AMotionEvent_getX(const AInputEvent*, size_t) { return 0; }
inline float AMotionEvent_getY(const AInputEvent*, size_t) { return 0; }
inline int32_t AMotionEvent_getPointerId(const AInputEvent*, size_t) { return 0; }
inline size_t AMotionEvent_getPointerCount(const AInputEvent*) { return 1; }
struct ALooper;
inline int ALooper_pollAll(int, int*, int*, void**) { return -1; }
extern "C" void android_main(android_app* app);
