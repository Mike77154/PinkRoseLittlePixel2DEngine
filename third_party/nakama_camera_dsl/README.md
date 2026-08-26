# Nakama Camera DSL - dsl_minimum

DSL minimo para controlar camaras, separado en modulos obligatorios. El parser no fuerza indentacion: acepta bloques con `:` + `end` o con `{` + `}`.

## Reglas tecnicas

- C89 puro: `cc -std=c89 -Wall -Wextra -pedantic`.
- Memoria fija: arreglos estaticos y arena embebida.
- Sin asignacion dinamica del proyecto.
- Sin punto flotante: todo valor numerico del DSL usa fixed-point `nkd_fx`.
- CLI y compiler son modulos separados.
- El nucleo tambien puede usarse por API desde memoria, sin pasar por el CLI.

## Arbol multimodulo

```text
dsl_minimum/
├─ token
├─ symtab
├─ polysym
├─ config
├─ lexer
├─ parser
├─ ast
├─ bytecode
├─ VM
├─ runtime
├─ CLI
├─ IR
├─ Transpiler
├─ arena
├─ alloc
├─ program
├─ warper
├─ types
├─ registry
├─ common
├─ build
├─ API
├─ stdlib
├─ compiler
├─ span
├─ util
├─ io
├─ error
├─ stream
├─ value
├─ store
├─ semantics
├─ opcodes
└─ built-ins
```

Cada modulo contiene, como minimo:

```text
<modulo>/
├─ include/nakama_camera_dsl/*.h
├─ src/*.c
└─ README.md
```

`API/include/nakama_camera_dsl/nakama_camera_dsl.h` es el umbrella header publico.

## Build

```sh
make
./out/nakama_camera_dsl_cli examples/camera_demo.nkd --run
```

Build alternativo:

```sh
sh build/build_c89.sh
```

Demo usando el modulo compiler sin CLI:

```sh
make compiler-demo
```

Auditoria de fuente:

```sh
make audit
```

## Ejemplo DSL

```nkd
scene:
  viewport 320 240
  camera main perspective 70 1 256
  pos main 0 2 -10
  lookat main 0 0 0
  zoom main 1
  let t 0
end

tick:
  add t 1/4
  yaw main 2
  move main 0 0 1/10
  print t
end
```

Tambien acepta bloques compactos:

```nkd
scene { viewport 320 240 camera main perspective 70 1 256 pos main 0 2 -10 lookat main 0 0 0 }
tick { yaw main 2 move main 0 0 1/10 }
```

## Pipeline del compiler

```text
source -> lexer -> parser -> semantics -> AST -> IR -> bytecode
```

El VM ejecuta bytecode por medio de `built-ins`, que concentra las primitivas de camara y variables.
