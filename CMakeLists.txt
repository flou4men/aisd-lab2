cmake_minimum_required(VERSION 4.1)

set(CMAKE_CXX_MODULE_STD ON)
set(CMAKE_EXPERIMENTAL_CXX_IMPORT_STD 451f2fe2-a8a2-47c3-bc32-94786d8fc91b)

project("aisd_lab2" CXX)

add_executable("aisd_lab2")

target_compile_features("aisd_lab2" PUBLIC cxx_std_23)

target_sources("aisd_lab2" PRIVATE "main.cpp")

if(MSVC)
    target_compile_options("aisd_lab2" PRIVATE /W4 /permissive-)
endif()
