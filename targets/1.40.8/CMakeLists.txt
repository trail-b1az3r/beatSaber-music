cmake_minimum_required(VERSION 3.25)
include(qpm_defines.cmake)
project(${COMPILE_ID})

set(CMAKE_CXX_STANDARD 20)
set(GAME_DEFINE BS_1_40)
include(../../cmake/mod.cmake)
