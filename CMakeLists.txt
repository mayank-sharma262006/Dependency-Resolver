cmake_minimum_required(VERSION 3.16)
project(depres CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

add_compile_options(-Wall -Wextra)

# ---- core library: graph + parser + algorithms, no CLI/main ----
# NOTE: algorithm sources are added incrementally as they're implemented
# (tarjan.cpp, kahn.cpp, critical_path.cpp, incremental.cpp, generator.cpp).
add_library(depres_core
    src/graph.cpp
    src/parser.cpp
    src/tarjan.cpp
    src/kahn.cpp
    src/critical_path.cpp
    src/incremental.cpp
    src/generator.cpp
    src/benchmark.cpp
)
target_include_directories(depres_core PUBLIC include)

# ---- CLI executable ----
add_executable(depres src/main.cpp)
target_link_libraries(depres PRIVATE depres_core)

# ---- tests ----
enable_testing()
add_executable(depres_tests tests/test_main.cpp)
target_link_libraries(depres_tests PRIVATE depres_core)
add_test(NAME depres_tests COMMAND depres_tests)
