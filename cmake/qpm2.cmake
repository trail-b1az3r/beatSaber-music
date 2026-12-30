# Applies the toolchain.json that `qpm2 restore` writes, which lists the dependencies' flags and libraries.
file(READ ${CMAKE_SOURCE_DIR}/toolchain.json QPM_TOOLCHAIN)

# Sets `output` to the array at the given keys, or to nothing if there isn't one.
function(qpm_array output)
    set(values)
    string(JSON length ERROR_VARIABLE error LENGTH "${QPM_TOOLCHAIN}" ${ARGN})
    if(NOT error AND length GREATER 0)
        math(EXPR last "${length} - 1")
        foreach(index RANGE ${last})
            string(JSON value GET "${QPM_TOOLCHAIN}" ${ARGN} ${index})
            list(APPEND values "${value}")
        endforeach()
    endif()
    set(${output} "${values}" PARENT_SCOPE)
endfunction()

qpm_array(includes compileOptions includePaths)
qpm_array(system_includes compileOptions systemIncludes)
qpm_array(cpp_flags compileOptions cppFlags)
qpm_array(c_flags compileOptions cFlags)
list(TRANSFORM includes PREPEND ${CMAKE_SOURCE_DIR}/)
list(TRANSFORM system_includes PREPEND ${CMAKE_SOURCE_DIR}/)

target_include_directories(${COMPILE_ID} PRIVATE ${CMAKE_SOURCE_DIR}/extern/includes ${includes})
target_include_directories(${COMPILE_ID} SYSTEM PRIVATE ${system_includes})
target_compile_options(${COMPILE_ID} PRIVATE
    "$<$<COMPILE_LANGUAGE:CXX>:${cpp_flags}>" "$<$<COMPILE_LANGUAGE:C>:${c_flags}>")

string(JSON package_count LENGTH "${QPM_TOOLCHAIN}" linkedBinaries)
math(EXPR last_package "${package_count} - 1")
foreach(index RANGE ${last_package})
    string(JSON package MEMBER "${QPM_TOOLCHAIN}" linkedBinaries ${index})
    qpm_array(binaries linkedBinaries ${package})
    list(TRANSFORM binaries PREPEND ${CMAKE_SOURCE_DIR}/)
    target_link_libraries(${COMPILE_ID} PRIVATE ${binaries})
endforeach()
