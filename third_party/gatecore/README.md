# GateCore C89 Pure

GateCore C89 Pure es el sistema de **puertas / compuertas / gatekeeping** extraído del preview TLPTL, pero sin el lenguaje.

Este paquete **no contiene**:

- DSL TLPTL
- lexer
- parser
- AST
- IR
- bytecode textual
- CLI de scripts
- verbos de DSL tipo `@...` o `!...`
- archivos `.tlptl`

Este paquete **sí contiene**:

- runtime de puertas
- estados de puerta
- requisitos de acceso
- efectos de paso o bloqueo
- inventario
- flags
- variables
- cola de eventos simple
- room actual / room pendiente
- callbacks de host para renderer/audio/UI/room manager

## Compilar

```sh
gcc -std=c89 -pedantic -Wall -Wextra -Werror -Iinclude src/*.c demo/demo_gatecore.c -o demo_gatecore
```

O con make:

```sh
make
make check
./demo_gatecore
```

## Uso mínimo

```c
#include "gatecore.h"

GK_Context ctx;
GK_Gate *door;
GK_GateResult result;
GK_Error error;

gk_context_init(&ctx);

door = gk_context_add_gate(&ctx, "mansion_east_door");
gk_gate_set_rooms(door, "main_hall", "east_hall");
gk_gate_set_state(door, GK_GATE_LOCKED);
gk_gate_require_item(door, "armor_key");
gk_gate_effect_pass_state(door, GK_GATE_OPEN);
gk_gate_effect_pass_room(door, "east_hall");
gk_gate_effect_block_message(door, "It is locked.");

gk_context_eval_gate(&ctx, "mansion_east_door", &result, &error);
```

## Filosofía

El engine debe llamar a `gk_context_eval_gate()` cuando el jugador toca/interactúa con una puerta o trigger.

```text
collision/input
    ↓
gk_context_eval_gate()
    ↓
passed / blocked
    ↓
callbacks al host
    ↓
room manager, renderer, audio, UI, savecore
```

## Conexión sugerida a engine

- `on_gate_pass`: desbloquear interacción, iniciar fade, cargar room.
- `on_gate_block`: mostrar texto, reproducir sonido de bloqueo.
- `on_room_pending`: preparar transición.
- `on_sound`: conectar a audio backend.
- `on_anim`: conectar a sprite/anim stack.
- `on_message`: conectar a HUD o caja de texto.

## Restricciones

- C89 estricto.
- Sin malloc/free/realloc.
- Sin float/double.
- Sin heap propio dinámico.
- Todo por arrays de capacidad fija configurables en `include/gk_config.h`.

