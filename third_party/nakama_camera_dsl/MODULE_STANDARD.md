# Cumplimiento del estandar multimodulo

Estado: cumple.

| Requisito | Carpeta | Estado |
|---|---|---|
| token | token/ | OK |
| symtab | symtab/ | OK |
| polysym | polysym/ | OK |
| config | config/ | OK |
| lexer | lexer/ | OK |
| parser | parser/ | OK |
| ast | ast/ | OK |
| bytecode | bytecode/ | OK |
| VM | VM/ | OK |
| runtime | runtime/ | OK |
| CLI | CLI/ | OK |
| IR | IR/ | OK |
| Transpiler | Transpiler/ | OK |
| arena | arena/ | OK |
| alloc | alloc/ | OK |
| program | program/ | OK |
| warper | warper/ | OK |
| types | types/ | OK |
| registry | registry/ | OK |
| common | common/ | OK |
| build | build/ | OK |
| API | API/ | OK |
| stdlib propia | stdlib/ | OK |
| compiler | compiler/ | OK |
| span | span/ | OK |
| util | util/ | OK |
| io | io/ | OK |
| error | error/ | OK |
| stream | stream/ | OK |
| value | value/ | OK |
| store | store/ | OK |
| semantics | semantics/ | OK |
| opcodes | opcodes/ | OK |
| built-ins | built-ins/ | OK |

Notas:

- `CLI/` contiene `nkd_cli_main()` y `nkd_cli_entry.c`.
- `compiler/` contiene `nkd_compiler_compile()` y el pipeline completo.
- `built-ins/` concentra primitivas VM de camara, variables y logs.
- `opcodes/` concentra utilidades de opcodes de bytecode.
- `semantics/` ejecuta la validacion semantica entre parser e IR.
- `stdlib/` es la stdlib propia del DSL, con nombres de comandos base y plantilla de escena.
