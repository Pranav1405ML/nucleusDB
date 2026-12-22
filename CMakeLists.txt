
cmake_minimum_required(VERSION 3.16)

project(nucleusDB LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Compiler warnings
add_compile_options(
    -Wall
    -Wextra
    -Wpedantic
)

# Debugging and sanitizers
if(CMAKE_BUILD_TYPE STREQUAL "Debug")
    add_compile_options(
        -g
        -fsanitize=address,undefined
        -fno-omit-frame-pointer
    )

    add_link_options(
        -fsanitize=address,undefined
    )
endif()

# Main executable
add_executable(nucleusDB
    src/main.cpp
    src/storage/page.cpp
    src/storage/slotted_page.cpp
    src/storage/disk_manager.cpp
)

target_include_directories(nucleusDB PRIVATE include)

add_executable(nucleusDB_tests
    tests/test_main.cpp
    src/storage/page.cpp
    src/storage/slotted_page.cpp
    src/storage/disk_manager.cpp
)

target_include_directories(nucleusDB_tests PRIVATE include)

enable_testing()
add_test(NAME nucleusDB_tests COMMAND nucleusDB_tests)
