# Migración desde TLPTL preview

Antes, una puerta se expresaba con lenguaje. Ahora se construye por API C.

## Antes, DSL conceptual

```text
[gate mansion_east]
use:
if missing armor_key:
  deny
else:
  open
  room east_hall
```

## Ahora, C puro

```c
door = gk_context_add_gate(&ctx, "mansion_east");
gk_gate_set_state(door, GK_GATE_LOCKED);
gk_gate_require_item(door, "armor_key");
gk_gate_effect_pass_state(door, GK_GATE_OPEN);
gk_gate_effect_pass_room(door, "east_hall");
gk_gate_effect_block_message(door, "It is locked.");
```

La diferencia importante: ya no hay palabras de lenguaje. El engine usa estructuras y funciones.
