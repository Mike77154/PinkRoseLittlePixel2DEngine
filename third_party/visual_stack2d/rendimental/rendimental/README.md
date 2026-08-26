# Rendimental (lego-ready)

Este refactor deja a **Rendimental** como un "núcleo" agnóstico con backends enchufables.

## Qué cambió (vs original)

- ✅ Se completó el **selector de backends**: ahora hay un **registry** (`ren_register_*` / `ren_get_registered_*`).
- ✅ Se agregó **`ren_create_ex`** con `Ren_Result` detallado + `ren_get_last_error()`.
- ✅ Se agregó backend **SOFT_FB** (framebuffer BGRA32) para pipeline software.
- ✅ Se agregó backend de ventana **Dummy** (headless).
- ✅ En Win32, se agregó backend de ventana **HOWM89** (Howlund Window Maker 89, backend-provider driven).
  - Además crea **WGL** y expone `RenGL_WindowFuncs` por `query_interface(REN_IID_GL_WINDOWFUNCS)`.
- ✅ El core ahora hace **resize robusto**: detecta cambios de tamaño y llama a `gfx->resize`.

## Pipeline recomendado ("bloques de lego")

### A) Software rendering + Presentator

1) `Rendimental` con `REN_GFX_BACKEND_SOFT_FB`
2) Lees el framebuffer con `ren_softfb_get_view()`
3) Lo presentas con tu `presentators_agnostic` (GDI/DX9/VK)

### B) OpenGL

1) `Rendimental` con `REN_WIN_BACKEND_HOWM89` + `REN_GFX_BACKEND_GRAPIX_GL`
2) El backend Win32 provee WGL y el backend GL dibuja y hace swap.

## Notas

- El core **no** depende de Win32/SDL/X11. Esos headers viven en backends.
- Si no quieres OpenGL, compila con `RENDIMENTAL_ENABLE_OPENGL=0`.


## Backends de consola: árbol canónico

Ahora los backends de consola tienen esta forma:

```txt
backends/Console/
  public_native/<plataforma>/
  experimental_public/<plataforma>/
  gated/<plataforma>/
```

Los archivos planos `backends/Console/*.c` quedaron como **wrappers de compatibilidad** para no romper scripts viejos.

Si vas a integrar por fuentes explícitas, usa `backends/Console/CONSOLE_BACKEND_SOURCES.mk`.
