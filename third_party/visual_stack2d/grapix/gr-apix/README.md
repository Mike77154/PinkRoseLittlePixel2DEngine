# gr-apix

API de render universal en **C89**: cola de comandos + un backend que tú implementas.

## Filosofía

- **Core mínimo** (`gr_apix.c/.h`):
  - encolas comandos (`GR_Command`) y luego `gr_present()` los envía al backend
  - mantiene un **arena** interno para copiar payloads (texto, polígonos, texturas)

- **Backend = traductor**:
  - recibe comandos y los adapta a un “modelo” de hardware:
    - **FrameBuffer / raster** (PC, SW, etc.)
    - **Tile/PPU** (NES/SNES/GB/GBA/MD…)
    - **Poly2D** (PSX/Saturn/DC…)

## Novedades (0.3.0)

- `GR_Caps` + `GR_BackendFamily` (enfoque por familia)
- `GR_FallbackPolicy` (STRICT / BEST_EFFORT / AUTO)
- **Texturas**: `GR_CMD_TEX_CREATE/UPDATE/DESTROY` + API `gr_tex_*()`
- **Sprites** texturizados: `GR_CMD_SPRITE` + helper `gr_draw_sprite_ex()`
- **Scissor**: `GR_CMD_SET_SCISSOR / GR_CMD_CLEAR_SCISSOR` + API `gr_set_scissor()`

## Uso mínimo

```c
#include "gr_apix.h"
#include "backends/PC/portable/gr_backend_portable.h"

int main(void)
{
    GR_SWBackend sw;
    GR_Context *ctx;

    const gr_num W = 320, H = 200;
    static gr_unum fb[320 * 200];

    gr_sw_backend_init(&sw, W, H, fb, (int)W);

    /* Recomendado: create_context_ex() para que el core conozca caps */
    {
        GR_ContextConfig cfg;
        memset(&cfg, 0, sizeof(cfg));
        cfg.width  = W;
        cfg.height = H;
        cfg.submit = gr_backend_sw();
        cfg.user_data = &sw;
        cfg.get_caps = gr_sw_backend_get_caps;
        cfg.fallback_policy = GR_FALLBACK_AUTO;
        ctx = gr_create_context_ex(&cfg);
    }

    gr_clear(ctx, (GR_Color){ GR_COLOR_VALUE_RGBA(0,0,0,255) });
    gr_fill_rect(ctx, 10, 10, 50, 30, (GR_Color){ GR_COLOR_VALUE_RGBA(255,0,0,255) });

    gr_present(ctx);

    gr_sw_write_ppm(&sw, "out.ppm");

    gr_destroy_context(ctx);
    gr_sw_backend_shutdown(&sw);
    return 0;
}
```

## Texturas + Sprite

```c
/* RGBA8888 en memoria: bytes R,G,B,A */
unsigned char *pix = ...;
GR_TexId tex = gr_tex_create(ctx, 64, 64, GR_PIXFMT_RGBA8888, pix, 64*4);

gr_set_blend(ctx, GR_BLEND_ALPHA);

gr_draw_sprite_ex(ctx, tex,
    80, 60, 128, 128,   /* dst rect */
    0,  0,  64,  64,    /* src rect (atlas) */
    (GR_Color){ GR_COLOR_VALUE_RGBA(255,255,255,255) },
    0);

gr_tex_destroy(ctx, tex);
```

## Backends de consola (taxonomía + wrappers de compatibilidad)

Los backends de consola quedaron separados en el árbol canónico:

```txt
backends/consoles/
  public_native/
  experimental_public/
  gated/
```

- Los archivos planos de `backends/consoles/*.c` siguen existiendo, pero ahora son **wrappers de compatibilidad**.
- El código fuente canónico vive en subcarpetas por **estatus** y **plataforma**.
- La API pública no cambió: sigues incluyendo el header de siempre.

```c
#include "backends/consoles/gr_console_backends.h"
```

Si integras por listas explícitas de fuentes, usa `backends/consoles/CONSOLE_BACKEND_SOURCES.mk`.

## Build (CMake)

```bash
mkdir build
cd build
cmake ..
cmake --build .
```
