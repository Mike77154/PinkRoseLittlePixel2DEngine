cmake_minimum_required(VERSION 3.16)

project(gr_apix C)

# C89-friendly core
set(CMAKE_C_STANDARD 90)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_library(gr_apix
    gr_apix.c
)

target_include_directories(gr_apix PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

# Portable backends (compilan en cualquier plataforma)
add_library(gr_apix_portable_backends
    backends/PC/portable/gr_backend_portable.c
)

target_link_libraries(gr_apix_portable_backends PUBLIC gr_apix)
target_include_directories(gr_apix_portable_backends PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

# Demo (PPM output)
add_executable(demo_sw_ppm
    examples/demo_sw_ppm.c
)

target_link_libraries(demo_sw_ppm PRIVATE gr_apix gr_apix_portable_backends)

# libm en plataformas donde haga falta (Linux típicamente)
if(UNIX)
    target_link_libraries(gr_apix PRIVATE m)
    target_link_libraries(demo_sw_ppm PRIVATE m)
endif()
