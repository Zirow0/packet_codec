cmake_minimum_required(VERSION 3.15)
project(packet_codec C)

add_library(packet_codec STATIC
    src/packet_codec.c
)

target_include_directories(packet_codec
    PUBLIC include
)

target_compile_options(packet_codec PRIVATE
    -std=c18
    -Wall
    -Wextra
)
