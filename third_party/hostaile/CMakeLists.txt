cmake_minimum_required(VERSION 3.16)

project(hostaile C)

# Optional Objective-C sources on macOS
if(APPLE)
  enable_language(OBJC)
endif()

option(HOSTAILE_DISABLE_X11 "Disable X11 backends on Unix" OFF)
option(HOSTAILE_DISABLE_GLX "Disable GLX backend on X11" OFF)
option(HOSTAILE_DISABLE_COCOA "Disable Cocoa backend on macOS" OFF)
option(HOSTAILE_DISABLE_COCOA_OPENGL "Disable NSOpenGL backend on macOS" OFF)

add_library(hostaile STATIC
  src/hostaile_core.c
  src/hostaile_registry.c
  src/hostaile_builtins.c

  src/backends/platform_headless.c
  src/backends/gfx_null.c

  # Windows
  src/backends/platform_win32.c
  src/backends/gfx_win32_gdi.c
  src/backends/gfx_win32_wgl.c
  src/backends/gfx_win32_d3d9.c

  # X11
  src/backends/platform_x11.c
  src/backends/gfx_x11_sw.c
  src/backends/gfx_x11_glx.c
  src/backends/gfx_x11_egl.c

  # Wayland (stubs)
  src/backends/platform_wayland.c
  src/backends/gfx_wayland_egl.c

  # macOS Cocoa
  src/backends/platform_cocoa.m
  src/backends/gfx_cocoa_opengl.m
  src/backends/gfx_cocoa_metal.m
)

target_include_directories(hostaile PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

# ---------------------------------------------------------------------------
# Windows link deps
# ---------------------------------------------------------------------------
if(WIN32)
  target_link_libraries(hostaile user32 gdi32 opengl32 d3d9)
endif()

# ---------------------------------------------------------------------------
# macOS frameworks
# ---------------------------------------------------------------------------
if(APPLE)
  find_library(COCOA_FRAMEWORK Cocoa)
  find_library(OPENGL_FRAMEWORK OpenGL)
  if(COCOA_FRAMEWORK)
    target_link_libraries(hostaile ${COCOA_FRAMEWORK})
  endif()
  if(OPENGL_FRAMEWORK)
    target_link_libraries(hostaile ${OPENGL_FRAMEWORK})
  endif()
endif()

# ---------------------------------------------------------------------------
# Unix deps (X11 + GL)
# ---------------------------------------------------------------------------
if(UNIX AND NOT APPLE)
  # If X11 is not available, automatically disable X11 code paths unless user forced it ON.
  if(NOT HOSTAILE_DISABLE_X11)
    find_package(X11)
    if(X11_FOUND)
      target_include_directories(hostaile PRIVATE ${X11_INCLUDE_DIR})
      target_link_libraries(hostaile ${X11_LIBRARIES})
    else()
      target_compile_definitions(hostaile PRIVATE HOSTAILE_DISABLE_X11=1)
    endif()
  else()
    target_compile_definitions(hostaile PRIVATE HOSTAILE_DISABLE_X11=1)
  endif()

  # GLX backend usually requires libGL headers + link
  if(NOT HOSTAILE_DISABLE_GLX)
    find_package(OpenGL)
    if(OpenGL_FOUND)
      target_link_libraries(hostaile ${OPENGL_gl_LIBRARY})
    else()
      target_compile_definitions(hostaile PRIVATE HOSTAILE_DISABLE_GLX=1)
    endif()
  else()
    target_compile_definitions(hostaile PRIVATE HOSTAILE_DISABLE_GLX=1)
  endif()
endif()
