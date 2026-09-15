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
    src/debug.cpp
    src/hart.cpp
)

target_include_directories(ISAProject PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_options(ISAProject PRIVATE
    $<$<CXX_COMPILER_ID:MSVC>:/W4>
    $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-Wall -Wextra -Wpedantic>
)