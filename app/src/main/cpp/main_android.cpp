// Entry point Android: NativeActivity (android_native_app_glue) + EGL + OpenGL ES 3.0 + input sentuh
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#include <android/log.h>
#include <android/native_window.h>
#include <android_native_app_glue.h>
#include <time.h>
#include "game.h"

#define LOG(...) __android_log_print(ANDROID_LOG_INFO, "MetroLife", __VA_ARGS__)

struct App {
    android_app* a = nullptr; EGLDisplay d = EGL_NO_DISPLAY; EGLSurface s = EGL_NO_SURFACE; EGLContext c = EGL_NO_CONTEXT;
    Game* g = nullptr; bool ready = false; double last = 0;
};

static double nowSec() { timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return t.tv_sec + t.tv_nsec * 1e-9; }

static bool initGL(App& A) {
    A.d = eglGetDisplay(EGL_DEFAULT_DISPLAY); eglInitialize(A.d, nullptr, nullptr);
    const EGLint attr[] = {EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT, EGL_SURFACE_TYPE, EGL_WINDOW_BIT, EGL_BLUE_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_RED_SIZE, 8, EGL_DEPTH_SIZE, 24, EGL_NONE};
    EGLConfig cfg; EGLint n = 0; if (!eglChooseConfig(A.d, attr, &cfg, 1, &n) || n < 1) { LOG("tidak ada config EGL ES3"); return false; }
    EGLint fmt = 0; eglGetConfigAttrib(A.d, cfg, EGL_NATIVE_VISUAL_ID, &fmt); ANativeWindow_setBuffersGeometry(A.a->window, 0, 0, fmt);
    A.s = eglCreateWindowSurface(A.d, cfg, A.a->window, nullptr);
    const EGLint ca[] = {EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE}; A.c = eglCreateContext(A.d, cfg, EGL_NO_CONTEXT, ca);
    if (!A.s || !A.c || !eglMakeCurrent(A.d, A.s, A.s, A.c)) { LOG("gagal membuat konteks EGL"); return false; }
    eglSwapInterval(A.d, 1); return true;
}
static void termGL(App& A) {
    if (A.d != EGL_NO_DISPLAY) {
        eglMakeCurrent(A.d, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
        if (A.c != EGL_NO_CONTEXT) eglDestroyContext(A.d, A.c);
        if (A.s != EGL_NO_SURFACE) eglDestroySurface(A.d, A.s);
        eglTerminate(A.d);
    }
    A.d = EGL_NO_DISPLAY; A.c = EGL_NO_CONTEXT; A.s = EGL_NO_SURFACE;
}

static void onCmd(android_app* app, int32_t cmd) {
    App& A = *(App*)app->userData;
    switch (cmd) {
    case APP_CMD_INIT_WINDOW:
        if (app->window && initGL(A)) {
            std::string path = std::string(app->activity->internalDataPath ? app->activity->internalDataPath : "/data/local/tmp") + "/save.txt";
            A.g = new Game(); A.g->gfx.init(); A.g->init(path);
            EGLint w = 0, h = 0; eglQuerySurface(A.d, A.s, EGL_WIDTH, &w); eglQuerySurface(A.d, A.s, EGL_HEIGHT, &h); A.g->resize(w, h);
            A.ready = true; A.last = nowSec(); LOG("game siap %dx%d", w, h);
        }
        break;
    case APP_CMD_TERM_WINDOW:
    case APP_CMD_LOST_FOCUS:
        if (cmd == APP_CMD_LOST_FOCUS) { if (A.g) A.g->saveGame(); break; }
        A.ready = false; if (A.g) { A.g->saveGame(); A.g->audio.stop(); delete A.g; A.g = nullptr; } termGL(A); break;
    case APP_CMD_WINDOW_RESIZED: case APP_CMD_CONFIG_CHANGED:
        if (A.ready && A.g) { EGLint w = 0, h = 0; eglQuerySurface(A.d, A.s, EGL_WIDTH, &w); eglQuerySurface(A.d, A.s, EGL_HEIGHT, &h); A.g->resize(w, h); }
        break;
    case APP_CMD_PAUSE: if (A.g) { A.g->saveGame(); A.g->audio.stop(); } break;
    case APP_CMD_RESUME: if (A.g) A.g->audio.start(); break;
    default: break;
    }
}

static int32_t onInput(android_app* app, AInputEvent* e) {
    App& A = *(App*)app->userData;
    if (!A.g || AInputEvent_getType(e) != AINPUT_EVENT_TYPE_MOTION) return 0;
    int32_t act = AMotionEvent_getAction(e), kind = act & AMOTION_EVENT_ACTION_MASK; int idx = (act & AMOTION_EVENT_ACTION_POINTER_INDEX_MASK) >> AMOTION_EVENT_ACTION_POINTER_INDEX_SHIFT;
    auto at = [&](int i) { return std::make_pair(AMotionEvent_getX(e, i), AMotionEvent_getY(e, i)); };
    switch (kind) {
    case AMOTION_EVENT_ACTION_DOWN: case AMOTION_EVENT_ACTION_POINTER_DOWN: { auto p = at(idx); A.g->touch(AMotionEvent_getPointerId(e, idx), 0, p.first, p.second); break; }
    case AMOTION_EVENT_ACTION_UP: case AMOTION_EVENT_ACTION_POINTER_UP: { auto p = at(idx); A.g->touch(AMotionEvent_getPointerId(e, idx), 2, p.first, p.second); break; }
    case AMOTION_EVENT_ACTION_CANCEL: for (size_t i = 0; i < AMotionEvent_getPointerCount(e); i++) { auto p = at((int)i); A.g->touch(AMotionEvent_getPointerId(e, (int)i), 2, p.first, p.second); } break;
    case AMOTION_EVENT_ACTION_MOVE: for (size_t i = 0; i < AMotionEvent_getPointerCount(e); i++) { auto p = at((int)i); A.g->touch(AMotionEvent_getPointerId(e, (int)i), 1, p.first, p.second); } break;
    default: break;
    }
    return 1;
}

void android_main(android_app* app) {
    App A; A.a = app; app->userData = &A; app->onAppCmd = onCmd; app->onInputEvent = onInput;
    while (true) {
        int ev; android_poll_source* src;
        while (ALooper_pollAll(A.ready ? 0 : -1, nullptr, &ev, (void**)&src) >= 0) {
            if (src) src->process(app, src);
            if (app->destroyRequested) { if (A.g) { A.g->saveGame(); A.g->audio.stop(); delete A.g; } termGL(A); return; }
        }
        if (A.ready && A.g) {
            double t = nowSec(); float dt = (float)(t - A.last); A.last = t; A.g->frame(dt); eglSwapBuffers(A.d, A.s);
        }
    }
}
