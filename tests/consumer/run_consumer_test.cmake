# Consumer smoke test driver, run with cmake -P.
#
# Installs simulnetx from an existing build tree into a scratch
# prefix, then configures, builds and runs the tests/consumer
# mini-project against that prefix through find_package. The
# consumer sets no C++ standard of its own: this pins the packaging
# contract that the exported simulnetx target propagates its C++20
# requirement to consumers.
#
# Required -D inputs:
#   SIMULNETX_BUILD_DIR    main build tree (already built)
#   SIMULNETX_CONSUMER_SRC tests/consumer source directory
#   SIMULNETX_WORK_DIR     scratch dir for the prefix + consumer build
#   SIMULNETX_GENERATOR    CMake generator of the main build
#   SIMULNETX_CXX_COMPILER C++ compiler of the main build
# Optional -D inputs:
#   SIMULNETX_CONFIG             build configuration (default: Release)
#   SIMULNETX_GENERATOR_PLATFORM generator platform (e.g. x64)
#   SIMULNETX_GENERATOR_TOOLSET  generator toolset
#   SIMULNETX_CXX_FLAGS          main build's CMAKE_CXX_FLAGS
#   SIMULNETX_EXE_LINKER_FLAGS   main build's CMAKE_EXE_LINKER_FLAGS
#
# The flag inputs matter when the main build is instrumented (e.g.
# ASan/UBSan): the installed archive then references sanitizer
# runtime symbols, and the consumer must link with matching flags.

foreach(var SIMULNETX_BUILD_DIR SIMULNETX_CONSUMER_SRC SIMULNETX_WORK_DIR
            SIMULNETX_GENERATOR SIMULNETX_CXX_COMPILER)
    if(NOT DEFINED ${var} OR "${${var}}" STREQUAL "")
        message(FATAL_ERROR "run_consumer_test: missing required -D${var}")
    endif()
endforeach()

if(NOT DEFINED SIMULNETX_CONFIG OR "${SIMULNETX_CONFIG}" STREQUAL "")
    set(SIMULNETX_CONFIG Release)
endif()

function(run_step label)
    execute_process(
        COMMAND ${ARGN}
        RESULT_VARIABLE rc
        OUTPUT_VARIABLE out
        ERROR_VARIABLE err)
    if(NOT rc EQUAL 0)
        message(FATAL_ERROR
            "consumer smoke step failed: ${label}\n"
            "command: ${ARGN}\n--- stdout ---\n${out}\n--- stderr ---\n${err}")
    endif()
    message(STATUS "consumer smoke: ${label} OK")
endfunction()

file(REMOVE_RECURSE "${SIMULNETX_WORK_DIR}")
file(MAKE_DIRECTORY "${SIMULNETX_WORK_DIR}")

run_step("install"
    "${CMAKE_COMMAND}" --install "${SIMULNETX_BUILD_DIR}"
        --prefix "${SIMULNETX_WORK_DIR}/prefix"
        --config "${SIMULNETX_CONFIG}")

set(configure_args
    -S "${SIMULNETX_CONSUMER_SRC}"
    -B "${SIMULNETX_WORK_DIR}/consumer-build"
    -G "${SIMULNETX_GENERATOR}"
    "-DCMAKE_PREFIX_PATH=${SIMULNETX_WORK_DIR}/prefix"
    "-DCMAKE_BUILD_TYPE=${SIMULNETX_CONFIG}"
    "-DCMAKE_CXX_COMPILER=${SIMULNETX_CXX_COMPILER}")
if(DEFINED SIMULNETX_GENERATOR_PLATFORM
        AND NOT "${SIMULNETX_GENERATOR_PLATFORM}" STREQUAL "")
    list(APPEND configure_args -A "${SIMULNETX_GENERATOR_PLATFORM}")
endif()
if(DEFINED SIMULNETX_GENERATOR_TOOLSET
        AND NOT "${SIMULNETX_GENERATOR_TOOLSET}" STREQUAL "")
    list(APPEND configure_args -T "${SIMULNETX_GENERATOR_TOOLSET}")
endif()
if(DEFINED SIMULNETX_CXX_FLAGS AND NOT "${SIMULNETX_CXX_FLAGS}" STREQUAL "")
    list(APPEND configure_args "-DCMAKE_CXX_FLAGS=${SIMULNETX_CXX_FLAGS}")
endif()
if(DEFINED SIMULNETX_EXE_LINKER_FLAGS
        AND NOT "${SIMULNETX_EXE_LINKER_FLAGS}" STREQUAL "")
    list(APPEND configure_args
        "-DCMAKE_EXE_LINKER_FLAGS=${SIMULNETX_EXE_LINKER_FLAGS}")
endif()

run_step("configure" "${CMAKE_COMMAND}" ${configure_args})

run_step("build"
    "${CMAKE_COMMAND}" --build "${SIMULNETX_WORK_DIR}/consumer-build"
        --config "${SIMULNETX_CONFIG}")

# ctest sits next to cmake.
get_filename_component(cmake_bin_dir "${CMAKE_COMMAND}" DIRECTORY)
run_step("run"
    "${cmake_bin_dir}/ctest"
        --test-dir "${SIMULNETX_WORK_DIR}/consumer-build"
        -C "${SIMULNETX_CONFIG}" --output-on-failure)

message(STATUS "consumer smoke: PASS")
