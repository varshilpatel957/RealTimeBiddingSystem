cmake_minimum_required(VERSION 3.10)
project(RTBExchange)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(CMAKE_CXX_COMPILER_ID MATCHES "GNU|Clang")
    add_compile_options(-O3 -march=native -pthread)
endif()

include_directories(${CMAKE_SOURCE_DIR}/include)

add_executable(rtb_engine src/main.cpp)