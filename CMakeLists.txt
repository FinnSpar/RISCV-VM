cmake_minimum_required(VERSION 3.20)

project(ISAProject LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(ISAProject
    src/main.cpp
    src/config.cpp
    src/memory.cpp
    src/registers.cpp
    src/hart.cpp
    src/debug.cpp
)

target_include_directories(ISAProject PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_options(ISAProject PRIVATE
    $<$<CXX_COMPILER_ID:MSVC>:/W4>
    $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-Wall -Wextra -Wpedantic>
)

add_executable(test_hart
    tests/test_hart.cpp
    src/hart.cpp
    src/registers.cpp
)

target_include_directories(test_hart PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_options(test_hart PRIVATE
    $<$<CXX_COMPILER_ID:MSVC>:/W4>
    $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-Wall -Wextra -Wpedantic>
)