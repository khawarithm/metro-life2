cmake_minimum_required(VERSION 3.22.1)
project(metrolife LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(GAME_SRC core.cpp gfx.cpp font.cpp bike.cpp world.cpp game.cpp game_ui.cpp ext.cpp audio.cpp)

if(ANDROID)
    # native_app_glue disediakan NDK
    add_library(native_app_glue STATIC ${ANDROID_NDK}/sources/android/native_app_glue/android_native_app_glue.c)
    target_include_directories(native_app_glue PUBLIC ${ANDROID_NDK}/sources/android/native_app_glue)

    add_library(metrolife SHARED main_android.cpp audio_android.cpp ${GAME_SRC})
    target_compile_options(metrolife PRIVATE -Wall -Wno-misleading-indentation -Wno-unused-parameter)
    target_link_libraries(metrolife native_app_glue android log EGL GLESv3 aaudio)
    # wajib agar NativeActivity menemukan ANativeActivity_onCreate di library statis
    set_target_properties(metrolife PROPERTIES LINK_FLAGS "-u ANativeActivity_onCreate")
else()
    # Build host untuk pengembangan: uji logika tanpa layar memakai header GLES tiruan
    add_executable(host_test ${CMAKE_CURRENT_SOURCE_DIR}/../../../../tests/host_test.cpp ${GAME_SRC})
    target_include_directories(host_test PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/../../../../tests/stubs)
endif()
