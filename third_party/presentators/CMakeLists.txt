cmake_minimum_required(VERSION 3.16)

project(presentators C)

option(PR_BUILD_EXAMPLES "Build example programs" ON)
option(PR_BUILD_TESTS "Build tests" ON)
option(PR_WARNINGS_AS_ERRORS "Treat compiler warnings as errors" ON)

function(pr_apply_c89 target_name)
    set_target_properties(${target_name} PROPERTIES
        C_STANDARD 90
        C_STANDARD_REQUIRED YES
        C_EXTENSIONS NO
    )
endfunction()

function(pr_apply_warnings target_name)
    if (MSVC)
        target_compile_options(${target_name} PRIVATE /W4)
        if (PR_WARNINGS_AS_ERRORS)
            target_compile_options(${target_name} PRIVATE /WX)
        endif()
    else()
        target_compile_options(${target_name} PRIVATE -Wall -Wextra -pedantic)
        if (PR_WARNINGS_AS_ERRORS)
            target_compile_options(${target_name} PRIVATE -Werror)
        endif()
    endif()
endfunction()

set(PR_SOURCES
    presenter_utils.c
    presenter_gdi.c
    presenter_gl.c
    presenter_dx9.c
    presenter_d3d11.c
    presenter_vk_wrap.c
    vk_presenter.c
    src/pr_fixed.c
    src/pr_surface.c
    src/pr_command_buffer.c
    src/pr_core.c
    src/pr_scene3d.c
    src/backends/pr_backend_null.c
    src/backends/pr_backend_memory.c
    src/backends/pr_backend_gdi.c
    src/backends/pr_backend_gl_win32.c
    src/backends/pr_backend_dx9.c
    src/backends/pr_backend_d3d11.c
    src/backends/pr_backend_vulkan.c
)

add_library(presentators STATIC ${PR_SOURCES})
pr_apply_c89(presentators)
pr_apply_warnings(presentators)

target_include_directories(presentators PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

if (WIN32)
    target_link_libraries(presentators PRIVATE opengl32 gdi32 user32 d3d9 d3d11 dxgi d3dcompiler)
endif()

if (PR_BUILD_EXAMPLES)
    add_executable(example_memory examples/example_memory.c)
    pr_apply_c89(example_memory)
    pr_apply_warnings(example_memory)
    target_link_libraries(example_memory PRIVATE presentators)

    add_executable(example_scene3d examples/example_scene3d.c)
    pr_apply_c89(example_scene3d)
    pr_apply_warnings(example_scene3d)
    target_link_libraries(example_scene3d PRIVATE presentators)

    add_executable(example_incremental examples/example_incremental.c)
    pr_apply_c89(example_incremental)
    pr_apply_warnings(example_incremental)
    target_link_libraries(example_incremental PRIVATE presentators)
endif()

if (PR_BUILD_TESTS)
    enable_testing()

    add_executable(test_memory tests/test_memory.c)
    pr_apply_c89(test_memory)
    pr_apply_warnings(test_memory)
    target_link_libraries(test_memory PRIVATE presentators)
    add_test(NAME presentators_memory COMMAND test_memory)

    add_executable(test_api tests/test_api.c)
    pr_apply_c89(test_api)
    pr_apply_warnings(test_api)
    target_link_libraries(test_api PRIVATE presentators)
    add_test(NAME presentators_api COMMAND test_api)

    add_executable(test_scene3d tests/test_scene3d.c)
    pr_apply_c89(test_scene3d)
    pr_apply_warnings(test_scene3d)
    target_link_libraries(test_scene3d PRIVATE presentators)
    add_test(NAME presentators_scene3d COMMAND test_scene3d)

    add_executable(test_iter2 tests/test_iter2.c)
    pr_apply_c89(test_iter2)
    pr_apply_warnings(test_iter2)
    target_link_libraries(test_iter2 PRIVATE presentators)
    add_test(NAME presentators_iter2 COMMAND test_iter2)

    add_executable(test_iter3 tests/test_iter3.c)
    pr_apply_c89(test_iter3)
    pr_apply_warnings(test_iter3)
    target_link_libraries(test_iter3 PRIVATE presentators)
    add_test(NAME presentators_iter3 COMMAND test_iter3)

    add_executable(test_iter4 tests/test_iter4.c)
    pr_apply_c89(test_iter4)
    pr_apply_warnings(test_iter4)
    target_link_libraries(test_iter4 PRIVATE presentators)
    add_test(NAME presentators_iter4 COMMAND test_iter4)

    add_executable(test_iter5 tests/test_iter5.c)
    pr_apply_c89(test_iter5)
    pr_apply_warnings(test_iter5)
    target_link_libraries(test_iter5 PRIVATE presentators)
    add_test(NAME presentators_iter5 COMMAND test_iter5)
endif()
