# graphs_femmes

Librería de overlay de texto multi-línea en **C89 puro**, sin `malloc`, sin `math.h` y con backend agnóstico.

## Qué trae esta tercera vuelta

- Corre en **C90/C89 estricto**.
- Sin memoria dinámica.
- Sin dependencia de `libm`.
- Soporta texto multi-línea con `\n`.
- Conserva la línea vacía final si la cadena termina en `\n`.
- Tiempo robusto con **inicio + duración**, tolerante a wraparound.
- Separación entre:
  - alineación del bloque (`align_h`)
  - alineación del texto (`text_align_h`)
- Márgenes de viewport y clamp opcional.
- Sistema opcional de overlays con hint de asignación.
- **Ruta rápida** para el caso barato:
  - top + left + left
  - sin caja
  - sin clamp
  - altura constante
- **Cache opcional por runtime**.
- **LUT opcional de anchos de glifo** de 256 entradas.
- **Switches de compilación** para podar partes opcionales en targets muy chicos.

## Filosofía para hardware humilde

Defaults pensados para ser conservadores:

- `size = 8`
- `pad = 2`
- `line_spacing = 0`
- `draw_box = 0`
- fallback de carácter `8x8`
- `use_runtime_cache = 0` por seguridad
- `use_glyph_width_lut = 0` por default

Para exprimir CPU en máquinas muy limitadas:

1. Usa `measure_text = 0` si tu fuente es monoespaciada.
2. O mejor: activa `cfg.use_glyph_width_lut = 1` con una tabla estática de 256 bytes.
3. Si tu texto se queda estable varios frames, activa `cfg.use_runtime_cache = 1`.
4. Usa `align_h = LEFT`, `text_align_h = LEFT`, `pos = TOP`.
5. Mantén `draw_box = 0`.
6. Evita `clamp_to_viewport` si tu layout ya es seguro.
7. Usa el sistema opcional sólo si realmente lo necesitas.

## Switches de compilación

Todos son opcionales y por default valen `1`, salvo donde se indique otra cosa.

```c
TEXTOVERLAY_ENABLE_BOX
TEXTOVERLAY_ENABLE_CLAMP
TEXTOVERLAY_ENABLE_SYSTEM
TEXTOVERLAY_ENABLE_TEXT_ALIGN
TEXTOVERLAY_ENABLE_MEASURE_TEXT
TEXTOVERLAY_ENABLE_RUNTIME_CACHE
TEXTOVERLAY_ENABLE_GLYPH_LUT
TEXTOVERLAY_CACHE_MAX_LINES
```

### Perfil tiny desde CMake

```bash
cmake -S . -B build-tiny -DTEXTOVERLAY_PROFILE_TINY=ON
cmake --build build-tiny
```

Ese perfil desactiva:

- box
- clamp
- system
- text_align avanzado
- measure_text callback

Y reduce el cache de líneas a `4` entradas por runtime.

## Cache por runtime

El cache vive dentro de `TextOverlayRuntime`, así que:

- no usa `malloc`
- ahorra CPU por frame
- sube el consumo de RAM por instancia

Se activa con:

```c
cfg.use_runtime_cache = 1;
```

Si mutas el texto **in-place** sin cambiar el puntero, invalida el cache manualmente:

```c
textoverlay_runtime_invalidate_cache(&rt);
```

## LUT de glifos

Puedes medir anchos sin `measure_text` usando una tabla estática de 256 bytes:

```c
static unsigned char glyph_lut[256];

cfg.use_glyph_width_lut = 1;
cfg.glyph_width_lut = glyph_lut;
cfg.fallback_char_h = 8;
```

Reglas:

- la LUT tiene prioridad sobre `measure_text`
- la altura sigue viniendo de `fallback_char_h`
- si una entrada vale `0`, usa `fallback_char_w`

## API principal

Archivos:

- `graph_femme_text_overlay.h`
- `graph_femme_text_overlay.c`

Funciones importantes:

- `textoverlay_config_default`
- `textoverlay_runtime_init`
- `textoverlay_runtime_invalidate_cache`
- `textoverlay_show`
- `textoverlay_clear`
- `textoverlay_is_active`
- `textoverlay_measure_block`
- `textoverlay_draw`

## Cambio de API en esta vuelta

Para que el cache pueda construirse sin trampas, el dibujado ahora puede mutar el runtime:

```c
void textoverlay_draw(..., TextOverlayRuntime *rt, ...);
void textoverlay_system_draw(..., TextOverlaySystem *sys, ...);
```

Antes esos parámetros podían ser `const`. En esta vuelta ya no.

## Build con CMake

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

### Ajustar el tamaño del cache desde CMake

```bash
cmake -S . -B build -DTEXTOVERLAY_CACHE_LINES=6
```

## Build directo con GCC

```bash
gcc -std=c89 -pedantic -Wall -Wextra -Werror -Wstrict-prototypes -Wmissing-prototypes \
    -I. graph_femme_text_overlay.c tests/test_graph_femme_text_overlay.c \
    -o graphs_femmes_tests
./graphs_femmes_tests
```

### Build directo en perfil tiny

```bash
gcc -std=c89 -pedantic -Wall -Wextra -Werror -Wstrict-prototypes -Wmissing-prototypes \
    -DTEXTOVERLAY_ENABLE_BOX=0 \
    -DTEXTOVERLAY_ENABLE_CLAMP=0 \
    -DTEXTOVERLAY_ENABLE_SYSTEM=0 \
    -DTEXTOVERLAY_ENABLE_TEXT_ALIGN=0 \
    -DTEXTOVERLAY_ENABLE_MEASURE_TEXT=0 \
    -DTEXTOVERLAY_CACHE_MAX_LINES=4 \
    -I. graph_femme_text_overlay.c tests/test_graph_femme_text_overlay.c \
    -o graphs_femmes_tests_tiny
./graphs_femmes_tests_tiny
```

## Notas de integración

- `draw_text` es obligatoria.
- `draw_filled_rect` es opcional.
- `measure_text` es opcional.
- La cadena apuntada por `TextOverlayRuntime.text` debe seguir viva mientras el overlay esté activo.
- `clamp_to_viewport` hace **clamp de posición**, no clipping geométrico real.
- Si activas `use_fallback_metrics = 1`, el ancho y alto se calculan con `fallback_char_w` y `fallback_char_h` aunque exista callback de medición.
- Si activas cache y cambias el contenido del texto sin cambiar el puntero, invalida el cache a mano.

## Tests incluidos

- defaults
- línea vacía final
- wraparound del timer
- separación de alineación bloque/texto
- clamp y márgenes
- fallback de altura cuando `measure_text` no reporta altura útil
- fuerza de métricas fijas sin callback de medición
- ruta rápida de dibujo sin medición
- LUT de glifos sin callback de medición
- cache de runtime reutilizando mediciones
- invalidación manual del cache
- reutilización de handles del sistema
