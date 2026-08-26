# Lumi DSL minimum map

This package maps every required DSL minimum module to a separate public header and source unit.

| Requirement | Header | Source | Status |
|---|---|---|---|
| token | `include/lumi_token.h` | `src/lumi_token.c` | present |
| symtab | `include/lumi_symtab.h` | `src/lumi_symtab.c` | present |
| polysym | `include/lumi_polysym.h` | `src/lumi_polysym.c` | present |
| config | `include/lumi_config.h` | macro unit | present |
| lexer | `include/lumi_lexer.h` | `src/lumi_lexer.c` | present |
| parser | `include/lumi_parser.h` | `src/lumi_parser.c` | present |
| ast | `include/lumi_ast.h` | `src/lumi_ast.c` | present |
| bytecode | `include/lumi_bytecode.h` | `src/lumi_bytecode.c` | present |
| VM | `include/lumi_vm.h` | `src/lumi_vm.c` | present |
| runtime | `include/lumi_runtime.h` | `src/lumi_runtime.c` | present |
| CLI | `include/lumi_cli.h` | `src/lumi_cli.c` | present |
| IR | `include/lumi_ir.h` | `src/lumi_ir.c` | present |
| Transpiler | `include/lumi_transpiler.h` | `src/lumi_transpiler.c` | present |
| arena | `include/lumi_arena.h` | `src/lumi_arena.c` | present |
| alloc | `include/lumi_alloc.h` | `src/lumi_alloc.c` | present |
| program | `include/lumi_program.h` | `src/lumi_program.c` | present |
| warper | `include/lumi_warper.h` | `src/lumi_warper.c` | present |
| types | `include/lumi_types.h` | `src/lumi_types.c` | present |
| registry | `include/lumi_registry.h` | `src/lumi_registry.c` | present |
| common | `include/lumi_common.h` | `src/lumi_common.c` | present |
| build | `include/lumi_build.h` | `src/lumi_build.c` | present |
| API | `include/lumi_api.h` | `src/lumi_api.c` | present |
| stdlib propia | `include/lumi_stdlib.h` | `src/lumi_stdlib.c` | present |
| compiler | `include/lumi_compiler.h` | `src/lumi_compiler.c` | present |
| span | `include/lumi_span.h` | `src/lumi_span.c` | present |
| util | `include/lumi_util.h` | `src/lumi_util.c` | present |
| io | `include/lumi_io.h` | `src/lumi_io.c` | present |
| error | `include/lumi_error.h` | `src/lumi_error.c` | present |
| stream | `include/lumi_stream.h` | `src/lumi_stream.c` | present |
| value | `include/lumi_value.h` | `src/lumi_value.c` | present |
| store | `include/lumi_store.h` | `src/lumi_store.c` | present |
| semantics | `include/lumi_semantics.h` | `src/lumi_semantics.c` | present |
| opcodes | `include/lumi_opcodes.h` | `src/lumi_opcodes.c` | present |
| built-ins | `include/lumi_builtins.h` | `src/lumi_builtins.c` | present |

The compile path is now:

```txt
source -> stream/io -> lexer -> token/span -> parser -> ast -> semantics/symtab/types/value -> IR -> opcodes/bytecode -> VM/runtime/store -> built-ins/stdlib/registry -> CLI/API/transpiler
```
