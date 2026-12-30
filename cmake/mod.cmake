# Shared by all targets. Each target's folder holds the files QPM generates for its game version.
set(ROOT ${CMAKE_CURRENT_LIST_DIR}/..)

set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
add_compile_options(-frtti -fexceptions -fdeclspec -fvisibility=hidden -O2)

add_subdirectory(${ROOT}/core core)

# beatsaber-hook 6 (Beat Saber 1.40.8) expects each mod to compile this helper. Later versions don't ship it.
set(INLINE_HOOK ${CMAKE_SOURCE_DIR}/extern/includes/beatsaber-hook/shared/inline-hook)
file(GLOB INLINE_HOOK_SOURCES ${INLINE_HOOK}/*.c ${INLINE_HOOK}/*.cpp)

add_library(${COMPILE_ID} SHARED
    ${ROOT}/src/main.cpp
    ${ROOT}/src/results.cpp
    ${ROOT}/src/tab.cpp
    ${ROOT}/src/tracker.cpp
    ${INLINE_HOOK_SOURCES}
)
target_include_directories(${COMPILE_ID} PRIVATE ${ROOT}/include)
target_compile_definitions(${COMPILE_ID} PRIVATE MOD_ID="BeatSaberMusic" VERSION="${MOD_VERSION}" ${GAME_DEFINE})
target_link_libraries(${COMPILE_ID} PRIVATE bsmusic_core log)

# Libraries this mod doesn't use must not become requirements for loading it.
target_link_options(${COMPILE_ID} PRIVATE -Wl,--as-needed)
if(EXISTS ${CMAKE_SOURCE_DIR}/qpm2.json)
    include(${CMAKE_CURRENT_LIST_DIR}/qpm2.cmake)
else()
    include(${CMAKE_SOURCE_DIR}/extern.cmake)
endif()

add_custom_command(TARGET ${COMPILE_ID} POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory debug
    COMMAND ${CMAKE_COMMAND} -E copy $<TARGET_FILE:${COMPILE_ID}> debug/
    COMMAND ${CMAKE_STRIP} --strip-all $<TARGET_FILE:${COMPILE_ID}>
    COMMENT "Keeping an unstripped copy in debug/"
)
