# VNglutoNeu — Arquitectura C89 sin `malloc`

## Pipeline

```txt
fuente .vngn
  -> lexer
  -> parser
  -> AST lineal
  -> normalizador / alias binding
  -> IR canónico
  -> bytecode-image
  -> VM / runtime hooks
```

## Restricciones duras

- **C89**
- **sin `malloc`**
- todo sobre **buffers estáticos** o un **arena lineal**
- símbolos internados
- aliasing y binding resueltos antes de VM
- punteros a host/natives registrados por API

## Módulos del bundle

```txt
src/
  vngn_common.h
  vngn_catalog.h/.c      # opcodes canónicos
  vngn_arena.h/.c        # arena lineal sin malloc
  vngn_token.h/.c        # token types
  vngn_lexer.h/.c        # lexer
  vngn_symtab.h/.c       # intern pool / symbols
  vngn_ast.h/.c          # AST lineal
  vngn_bindings.h/.c     # aliases + native fn table
  vngn_parser.h/.c       # parser lineal
  vngn_ir.h/.c           # IR / program image
  vngn_bytecode.h        # alias de la imagen de bytecode
  vngn_transpiler.h/.c   # AST -> IR
  vngn_runtime.h/.c      # hooks de render/audio/log
  vngn_vm.h/.c           # VM
  vngn_api.h/.c          # bindings por punteros
  vngn_cli.c             # CLI
```

## Arena

El arena es un bloque fijo de bytes que usa asignación lineal. Se utiliza para:

- strings internados
- copias lower-case temporales
- trozos del parser / transpiler

No existe `free()` granular; solo reset total.

## Symbol table

Toda cadena relevante acaba internada:

- nombres de statements
- labels
- raw args
- nombres de natives

Eso permite que IR y VM trabajen mayormente con **ids enteros**.

## Alias strategy

```txt
script token "bgload"
    -> symtab intern lower("bgload")
    -> bindings resolve("bgload") = BACKGROUND
    -> transpiler emite opcode BACKGROUND
```

## Native strategy

```txt
script: echo print "hola"
alias:  echo -> NATIVE
API:    "print" -> puntero a función C
VM:     opcode NATIVE, native_name="print", args='print "hola"'
```
