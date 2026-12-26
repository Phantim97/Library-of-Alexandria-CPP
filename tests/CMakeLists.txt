# Tests, built on their own (the repo has no top-level build):
#   cmake -S tests -B build-tests && cmake --build build-tests && ctest --test-dir build-tests
# With AddressSanitizer, to catch leaks: add -DCMAKE_CXX_FLAGS=-fsanitize=address
cmake_minimum_required(VERSION 3.14)
project(LibraryTests LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
enable_testing()

set(ROOT ${CMAKE_CURRENT_SOURCE_DIR}/..)

add_executable(test_mempool test_mempool.cpp)
target_include_directories(test_mempool PRIVATE ${ROOT}/Performance/Structures)

add_executable(test_hsv test_hsv.cpp)
target_include_directories(test_hsv PRIVATE "${ROOT}/Algorithms/Computer Vision")
# The gray bug turns NaN into a byte. x86 happens to give 0, so only the sanitizer sees it.
if(NOT MSVC)
    target_compile_options(test_hsv PRIVATE -fsanitize=float-cast-overflow -fno-sanitize-recover=all)
    target_link_options(test_hsv PRIVATE -fsanitize=float-cast-overflow)
endif()

# With ThreadSanitizer, to catch data races: add -DCMAKE_CXX_FLAGS=-fsanitize=thread
find_package(Threads REQUIRED)
add_executable(test_lfq test_lfq.cpp)
target_include_directories(test_lfq PRIVATE ${ROOT}/Performance/Structures)
target_link_libraries(test_lfq PRIVATE Threads::Threads)

foreach(t test_mempool test_hsv test_lfq)
    add_test(NAME ${t} COMMAND ${t})
endforeach()
