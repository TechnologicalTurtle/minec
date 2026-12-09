cmake_minimum_required(VERSION 4.2)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# HUGE thanks to https://github.com/rafagaitan/cpp-modules-cmake/blob/main/CMakeLists.txt!
set(PREBUILT_MODULE_PATH ${CMAKE_BINARY_DIR}/modules)
add_compile_options(-fmodules)
set(CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/CMakeModules;${CMAKE_MODULE_PATH}")

project(minec)

add_subdirectory(minec)
add_subdirectory(Client)