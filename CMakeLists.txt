cmake_minimum_required(VERSION 3.10)
project(kdz3_dlog LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
add_compile_options(-Wall -Wextra -Wpedantic)

add_library(dlog INTERFACE)
target_include_directories(dlog INTERFACE ${CMAKE_SOURCE_DIR}/include)

add_executable(demo apps/demo.cpp)
target_link_libraries(demo PRIVATE dlog)