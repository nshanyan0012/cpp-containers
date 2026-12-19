cmake_minimum_required(VERSION 3.16)
project(cpp_containers LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
if(NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

add_compile_options(-Wall -Wextra -Wpedantic)

# Header-only library
add_library(containers INTERFACE)
target_include_directories(containers INTERFACE include)

add_executable(demo examples/demo.cpp)
target_link_libraries(demo PRIVATE containers)

enable_testing()
foreach(t test_vector test_lru)
  add_executable(${t} tests/${t}.cpp)
  target_link_libraries(${t} PRIVATE containers)
  target_compile_options(${t} PRIVATE -UNDEBUG)
  add_test(NAME ${t} COMMAND ${t})
endforeach()
