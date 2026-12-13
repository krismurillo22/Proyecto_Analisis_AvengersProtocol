add_library(tsp STATIC
    instance.cpp
    exact.cpp
    iterative.cpp
)

target_include_directories(tsp PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})
