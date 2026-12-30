cmake_minimum_required(VERSION 3.25)

# QPM 2 doesn't set up the NDK or name the target, as QPM 1 does for the older versions.
file(READ ${CMAKE_CURRENT_SOURCE_DIR}/qpm2.json QPM_CONFIG)
string(JSON COMPILE_ID GET "${QPM_CONFIG}" id)
string(JSON MOD_VERSION GET "${QPM_CONFIG}" version)
file(STRINGS ${CMAKE_CURRENT_SOURCE_DIR}/ndkpath.txt NDK_PATH LIMIT_COUNT 1)
set(CMAKE_TOOLCHAIN_FILE ${NDK_PATH}/build/cmake/android.toolchain.cmake)
set(ANDROID_PLATFORM 24)
set(ANDROID_ABI arm64-v8a)
set(ANDROID_STL c++_static)
set(ANDROID_USE_LEGACY_TOOLCHAIN_FILE OFF)
project(${COMPILE_ID})

set(CMAKE_CXX_STANDARD 26)
set(GAME_DEFINE BS_1_47)
include(../../cmake/mod.cmake)
