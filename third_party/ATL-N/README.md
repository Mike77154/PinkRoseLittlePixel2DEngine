# ATL-N

**ATL-N** is a C89, arena-only, fixed-point implementation scaffold for a Ren'Py-compatible ATL dialect that can be embedded as an engine-agnostic DSL.

ATL means **Animate, Transform and Layer language** here. The syntax is intentionally mapped to Ren'Py ATL, while the runtime does not know what a sprite, Ren'Py displayable, scene graph, ECS entity, UI widget, camera, or layer is. The host supplies those meanings through callbacks.

## Hard constraints

Core library:

- C89-compatible public headers and sources.
- No heap allocation. No `malloc`, `realloc`, or `free` in the core.
- No stdio in the core library.
- No binary floating-point types in the core. All time and numeric literals are `ATLN_Fixed`.
- Caller-owned arena and caller-owned runtime lane/join storage.

Optional command-line tool and examples use the C standard I/O layer because they are host programs, not the core library.

## Required module split

```text
ATL-N/
├── include/atln/
│   ├── atln.h
│   ├── atln_config.h
│   ├── atln_types.h
│   ├── atln_arena.h
│   ├── atln_token.h
│   ├── atln_lexer.h
│   ├── atln_value.h
│   ├── atln_symtab.h
│   ├── atln_ast.h
│   ├── atln_registry.h
│   ├── atln_parser.h
│   ├── atln_semantics.h
│   ├── atln_ir.h
│   ├── atln_transpiler.h
│   ├── atln_bytecode.h
│   ├── atln_program.h
│   ├── atln_runtime.h
│   ├── atln_vm.h          # VM is currently represented by atln_runtime.h/.c
│   ├── atln_warper.h
│   ├── atln_build.h
│   └── atln_cli.h
├── src/
│   ├── atln_types.c
│   ├── atln_arena.c
│   ├── atln_token.c
│   ├── atln_lexer.c
│   ├── atln_value.c
│   ├── atln_symtab.c
│   ├── atln_ast.c
│   ├── atln_registry.c
│   ├── atln_parser.c
│   ├── atln_semantics.c
│   ├── atln_ir.c
│   ├── atln_transpiler.c
│   ├── atln_bytecode.c
│   ├── atln_program.c
│   ├── atln_runtime.c
│   ├── atln_warper.c
│   └── atln_build.c
├── cli/
│   └── atln_cli.c
├── examples/
│   ├── demo_host.c
│   └── renpy_like.atln
└── docs/
    ├── ARCHITECTURE.md
    ├── ATL_COMPAT.md
    └── HOST_API.md
```

## Pipeline

```text
source .atl/.atln
    ↓
token
    ↓
indent-aware lexer
    ↓
parser
    ↓
AST
    ↓
semantics
    ↓
IR
    ↓
transpiler
    ↓
bytecode
    ↓
VM/runtime
    ↓
host callbacks
```

## Core syntax implemented now

```renpy
transform name(params):
    property value [property value ...]
    pause 0.25
    0.25
    pass
    repeat
    repeat 3

    block:
        ...

    parallel:
        ...
    parallel:
        ...

    choice:
        ...
    choice 2.0:
        ...

    animation

    on show:
        ...
    on hover, idle:
        ...

    contains child
    contains:
        ...

    function callback_name
    time 2.0
    event hide

    linear 1.0 xalign 1.0
    ease 0.5:
        alpha 1.0
        zoom 1.1
    warp custom_warper 1.0 xpos 200
```

## Build

```sh
make
./atln_demo
./atln --check examples/renpy_like.atln
```

Strict C89 check:

```sh
make clean
make CFLAGS="-std=c89 -pedantic -Wall -Wextra -Iinclude"
```

## Host integration sketch

```c
ATLN_Arena arena;
ATLN_Program program;
ATLN_Host host;
ATLN_InstanceStorage storage;
ATLN_Instance instance;

atln_arena_init(&arena, memory, memory_size);
atln_build_program(&arena, source, source_len, &cfg, &program, &diag);

storage.lanes = lanes;
storage.lane_capacity = lane_count;
storage.joins = joins;
storage.join_capacity = join_count;

atln_instance_init(&instance, &program, "pulse_button", target_id, &host, &storage);
atln_instance_step(&instance, dt_fixed, 1024);
atln_instance_send_event(&instance, "hover");
```

## Current status

This zip is the expanded ATL-N foundation: module split, fixed-point lexer/parser/AST/semantics/IR/bytecode/runtime, no heap in core, and a compatibility map for Ren'Py ATL. It is not claiming final perfect behavioral parity with Ren'Py yet; the difficult pieces still marked in `docs/ATL_COMPAT.md` are expression evaluation parity, exact Ren'Py transform inheritance, Python callable semantics, full Penner easing curves, exact displayable prediction behavior, and renderer-specific transform property effects.

## Ren'Py-internals expansion

This package now includes additional ATL-internal support modules:

```text
include/atln/
├── atln_expr.h        # host expression bridge
├── atln_params.h      # params/curry binding
├── atln_replace.h     # replacement inheritance helpers
├── atln_predict.h     # prediction traversal
├── atln_matrix.h      # 4x4 transform/color matrices
├── atln_contains.h    # contains/Fixed-style grouping
├── atln_transition.h  # old_widget/new_widget transition state
├── atln_spline.h      # knot/circular interpolation helpers
└── atln_render.h      # render-state/model submission hooks
```

## Non-indented ATL

Indentation is no longer mandatory.

```renpy
transform brace_button: { alpha 0.0; linear 0.25 alpha 1.0; repeat }
```

Loose top-level bodies also parse:

```renpy
transform loose_button:
alpha 0.0
linear 0.25 alpha 1.0
repeat
```

For nested non-indented blocks, prefer braces.

## Extra examples

```sh
./atln --check examples/no_indent_braces.atln
./atln --check examples/no_indent_loose.atln
./atln --check examples/transition_spin.atln
```
