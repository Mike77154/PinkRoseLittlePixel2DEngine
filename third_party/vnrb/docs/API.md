# API VNRB

## Tipos base

```c
typedef unsigned char VNRB_Byte;
typedef unsigned int VNRB_UInt;
typedef unsigned long VNRB_ULong;
typedef int VNRB_Result;
```

La API evita tipos C99 para mantenerse en C89.

## Configuración

```c
typedef struct VNRB_Config {
    VNRB_Mark *marks;
    void *snapshots;
    VNRB_UInt capacity;
    VNRB_ULong state_size;
    VNRB_ULong snapshot_bytes;
    VNRB_ULong flags;
} VNRB_Config;
```

`marks` debe apuntar a `capacity` elementos. `snapshots` debe apuntar a una arena de al menos:

```c
vnrb_required_snapshot_bytes(capacity, state_size)
```

bytes.

## Marca de historial

```c
typedef struct VNRB_Mark {
    VNRB_ULong sequence;
    VNRB_ULong branch;
    VNRB_ULong frame;
    VNRB_ULong scene_id;
    VNRB_ULong node_id;
    VNRB_ULong line_id;
    VNRB_ULong text_id;
    VNRB_ULong actor_id;
    VNRB_ULong choice_id;
    VNRB_ULong choice_index;
    VNRB_ULong user0;
    VNRB_ULong user1;
    VNRB_UInt kind;
    VNRB_ULong flags;
} VNRB_Mark;
```

La librería sobreescribe `sequence` y `branch` en cada `vnrb_commit`.

### Kinds incluidos

| Kind | Uso sugerido |
|---|---|
| `VNRB_KIND_LINE` | línea de diálogo visible |
| `VNRB_KIND_PAGE` | página completa / avance de textbox |
| `VNRB_KIND_CHOICE_OPEN` | el motor abrió un menú de elección |
| `VNRB_KIND_CHOICE_PICK` | el jugador eligió una opción |
| `VNRB_KIND_SCENE_JUMP` | cambio de escena/script |
| `VNRB_KIND_SAVEPOINT` | punto de guardado lógico |
| `VNRB_KIND_BACKLOG` | entrada de backlog |
| `VNRB_KIND_CUSTOM` | uso propio |

### Flags útiles

| Flag | Efecto |
|---|---|
| `VNRB_MARK_USER_VISIBLE` | marca visible para rollback/backlog |
| `VNRB_MARK_FENCE_BEFORE` | no permite retroceder desde esta marca hacia la anterior |
| `VNRB_MARK_CLEAR_BEFORE` | al hacer commit, descarta todo lo anterior |
| `VNRB_MARK_CHOICE` | marca relacionada con choices |
| `VNRB_MARK_AUTOMODE` | snapshot tomado en auto mode |
| `VNRB_MARK_SKIPMODE` | snapshot tomado en skip mode |
| `VNRB_MARK_AUDIO_SYNC` | el motor debería resincronizar audio |
| `VNRB_MARK_SCRIPT_SYNC` | el motor debería resincronizar VM/script |

## Historia

```c
VNRB_Result vnrb_init(VNRB *rb, const VNRB_Config *config);
void vnrb_clear(VNRB *rb);
VNRB_Result vnrb_commit(VNRB *rb, const void *state, const VNRB_Mark *mark);
VNRB_Result vnrb_restore_current(const VNRB *rb, void *state_out);
VNRB_Result vnrb_restore_to(VNRB *rb, void *state_out, VNRB_UInt index);
VNRB_Result vnrb_step_back(VNRB *rb, void *state_out);
VNRB_Result vnrb_step_forward(VNRB *rb, void *state_out);
VNRB_Result vnrb_seek_newest(VNRB *rb, void *state_out);
VNRB_Result vnrb_prune_before_cursor(VNRB *rb);
```

### Cursor

El índice `0` es el snapshot más antiguo disponible. `vnrb_cursor()` devuelve el índice actual.

```text
oldest                                             newest
  0       1       2       3       4       5
 [A] --- [B] --- [C] --- [D] --- [E] --- [F]
                         ↑
                      cursor
```

Si haces commit estando en `[D]`, se borran `[E]` y `[F]`, se crea una nueva rama y el nuevo snapshot queda al final.

```text
[A] --- [B] --- [C] --- [D] --- [X]
                                ↑
                              cursor
```

## Consultas

```c
int vnrb_can_step_back(const VNRB *rb);
int vnrb_can_step_forward(const VNRB *rb);
VNRB_UInt vnrb_count(const VNRB *rb);
VNRB_UInt vnrb_capacity(const VNRB *rb);
VNRB_UInt vnrb_cursor(const VNRB *rb);
VNRB_ULong vnrb_branch(const VNRB *rb);
VNRB_ULong vnrb_next_sequence(const VNRB *rb);
```

```c
VNRB_Result vnrb_get_mark(const VNRB *rb, VNRB_UInt index, VNRB_Mark *mark_out);
VNRB_Result vnrb_current_mark(const VNRB *rb, VNRB_Mark *mark_out);
VNRB_Result vnrb_newest_mark(const VNRB *rb, VNRB_Mark *mark_out);
VNRB_Result vnrb_find_prev_kind(const VNRB *rb, VNRB_UInt kind, VNRB_UInt *index_out, VNRB_Mark *mark_out);
VNRB_Result vnrb_find_prev_flags(const VNRB *rb, VNRB_ULong any_flags, VNRB_ULong all_flags, VNRB_UInt *index_out, VNRB_Mark *mark_out);
```

## Event log

El log es opcional y sirve para registrar inputs/eventos del jugador sin almacenar payload variable.

```c
typedef struct VNRB_Event {
    VNRB_ULong sequence;
    VNRB_ULong branch;
    VNRB_ULong frame;
    VNRB_UInt type;
    VNRB_ULong flags;
    VNRB_ULong a;
    VNRB_ULong b;
    VNRB_ULong c;
    VNRB_ULong d;
} VNRB_Event;
```

Campos sugeridos:

```text
CHOICE: a = choice_id, b = choice_index
JUMP:   a = scene_id,  b = node_id
MENU:   a = menu_id,   b = action_id
```

Funciones:

```c
VNRB_Result vnrb_log_init(VNRB_Log *log, const VNRB_Log_Config *config);
void vnrb_log_clear(VNRB_Log *log);
VNRB_Result vnrb_log_push(VNRB_Log *log, const VNRB_Event *event);
VNRB_Result vnrb_log_get(const VNRB_Log *log, VNRB_UInt index, VNRB_Event *event_out);
VNRB_Result vnrb_log_newest(const VNRB_Log *log, VNRB_Event *event_out);
VNRB_Result vnrb_log_trim_after(VNRB_Log *log, VNRB_ULong sequence);
VNRB_UInt vnrb_log_count(const VNRB_Log *log);
VNRB_UInt vnrb_log_capacity(const VNRB_Log *log);
```
