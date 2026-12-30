cmake_minimum_required(VERSION 3.25)
include(qpm_defines.cmake)
project(${COMPILE_ID})

set(CMAKE_CXX_STANDARD 26)
set(GAME_DEFINE BS_1_45)
include(../../cmake/mod.cmake)
