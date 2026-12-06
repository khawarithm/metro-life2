// Tiruan EGL (hanya cek sintaks main_android.cpp di host; tanda tangan mengikuti header NDK asli)
#pragma once
typedef void* EGLDisplay; typedef void* EGLSurface; typedef void* EGLContext; typedef void* EGLConfig; typedef int EGLint; typedef unsigned EGLBoolean;
typedef void* EGLNativeDisplayType; typedef struct ANativeWindow* EGLNativeWindowType;
#define EGL_DEFAULT_DISPLAY ((EGLNativeDisplayType)0)
#define EGL_NO_DISPLAY ((EGLDisplay)0)
#define EGL_NO_SURFACE ((EGLSurface)0)
#define EGL_NO_CONTEXT ((EGLContext)0)
#define EGL_RENDERABLE_TYPE 1
#define EGL_OPENGL_ES3_BIT 2
#define EGL_SURFACE_TYPE 3
#define EGL_WINDOW_BIT 4
#define EGL_BLUE_SIZE 5
#define EGL_GREEN_SIZE 6
#define EGL_RED_SIZE 7
#define EGL_DEPTH_SIZE 8
#define EGL_NONE 0x3038
#define EGL_NATIVE_VISUAL_ID 9
#define EGL_CONTEXT_CLIENT_VERSION 10
#define EGL_WIDTH 11
#define EGL_HEIGHT 12
inline EGLDisplay eglGetDisplay(EGLNativeDisplayType) { return 0; }
inline EGLBoolean eglInitialize(EGLDisplay, EGLint*, EGLint*) { return 1; }
inline EGLBoolean eglChooseConfig(EGLDisplay, const EGLint*, EGLConfig*, EGLint, EGLint* n) { *n = 1; return 1; }
inline EGLBoolean eglGetConfigAttrib(EGLDisplay, EGLConfig, EGLint, EGLint*) { return 1; }
inline EGLSurface eglCreateWindowSurface(EGLDisplay, EGLConfig, EGLNativeWindowType, const EGLint*) { return 0; }
inline EGLContext eglCreateContext(EGLDisplay, EGLConfig, EGLContext, const EGLint*) { return 0; }
inline EGLBoolean eglMakeCurrent(EGLDisplay, EGLSurface, EGLSurface, EGLContext) { return 1; }
inline EGLBoolean eglSwapInterval(EGLDisplay, EGLint) { return 1; }
inline EGLBoolean eglDestroyContext(EGLDisplay, EGLContext) { return 1; }
inline EGLBoolean eglDestroySurface(EGLDisplay, EGLSurface) { return 1; }
inline EGLBoolean eglTerminate(EGLDisplay) { return 1; }
inline EGLBoolean eglQuerySurface(EGLDisplay, EGLSurface, EGLint, EGLint*) { return 1; }
inline EGLBoolean eglSwapBuffers(EGLDisplay, EGLSurface) { return 1; }
