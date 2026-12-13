
cmake_minimum_required(VERSION 3.20)

project(AvengersProtocolEngine
    VERSION 1.0.0
    LANGUAGES CXX
)

# C++ Standard
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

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

# Algorithm modules
add_subdirectory(knapsack)
add_subdirectory(set-cover)
add_subdirectory(tsp)

# Shared simulator engine
add_executable(avengers_engine
    cli/main.cpp
)

target_include_directories(avengers_engine
    PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party
)

target_link_libraries(avengers_engine
    PRIVATE knapsack set_cover tsp
)


# Optional academic tools
option(AVP_ACADEMIC
    "Build academic tests and benchmarks"
    OFF
)

if(AVP_ACADEMIC)

    enable_testing()

    add_library(knapsack_generator STATIC
        academic/generator.cpp
    )

    target_include_directories(knapsack_generator
        PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/academic
    )

    target_link_libraries(knapsack_generator
        PUBLIC knapsack
    )

    add_executable(engine_smoke_test
        academic/tests/smoke_test.cpp
    )

    add_test(
        NAME EngineSmokeTest
        COMMAND engine_smoke_test
    )

    add_executable(knapsack_test
        academic/tests/knapsack_test.cpp
    )

    target_link_libraries(knapsack_test
        PRIVATE knapsack
    )

    add_test(
        NAME KnapsackExactTest
        COMMAND knapsack_test
    )

    add_executable(knapsack_iterative_test
        academic/tests/knapsack_iterative_test.cpp
    )

    target_link_libraries(knapsack_iterative_test
        PRIVATE knapsack
    )

    add_test(
        NAME KnapsackIterativeTest
        COMMAND knapsack_iterative_test
    )

    add_executable(knapsack_validation_test
        academic/tests/knapsack_validation_test.cpp
    )

    target_link_libraries(knapsack_validation_test
        PRIVATE knapsack_generator
    )

    add_test(
        NAME KnapsackValidationTest
        COMMAND knapsack_validation_test
    )

    add_executable(knapsack_benchmark
        academic/benchmark/knapsack_benchmark.cpp
    )

    target_link_libraries(knapsack_benchmark
        PRIVATE knapsack_generator
    )

    add_executable(set_cover_test
        academic/tests/set_cover_test.cpp
    )

    target_link_libraries(set_cover_test
        PRIVATE set_cover
    )

    add_test(
        NAME SetCoverTest
        COMMAND set_cover_test
    )

    add_executable(set_cover_benchmark
        academic/benchmark/set_cover_benchmark.cpp
    )

    target_link_libraries(set_cover_benchmark
        PRIVATE set_cover
    )

    add_executable(tsp_test academic/tests/tsp_test.cpp)
    target_link_libraries(tsp_test PRIVATE tsp)
    add_test(NAME TspTest COMMAND tsp_test)

    add_executable(tsp_benchmark academic/benchmark/tsp_benchmark.cpp)
    target_link_libraries(tsp_benchmark PRIVATE tsp)

endif()
