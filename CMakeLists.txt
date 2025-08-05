cmake_minimum_required(VERSION 3.25)

project(Chimera VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS ON)

if(MSVC)
    add_compile_options(/W4 /permissive-)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()


add_library(Chimera SHARED
    src/main.cpp
    src/core/allocator.cpp
    src/utils/scanner.cpp
    src/utils/logger.cpp
)

target_include_directories(Chimera PRIVATE include)
target_link_libraries(Chimera PRIVATE minhook_lib psapi)

target_compile_features(Chimera PRIVATE cxx_std_23)

