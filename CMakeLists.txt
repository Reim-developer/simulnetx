cmake_minimum_required(VERSION 3.20)
project(simulnetx VERSION 1.1.1 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(simulnetx
    src/json.cxx
    src/network.cxx
    src/node.cxx
    src/rng.cxx
    src/scenario.cxx
    src/tcp.cxx
    src/udp.cxx
)
target_include_directories(simulnetx PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)
# The public headers require C++20 (e.g. lambdas in unevaluated
# contexts in detail/reflect_generated.hxx). Propagate the requirement
# to consumers: without this, a find_package consumer that does not set
# C++20 itself fails to compile the headers.
target_compile_features(simulnetx PUBLIC cxx_std_20)

# Same target name for find_package and subproject (FetchContent /
# add_subdirectory) consumers.
add_library(simulnetx::simulnetx ALIAS simulnetx)

# Tests and examples default on for top-level builds only. Subproject
# consumers build just the library unless they opt in explicitly.
# (PROJECT_IS_TOP_LEVEL needs CMake 3.21; the 3.20 floor stays for
# 1.x consumers, so use the equivalent source-dir comparison.)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    set(SIMULNETX_TOP_LEVEL ON)
else()
    set(SIMULNETX_TOP_LEVEL OFF)
endif()

if(MSVC)
    target_compile_options(simulnetx PRIVATE /W4 /WX)
else()
    target_compile_options(simulnetx PRIVATE -Wall -Wextra -Werror)
endif()

option(SIMULNETX_BUILD_TESTS "Build simulnetx tests" ${SIMULNETX_TOP_LEVEL})

if(SIMULNETX_BUILD_TESTS)
    include(FetchContent)
    FetchContent_Declare(
        googletest
        URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
    )
    # For Windows: prevent overriding the parent project's compiler/linker settings.
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)

    enable_testing()

    add_executable(simulnetx_tests
        tests/api_surface_test.cxx
        tests/crash_test.cxx
        tests/determinism_test.cxx
        tests/directed_test.cxx
        tests/errors_test.cxx
        tests/expectation_test.cxx
        tests/bandwidth_test.cxx
        tests/golden_test.cxx
        tests/json_test.cxx
        tests/network_test.cxx
        tests/partition_test.cxx
        tests/reflect_test.cxx
        tests/request_test.cxx
        tests/request_trace_test.cxx
        tests/rng_test.cxx
        tests/scenario_test.cxx
        tests/serializer_test.cxx
        tests/socket_test.cxx
        tests/tcp_test.cxx
        tests/topology_test.cxx
        tests/trace_dump_test.cxx
        tests/trace_test.cxx
        tests/typed_test.cxx
    )
    target_link_libraries(simulnetx_tests PRIVATE simulnetx GTest::gtest_main)

    if(MSVC)
        target_compile_options(simulnetx_tests PRIVATE /W4 /WX)
    else()
        target_compile_options(simulnetx_tests PRIVATE -Wall -Wextra -Werror)
    endif()

    include(GoogleTest)
    gtest_discover_tests(simulnetx_tests)

    # Regression tests: one file per fixed defect under
    # tests/regressions/, aggregated into a single target. Each case
    # fails on the unfixed code and passes with the fix.
    add_executable(simulnetx_regressions
        tests/regressions/001_DuplicateSegmentReAck.cxx
        tests/regressions/002_RtoRetryBudgetReset.cxx
    )
    target_link_libraries(simulnetx_regressions PRIVATE simulnetx GTest::gtest_main)

    if(MSVC)
        target_compile_options(simulnetx_regressions PRIVATE /W4 /WX)
    else()
        target_compile_options(simulnetx_regressions PRIVATE -Wall -Wextra -Werror)
    endif()

    gtest_discover_tests(simulnetx_regressions)

    # Packaging regression test: install to a scratch prefix and build
    # tests/consumer through find_package with no C++ standard set by
    # the consumer. Pins the contract that the exported target
    # propagates cxx_std_20. Requires the library to be built first
    # (the normal build-then-ctest flow).
    add_test(NAME consumer_smoke
        COMMAND ${CMAKE_COMMAND}
            -DSIMULNETX_BUILD_DIR=${CMAKE_BINARY_DIR}
            -DSIMULNETX_CONSUMER_SRC=${CMAKE_CURRENT_SOURCE_DIR}/tests/consumer
            -DSIMULNETX_WORK_DIR=${CMAKE_CURRENT_BINARY_DIR}/consumer-smoke
            -DSIMULNETX_CONFIG=$<CONFIG>
            -DSIMULNETX_GENERATOR=${CMAKE_GENERATOR}
            -DSIMULNETX_GENERATOR_PLATFORM=${CMAKE_GENERATOR_PLATFORM}
            -DSIMULNETX_GENERATOR_TOOLSET=${CMAKE_GENERATOR_TOOLSET}
            -DSIMULNETX_CXX_COMPILER=${CMAKE_CXX_COMPILER}
            -DSIMULNETX_CXX_FLAGS=${CMAKE_CXX_FLAGS}
            -DSIMULNETX_EXE_LINKER_FLAGS=${CMAKE_EXE_LINKER_FLAGS}
            -P ${CMAKE_CURRENT_SOURCE_DIR}/tests/consumer/run_consumer_test.cmake)
    set_tests_properties(consumer_smoke PROPERTIES TIMEOUT 900)
endif()

option(SIMULNETX_BUILD_EXAMPLES "Build simulnetx examples" ${SIMULNETX_TOP_LEVEL})

if(SIMULNETX_BUILD_EXAMPLES)
    add_executable(retry_under_loss examples/retry_under_loss.cxx)
    target_link_libraries(retry_under_loss PRIVATE simulnetx)

    if(MSVC)
        target_compile_options(retry_under_loss PRIVATE /W4 /WX)
    else()
        target_compile_options(retry_under_loss PRIVATE -Wall -Wextra -Werror)
    endif()

    add_executable(scenario_retry examples/scenario_retry.cxx)
    target_link_libraries(scenario_retry PRIVATE simulnetx)

    if(MSVC)
        target_compile_options(scenario_retry PRIVATE /W4 /WX)
    else()
        target_compile_options(scenario_retry PRIVATE -Wall -Wextra -Werror)
    endif()

    add_executable(failover examples/failover.cxx)
    target_link_libraries(failover PRIVATE simulnetx)

    if(MSVC)
        target_compile_options(failover PRIVATE /W4 /WX)
    else()
        target_compile_options(failover PRIVATE -Wall -Wextra -Werror)
    endif()

    add_executable(typed_ping_pong examples/typed_ping_pong.cxx)
    target_link_libraries(typed_ping_pong PRIVATE simulnetx)

    if(MSVC)
        target_compile_options(typed_ping_pong PRIVATE /W4 /WX)
    else()
        target_compile_options(typed_ping_pong PRIVATE -Wall -Wextra -Werror)
    endif()

    add_executable(trace_retry examples/trace_retry.cxx)
    target_link_libraries(trace_retry PRIVATE simulnetx)

    if(MSVC)
        target_compile_options(trace_retry PRIVATE /W4 /WX)
    else()
        target_compile_options(trace_retry PRIVATE -Wall -Wextra -Werror)
    endif()

    add_executable(udp_echo examples/udp_echo.cxx)
    target_link_libraries(udp_echo PRIVATE simulnetx)

    if(MSVC)
        target_compile_options(udp_echo PRIVATE /W4 /WX)
    else()
        target_compile_options(udp_echo PRIVATE -Wall -Wextra -Werror)
    endif()

    add_executable(tcp_echo examples/tcp_echo.cxx)
    target_link_libraries(tcp_echo PRIVATE simulnetx)

    if(MSVC)
        target_compile_options(tcp_echo PRIVATE /W4 /WX)
    else()
        target_compile_options(tcp_echo PRIVATE -Wall -Wextra -Werror)
    endif()

    add_executable(bandwidth_slow_link examples/bandwidth_slow_link.cxx)
    target_link_libraries(bandwidth_slow_link PRIVATE simulnetx)

    if(MSVC)
        target_compile_options(bandwidth_slow_link PRIVATE /W4 /WX)
    else()
        target_compile_options(bandwidth_slow_link PRIVATE -Wall -Wextra -Werror)
    endif()
endif()

# Install rules: `find_package(simulnetx)` for consumers. The library is
# header + archive only; tests, examples and the internal reflect
# generator (tools/generate_reflect.py) are not installed.
include(GNUInstallDirs)
include(CMakePackageConfigHelpers)

install(TARGETS simulnetx
    EXPORT simulnetxTargets
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
)
install(DIRECTORY include/simulnetx DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})

install(EXPORT simulnetxTargets
    FILE simulnetxTargets.cmake
    NAMESPACE simulnetx::
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/simulnetx
)

configure_package_config_file(
    ${CMAKE_CURRENT_SOURCE_DIR}/cmake/simulnetxConfig.cmake.in
    ${CMAKE_CURRENT_BINARY_DIR}/simulnetxConfig.cmake
    INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/simulnetx
)
write_basic_package_version_file(
    ${CMAKE_CURRENT_BINARY_DIR}/simulnetxConfigVersion.cmake
    VERSION ${PROJECT_VERSION}
    COMPATIBILITY SameMajorVersion
)
install(FILES
    ${CMAKE_CURRENT_BINARY_DIR}/simulnetxConfig.cmake
    ${CMAKE_CURRENT_BINARY_DIR}/simulnetxConfigVersion.cmake
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/simulnetx
)
