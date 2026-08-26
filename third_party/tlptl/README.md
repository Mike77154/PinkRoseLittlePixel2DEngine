# dsl_minimum — TLPTL lenguaje aislado

Este paquete separa el núcleo del lenguaje TLPTL/Gatekeeper en módulos mínimos estilo engine/DSL.

## Reglas del paquete

- C89 estricto.
- Sin `malloc`.
- Sin `realloc`.
- Sin `free`.
- Sin heaps dinámicos.
- Sin `float` ni `double`.
- Arena externa + buffers fijos.
- CLI separada del núcleo.

## Árbol principal

```txt
dsl_minimum/
├─ common        ├─ config       ├─ util         ├─ span
├─ error         ├─ io           ├─ stream       ├─ arena
├─ alloc         ├─ types        ├─ value        ├─ token
├─ lexer         ├─ parser       ├─ ast          ├─ semantics
├─ symtab        ├─ polysym      ├─ registry     ├─ store
├─ IR            ├─ opcodes      ├─ bytecode     ├─ VM
├─ runtime       ├─ builtins     ├─ stdlib       ├─ API
├─ program       ├─ warper       ├─ transpiler   ├─ compiler
├─ CLI           └─ build
```

## Build rápido

```bash
make -f build/Makefile
```

## Prueba

```bash
./build/tlptl validate examples/door_v10.tlptl
./build/tlptl run examples/door_v10.tlptl mansion_east use
./build/tlptl compile examples/modular_flow_v10.tlptl build/modular_flow_v10.gkbc
./build/tlptl runbc build/modular_flow_v10.gkbc deploy_gate use --var ticket_id=CHG-123
```

## Sintaxis base

```tlptl
[gate mansion_east]
to="east_hall"
key="armor_key"

use:
if not has(key):
@deny
(text "Está cerrada con llave.")
@halt

if has(key):
!unlock
!open
@accept
```

## Notas

El módulo `runtime` todavía trae bindings default de gate/door/workflow para probar el lenguaje. Para integrarlo en otro engine, registra bindings propios vía `registry`/`API` y usa `bytecode` + `VM` como núcleo portable.
