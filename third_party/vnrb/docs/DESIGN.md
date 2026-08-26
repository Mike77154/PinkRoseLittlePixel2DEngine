# Diseño interno

## Objetivo

VNRB no intenta ser rollback netcode ni un sistema de save files. Es una pila/ring de snapshots para la experiencia típica de visual novel:

```text
leer línea → avanzar → elegir → volver → re-elegir → cortar rama futura
```

## Sin dependencias de engine

La librería no llama callbacks. Esto es intencional: el motor decide cuándo copiar desde/hacia su estado. VNRB solo copia bytes.

```text
Motor VN                                VNRB
--------                                ----
NovelState actual  ── commit ────────>  snapshot bytes + mark
NovelState actual  <─ restore_back ───  snapshot bytes + mark
Renderer/audio     <─ mark metadata ──  scene_id, line_id, flags
```

## Ring buffer

La historia mantiene un `head`, un `count` y un `cursor` lógico.

```text
arena física:  [0] [1] [2] [3]
head = 2
count = 3

orden lógico:  [2] [3] [0]
índices:        0   1   2
```

Cuando se llena, se descarta el más antiguo. Esto mantiene memoria fija y tiempo predecible.

## Branches

`branch` empieza en `1`. Si el usuario hace rollback al medio y luego comitea, el futuro se descarta y `branch` sube.

```text
rama 1: A -- B -- C -- D
              ↑ rollback a B
rama 2: A -- B -- X
```

Las marcas guardan la rama a la que pertenecen. El motor puede usarlo para invalidar caches, previews o logs externos.

## Fences

`VNRB_MARK_FENCE_BEFORE` significa: “desde esta marca no cruces hacia la anterior usando rollback”.

```text
[A] -- [B] -- [C fence_before]
              ↑ no puede volver a B desde C
```

Útil para escenas que ya reprodujeron algo que no quieres revertir desde la UI normal.

## Clear-before

`VNRB_MARK_CLEAR_BEFORE` borra todo lo anterior al commit actual.

```text
[A] -- [B] -- [C clear_before]
                 ↓
                [C]
```

Útil para puntos irreversibles o cambios de capítulo.

## Qué debe ir en tu snapshot

Incluye todo lo que necesites para reconstruir la pantalla tras restaurar:

```text
NovelState
├── scene_id / node_id / line_id
├── VM instruction pointer
├── flags de ruta
├── variables de choices
├── ids de sprites visibles
├── ids de fondos
├── id de música / posición discreta si aplica
├── modo auto / skip
└── IDs/offsets de texto, no texto gigante
```

## Qué no hace

- No guarda archivos.
- No almacena strings grandes.
- No comprime snapshots.
- No usa callbacks.
- No gestiona render, audio ni scripting.
- No intenta historial infinito.

La idea es ser una pieza predecible y portable que tu engine puede envolver con su propia semántica.
