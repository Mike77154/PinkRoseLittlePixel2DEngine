# ATL-N Ren'Py ATL Internals Port

This pass moves ATL-N from an ATL-like base toward a host-agnostic port of the ATL subsystem itself.

ATL-N keeps the compiler/runtime split explicit:

```text
source
  -> token
  -> lexer
  -> parser
  -> AST
  -> semantics
  -> IR
  -> transpiler
  -> bytecode
  -> VM/runtime
  -> host API
```

Additional internal support modules added in this pass:

```text
atln_expr        host expression bridge
atln_params      transform parameter signatures and curry binding
atln_replace     transform replacement inheritance helpers
atln_predict     prediction traversal callbacks
atln_matrix      4x4 transform matrices and color matrices
atln_contains    grouped contains/Fixed-style child collection
atln_transition  old_widget/new_widget transition state helpers
atln_spline      knot/circular interpolation support
atln_render      render-state and model submission hooks
```

## Expression parity boundary

ATL-N captures ATL expression spans and hands them to the host through `ATLN_ExprHost` or the older `ATLN_Host.eval_expr` callback. This is the clean boundary for Ren'Py/Python parity while keeping the C core C89, arena-only, host-agnostic, and numeric-core fixed-point.

The core can parse, store, move, predict, and request evaluation of expressions. Exact Python semantics belong to the embedding host or a separate expression backend.

## Parameter/curry model

`atln_params` supports:

- positional or keyword parameters
- keyword-only parameters after `*`
- `*args` marker storage
- `**kwargs` marker storage
- initial values as ATL values or expression spans
- partial binding through `ATLN_Curry`
- special `child`, `old_widget`, and `new_widget` index discovery

## Replacement model

`atln_replace` implements the data movement needed by Ren'Py-style replacement:

```text
old at-list: a, b, c
new at-list: d, e
match:       b->d, c->e
```

Property banks carry current property values so a host can copy the outgoing transform state into the incoming transform before new ATL instructions continue.

## Prediction model

`atln_predict` traverses values and selected bytecode instructions and invokes host callbacks for:

- expression spans
- property values
- displayable/child references
- function callbacks
- contains entry PCs
- transform references

The host decides whether to load assets, prewarm render resources, invoke side-effect-safe callbacks, or just collect metadata.

## Contains/Fixed model

Consecutive `contains:` blocks are represented as a grouped child list. `atln_contains` gives the host a compact `ATLN_ContainsGroup` so the renderer can build a Fixed-like child container, submit every child block, and continue immediately without waiting for child animations to finish.

## Transition model

`atln_transition` captures and validates the `old_widget` and `new_widget` arguments and stores transition timing state. ATL-N does not impose a renderer; it exposes enough state for the host to render the old/new displayables with the same transform rules as normal ATL.

## Matrix/3D/model model

`atln_matrix` provides deterministic fixed-point 4x4 matrices for transform-space work and 4x4 color matrices for `matrixcolor`-style work. `atln_render` collects render state and submits child/model draw requests to the host.

Renderer ownership stays outside the core. ATL-N owns ATL parsing, property animation, transform state, and render intent; the host owns actual GPU/CPU drawing.
