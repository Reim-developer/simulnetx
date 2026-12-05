cmake_minimum_required(VERSION 3.20)
project(simulnetx_consumer_smoke LANGUAGES CXX)

# Deliberately no CMAKE_CXX_STANDARD here: simulnetx must propagate
# its C++20 requirement through the exported target. Setting the
# standard in this file would defeat the test.
find_package(simulnetx REQUIRED)

add_executable(consumer_smoke main.cxx)
target_link_libraries(consumer_smoke PRIVATE simulnetx::simulnetx)

enable_testing()
add_test(NAME consumer_smoke_run COMMAND consumer_smoke)
