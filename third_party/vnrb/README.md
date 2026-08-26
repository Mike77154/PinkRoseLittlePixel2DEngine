# VNRB — Visual Novel Rollback, C89, cero heap

**VNRB** es una librería pequeña y agnóstica para rollback estilo visual novel: volver a líneas/páginas/choices previas, restaurar estado determinista y cortar ramas cuando el jugador elige otro camino.

Está pensada para motores propios, ports raros, consolas homebrew, interpretes embedded o cualquier runtime donde no quieres depender de IO ni asignación dinámica.

## Garantías de diseño

- C89 / ANSI C.
- La librería no usa `malloc`, `free`, `realloc`, heap interno, `stdio`, `stdin`, `float` ni `double`.
- No serializa texto ni toca archivos: todo texto, audio, rendering y scripting queda del lado del motor.
- Todo el almacenamiento lo entrega el usuario: arreglo de marcas + arena fija de snapshots.
- Snapshots por copia de bytes de tu struct de estado.
- Cursor estilo visual novel: puedes ir atrás y adelante mientras no confirmes una nueva rama.
- Commit después de rollback descarta el futuro y aumenta `branch`.
- Fences: evita cruzar hacia atrás puntos protegidos.
- Clear-before: borra historial anterior en checkpoints irreversibles.
- Event log fijo para acciones: advance, choice, jump, auto/skip, custom.

## Estructura

```text
vnrb/
├── include/
│   └── vnrb.h
├── src/
│   └── vnrb.c
├── examples/
│   └── noio_demo.c
├── tests/
│   └── test_vnrb.c
├── docs/
│   ├── API.md
│   └── DESIGN.md
├── Makefile
└── README.md
```

## Build

```sh
make
make test
make demo
```

El test y el demo tampoco imprimen nada. Devuelven `0` si todo salió bien y un código distinto si algo falló.

## Uso mínimo

```c
#include "vnrb.h"

#define CAP 16u

typedef struct NovelState {
    unsigned long scene;
    unsigned long node;
    unsigned long line;
    unsigned int choice;
    unsigned char flags[32];
} NovelState;

static VNRB_Mark marks[CAP];
static unsigned char snapshots[CAP * sizeof(NovelState)];
static VNRB rb;

int boot(void)
{
    VNRB_Config cfg;

    cfg.marks = marks;
    cfg.snapshots = snapshots;
    cfg.capacity = CAP;
    cfg.state_size = (VNRB_ULong)sizeof(NovelState);
    cfg.snapshot_bytes = (VNRB_ULong)sizeof(snapshots);
    cfg.flags = 0UL;

    return vnrb_init(&rb, &cfg);
}
```

Commit de una línea:

```c
VNRB_Mark mark;
NovelState state;

vnrb_zero_mark(&mark);
mark.kind = VNRB_KIND_LINE;
mark.flags = VNRB_MARK_USER_VISIBLE | VNRB_MARK_SCRIPT_SYNC;
mark.scene_id = state.scene;
mark.node_id = state.node;
mark.line_id = state.line;

vnrb_commit(&rb, &state, &mark);
```

Volver una línea:

```c
NovelState restored;

if (vnrb_step_back(&rb, &restored) == VNRB_OK) {
    /* Tu motor aplica restored y redibuja. */
}
```

Choice irreversible:

```c
VNRB_Mark mark;

vnrb_zero_mark(&mark);
mark.kind = VNRB_KIND_CHOICE_PICK;
mark.flags = VNRB_MARK_USER_VISIBLE |
             VNRB_MARK_CHOICE |
             VNRB_MARK_CLEAR_BEFORE;
mark.choice_id = 42UL;
mark.choice_index = 2UL;

vnrb_commit(&rb, &state, &mark);
```

## Cómo modelar una VN

La librería no sabe qué es un sprite, una línea de diálogo o un save file. Solo sabe guardar/restaurar bytes y metadatos.

Una integración típica:

```text
script VM / engine
        │
        ├─ actualiza NovelState determinista
        ├─ al mostrar línea: vnrb_commit(kind=LINE)
        ├─ al abrir choice: vnrb_commit(kind=CHOICE_OPEN)
        ├─ al elegir opción: vnrb_log_push(type=CHOICE)
        ├─ al confirmar rama: vnrb_commit(kind=CHOICE_PICK)
        └─ al rollback: vnrb_step_back() + redraw desde NovelState
```

## Notas

- El snapshot debe contener todo lo necesario para restaurar la VN: escena, nodo, línea, variables, flags, índices de música/sprites, modo auto/skip, etc.
- Para texto largo, guarda IDs o offsets, no cadenas grandes dentro del snapshot.
- Si quieres historial infinito, esta librería no lo intenta. Es rollback fijo y predecible.
- Si la capacidad se llena, se descarta el snapshot más antiguo.
