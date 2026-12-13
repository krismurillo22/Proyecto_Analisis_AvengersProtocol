add_library(set_cover STATIC
    exact.cpp
    approximate.cpp
    rarest_first.cpp
)

target_include_directories(set_cover
    PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)
