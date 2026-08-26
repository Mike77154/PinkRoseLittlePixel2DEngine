# Phase 3 checklist de regresión

## Suite automatizada incluida

La fase 3 agrega una suite chica pero útil, pensada para cazar regresiones justo en los puntos tocados por la auditoría.

### 1. `tests/test_img_smoke.c`
Valida que `img` siga funcionando como bloque lego independiente:
- bind de superficies RGBA8888
- clear
- fill rect
- blit
- lectura de píxel

### 2. `tests/test_grapix_smoke.c`
Valida que `gr-apix` siga funcionando por sí solo:
- backend callback mínimo
- envío de `CLEAR`, `PRIMITIVE`, `SET_LAYER`
- política `STRICT` para texto no soportado
- contadores de comandos emitidos

### 3. `tests/test_grv_handles.c`
Valida el contrato nuevo de `grv` sin depender de layouts privados:
- `grx_set_internal_*`
- `grx_set_internal_handles`
- getters correspondientes
- begin/end/present del surface dummy

### 4. `tests/test_rendimental_frontends.c`
Valida `rendimental` con `RENDIMENTAL_ENABLE_OPENGL=0`:
- registro GL realmente ausente cuando el flag está desactivado
- backend `SOFT_FB` sigue disponible
- `render_pc` usa allocator de `rendimental`
- `render_console` usa allocator de `rendimental`
- sin fugas en create/destroy de frontends

### 5. `tests/test_vs2d_regressions.c`
Valida el glue `vs2d` como integración:
- `grv` recibe punteros internos vía setters públicos
- caps coherentes (`text/scale/rotate/affine = 0`)
- translate-only sigue funcionando sobre raster real
- `SET_LAYER` deja warning visible y conserva layer actual
- `TEX_DESTROY` libera hueco reutilizable
- sprite con textura inexistente propaga error al final del frame
- limpieza explícita de estado con `vs2d_stack_clear_status()`

## Runner

```sh
sh build_demo.sh
sh run_phase3_suite.sh
```

## Qué sigue siendo intencionalmente manual

- probar la ruta OpenGL habilitada (`RENDIMENTAL_ENABLE_OPENGL=1`) en una máquina con headers/librerías GL reales
- validar presentadores/host layer futuros
- ampliar coverage para más formatos de textura y paths de scissor complejos

## Señal de salida esperada

- `build/demo_vs2d.ppm`
- `build/tests/summary.txt`
- logs por prueba en `build/tests/logs/`
