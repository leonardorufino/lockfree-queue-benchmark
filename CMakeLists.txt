cmake_minimum_required(VERSION 3.15)
project(lockfree-queue-benchmark CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -O3 -march=native -pthread")

find_package(Boost REQUIRED COMPONENTS)
add_executable(lockfree-queue-benchmark
    src/queue_benchmark.cpp
)

target_include_directories(lockfree-queue-benchmark PRIVATE include)
target_link_libraries(lockfree-queue-benchmark PRIVATE Boost::boost)
