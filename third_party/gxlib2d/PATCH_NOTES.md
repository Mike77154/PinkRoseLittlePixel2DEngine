# gxlib2d patch notes

## Cambios principales

- Se añadió `gx2_affine2d`, una transformación afín 2D exacta y cerrada.
- `gx2_transform2d` ahora tiene:
  - determinante
  - chequeo de invertibilidad
  - inversión de puntos y vectores
  - exportación a matriz 2x3 y 3x3
  - composición exacta dentro de la familia TRS
  - rechazo explícito cuando una composición introduce shear
- `gx2_rotate2d` ahora tiene:
  - base normalizada
  - inversión exacta
  - composición exacta
- `gx2_scale2d` ahora tiene:
  - setter uniforme
  - chequeo de uniformidad
  - chequeo de invertibilidad
  - inversión exacta
  - composición exacta
- `gx2_body_wrap_rect` ahora soporta overshoot grande.
- `gx2_body_clamp_rect`, `gx2_body_wrap_rect` y `gx2_camera2d_set_viewport`
  normalizan rectángulos con tamaños negativos.
- `gx2_core.h` se unificó como fuente canónica y los headers duplicados quedaron
  como wrappers legados.
- Se añadieron self-tests en `tests/test_gxlib2d.c`.
- `CMakeLists.txt` ahora define `project()`, estándar C90 y soporte de tests.

## Nota de diseño importante

`gx2_transform2d` sigue siendo una representación TRS ergonómica.
La clausura algebraica total bajo composición e inversión la da `gx2_affine2d`.
Eso evita "falsos exactos" cuando aparece shear.
