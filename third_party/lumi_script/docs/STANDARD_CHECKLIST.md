# Checklist del estándar pedido

| Módulo | Archivo principal | Estado |
|---|---|---|
| token | `lumi_token.h/.c` | Listo |
| symtab | `lumi_symtab.h/.c` | Listo |
| polysym | `lumi_polysym.h/.c` | Listo |
| config | `lumi_config.h` | Listo |
| lexer | `lumi_lexer.h/.c` | Listo |
| parser | `lumi_parser.h/.c` | Listo |
| ast | `lumi_ast.h/.c` | Listo |
| bytecode | `lumi_bytecode.h/.c` | Listo |
| VM | `lumi_vm.h/.c` | Listo |
| runtime | `lumi_runtime.h/.c` | Listo |
| CLI | `lumi_cli.h/.c` | Listo |
| IR | `lumi_ir.h/.c` | Listo |
| Transpiler | `lumi_transpiler.h/.c` | Listo |
| arena | `lumi_arena.h/.c` | Listo |
| alloc | `lumi_alloc.h/.c` | Listo |
| program | `lumi_program.h/.c` | Listo |
| warper | `lumi_warper.h/.c` | Listo |
| types | `lumi_types.h/.c` | Listo |
| registry | `lumi_registry.h/.c` | Listo |
| common | `lumi_common.h/.c` | Listo |
| build | `Makefile`, `build/*`, `lumi_build.h/.c` | Listo |
| API | `lumi_api.h/.c`, `lumi.h` | Listo |
| stdlib propia | `lumi_stdlib.h/.c` | Listo |
| compiler | `lumi_compiler.h/.c` | Listo |
| span | `lumi_span.h/.c` | Listo |
| util | `lumi_util.h/.c` | Listo |
| io | `lumi_io.h/.c` | Listo |
| error | `lumi_error.h/.c` | Listo |
| stream | `lumi_stream.h/.c` | Listo |
| value | `lumi_value.h/.c` | Listo |
| store | `lumi_store.h/.c` | Listo |
| semantics | `lumi_semantics.h/.c` | Listo |
| opcodes | `lumi_opcodes.h/.c` | Listo |
| built-ins | `lumi_builtins.h/.c` | Listo |

## Validación realizada

```txt
cc -std=c89 -Wall -Wextra -Werror -pedantic -Iinclude ...
make
make test
```

También se hizo un scan textual sobre `include/`, `src/`, `examples/`, `tests/`, `docs/`, `dsl_minimum/`, `build/`, `README.md` y `Makefile` para mantener el estándar de memoria y números.
