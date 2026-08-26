cmake_minimum_required(VERSION 3.10)
project(rt_time C)

set(CMAKE_C_STANDARD 90)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS ON)

add_library(rt_time STATIC
    rt_time_base.c
    rt_clock_core.c
    rt_clock_runtime.c
    rt_timers.c
    rt_time.c
)

target_include_directories(rt_time
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
)

option(RT_TIME_BUILD_TESTS "Build rt_time tests" OFF)

if(RT_TIME_BUILD_TESTS)
    enable_testing()

    add_executable(rt_time_tests
        tests/test_rt_time.c
    )

    target_link_libraries(rt_time_tests
        PRIVATE
            rt_time
    )

    add_test(NAME rt_time_tests COMMAND rt_time_tests)
endif()
