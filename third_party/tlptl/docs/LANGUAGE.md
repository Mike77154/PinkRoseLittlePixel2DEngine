# TLPTL — Transition Lock Passage Threshold Language

TLPTL ya va en modo **v1.0 preview**: un **gatekeeper DSL plano** para describir barreras, accesos, transiciones, umbrales y políticas de paso. Nació con foco en puertas de videojuego, pero está formalizado como un **DSL generalista de control de flujo** para approval gates, deploy workflows, validadores de interacción, barreras UI, handlers de transición y compuertas de procesos.

## Qué trae esta versión

### Semántica base del lenguaje

- `[]` contexto / objeto / preset
- `=` definición
- `:` apertura de secuencia
- `!` perform-on-self
- `@` acción de sistema/runtime
- `()` llamada / predicado / resolución
- `#` comentario

### Mejoras fuertes hacia 1.0

- **presets/templates** con expansión y merge
- **includes** por preprocesado (`include "ruta.tlptl"`)
- **comparaciones infijas**:
  - `== != < <= > >=`
  - `contains`
  - `starts_with`
  - `ends_with`
  - `is`
  - `is not`
- **secuencias planas más claras** con:
  - `always:`
  - `default:`
  - `otherwise:`
- **VM con eventos compuestos**
  - `@emit checks`
  - `@emit other_gate check`
- **control duro de flujo**
  - `@halt`
  - alias `@return`, `@stop`
- **runtime variables**
  - `--var name=value`
  - `@set_var "status" approved`
  - `(var "status")`
  - `missing("ticket_id")`
- **trace y debugging**
  - `--trace`
  - `@trace mensaje`
  - `tlptl bindings`
- **bytecode portable + relink post-compilación**
  - compila a `.gkbc`
  - luego se vuelve a bindear por punteros contra el host
- **sin malloc**
  - buffers fijos
  - arena allocator
  - C89

## Modelo mental

TLPTL no es “un lenguaje de puertas”.  
Es un lenguaje para describir **quién puede pasar, cuándo, bajo qué condición, y qué secuencia ocurre si sí o si no**.

Eso incluye:

- puertas
- compuertas
- cinemáticas de transición
- workflows
- approvals
- validaciones
- gates de despliegue
- automatizaciones hosteadas

---

## Sintaxis rápida

```tlptl
[gate mansion_east]
to="east_hall"
video="doors/wood_01.avi"
key="armor_key"

use:
if not has(key):
@deny
(text "Está cerrada con llave.")
@halt

if has(key):
!unlock
!play_anim open
!open
@freeze_player
@fade_out
(video video)
(room to)
@load
@fade_in
@release_player
@accept
```

---

## Comparaciones infijas

```tlptl
if environment == prod:
if build_number >= 100:
if ticket_id starts_with CHG-:
if region is mx:
if stage is not canary:
```

Estas se compilan a predicados runtime equivalentes (`eq`, `gte`, `starts_with`, etc.).

---

## always/default/otherwise

Como TLPTL es plano y rolling, una guardia activa “jala” las acciones que vienen después hasta que otra guardia o evento tome el control.  
Para meter una sección explícitamente incondicional después de varias guardias, usa:

```tlptl
always:
@emit checks
```

También valen:

```tlptl
default:
otherwise:
```

---

## Includes

Puedes modularizar archivos:

```tlptl
include "lib/policies.tlptl"
include "lib/cinematics.tlptl"
```

El CLI tiene:

```bash
./tlptl pre examples/door_v10.tlptl
```

para ver el source ya expandido.

---

## Presets

```tlptl
[preset key_lock_policy]
message_locked="Access denied"

use:
if not has(key):
@deny
(text message_locked)
@halt
```

```tlptl
[gate re_gate]
use_preset="key_lock_policy"
key="armor_key"
```

Reglas de composición:

- el objeto final sobreescribe propiedades del preset
- los eventos se concatenan en orden
- detecta ciclos
- detecta presets inexistentes

---

## Runtime vars y notas semánticas

Los identificadores desnudos en args se resuelven así:

1. primero como propiedad del objeto
2. luego como var runtime
3. si no existe, queda como símbolo/literal ident

Eso hace cómodo escribir:

```tlptl
(video video)
(room to)
if environment == prod:
```

Pero para funciones que trabajan por **nombre**, conviene pasar strings explícitos:

```tlptl
missing("ticket_id")
(var "status")
@set_var "status" approved
@clear_var "status"
```

---

## Vocabulario default

### `!` self

```txt
open
close
lock
unlock
move
play_anim
set_sprites
set_sprite
show
hide
enable_collision
disable_collision
destroy
```

### `@` system

```txt
block
deny
allow
accept
load
set_flag
clear_flag
set_var
clear_var
freeze_player
release_player
fade_in
fade_out
trace
noop
emit
halt
```

> `emit` y `halt` se compilan como opcodes dedicados del VM.
>
> `accept` / `deny` cambian estado, pero no cortan ejecución por sí solos. Si quieres que una regla sea terminal, agrega `@halt`.

### `()` calls / predicates

```txt
text
sfx
video
room
has
flag
input
truthy
eq
neq
gt
gte
lt
lte
contains
starts_with
ends_with
all
any
none
open
locked
blocked
allowed
destroyed
prop
state
var
exists
missing
```

---

## Arquitectura

```txt
source
  -> include preprocessor
  -> lexer
  -> token buffer
  -> parser
  -> AST
  -> IR
  -> bytecode
  -> bound program (pointer registry relink)
  -> VM
  -> runtime
```

### Módulos

```txt
src/
  arena.[ch]
  common.[ch]
  token.[ch]
  lexer.[ch]
  ast.[ch]
  parser.[ch]
  ir.[ch]
  opcodes.[ch]
  bytecode.[ch]
  runtime.[ch]
  vm.[ch]
  cli.c
```

---

## Build

```bash
make
```

o directo:

```bash
gcc -std=c89 -pedantic -Wall -Wextra -Werror src/*.c -o tlptl
```

---

## CLI

```bash
./tlptl bindings
./tlptl pre examples/door_v10.tlptl
./tlptl lex examples/door_v10.tlptl
./tlptl ast examples/door_v10.tlptl
./tlptl ir examples/door_v10.tlptl
./tlptl bc examples/door_v10.tlptl
./tlptl validate examples/door_v10.tlptl
./tlptl run examples/door_v10.tlptl mansion_east use --key armor_key
./tlptl compile examples/door_v10.tlptl door_v10.gkbc
./tlptl runbc door_v10.gkbc mansion_east use --key armor_key
```

Con vars y trace:

```bash
./tlptl run examples/release_workflow_v10.tlptl release_gate use \
  --var environment=prod \
  --var build_number=140 \
  --var ticket_id=CHG-777 \
  --trace
```

---

## Ejemplos incluidos

- `examples/lib/policies.tlptl`
- `examples/door_v10.tlptl`
- `examples/release_workflow_v10.tlptl`
- `examples/modular_flow_v10.tlptl`

---

## Estado

Esta versión ya está muy cerca de un **1.0 usable** para:

- prototipado
- interpretación hosteada
- bytecode portable
- policies y gates composables
- puertas y transiciones gameplay
- flujos de aprobación y validación

Lo que todavía sería v1.x+:

- imports con namespaces reales
- macros
- labels/jumps explícitos
- optimizaciones de bytecode
- hot reload más fino
- host ABI más rica
