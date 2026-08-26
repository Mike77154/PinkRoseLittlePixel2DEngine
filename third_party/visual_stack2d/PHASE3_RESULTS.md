# Phase 3 resultados

## Estado final en este entorno

Se ejecutó con éxito:

```sh
sh build_demo.sh
sh run_phase3_suite.sh
```

Resultado:

- demo generado: `build/demo_vs2d.ppm`
- suite automatizada: **5/5 pruebas OK**
- logs disponibles en `build/tests/logs/`
- resumen rápido en `build/tests/summary.txt`

## Pruebas que pasaron

- `test_img_smoke`
- `test_grapix_smoke`
- `test_grv_handles`
- `test_rendimental_frontends`
- `test_vs2d_regressions`

## Hallazgo extra descubierto en fase 3

Mientras se escribía la prueba de transform apareció un bug real en `gr-apix`:

- `gr_transform_translate()` estaba multiplicando `tx` y `ty` por `GR_FIXED_ONE` una segunda vez.
- eso rompía matrices de traslación 16.16 válidas y hacía que la geometría se fuera fuera de rango.
- quedó corregido en `grapix/gr-apix/gr_apix.c`.

Con ese ajuste, la prueba de translate-only en `vs2d` pasó correctamente.

## Alcance honesto

La suite de esta fase cubre el camino con:

```txt
RENDIMENTAL_ENABLE_OPENGL=0
```

No se validó aquí la ruta GL habilitada porque este entorno no trae headers/librerías OpenGL del sistema.
