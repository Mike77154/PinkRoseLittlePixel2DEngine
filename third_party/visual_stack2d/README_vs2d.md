# VS2D Visual Stack

Cierre del **stack visual 2D** sobre estas 4 librerías, manteniéndolas como bloques lego:

- `img` = raster y surfaces
- `gr-apix` = cola/API de comandos 2D
- `grv` = orquestación de frame y ownership interno
- `rendimental` = framebuffer final 2D (`SOFT_FB`)

`vs2d` sigue siendo solo el **pegamento API** entre ellas.

## Orden real de la cadena

```txt
RGBA / surfaces / raster data
    -> img
    -> gr-apix
    -> grv
    -> rendimental (soft framebuffer final)
```

## Qué agrega `vs2d`

- `vs2d_fixed_arena.*`
  - arena estática C89
  - sin `malloc` del sistema para el bridge
  - adaptadores de allocator para `gr-apix` y `rendimental`

- `vs2d_visual_stack.*`
  - crea el stack 2D fijo
  - conecta `grv` con `rendimental` usando setters públicos de `grv`
  - implementa un backend `GR_BackendSubmit` que rasteriza sobre `img`
  - usa el `soft framebuffer` de `rendimental` como superficie final
  - mantiene un banco de texturas con memoria fija reutilizable por slot
  - expone estado y diagnósticos del bridge

## Restricciones y contratos

- C89
- `vs2d` no usa heap del sistema
- `render_pc` / `render_console` ahora respetan el allocator de `rendimental`
- `grv`, `gr-apix`, `img` y `rendimental` siguen siendo módulos separados
- `grv` ya no necesita que `vs2d` conozca el layout privado de `GRX_Context`

## Qué soporta el backend bridge

- clear
- blend `opaque` y `alpha`
- scissor
- transform **translate-only** (caps coherentes: sin scale/rotate/affine)
- point / line / rect / tri / quad / circle
- texturas `RGBA8888` y `RGB565`
- sprites axis-aligned con escala nearest por rect destino y flip
- polígono relleno por fan

## Qué deja fuera a propósito

- `INDEX8` como textura de `gr-apix` (sin paleta explícita en el contrato)
- affine general / rotación / escala por matriz en el backend bridge
- texto de `gr-apix` en `vs2d`
- semántica real de `layer` en el raster inmediato actual

Cuando entran comandos no soportados por el glue, `vs2d` deja trazas en su estado:

- `vs2d_stack_last_error()`
- `vs2d_stack_last_warning()`
- `vs2d_status_string()`

## Banco de texturas

`cfg.max_textures` ya no mezcla mal el contrato:

- `VS2D_TEXTURE_SLOT_CAP` / `VS2D_MAX_TEXTURES` = **hard cap** de compilación
- `cfg.max_textures` = **runtime slot limit** dentro de ese hard cap

La memoria de texturas ya no depende de un arena monotónico. Al destruir una textura,
ese hueco vuelve a quedar disponible para nuevas definiciones.

## Uso básico

```c
static unsigned char g_gr_mem[96 * 1024];
static unsigned char g_ren_mem[320 * 240 * 4 + 16 * 1024];
static unsigned char g_tex_mem[128 * 1024];

VS2D_Stack stack;
VS2D_Config cfg;
VS2D_Memory mem;

vs2d_config_init(&cfg);
cfg.max_textures = 32; /* runtime limit dentro del hard cap */

mem.gr_memory = g_gr_mem;
mem.gr_memory_size = sizeof(g_gr_mem);
mem.ren_memory = g_ren_mem;
mem.ren_memory_size = sizeof(g_ren_mem);
mem.texture_memory = g_tex_mem;
mem.texture_memory_size = sizeof(g_tex_mem);

if (!vs2d_stack_init(&stack, &cfg, &mem)) {
    return 1;
}
```

## Frame callback

Dentro del callback usas `gr-apix` normal:

```c
GR_Context *gr = vs2d_stack_gr(stack);
gr_clear(gr, color);
gr_fill_rect(gr, ...);
gr_draw_sprite_ex(gr, ...);
```

## Diagnóstico

Después del frame puedes consultar:

```c
VS2D_Status err  = vs2d_stack_last_error(&stack);
VS2D_Status warn = vs2d_stack_last_warning(&stack);
```

y convertirlos a texto con:

```c
vs2d_status_string(err)
```

## Salida para la futura cola de salida

El framebuffer final queda accesible por:

- `vs2d_stack_view()` -> `Ren_SoftFB_View`
- `vs2d_stack_target()` -> `IMG_Surface`

Eso deja el visual stack listo para la futura cola de salida:

```txt
hostaile + hwnd + presentators
```

## Demo

Compilar y correr:

```sh
./build_demo.sh
```

Genera:

```txt
build/demo_vs2d.ppm
```


## Fase 3

Se añadió una suite de regresión y smoke tests:

```sh
sh run_phase3_suite.sh
```

Archivos principales:

- `tests/test_img_smoke.c`
- `tests/test_grapix_smoke.c`
- `tests/test_grv_handles.c`
- `tests/test_rendimental_frontends.c`
- `tests/test_vs2d_regressions.c`
- `PHASE3_CHECKLIST.md`
- `PHASE3_RESULTS.md`
