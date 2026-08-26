/* hostaile_builtins.c - register compiled-in builtin backends */

#include "hostaile/hostaile_backend.h"

/* Platform backends */
void hostaile_register_platform_win32(void);
void hostaile_register_platform_x11(void);
void hostaile_register_platform_wayland(void);
void hostaile_register_platform_cocoa(void);
void hostaile_register_platform_headless(void);

/* Gfx backends */
void hostaile_register_gfx_null(void);
void hostaile_register_gfx_win32_gdi(void);
void hostaile_register_gfx_win32_wgl(void);
void hostaile_register_gfx_win32_d3d9(void);
void hostaile_register_gfx_x11_sw(void);
void hostaile_register_gfx_x11_glx(void);
void hostaile_register_gfx_x11_egl(void);
void hostaile_register_gfx_wayland_egl(void);
void hostaile_register_gfx_cocoa_opengl(void);
void hostaile_register_gfx_cocoa_metal(void);

void hostaile_register_builtin_backends(void)
{
    /* Always register a null backend (portable). */
    hostaile_register_gfx_null();

    /* Headless platform is portable. */
    hostaile_register_platform_headless();

#if defined(_WIN32)
    hostaile_register_platform_win32();
    hostaile_register_gfx_win32_gdi();
    hostaile_register_gfx_win32_wgl();
    hostaile_register_gfx_win32_d3d9();
#elif defined(__APPLE__)
    hostaile_register_platform_cocoa();
    hostaile_register_gfx_cocoa_metal();
    hostaile_register_gfx_cocoa_opengl();
#else
    /* Unix-like */
    hostaile_register_platform_x11();
    hostaile_register_platform_wayland();

    hostaile_register_gfx_x11_sw();
    hostaile_register_gfx_x11_glx();
    hostaile_register_gfx_x11_egl();
    hostaile_register_gfx_wayland_egl();
#endif
}
