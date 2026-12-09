cmake_minimum_required(VERSION 4.2)

project(minec LANGUAGES CXX)
add_library(minec)

set_target_properties(minec PROPERTIES
        CXX_STANDARD 20
        CXX_STANDARD_REQUIRED ON
        CMAKE_CXX_EXTENSIONS OFF
)

find_package(ZLIB)
target_link_libraries(minec
        ssl
        crypto
        ZLIB::ZLIB
)
target_sources(minec
    PUBLIC FILE_SET CXX_MODULES FILES
        types.cpp
        net/encryption.cpp
        net/compression.cpp
        net/packet.cpp
)
