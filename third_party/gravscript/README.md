# GravScript C89 prototype

Proyecto de referencia para un DSL de físicas del mundo, pensado para ser:

- legible
- declarativo
- compilable en **C89**
- sin `malloc`

## Incluye

- token
- lexer
- parser
- AST
- binder
- symtab
- IR
- bytecode
- runtime
- transpiler
- arena
- demo

## Pipeline

```txt
gravscript.dsl
    -> lexer
    -> parser
    -> AST
    -> binder/semantics
    -> IR
    -> bytecode
    -> runtime
```

## Estado del prototipo

Esta entrega es una **base funcional**. Quedan varias zonas como "subset útil" y no como implementación final:

- selector de zona: soporta `x:.., y:..`
- shape literal: soporta forma canónica `sphere(...)`, `capsule(...)`, `box(...)` por conteo de argumentos
- commands: binder por punteros ya conectado
- bytecode: stackless
- runtime: aplica reglas sobre `world`, cuerpos definidos y `event_body`

## Sintaxis recomendada

```txt
world:
    gravity: 9.81 m/s2
    air_drag: 0.02
    sleep_after: 1.0 s

material wood:
    density: 0.70
    friction: 0.55
    bounciness: 0.18
    drag: 0.01

body hero:
    material: wood
    mass: 78 kg
    lock_rot: yes
    shape: capsule(0.45, 1.80)

zone lake @ x:20..60, y:-4..2:
    gravity: 2.50 m/s2
    drag: 0.35
    buoyancy: 0.90
    splash: yes

rule moon_mode:
    when moon == on
    -> world.gravity = 1.62 m/s2
    -> jump_force x1.80
    -> call radial_impulse(20, 5)
```

## Build rápido

```sh
gcc -std=c89 -pedantic -Wall -Wextra -O2 \
  gs_diag.c gs_ast.c gs_symtab.c gs_lexer.c gs_parser.c \
  gs_bind.c gs_build.c gs_emit.c gs_runtime.c gs_transpile.c demo_main.c \
  -o gravdemo
```

## Ejecución

```sh
./gravdemo
./gravdemo sample.grav
```
