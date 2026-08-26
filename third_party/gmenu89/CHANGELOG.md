# CHANGELOG

## 1.1.0-pro

Agregado:

- Draw commands ricos (`GMENU_DrawCmd`).
- Styles por ID (`GMENU_Style`).
- Stable IDs para menús, items, estilos y grupos.
- Focus groups (`GMENU_Group`).
- Estados separados: focused, active, hovered, pressed, selected, checked, dirty.
- Inputs abstractos extra: tab next, tab prev y pointer accept.
- Pointer press/release, además de move/accept.
- Layouts extra: stack, tabs y radial con fixed point.
- Debug snapshot.
- Validación interna con `GMENU_ValidationReport`.
- Frame lifecycle: `gmenu_begin_frame` / `gmenu_end_frame`.
- Ejemplo `demo_pro.c`.
- Tests ampliados para features pro.

Mantenido:

- C89.
- Sin heap.
- Sin `malloc`, `free`, `realloc`.
- Sin `float`/`double`.
- Sin DSL/parser/lenguaje interno.
- Renderer/input agnóstico.
