cmake_minimum_required(VERSION 3.15)
project(rendimental C)

option(RENDIMENTAL_ENABLE_OPENGL "Enable OpenGL backend" ON)

add_library(rendimental STATIC
    rendimental_core.c
    rendimental_registry.c
    rend_backend_window_dummy.c
    rend_backend_gfx_softfb.c
    render_pc.c
    render_console.c
)

target_include_directories(rendimental PUBLIC ${CMAKE_CURRENT_LIST_DIR})

if(RENDIMENTAL_ENABLE_OPENGL)
    target_sources(rendimental PRIVATE rend_backend_gfx_gl.c)
    target_compile_definitions(rendimental PRIVATE RENDIMENTAL_ENABLE_OPENGL=1)
else()
    target_compile_definitions(rendimental PRIVATE RENDIMENTAL_ENABLE_OPENGL=0)
endif()

if(WIN32)
    target_sources(rendimental PRIVATE backends/rend_backend_window_hwnd_core_win32.c)
    target_link_libraries(rendimental PUBLIC opengl32)
endif()
