# dsl_minimumv2 / LuvScript C89

A compact modular DSL core using C89, caller-provided arenas, bytecode, a small VM, and fixed-point numeric helpers.

## Required v2 module map

```text
dsl_minimumv2/
  token         -> include/luvscript/luv_token.h        src/luv_token.c
  symtab        -> include/luvscript/luv_symtab.h       src/luv_symtab.c
  polysym       -> include/luvscript/luv_polysym.h      src/luv_polysym.c
  config        -> include/luvscript/luv_config.h       src/luv_config.c
  lexer         -> include/luvscript/luv_lexer.h        src/luv_lexer.c
  parser        -> include/luvscript/luv_parser.h       src/luv_parser.c
  ast           -> include/luvscript/luv_ast.h          src/luv_ast.c
  bytecode      -> include/luvscript/luv_bytecode.h     src/luv_bytecode.c
  VM            -> include/luvscript/luv_vm.h           src/luv_vm.c
  runtime       -> include/luvscript/luv_runtime.h      src/luv_runtime.c
  CLI           -> cli/luv_cli.c
  IR            -> include/luvscript/luv_ir.h           src/luv_ir.c
  Transpiler    -> include/luvscript/luv_transpiler.h   src/luv_transpiler.c
  arena         -> include/luvscript/luv_arena.h        src/luv_arena.c
  alloc         -> include/luvscript/luv_alloc.h        src/luv_alloc.c
  program       -> include/luvscript/luv_program.h      src/luv_program.c
  warper        -> include/luvscript/luv_warper.h       src/luv_warper.c
  types         -> include/luvscript/luv_types.h        src/luv_types.c
  registry      -> include/luvscript/luv_registry.h     src/luv_registry.c
  common        -> include/luvscript/luv_common.h       src/luv_common.c
  build         -> Makefile, build/README.md, luv_build
  API           -> include/luvscript/luv_api.h          src/luv_api.c
  stdlib propia -> include/luvscript/luv_stdlib.h       src/luv_stdlib.c
  compiler      -> include/luvscript/luv_compiler.h     src/luv_compiler.c
  span          -> include/luvscript/luv_span.h         src/luv_span.c
  util          -> include/luvscript/luv_util.h         src/luv_util.c
  io            -> include/luvscript/luv_io.h           src/luv_io.c
  error         -> include/luvscript/luv_error.h        src/luv_error.c
  stream        -> include/luvscript/luv_stream.h       src/luv_stream.c
  value         -> include/luvscript/luv_value.h        src/luv_value.c
  store         -> include/luvscript/luv_store.h        src/luv_store.c
  semantics     -> include/luvscript/luv_semantics.h    src/luv_semantics.c
  opcodes       -> include/luvscript/luv_opcodes.h      src/luv_opcodes.c
  built-ins     -> include/luvscript/luv_builtins.h     src/luv_builtins.c
```

## Pipeline

```text
source -> stream/lexer -> parser -> AST -> semantics -> IR -> bytecode/opcodes -> VM/runtime
```

## Build

```sh
make
make test
```

Strict object build:

```sh
cc -std=c89 -pedantic -Wall -Wextra -Werror -Iinclude -c src/*.c
```

CLI examples:

```sh
./build/luv_cli --check tests/smoke.luv
./build/luv_cli --tokens tests/smoke.luv
./build/luv_cli --bytecode tests/smoke.luv
./build/luv_cli --run tests/smoke.luv
./build/luv_cli --c89 tests/smoke.luv
```

## Public includes

```c
#include "luvscript.h"
#include "luvscript/luvscript.h"
```

The core is static-buffer friendly and keeps storage under caller-owned arenas. Numeric work stays in integer and fixed-point paths.
