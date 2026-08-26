cmake_minimum_required(VERSION 3.10)
project(hadron_falcon_collision C)

add_library(hadron_falcon_collision STATIC
    hadron_falcon_collision.c
)

target_include_directories(hadron_falcon_collision
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
)

set_target_properties(hadron_falcon_collision PROPERTIES
    C_STANDARD 90
    C_STANDARD_REQUIRED YES
    C_EXTENSIONS NO
)
