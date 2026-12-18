cmake_minimum_required(VERSION 3.20)

project(aisd_lab2 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    # Assignment requirement: the maximum warning level for MSVC.
    add_compile_options(/W4 /permissive- /utf-8 /EHsc)
else()
    # Assignment requirement: the strict warning set for GCC and Clang.
    add_compile_options(-Wall -Wextra -Wconversion -Wpedantic)
endif()

add_executable(aisd_lab2 main.cpp)
