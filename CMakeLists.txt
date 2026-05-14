cmake_minimum_required(VERSION 3.14)
project(tape_sort LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_library(tape_core
        src/config.cpp
        src/file_tape.cpp
        src/tape_sorter.cpp
)
target_include_directories(tape_core PUBLIC include)

add_executable(tape_sort src/main.cpp)
target_link_libraries(tape_sort PRIVATE tape_core)

option(BUILD_TESTS "Build unit tests" ON)

if(BUILD_TESTS)
    include(FetchContent)
    FetchContent_Declare(
            googletest
            GIT_REPOSITORY https://github.com/google/googletest.git
            GIT_TAG        v1.14.0
    )
    set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
    FetchContent_MakeAvailable(googletest)

    enable_testing()

    add_executable(tape_tests
            tests/test_file_tape.cpp
            tests/test_tape_sorter.cpp
    )
    target_link_libraries(tape_tests PRIVATE tape_core GTest::gtest_main)

    include(GoogleTest)
    gtest_discover_tests(tape_tests)
endif()
