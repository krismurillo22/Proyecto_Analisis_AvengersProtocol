
add_library(knapsack STATIC
    exact.cpp
    iterative.cpp
)

target_include_directories(knapsack
    PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)
