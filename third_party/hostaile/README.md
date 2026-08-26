# HostAile (lego edition)

HostAile is a **self-contained** host/runtime library:

- ✅ Window creation + event pumping + time.
- ✅ Optional "gfx backends" that create a context/device bound to a window.
- ✅ **Pluggable backends**: you can register your own platform/gfx backends and use HostAile as a lego connector.

> The core **does not depend on any other user libraries**.  
> Backends depend only on their OS/system SDKs (Win32, X11, Cocoa, etc).

---

## Architecture

HostAile has two layers:

1) **Platform backend** (window + events + time)  
2) **Gfx backend** (optional) (WGL, D3D9, GDI, GLX, etc.)

Both are selected by **name** at runtime.

---

## Public API

See: `include/hostaile/hostaile.h`

Key functions:

- `host_init_ex({ .platform_backend = "auto" })`
- `host_window_create(...)`
- `host_poll_events()`
- `host_time_seconds()`
- `host_gfx_create(window, { .backend = "auto" })`
- `host_gfx_make_current()`, `host_gfx_present()`
- `host_window_query()`, `host_gfx_query()` for native handles.

---

## Built-in backend names

### Platform backends

| OS | Backend name | Notes |
|---|---|---|
| Windows 32/64 | `win32` | Same backend, built for x86 or x64 |
| Linux/BSD 32/64 | `x11` | Requires Xlib development headers |
| Linux (future) | `wayland` | Stub placeholder (not implemented yet) |
| macOS 64 (and legacy 32) | `cocoa` | Minimal manual event pump |

### Gfx backends

| OS | Backend name | Notes |
|---|---|---|
| Windows | `win32_d3d9` | Creates `IDirect3DDevice9*` |
| Windows | `win32_wgl` | Creates `HGLRC` and uses `SwapBuffers` |
| Windows | `win32_gdi` | Provides a DIB BGRA32 buffer + blit |
| X11 | `x11_glx` | Best-effort GLX context (uses window's visual) |
| X11 | `x11_sw` | Software BGRA32 buffer + `XPutImage` |
| X11 | `x11_egl` | Stub placeholder |
| Wayland | `wayland_egl` | Stub placeholder |
| macOS | `cocoa_opengl` | NSOpenGLContext (deprecated by Apple) |
| macOS | `cocoa_metal` | Stub placeholder |
| Any | `null` | No-op backend |

> **32-bit vs 64-bit**: the same backend names work for both; the architecture is selected by your toolchain.

---

## Native handle querying

HostAile core headers do not include platform headers.
Use `host_window_query()` / `host_gfx_query()`:

Example (Win32):

```c
Host_NativeHandle h;
host_window_query(w, HOSTA_IID_WIN32_HWND, &h);
HWND hwnd = (HWND)h.ptr;
```

Example (X11):

```c
Host_NativeHandle d, w;
host_window_query(win, HOSTA_IID_X11_DISPLAY, &d);
host_window_query(win, HOSTA_IID_X11_WINDOW, &w);

Display* dpy = (Display*)d.ptr;
Window   xwin = (Window)w.uptr;
```

---

## Plug your own backends

See `include/hostaile/hostaile_backend.h`

Register:

```c
host_register_platform_backend(&my_platform_vt);
host_register_gfx_backend(&my_gfx_vt);
```

Then select by name:

```c
Host_InitDesc init = { "my_platform", 1 };
host_init_ex(&init);

Host_GfxDesc gd = { "my_gfx", 1, 0 };
Host_Gfx* g = host_gfx_create(w, &gd);
```

---

## Notes / TODO

- Wayland backend is a stub placeholder.
- EGL backend is a stub placeholder.
- Metal backend is a stub placeholder.

The project already has the registry/hooks so these can be implemented cleanly when you want.
