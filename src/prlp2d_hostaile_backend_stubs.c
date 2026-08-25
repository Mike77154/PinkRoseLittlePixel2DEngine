/* Optional HostAile GPU backends not linked in the default Win32-GDI build. */
void hostaile_register_gfx_win32_wgl(void) { }
void hostaile_register_gfx_win32_d3d9(void) { }
void hostaile_register_platform_x11(void) { }
void hostaile_register_platform_wayland(void) { }
void hostaile_register_platform_cocoa(void) { }
void hostaile_register_gfx_x11_sw(void) { }
void hostaile_register_gfx_x11_glx(void) { }
void hostaile_register_gfx_x11_egl(void) { }
void hostaile_register_gfx_wayland_egl(void) { }
void hostaile_register_gfx_cocoa_opengl(void) { }
void hostaile_register_gfx_cocoa_metal(void) { }
