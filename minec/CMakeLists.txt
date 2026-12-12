cmake_minimum_required(VERSION 4.2)

project(minec LANGUAGES CXX)
add_library(minec)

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
        net/connection.cpp
        player.cpp
)
