# dsl_minimumv2

Small C89 Control Profile Language implementation with static-capacity storage, symbolic atoms, decimal fixed-point numeric values, lexer, parser, AST, semantic checks, IR, bytecode, VM, runtime and CLI.

## Build

```sh
make
```

## Run

```sh
./cplvm examples/shoulder.dsl input.aim cover.block_right
./cplvm --dump-tokens --dump-ast --dump-ir --dump-bc examples/robot_arm.dsl vision.target_seen task.pick
```

## Memory and numeric model

- C89 build flags: `-std=c89 -pedantic -Wall -Wextra -Werror`.
- Static-capacity storage only: bounded arrays plus a caller-owned arena buffer.
- Numeric assignment values are parsed as decimal fixed-point with scale `10000`.
- Non-numeric values remain symbols, so `side=left` and `turn=90deg` stay symbolic.

## Minimum DSL pipeline

```txt
source.dsl
  -> lexer/token stream
  -> parser/AST
  -> semantic validation
  -> IR
  -> bytecode/opcodes
  -> VM loader
  -> runtime profiles/events
```

## Directory map

```txt
dsl_minimumv2/
├─ token/        token model
├─ symtab/       fixed-capacity symbol interning
├─ polysym/      typed symbolic helper
├─ config/       build/runtime constants
├─ lexer/        indentation-aware lexer
├─ parser/       recursive-descent parser
├─ ast/          AST nodes and dump
├─ bytecode/     bytecode lowering/dump
├─ VM/           bytecode loader
├─ runtime/      profiles/modules/states/rules
├─ CLI/          command-line entry point
├─ IR/           intermediate representation
├─ Transpiler/   tiny C89-comment emitter hook
├─ arena/        caller-owned arena buffer
├─ alloc/        arena allocation facade
├─ program/      program initialization helper
├─ warper/       wrapper hook folder
├─ types/        value type names
├─ registry/     fixed-capacity registry helper
├─ common/       small common macros
├─ build/        build helper script
├─ API/          public version hook
├─ stdlib/       standard usage names
├─ compiler/     AST-to-IR compiler
├─ span/         line/column span helper
├─ util/         string helpers
├─ io/           file reader
├─ error/        bounded error helpers
├─ stream/       character stream helper
├─ value/        fixed-point value parser/formatter
├─ store/        fixed-capacity value store
├─ semantics/    semantic validator
├─ opcodes/      opcode enum
└─ built-ins/    VM primitive recognizer
```

## Syntax sketch

```txt
profile (Name) on (Host):
    target: (entity)

    camera: (Preset)
        dist=2.2
        side=right

    state (aiming):
        camera:
            dist=1.9

    rules:
        on (input.aim): _perform:execute_ (enter aiming)
        on (cover.block_right): _perform:execute_ (camera.side=left)
```
