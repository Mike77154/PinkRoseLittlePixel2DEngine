# Ren'Py ATL Parity Matrix

| Area | ATL-N status after this pass |
|---|---|
| Token/lexer/parser/AST | Present. Lexer now has optional indentation plus brace/semicolon block syntax. |
| Semantics | Repeat placement, time monotonic checks, strict property mode, event handling. |
| IR/transpiler/bytecode/VM | Present. Parallel, choice, repeat, event handlers, contains entry points, time gates. |
| Python-like expressions | Captured exactly as spans and evaluated through host callbacks. |
| Transform params/curry | `atln_params` supports signatures, keyword-only args, initial expressions, partial binding, child/old/new discovery. |
| Replacement | `atln_replace` provides at-list matching and property-bank inheritance. |
| Prediction | `atln_predict` walks bytecode and values and calls host prediction hooks. |
| Penner warpers | Built-in fixed-point functions for base ATL warpers and Ren'Py Penner-name table. |
| `old_widget` / `new_widget` | `atln_transition` validates/stores them for ATL transition execution. |
| Contains/Fixed semantics | `atln_contains` groups contains children for host Fixed-like rendering. |
| Matrix/3D/model | `atln_matrix` and `atln_render` provide transform/color matrices, render state, and draw/model submission hooks. |
| Arena/no heap policy | Core check passes. |
| C89/no stdio/no binary-real policy | Core check passes. |

## Notes

ATL-N is agnostic by design. It does not ship a Ren'Py renderer, Python interpreter, image cache, or GPU backend. Instead, it exposes the same ATL concepts to a host implementation using deterministic fixed-point data and callbacks.
