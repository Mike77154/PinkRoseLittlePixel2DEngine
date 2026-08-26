cmake_minimum_required(VERSION 3.10)
project(graphs_femmes C)

option(TEXTOVERLAY_BUILD_TESTS "Build the C89 test executable" ON)
option(TEXTOVERLAY_BUILD_EXAMPLES "Build example executables" ON)
option(TEXTOVERLAY_PROFILE_TINY "Strip optional features for tiny targets" OFF)
set(TEXTOVERLAY_CACHE_LINES "8" CACHE STRING "Max lines stored in runtime cache")

if (TEXTOVERLAY_PROFILE_TINY)
    set(TEXTOVERLAY_CACHE_LINES "4" CACHE STRING "Max lines stored in runtime cache" FORCE)
endif()

add_library(graphs_femmes STATIC
    graph_femme_text_overlay.c
)

target_include_directories(graphs_femmes
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
)

target_compile_definitions(graphs_femmes PUBLIC
    TEXTOVERLAY_CACHE_MAX_LINES=${TEXTOVERLAY_CACHE_LINES}
)

set_target_properties(graphs_femmes PROPERTIES
    C_STANDARD 90
    C_STANDARD_REQUIRED YES
    C_EXTENSIONS NO
)

if (TEXTOVERLAY_PROFILE_TINY)
    target_compile_definitions(graphs_femmes PUBLIC
        TEXTOVERLAY_ENABLE_BOX=0
        TEXTOVERLAY_ENABLE_CLAMP=0
        TEXTOVERLAY_ENABLE_SYSTEM=0
        TEXTOVERLAY_ENABLE_TEXT_ALIGN=0
        TEXTOVERLAY_ENABLE_MEASURE_TEXT=0
    )
endif()

if (MSVC)
    target_compile_options(graphs_femmes PRIVATE /W4)
else()
    target_compile_options(graphs_femmes PRIVATE
        -Wall
        -Wextra
        -Wpedantic
        -Wstrict-prototypes
        -Wmissing-prototypes
    )
endif()

if (TEXTOVERLAY_BUILD_EXAMPLES)
    add_executable(graphs_femmes_example_minimal
        examples/example_minimal.c
    )
    target_link_libraries(graphs_femmes_example_minimal PRIVATE graphs_femmes)
    target_include_directories(graphs_femmes_example_minimal PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

    set_target_properties(graphs_femmes_example_minimal PROPERTIES
        C_STANDARD 90
        C_STANDARD_REQUIRED YES
        C_EXTENSIONS NO
    )
endif()

if (TEXTOVERLAY_BUILD_TESTS)
    enable_testing()

    add_executable(graphs_femmes_tests
        tests/test_graph_femme_text_overlay.c
    )

    target_link_libraries(graphs_femmes_tests PRIVATE graphs_femmes)
    target_include_directories(graphs_femmes_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})

    set_target_properties(graphs_femmes_tests PROPERTIES
        C_STANDARD 90
        C_STANDARD_REQUIRED YES
        C_EXTENSIONS NO
    )

    if (MSVC)
        target_compile_options(graphs_femmes_tests PRIVATE /W4)
    else()
        target_compile_options(graphs_femmes_tests PRIVATE
            -Wall
            -Wextra
            -Wpedantic
            -Wstrict-prototypes
            -Wmissing-prototypes
        )
    endif()

    add_test(NAME graphs_femmes_tests COMMAND graphs_femmes_tests)
endif()
