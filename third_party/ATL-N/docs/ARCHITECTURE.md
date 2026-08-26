# ATL-N Architecture

ATL-N is split into explicit compiler/runtime stages so the language can remain close to Ren'Py ATL while the runtime stays host-agnostic.

```text
┌────────┐   ┌───────┐   ┌────────┐   ┌─────┐   ┌───────────┐
│ source │ → │ lexer │ → │ parser │ → │ AST │ → │ semantics │
└────────┘   └───────┘   └────────┘   └─────┘   └───────────┘
                                                       ↓
┌─────────┐   ┌────────────┐   ┌──────────┐   ┌────────────┐
│ runtime │ ← │ bytecode   │ ← │ IR       │ ← │ transpiler │
└─────────┘   └────────────┘   └──────────┘   └────────────┘
     ↓
┌──────────────┐
│ host engine  │
└──────────────┘
```

## Module responsibilities

| Module | Responsibility |
|---|---|
| `token` | Token IDs and token debug names. |
| `lexer` | Optional indentation scanning, braces, semicolons, strings, fixed-point numbers, opaque host expressions. |
| `parser` | Ren'Py-like ATL grammar into AST nodes; supports indented and non-indented block layout. |
| `AST` | Arena-owned syntax tree. |
| `semantics` | Repeat placement, animation placement, monotonic time, optional strict property validation. |
| `IR` | Label-based intermediate instructions. |
| `transpiler` | AST lowering into IR with explicit block frames, local repeat labels, fork/join, choice sets, event handlers. |
| `bytecode` | Label resolution and compact VM instructions. |
| `VM/runtime` | Cooperative lane scheduler using fixed-point time. |
| `expr` | Host expression evaluation bridge. |
| `params` | Transform signatures and curry/partial binding helpers. |
| `replace` | Transform replacement chain matching and property inheritance. |
| `predict` | Prediction traversal callbacks over values/bytecode. |
| `matrix` | Fixed-point transform and color matrices. |
| `contains` | Grouped contains/Fixed-style child container helpers. |
| `transition` | `old_widget` / `new_widget` transition state helpers. |
| `spline` | Knot/circular interpolation helpers. |
| `render` | Host-facing render-state/model submission API. |
| `symtab` | Arena-backed symbol interning. |
| `arena` | Caller-owned bump allocator. |
| `CLI` | Optional host-side checker. |

## Runtime model

The VM is cooperative and lane-based.

```text
instance
├── now: ATLN_Fixed
├── lane[0]
│   ├── pc
│   ├── wait_kind
│   ├── frame stack
│   └── loop slots
├── lane[1..N]
└── join slots
```

`parallel:` compiles to forked lanes and a join slot. `repeat` compiles to a jump to the local block label, fixing the common bug where a repeat inside a parallel branch accidentally restarts the whole transform.

## Core does not render

ATL-N emits intent:

- set property
- begin interpolation
- set child/displayable
- execute transform expression
- enter contains block
- call function
- emit event

The host decides what those mean.

## Layout model

Indentation is optional. ATL-N accepts Ren'Py-style indentation, brace/semicolon suites, and loose top-level transform bodies. For nested non-indented blocks, braces are recommended.
