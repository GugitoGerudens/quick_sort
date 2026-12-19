cmake_minimum_required(VERSION 3.14)
project(quick_sort LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)
FetchContent_Declare(
    googletest
    URL https://github.com/google/googletest/archive/refs/tags/v1.14.0.zip
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
set(gtest_force_shared_crt ON CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

add_executable(sort_tests test_sort.cpp)
target_link_libraries(sort_tests GTest::gtest_main)
target_compile_options(sort_tests PRIVATE -Wall -Wextra -Wpedantic)

add_executable(sort_bench bench.cpp)
target_compile_options(sort_bench PRIVATE -Wall -Wextra -Wpedantic)
