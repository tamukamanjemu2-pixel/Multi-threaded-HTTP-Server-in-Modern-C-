cmake_minimum_required(VERSION 3.16)
project(http_server VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(CMAKE_CXX_COMPILER_ID MATCHES "Clang|AppleClang|GNU")
    add_compile_options(-Wall -Wextra -Wpedantic -Wconversion -Wshadow)
endif()

add_executable(http_server
        src/main.cpp
        src/thread_pool.cpp
        src/http_server.cpp
)

target_include_directories(http_server PRIVATE include)