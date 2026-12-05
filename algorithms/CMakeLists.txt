
cmake_minimum_required(VERSION 3.20)

project(AvengersProtocolEngine
    VERSION 1.0.0
    LANGUAGES CXX
)

# C++ Standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Compilation database
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Output directories
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY
    "${CMAKE_BINARY_DIR}/bin"
)

set(CMAKE_LIBRARY_OUTPUT_DIRECTORY
    "${CMAKE_BINARY_DIR}/lib"
)

set(CMAKE_ARCHIVE_OUTPUT_DIRECTORY
    "${CMAKE_BINARY_DIR}/lib"
)

# Compiler warnings
if(MSVC)
    add_compile_options(/W4)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

# Testing
enable_testing()

# Engine information
message(STATUS "Avengers Protocol Engine")
message(STATUS "C++ Standard: ${CMAKE_CXX_STANDARD}")
message(STATUS "Compiler: ${CMAKE_CXX_COMPILER}")
message(STATUS "Build type: ${CMAKE_BUILD_TYPE}")

add_executable(engine_smoke_test
    tests/smoke_test.cpp
)

add_test(
    NAME EngineSmokeTest
    COMMAND engine_smoke_test
)

# Knapsack module
add_subdirectory(knapsack)

# Knapsack tests
add_executable(knapsack_test
    tests/knapsack_test.cpp
)

target_link_libraries(knapsack_test
    PRIVATE knapsack
)

add_test(
    NAME KnapsackExactTest
    COMMAND knapsack_test
)

# Knapsack approximate tests

add_executable(knapsack_approximate_test
    tests/knapsack_approximate_test.cpp
)

target_link_libraries(knapsack_approximate_test
    PRIVATE knapsack
)

add_test(
    NAME KnapsackApproximateTest
    COMMAND knapsack_approximate_test
)

# Knapsack validation tests

add_executable(knapsack_validation_test
    tests/knapsack_validation_test.cpp
)

target_link_libraries(knapsack_validation_test
    PRIVATE knapsack
)

add_test(
    NAME KnapsackValidationTest
    COMMAND knapsack_validation_test
)

# Knapsack benchmark

add_executable(knapsack_benchmark
    benchmark/knapsack_benchmark.cpp
)

target_link_libraries(knapsack_benchmark
    PRIVATE knapsack
)

# Shared simulator engine

add_executable(avengers_engine
    cli/main.cpp
)

target_include_directories(avengers_engine
    PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party
)

target_link_libraries(avengers_engine
    PRIVATE knapsack
)