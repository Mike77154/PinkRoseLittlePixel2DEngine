# anim2d_fixed

Motorcito de animación/composición 2D en **C89**, **sin heap**, **sin `malloc`**, **sin `realloc`**, **sin `float`/`double`**, con **fixed-point Q16.16** para transformaciones y **timeline por ticks enteros** para que la reproducción sea estable y determinista.

## Qué trae

- **Animación frame-by-frame** desde:
  - **spritesheets / atlas** (`anim2d_build_frames_from_grid`)
  - **rectángulos arbitrarios** (`anim2d_build_frames_from_rects`)
  - **imágenes sueltas ya decodificadas** (`anim2d_build_frames_from_surfaces`)
- **Reutilización de frames** con secuencias arbitrarias:
  - `anim2d_build_clip_from_indices`
- **Reproductor determinista**:
  - `ONCE`, `LOOP`, `PINGPONG`
  - actualización por **ticks enteros**, no por reloj del sistema
- **Compositor software**:
  - RGBA8888 empaquetado como `0xRRGGBBAA`
  - alpha blend
  - modulación RGBA
  - flip X/Y
  - escala nearest-neighbor con fixed-point
- **Escena sin heap**:
  - inserción estable por `sort_key`
  - capacidad fija por `ANIM2D_SCENE_MAX_ITEMS`

## Qué NO hace

A propósito, este runtime **no decodifica PNG/GIF/JPG**.  
La idea es mantenerlo **agnóstico** y 100% portable: tú le entregas `surfaces` ya decodificadas a **RGBA8888** y el motor hace lo demás.

Eso encaja con el enfoque de motores 2D que animan tanto **imágenes individuales** como **spritesheets**, y con el patrón de **sprite swap / frame-by-frame** por intercambio de sprites en runtime.

## Por qué está armado así

Usé **fixed-point** para la parte espacial y dejé la línea de tiempo en **ticks enteros**.  
La combinación está pensada para minimizar variaciones entre plataformas: sistemas deterministas comerciales como Photon Quantum reemplazan `float`/`double` por fixed-point justamente para asegurar determinismo cross-platform, y `Q16.16` es un formato fijo muy común en bibliotecas dedicadas a este tipo de aritmética.

## Estructura

```text
anim2d_fixed/
├── Makefile
├── README.md
├── src/
│   ├── anim2d_fixed.c
│   └── anim2d_fixed.h
├── demo/
│   └── demo_ppm.c
└── test/
    └── test_anim2d.c
```

## Build

```bash
make
```

Genera:

- `demo_ppm`
- `test_anim2d`

## Test

```bash
./test_anim2d
```

## Demo

```bash
./demo_ppm
```

Eso escupe una secuencia de archivos:

```text
demo_000.ppm
demo_001.ppm
...
demo_023.ppm
```

Son imágenes PPM crudas para inspeccionar rápidamente el compositor sin depender de SDL, raylib, Allegro o backend alguno.

## Uso mínimo

```c
#include "anim2d_fixed.h"

#define MAX_FRAMES 16
#define MAX_KEYS   32

static anim2d_u32 atlas_pixels[256 * 256];
static anim2d_surface_t atlas;
static anim2d_frame_t bank[MAX_FRAMES];
static anim2d_keyframe_t clip_keys[MAX_KEYS];
static anim2d_clip_t walk_clip;
static anim2d_instance_t actor;

void init_anim(void)
{
    anim2d_surface_init(&atlas, 256, 256, 256, atlas_pixels);

    anim2d_build_frames_from_grid(
        &atlas,
        0, 0,
        32, 32,
        4, 1,
        0, 0,
        16, 16,
        bank, MAX_FRAMES
    );

    anim2d_build_clip_constant(
        bank,
        4,
        5,
        clip_keys,
        MAX_KEYS,
        &walk_clip,
        ANIM2D_CLIP_LOOP
    );

    anim2d_instance_init(&actor, &walk_clip);
    anim2d_instance_set_position(&actor, ANIM2D_FP_FROM_INT(120), ANIM2D_FP_FROM_INT(80));
}
```

## Secuencia arbitraria reusando frames

Esto es la parte buena si quieres “convertir cualquier secuencia” a clip sin duplicar datos:

```c
static anim2d_u16 seq_idx[]   = { 0, 1, 2, 1, 0, 3, 4, 3 };
static anim2d_u16 seq_ticks[] = { 3, 3, 3, 3, 6, 2, 2, 2 };

anim2d_build_clip_from_indices(
    bank,
    seq_idx,
    seq_ticks,
    0,
    8,
    clip_keys,
    MAX_KEYS,
    &walk_clip,
    ANIM2D_CLIP_LOOP
);
```

Con eso puedes:

- reutilizar frames
- construir animaciones desde atlas o imágenes sueltas
- definir duraciones por frame
- mantener todo en memoria estática

## Integración con un renderer real

Este runtime ya resuelve:

- sampling de frame actual
- reproducción
- composición software determinista

Si luego quieres enchufarlo a SDL/raylib/OpenGL/tu backend, tienes dos caminos:

1. seguir usando el compositor software tal cual, o  
2. usar solo el **player** y mandar el `frame->rect` / `surface` a tu renderer.

## Notas prácticas

- `scale_x` y `scale_y` deben ser positivas.
- `override_frame` te deja usar una instancia como sprite estático o hacer sprite-swap manual.
- `ANIM2D_SCENE_MAX_ITEMS` se puede redefinir al compilar.
- El formato de pixel interno es **siempre** `0xRRGGBBAA`.
- La librería evita heap por completo; toda la memoria la aporta el llamador.

## Licencia

MIT
