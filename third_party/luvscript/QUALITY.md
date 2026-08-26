# Verification

Checked from the package root with:

```sh
make clean
make test
cc -std=c89 -pedantic -Wall -Wextra -Werror -Iinclude -c src/*.c
```

The source tree was also scanned for disallowed dynamic-storage and binary real-number API calls.

`make test` runs:

```sh
./build/example_host
./build/luv_cli --check tests/smoke.luv
./build/luv_cli --bytecode tests/smoke.luv >/dev/null
./build/luv_cli --c89 tests/smoke.luv >/dev/null
```

Core guarantees:

```text
C89 strict build passes with warnings as errors.
All core storage goes through caller-provided arenas.
Runtime numerics are integer or fixed-point values.
The v2 module list is represented by real headers and real source files.
The compiler performs AST -> semantics -> IR -> bytecode.
The VM executes bytecode opcodes and installs native built-ins through the registry.
```

Known conservative area:

```text
luv_transpile_c89 emits a valid C89 wrapper plus AST trace comments.
It is a safe module/API surface, not a complete direct-lowering backend yet.
```
