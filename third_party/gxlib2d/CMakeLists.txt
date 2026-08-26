cmake_minimum_required(VERSION 3.10)
project(gxlib2d C)

add_library(gxlib2d STATIC
    gx2d_affine2d.c
    gx2d_camera.c
    gx2d_move2d.c
    gx2d_rotate.c
    gx2d_scale.c
    gx2d_transform.c
    math_helpers/gx2d_math.c
)

set_target_properties(gxlib2d PROPERTIES
    C_STANDARD 90
    C_STANDARD_REQUIRED YES
    C_EXTENSIONS OFF
)

target_include_directories(gxlib2d
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/core
        ${CMAKE_CURRENT_SOURCE_DIR}/math_helpers
)

if(NOT MSVC)
    target_link_libraries(gxlib2d PUBLIC m)
endif()

include(CTest)

if(BUILD_TESTING)
    add_executable(gxlib2d_selftest
        tests/test_gxlib2d.c
    )

    set_target_properties(gxlib2d_selftest PROPERTIES
        C_STANDARD 90
        C_STANDARD_REQUIRED YES
        C_EXTENSIONS OFF
    )

    target_link_libraries(gxlib2d_selftest PRIVATE gxlib2d)
    add_test(NAME gxlib2d_selftest COMMAND gxlib2d_selftest)
endif()
