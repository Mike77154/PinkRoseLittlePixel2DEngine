# Architecture

Pipeline:

```text
source text
  -> parse mode selection
  -> parser: indented or declarative
  -> AST with stable node IDs
  -> semantics
  -> bind table
  -> semantic bytecode program
  -> optional v0.5 style table / layout resolver / cooked SLD5 binary
  -> VM callbacks or AST UI executor
  -> dump/transpiler/fake renderer/engine backend
```

The registry describes statements, displayables, positional arguments, property groups, and block arity. That keeps the grammar open to custom screen statements without changing the parser.

## Storage model

All major structures are fixed capacity. Limits are configurable through `SLDSL_MAX_*` macros before including `screenlang_dsl.h`.

The original concrete structs remain available for engine-level users. v0.3 also adds `include/sldsl/public.h` as a smaller workspace facade for tools that do not need direct struct access.

## Parser modes

- `SLDSL_PARSE_INDENTED`: v0.2 behavior; indentation chooses parents.
- `SLDSL_PARSE_DECLARATIVE`: `:` opens a block; `end` / `end N` closes blocks.
- `SLDSL_PARSE_AUTO`: picks declarative when explicit `end` lines are present.

Both modes produce the same AST shape.

## Runtime model

There are two execution paths:

1. `sldsl_vm_run`: reads bytecode and emits callbacks. Useful for bytecode tooling and low-level tracing.
2. `sldsl_execute_ui`: walks the AST semantically and calls UI/evaluator callbacks. This is the recommended path for real renderers.

The evaluator is deliberately external. `if`, `showif`, `for`, and `default` forward expression text to host callbacks rather than embedding Python.

## Compatibility note

The parser accepts common screen syntax: `screen`, displayable statements, inline properties, block property lines, `if/elif/else`, `showif`, `for`, `on`, `use`, `transclude`, `default`, `has`, `python`, and `style`.

## v0.5 integration layer

v0.5 adds lightweight editor/runtime helpers around the existing parser and bytecode compiler:

- `SlDslUiCallbacks.condition_begin` / `condition_end` expose conditional structure.
- `SlDslAction` and `SlDslActionDispatch` parse symbolic action calls and can mutate fixed screen variables.
- `SlDslStyleTable` extracts style blocks for editor inspection and inherited lookup.
- `SlDslLayout` produces simple integer boxes for preview and tooling.
- The `SLD5` cooked format serializes AST + bytecode for asset pipelines.

Unknown symbolic conditions are still truthy in the default UI runner. This is an intentional expansion hook: engines can preview content optimistically and later provide stricter `eval_bool` logic or set `unknown_condition_policy`.
