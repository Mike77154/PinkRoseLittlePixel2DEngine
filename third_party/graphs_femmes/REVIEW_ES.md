# Revisión tercera vuelta

## Qué se metió

### 1) Cache opcional por runtime

Se añadió cache de layout dentro de `TextOverlayRuntime`.

Guarda:

- ancho total del bloque
- alto total del bloque
- modo de medición usado
- firma mínima del layout
- líneas cacheadas hasta `TEXTOVERLAY_CACHE_MAX_LINES`

Ventajas:

- evita re-mediciones por frame cuando el texto no cambia
- evita volver a partir la cadena si todas las líneas entran en el cache
- sirve tanto con `measure_text`, como con ancho fijo, como con LUT

Costo:

- sube la RAM por runtime
- si mutas el texto **in-place** sin cambiar el puntero, debes llamar:

```c
textoverlay_runtime_invalidate_cache(&rt);
```

### 2) LUT opcional de glifos/ancho

Se añadió soporte para una tabla de 256 anchos:

```c
cfg.use_glyph_width_lut = 1;
cfg.glyph_width_lut = my_lut_256;
```

Heurística:

- la LUT tiene prioridad sobre `measure_text`
- la altura sale de `fallback_char_h`
- si una entrada vale `0`, cae a `fallback_char_w`

Esto deja una vía barata para fuentes proporcionales sin callback caro.

## Otras mejoras reales

- `textoverlay_draw()` y `textoverlay_system_draw()` ya no aceptan runtime/system `const`, porque el cache se construye durante el dibujado.
- El fast path barato ahora también se aprovecha del cache cuando existe.
- El código compila mejor en combinaciones de flags donde cache y LUT se desactivan.
- El `CMakeLists.txt` ahora expone `TEXTOVERLAY_CACHE_LINES`.
- El perfil tiny reduce el cache a `4` líneas.
- Se añadieron tests para:
  - LUT
  - reuse del cache
  - invalidación manual del cache

## Coste estimado

Medido en este host de validación, sólo como referencia local:

### Tamaño de código del objeto

```text
normal                11378 bytes .text
sin cache ni LUT       7806 bytes .text
tiny                    8732 bytes .text
```

### Tamaño de estructuras en este host

```text
normal:
  sizeof(TextOverlayConfig)   = 104
  sizeof(TextOverlayRuntime)  = 160
  sizeof(TextOverlayInstance) = 272

sin cache ni LUT:
  sizeof(TextOverlayConfig)   = 84
  sizeof(TextOverlayRuntime)  = 24
  sizeof(TextOverlayInstance) = 112

tiny (cache de 4 líneas):
  sizeof(TextOverlayConfig)   = 104
  sizeof(TextOverlayRuntime)  = 128
```

**Ojo:** esos `sizeof` son del host donde validé (punteros grandes). En una plataforma 16-bit/8-bit real van a cambiar. Pero la tendencia sí importa: el cache ahorra CPU y consume RAM.

## Dictamen

La tercera vuelta ya tiene dos perfiles claros:

- **perfil CPU-friendly**: cache + LUT
- **perfil RAM-friendly**: sin cache y, si quieres, sin LUT

Para un target NES-like muy duro yo haría una de estas dos:

### Opción A: monoespaciado extremo

- `measure_text = 0`
- `use_fallback_metrics = 1`
- `use_runtime_cache = 0`
- `TEXTOVERLAY_ENABLE_BOX=0`
- `TEXTOVERLAY_ENABLE_CLAMP=0`
- `TEXTOVERLAY_ENABLE_SYSTEM=0`

### Opción B: proporcional barato

- `measure_text = 0`
- `use_glyph_width_lut = 1`
- `use_runtime_cache = 1` sólo si el texto vive varios frames
- `TEXTOVERLAY_CACHE_MAX_LINES` bajo (`2`, `4` o `6`)

Esta vuelta ya queda bastante más madura y con tradeoff controlable entre RAM y CPU.
