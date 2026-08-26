# Fixes aplicados tras auditoría

## 1) `RENDIMENTAL_ENABLE_OPENGL` ahora sí gobierna el registro
- `rendimental_registry.c` sólo registra GL cuando `RENDIMENTAL_ENABLE_OPENGL != 0`.
- `build_demo.sh` ya no compila `rend_backend_gfx_gl.c` cuando el flag está en `0`.

## 2) `vs2d` dejó de depender del layout privado de `GRX_Context`
- `grv` expone setters públicos:
  - `grx_set_internal_gr_context()`
  - `grx_set_internal_ren_instance()`
  - `grx_set_internal_host_handle()`
  - `grx_set_internal_handles()`
- `vs2d_visual_stack.c` usa esos setters.
- `graphic_receival_bind.c` también dejó de duplicar el struct privado.

## 3) Caps honestas con el transform real
- `supports_scale = 0`
- `supports_rotate = 0`
- `supports_affine = 0`
- el bridge sigue siendo translate-only 16.16 y ahora las caps lo dicen sin vender humo.

## 4) `GR_CMD_SET_LAYER` dejó de ignorarse en silencio
- `SET_LAYER` conserva el layer actual en `render.current_layer`.
- además deja warning visible en runtime:
  - `VS2D_STATUS_WARN_LAYER_IGNORED`
- `GR_CMD_TEXT` ya no se anuncia como soportado por `vs2d` (`supports_text = 0`).

## 5) Errores internos del backend ya no se pierden
- `vs2d` expone diagnóstico público:
  - `vs2d_stack_last_error()`
  - `vs2d_stack_last_warning()`
  - `vs2d_stack_clear_status()`
  - `vs2d_status_string()`
- si un submit falla en textura/target, `vs2d_stack_end_frame()` devuelve `GRX_ERR_BACKEND_FAILURE`.

## 6) `TEX_DESTROY` recupera memoria reutilizable
- la memoria de texturas ya no depende del arena monotónico.
- `vs2d` usa ahora un banco fijo con first-fit sobre `memory->texture_memory`.
- al destruir una textura, ese hueco vuelve a estar disponible.

## 7) `VS2D_Stack` quedó partido por responsabilidades
- `runtime`
- `memory`
- `backends`
- `render`
- `texture_bank`

## 8) `render_pc.c` y `render_console.c` ya no usan `malloc/free` directos
- ahora usan `ren__malloc()` / `ren__free()`.
- respetan el allocator global de `rendimental`.

## 9) runtime cap vs hard cap de texturas quedó explícito
- `VS2D_TEXTURE_SLOT_CAP` / `VS2D_MAX_TEXTURES` = hard cap de compilación.
- `cfg.max_textures` = runtime slot limit dentro de ese hard cap.
- getters públicos:
  - `vs2d_stack_texture_limit()`
  - `vs2d_stack_texture_hard_cap()`

## 10) El pseudo-soporte de texto salió de la config pública
- `VS2D_Config` ya no expone `enable_text`.
- `vs2d` declara `supports_text = 0` de forma consistente.
- el contrato público deja claro que texto no forma parte del bridge actual.

## Verificación
- `./build_demo.sh` compila limpio con `-std=c89 -Wall -Wextra -pedantic` usando `RENDIMENTAL_ENABLE_OPENGL=0`.
- el demo genera `build/demo_vs2d.ppm`.
- `build/demo_vs2d.png` fue regenerado desde la salida actual.
- además se probó:
  - reutilización de memoria de texturas tras `TEX_DESTROY`
  - warning de `SET_LAYER`
  - propagación de error por textura inexistente en sprite


## Fase 3 adicional
- se añadió `run_phase3_suite.sh` con smoke tests y regresiones automatizadas.
- se corrigió además `gr_transform_translate()` para que respete 16.16 sin escalar dos veces `tx/ty`.
- resultados de la corrida local en `PHASE3_RESULTS.md`.
