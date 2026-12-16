# CVM++ Bytecode Compiler & Stack Virtual Machine — Author: Hardik Jain
cmake_minimum_required(VERSION 3.14)
project(CVMpp VERSION 1.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(MSVC)
    add_compile_options(/W4)
else()
    add_compile_options(-Wall -Wextra -Wpedantic)
endif()

add_library(cvm_core STATIC
    src/lexer.cpp
    src/parser.cpp
    src/compiler.cpp
    src/vm.cpp
)
target_include_directories(cvm_core PUBLIC src)

add_executable(cvm src/main.cpp)
target_link_libraries(cvm PRIVATE cvm_core)

enable_testing()
add_executable(cvm_tests tests/test_runner.cpp)
target_link_libraries(cvm_tests PRIVATE cvm_core)
add_test(NAME CVMppIntegrationTests COMMAND cvm_tests ${CMAKE_SOURCE_DIR}/scripts)
