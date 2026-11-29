cmake_minimum_required(VERSION 3.20)

project(ISAProject LANGUAGES CXX)
find_package(Threads REQUIRED)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# =========================
# Main project executable
# =========================
add_executable(ISAProject
    src/main.cpp
    src/config.cpp
    src/memory.cpp
    src/registers.cpp
    src/hart.cpp
    src/debug.cpp
    src/sign_extend.cpp
    src/elf.cpp
    src/fetch.cpp
    src/decode.cpp
    src/execute.cpp
    src/instruction_utils.cpp
    src/memoryStage.cpp
    src/memorySystem.cpp
    src/cache.cpp
    src/writeback.cpp
    src/machine_controller.cpp
    src/hart_pipeline.cpp
)
target_link_libraries(ISAProject PRIVATE Threads::Threads)

target_include_directories(ISAProject PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_options(ISAProject PRIVATE
    $<$<CXX_COMPILER_ID:MSVC>:/W4>
    $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-Wall -Wextra -Wpedantic>
)

# =========================
# Hart tests
# =========================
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

# =========================
# Sign extension tests
# =========================
add_executable(test_sign_extend
    tests/test_sign_extend.cpp
    src/sign_extend.cpp
    src/debug.cpp
    src/memory.cpp
)

target_include_directories(test_sign_extend PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_compile_options(test_sign_extend PRIVATE
    $<$<CXX_COMPILER_ID:MSVC>:/W4>
    $<$<NOT:$<CXX_COMPILER_ID:MSVC>>:-Wall -Wextra -Wpedantic>
)

add_executable(test_memoryStage
    tests/test_memoryStage.cpp
    src/memoryStage.cpp
    src/memorySystem.cpp
    src/memory.cpp
    src/hart.cpp
    src/registers.cpp
    src/sign_extend.cpp
    src/cache.cpp
)

target_include_directories(test_memoryStage PRIVATE include)