cmake_minimum_required(VERSION 3.28)
project(quicksort_parallel)

find_package(TBB REQUIRED)

set(CMAKE_CXX_STANDARD 20)
add_executable(quicksort_parallel main.cpp)
target_compile_options(quicksort_parallel PRIVATE -fno-tree-vectorize -fno-vectorize -fno-slp-vectorize)
target_link_libraries(quicksort_parallel PRIVATE TBB::tbb)
